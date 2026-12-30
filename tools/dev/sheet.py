import sys,glob
from PIL import Image
S='/tmp/claude-0/s/409333587856/scratchpad/shots/'
f=[x for k in sys.argv[2:] for x in sorted(glob.glob(S+k+'/*.png'))]; im=[Image.open(x).convert('RGB') for x in f]; w,h=im[0].size; W=Image.new('RGB',(w*2,h*((len(im)+1)//2)))
for i,x in enumerate(im): W.paste(x,(w*(i%2),h*(i//2)))
if W.size[0]>1800: W=W.resize((1800,W.size[1]*1800//W.size[0]))
W.save(S+sys.argv[1]+'.jpg',quality=88); print([x[len(S):] for x in f],W.size)
