#!/usr/bin/env python3
"""Writes native/src/game/state.gen.h: what every kind of thing in the game consists of, down to the last number, as the compiler
sees it. With it a game that is cut off goes on where it was (REQUIREMENTS 492); nothing can be forgotten when a field is added,
because nobody writes this list by hand, and state.cpp does not compile when it is out of date.

    python3 tools/state/gen.py            (needs g++ and gdb)
"""
import json, os, re, subprocess, tempfile
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', 'native'))
# What belongs to the machine and not to the game: the picture maker, the sounds, what is built the same way every time.
SKIP = {'Game': {'aside_', 'unheard_', 'faint_', 'sideMs_', 'R', 'bank', 'words', 'takes', 'level_', 'earth', 'mesh_', 'uiTex_', 'shopTex_', 'goodsTex_', 'chairTex_', 'roadTex_', 'blank_', 'resound_', 'stamp_', 'autoT_', 'pw', 'ph', 'ear', 'earRight', 'muffle', 'loops'},
        'Stage': {'cage', 'feeder', 'tiles', 'heads', 'nextId', 'bank', 'takes', 'onLine', 'brain', 'menu_'},
        'Feeder': {'white', 'black'}, 'Fluids': {'wind', 'vein', 'world', 'form', 'skin', 'now_'}, 'Target': {'e'}, 'phys::World': {'wind', 'windy', 'ix_'}}
HEAD = ''.join(f'#include <{h}>\n' for h in 'algorithm array atomic cmath condition_variable cstdint cstdio cstdlib cstring deque functional map memory mutex optional set string string_view thread unordered_map unordered_set vector'.split())
GDB = r'''
import gdb, json
seen = {}
def walk(t):
    t = t.strip_typedefs().unqualified()
    if t.code == gdb.TYPE_CODE_ARRAY: return walk(t.target())
    if t.code != gdb.TYPE_CODE_STRUCT: return
    n = str(t)
    if n.startswith('std::'):
        for i in range(3):
            try: k = t.template_argument(i)
            except Exception: break
            if isinstance(k, gdb.Type): walk(k)
        return
    if n in seen or n.startswith('struct {'): return
    fs = seen[n] = []
    for f in t.fields():
        if not hasattr(f, 'bitpos'): continue
        fs.append((('<base>' if f.is_base_class else f.name), str(f.type), f.type.strip_typedefs().code == gdb.TYPE_CODE_PTR))
        walk(f.type)
walk(gdb.lookup_type('Game'))
json.dump(seen, open('OUT', 'w'))
'''
def main():
    with tempfile.TemporaryDirectory() as d:
        src, obj, out = (os.path.join(d, n) for n in ('t.cpp', 't.o', 'f.json'))
        open(src, 'w').write(HEAD + '#define private public\n#include "game/game.h"\nGame* g;\nint main() { return int(sizeof *g); }\n')
        subprocess.run(['g++', '-std=c++20', '-g', '-O0', '-w', '-I', ROOT + '/src', '-I', ROOT + '/third_party', '-c', src, '-o', obj], check=True)
        open(d + '/g.py', 'w').write(GDB.replace('OUT', out))
        subprocess.run(['gdb', '-nx', '-batch', '-x', d + '/g.py', obj], check=True, stdout=subprocess.DEVNULL)
        types = json.load(open(out))
    used, order = {'Game'}, []
    def visit(n):
        for f, t, _ in types[n]:
            if f in SKIP.get(n, ()): continue
            for k in types:
                if k not in used and re.search(r'(?<![\w:])' + re.escape(k) + r'(?![\w:])', t): used.add(k), visit(k)
        order.append(n)
    visit('Game')
    # which of them hold something that is not a plain lump of memory
    bad, L = set(), []
    for n in order:
        fs = [(f, t) for f, t, p in types[n] if f not in SKIP.get(n, ())]
        for f, t, p in types[n]:
            if p and f not in SKIP.get(n, ()): raise SystemExit(f'{n}::{f} is a pointer: say in SKIP that it is not kept, or keep a number instead')
        if any(f == '<base>' for f, _ in fs): raise SystemExit(f'{n} has a base class')
        L.append(f'template <class A> void io(A& a, {n}& v) {{')
        row = '   '
        for f, _ in fs:
            if len(row) > 150: L.append(row); row = '   '
            row += f' F({n}, {f})'
        if fs: L.append(row)
        L.append('}')
        if SKIP.get(n) or any(re.search(r'(?<![\w:])' + re.escape(k) + r'(?![\w:])', t) for _, t in fs for k in bad): bad.add(n)
    size = lambda n: f'sizeof({n})'
    host = [f'static_assert(sizeof({n}) == SIZE, "tools/state/gen.py has to be run again");' for n in order]
    text = ['// Written by tools/state/gen.py: every field of everything the game consists of. Do not edit.', '#pragma once', f'constexpr uint32_t STATE_KEY = 0x{fnv(chr(10).join(L)):08x}u;', 'namespace state {', '#define F(T, f) if constexpr (A::named) a.name(#T "." #f); a(v.f);']
    text += [f'template <class A> void io(A& a, {n}& v);' for n in order] + L + ['template <class T> constexpr bool PARTLY = false;'] + [f'template <> inline constexpr bool PARTLY<{n}> = true;' for n in order if n in bad]
    text += ['#undef F', '}  // namespace state', '']
    # the sizes, as this compiler lays them out: a field added without a new list is noticed at once
    with tempfile.TemporaryDirectory() as d:
        open(d + '/s.cpp', 'w').write(HEAD + '#define private public\n#include "game/game.h"\nint main() {\n' + ''.join(f'    printf("{n} %zu\\n", sizeof({n}));\n' for n in order) + '}\n')
        subprocess.run(['g++', '-std=c++20', '-w', '-I', ROOT + '/src', '-I', ROOT + '/third_party', '-c', d + '/s.cpp', '-o', d + '/s.o'], check=True)
        sizes = dict(l.rsplit(' ', 1) for l in run_sizes(d))
    text += ['#if defined(__GLIBCXX__) && defined(__x86_64__)'] + [f'static_assert(sizeof({n}) == {sizes[n]}, "{n} has changed: run tools/state/gen.py");' for n in order] + ['#endif', '']
    open(ROOT + '/src/game/state.gen.h', 'w').write('\n'.join(text))
    print(len(order), 'kinds,', sum(len(types[n]) - len(SKIP.get(n, ())) for n in order), 'fields')
def run_sizes(d):
    # sizes only: constants, so nothing of the game has to be linked
    subprocess.run(['g++', d + '/s.o', '-Wl,--unresolved-symbols=ignore-all', '-o', d + '/s'], check=True)
    return subprocess.run([d + '/s'], check=True, capture_output=True, text=True).stdout.split('\n')[:-1]
def fnv(s):
    h = 2166136261
    for c in s.encode(): h = (h ^ c) * 16777619 & 0xffffffff
    return h
main()
subprocess.run([os.sys.executable, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'schema.py'), ROOT, ROOT + '/src/game/save.gen.h'], check=True)
