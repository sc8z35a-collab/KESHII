# Writes the three pupils into the file the game reads: python3 export.py <txt.pt> <mid.pt> <voc.pt> <out>      (see native/src/voice/net.cpp)
import sys, struct, torch, numpy as np
bits = []
for pre, f in zip(('txt.', 'mid.', 'voc.'), sys.argv[1:4]):
    q = torch.load(f, map_location='cpu', weights_only=True); q = q.get('E', q.get('G', q))
    for k, v in q.items():
        if k.endswith('win'): continue
        v = v.float()
        if k.startswith('ins.') and k.endswith('weight'): v = v.permute(0, 2, 1).reshape(v.shape[0], -1)        # looks at 7 frames (or one): the same as one dense step from them side by side
        bits.append((pre + k, v.numpy().astype('<f2')))
head = struct.pack('<II', 0x434F564B, len(bits)); size = 8 + sum(4 + len(k) + 4 + 4 * v.ndim + 4 for k, v in bits); at = (size + 63) // 64 * 64; body = b''
for k, v in bits:
    head += struct.pack('<I', len(k)) + k.encode() + struct.pack(f'<I{v.ndim}I', v.ndim, *v.shape) + struct.pack('<I', at + len(body)); b = v.tobytes(); body += b + b'\0' * (-len(b) % 64)
open(sys.argv[4], 'wb').write(head + b'\0' * (at - size) + body); print(len(bits), 'pieces', (at + len(body)) >> 20, 'MB')
