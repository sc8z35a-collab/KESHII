import re
p='/home/user/KESHII/docs/REQUIREMENTS.md'
R="10 15 19 20 21 23 27 31 39 76 79 80 82-89 94 96 104-114 116-133 157 173-175 178-183 188-195 202 210 212 213 219 221-232 238 242 255-262 277-332".split()
ok=set()
for r in R:
    a,*b=r.split('-'); ok|=set(range(int(a),int(b[0] if b else a)+1))
s=open(p).read().split('\n'); n=0
for i,l in enumerate(s):
    m=re.match(r'\| (\d+) \|',l)
    if m and int(m[1]) in ok and re.search(r'\| (☐|◐)[^|]*\|$',l): s[i]=re.sub(r'\| (☐|◐)[^|]*\|$','| ☑ |',l); n+=1
    if m and int(m[1])==273: s[i]=re.sub(r'\| (☐|◐)[^|]*\|$','| ◐ |',l)
open(p,'w').write('\n'.join(s)); print(n)
print({c:sum(1 for l in s if re.match(r'\| \d+ \|',l) and l.rstrip().endswith(c+' |')) for c in '☑◐☐'})
