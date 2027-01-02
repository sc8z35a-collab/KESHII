# The actor: Irodori-TTS v5 Small in its four-step form (MIT), run on this computer. Decoder of the codec written out here, weights from the GGUF file.
import os, sys, math, time
os.environ.setdefault('KMP_BLOCKTIME', '0'); os.environ.setdefault('OMP_WAIT_POLICY', 'PASSIVE')      # two sets of workers must not wait in each other's way
import numpy as np, torch
import torch.nn.functional as F
B = os.environ['IRODORI']                      # m/pdd4.safetensors, m/q8.gguf (the decoder), space/irodori_tts (the authors' package)
sys.path.insert(0, B + '/space')
import irodori_tts.checkpoint, irodori_tts.generation, irodori_tts.inference_runtime as RT, irodori_tts.codec as CO
from irodori_tts.request import SamplingRequest
STEPS = 4
class PDD(irodori_tts.checkpoint.TextToLatentRFDiT):
    def __init__(s, *a, **k):
        super().__init__(*a, **k); o = s.out_proj; s.out_proj = torch.nn.Linear(o.in_features, STEPS * o.out_features)
def schedule(n):
    g = torch.cos(torch.arange(129, dtype=torch.float64) * math.pi / 256); g[0], g[-1] = 1.0, 0.0
    return g.float()[::128 // n]
@torch.inference_mode()
def sample(model, conditions, latent_mask, *, initial_noise, use_context_kv_cache=True, **_):
    x = initial_noise.float(); ctx = model.project_context(conditions) if use_context_kv_cache else None; ts = schedule(STEPS)
    for i in range(STEPS):
        out = model.velocity(x.to(model.dtype), ts[i].expand(x.shape[0]).to(model.dtype), conditions, latent_mask, context_kv=ctx)
        x = x + (ts[i + 1] - ts[i]) * out.reshape(*x.shape[:2], STEPS, x.shape[2])[:, :, i].float()
    return x.to(model.dtype)
irodori_tts.checkpoint.TextToLatentRFDiT = PDD
irodori_tts.generation.sample_euler_rf_cfg = sample
class Codec:
    """Latent to sound: a pile of upsampling convolutions with periodic activations."""
    sample_rate, latent_dim, hop = 48000, 32, 1920
    def __init__(s, which='codec.distilled.w768-48k'):
        import gguf
        s.w = {}
        for t in gguf.GGUFReader(B + '/m/q8.gguf').tensors:
            if t.name.startswith(which + '.'):
                s.w[t.name[len(which) + 1:]] = torch.from_numpy(np.array(t.data, np.float32).reshape([int(x) for x in reversed(t.shape)]))
        for k, v in list(s.w.items()):
            if v.dim() == 3: s.w[k] = (v.permute(2, 1, 0) if '.up.' in k else v.permute(1, 2, 0)).contiguous()
        s.model = type('M', (), dict(hop_length=1920))()
        s.device, s.dtype = torch.device('cpu'), torch.float32
    def conv(s, x, n, d=1): w = s.w[n + '.weight']; return F.conv1d(x, w, s.w[n + '.bias'], padding=d * (w.shape[2] - 1) // 2, dilation=d)
    def snake(s, x, n): a = s.w[n + '.alpha'].view(1, -1, 1); return x + torch.sin(a * x) ** 2 * s.w[n + '.inv_alpha'].view(1, -1, 1)
    @torch.inference_mode()
    def decode_latent(s, z):
        x = s.conv(s.conv(z.float().transpose(1, 2), 'in_proj'), 'conv_in')
        for i, r in enumerate((12, 10, 8, 2)):
            x = s.snake(x, f'blk.{i}.snake'); w = s.w[f'blk.{i}.up.weight']
            x = F.conv_transpose1d(x, w, s.w[f'blk.{i}.up.bias'], stride=r, padding=(w.shape[2] - r) // 2)
            for j, d in enumerate((1, 3, 9)):
                k = f'blk.{i}.res.{j}.'; x = x + s.conv(s.snake(s.conv(s.snake(x, k + 'snake1'), k + 'conv1', d), k + 'snake2'), k + 'conv2')
        return torch.tanh(s.conv(s.snake(x, 'out_snake'), 'conv_out'))
# The same calculation, handed to a compiler for this kind of processor: two and a half times as fast, and the same sound to the sixth place.
class Quick(Codec):
    def __init__(s, *a):
        super().__init__(*a); s.q = None
    def ready(s):
        import openvino as ov
        plain = Codec.decode_latent.__wrapped__
        class D(torch.nn.Module):
            def forward(_, z): return plain(s, z)
        m = ov.convert_model(D(), example_input=torch.zeros(1, 50, 32)); m.reshape([-1, -1, 32])
        s.q = ov.Core().compile_model(m, 'CPU', {'PERFORMANCE_HINT': 'LATENCY', 'INFERENCE_NUM_THREADS': int(os.environ.get('THREADS', 4))})
    def decode_latent(s, z):
        if s.q is None: s.ready()
        # lengths in whole seconds, so that few different plans have to be made
        n = z.shape[1]; y = s.q(F.pad(z.float(), (0, 0, 0, -n % 25)).numpy())[0]
        return torch.from_numpy(np.array(y[..., :n * 1920]))
CO.DACVAECodec.load = classmethod(lambda c, **k: Quick())
RT.DACVAECodec.load = CO.DACVAECodec.load
# What repeats is thought through once: how a voice and a manner are described. And the many layers calculate with whole numbers.
def actor(threads=4, quick=True):
    torch.set_num_threads(threads)
    a = RT.InferenceRuntime.from_key(RT.RuntimeKey(checkpoint=B + '/m/pdd4.safetensors', model_device='cpu', codec_device='cpu'))
    if quick:
        torch.ao.quantization.quantize_dynamic(a.model.blocks, {torch.nn.Linear}, dtype=torch.qint8, inplace=True)
        for n in ('pretrained_text_backbone', 'pretrained_caption_backbone'):
            m = getattr(a.model, n)
            try: torch.ao.quantization.quantize_dynamic(m, {torch.nn.Linear}, dtype=torch.qint8, inplace=True)
            except Exception as e: print('not quick:', n, e)
    m, f, keep = a.model, a.model._encode_tokens, {}
    def once(enc, back, ids, mask):
        k = (id(enc), bytes(ids.numpy().tobytes()), bytes(mask.numpy().tobytes()))
        if k not in keep:
            if len(keep) > 4000: keep.clear()
            keep[k] = f(enc, back, ids, mask)
        return keep[k]
    m._encode_tokens = once
    g, held = m._encode_speaker, {}
    def heard(batch, text):
        r = batch.get('ref_latent')
        if r is None: return g(batch, text)
        k = (r.numpy().tobytes(), batch['ref_mask'].numpy().tobytes())
        if k not in held: held[k] = g(batch, text)
        return held[k]
    m._encode_speaker = heard
    return a
