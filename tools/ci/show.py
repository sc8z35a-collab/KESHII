"""show.py <folder> <name> [width]: every picture of the folder on one sheet, written into the log as text, so that it can be read from anywhere the
log can be read (fetch: tools/ci/look.sh <job>)."""
import base64, glob, io, sys, textwrap
from PIL import Image
im = [Image.open(x).convert('RGB') for x in sorted(glob.glob(sys.argv[1] + '/*.png'))][:12]
if im:
    n = 1 if len(im) == 1 else 2; w, h = im[0].size; W = Image.new('RGB', (w * n, h * ((len(im) + n - 1) // n)))
    for i, x in enumerate(im): W.paste(x, (w * (i % n), h * (i // n)))
    m = int(sys.argv[3]) if len(sys.argv) > 3 else 1900
    if W.width > m: W = W.resize((m, W.height * m // W.width), Image.LANCZOS)
    b = io.BytesIO(); W.save(b, 'WEBP', quality=78, method=6)
    print('PICTURE', sys.argv[2]); print('\n'.join(textwrap.wrap(base64.b64encode(b.getvalue()).decode(), 4000))); print('END')
