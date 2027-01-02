"""The first voice as it can be made on the phone itself (REQUIREMENTS 577-582, 699): what reads the words is the pupil that was taught before (read.net),
what turns that into sound are the very parts of the model the first voice came from (jvnv-M1-jp): its flow and its decoder, nothing taught anew, nothing rough.
export.py <folder of jvnv-M1-jp> <out: voice.net> <out: check.bin>      see native/src/voice/throat.cpp"""
import struct, sys, pathlib
import numpy as np, torch
if not hasattr(torch.jit, 'script'): torch.jit.script = lambda f=None, **k: f if f else (lambda g: g)
from style_bert_vits2.tts_model import TTSModel
from torch.nn.utils import remove_weight_norm
from torch.nn.utils.parametrize import is_parametrized, remove_parametrizations
d, out, check = pathlib.Path(sys.argv[1]), sys.argv[2], sys.argv[3]
m = TTSModel(model_path=d / 'model.safetensors', config_path=d / 'config.json', style_vec_path=d / 'style_vectors.npy', device='cpu'); m.load()
net = [v for k, v in vars(m).items() if k.endswith('net_g')][0].eval(); print(open(d / 'config.json').read()[:2500])
for x in net.modules():
    try: remove_weight_norm(x)
    except ValueError: pass
    if is_parametrized(x, 'weight'): remove_parametrizations(x, 'weight')
T = [(k, v.detach().float()) for k, v in net.state_dict().items() if k.startswith(('flow.', 'dec.', 'emb_g.'))]
print('\n'.join(f'{k} {tuple(v.shape)}' for k, v in T if not any(f'.{i}.' in k for i in (1, 2, 3, 5, 7, 8, 9, 10, 11, 12, 13, 14))))
old = open(pathlib.Path(__file__).parent / 'read.net', 'rb').read(); tag, n = struct.unpack_from('<II', old); q = 8; bits = []
for _ in range(n):
    l, = struct.unpack_from('<I', old, q); k = old[q + 4:q + 4 + l].decode(); q += 4 + l; nd, = struct.unpack_from('<I', old, q); sh = struct.unpack_from(f'<{nd}I', old, q + 4); q += 4 + 4 * nd; at, = struct.unpack_from('<I', old, q); q += 4; bits.append((k, sh, old[at:at + 2 * int(np.prod(sh))]))
for k, v in T:
    if k.startswith('flow.') and v.ndim == 3 and v.numel() > 30000:       # a byte for every number there, and a scale for every row
        s = v.abs().amax((1, 2)).clamp(min=1e-9) / 127; bits.append((k + '#8', tuple(v.shape), np.round((v / s[:, None, None]).numpy()).astype('i1').tobytes())); v, k = s, k + '#s'
    bits.append((k, tuple(v.shape), v.numpy().astype('<f2').tobytes() if not k.endswith('#s') else v.numpy().astype('<f4').tobytes()))
head = struct.pack('<II', tag, len(bits)); size = 8 + sum(4 + len(k) + 4 + 4 * len(sh) + 4 for k, sh, b in bits); at = (size + 63) // 64 * 64; body = []; pos = 0
for k, sh, b in bits: head += struct.pack('<I', len(k)) + k.encode() + struct.pack(f'<I{len(sh)}I', len(sh), *sh) + struct.pack('<I', at + pos); b += b'\0' * (-len(b) % 64); body.append(b); pos += len(b)
open(out, 'wb').write(head + b'\0' * (at - size) + b''.join(body)); print(len(bits), 'pieces', (at + pos) / 1e6, 'MB')
torch.manual_seed(1); F = 48; z = torch.randn(1, 192, F) * .6; mask = torch.ones(1, 1, F); g = net.emb_g(torch.zeros(1, dtype=torch.long)).unsqueeze(-1)
with torch.no_grad(): a = net.flow(z, mask, g=g, reverse=True); o = net.dec(a, g=g)
open(check, 'wb').write(struct.pack('<II', F, o.shape[-1]) + z[0].T.numpy().astype('<f4').tobytes() + a[0].T.numpy().astype('<f4').tobytes() + o[0, 0].numpy().astype('<f4').tobytes()); print('check', F, tuple(o.shape), float(o.abs().mean()))
