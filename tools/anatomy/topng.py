import sys
from PIL import Image
b = open(sys.argv[1], 'rb').read()
i = b.index(b'\n')
w, h = map(int, b[:i].split())
Image.frombytes('RGBA', (w, h), b[i + 1:]).save(sys.argv[2])
