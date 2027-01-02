import os, sys, shutil, filecmp
a, b = sys.argv[1:3]
seen = set()
for d, _, fs in os.walk(a):
    r = os.path.relpath(d, a); os.makedirs(os.path.join(b, r), exist_ok=True)
    for f in fs:
        x, y = os.path.join(d, f), os.path.join(b, r, f); seen.add(os.path.normpath(y))
        if not os.path.exists(y) or not filecmp.cmp(x, y, shallow=False): shutil.copy2(x, y); os.utime(y)
for d, _, fs in os.walk(b):
    for f in fs:
        y = os.path.normpath(os.path.join(d, f))
        if y not in seen: os.remove(y)
