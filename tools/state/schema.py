#!/usr/bin/env python3
"""What a save file of this version of the game consists of, field by field, with names: that is what lets every later version read it and
keep whoever lives in it (REQUIREMENTS 586). The order of the fields comes from the io() members in the headers, their types from the compiler.

    python3 tools/state/schema.py <native folder> <out file>            (needs g++ and gdb)

One line for each kind of thing: `S name io|raw size field:type field:type ...` (raw: field@offset:type). Types: f4 i4 u1 b1 ... numbers, V<type> a
list, A<n>,<type> a fixed row, P<type> what is owned, @name a thing, #name the same as a plain lump of memory."""
import json, os, re, subprocess, sys, tempfile
sys.argv += [''] * 3
ROOT, OUT = os.path.abspath(sys.argv[1]), sys.argv[2]
HEAD = ''.join(f'#include <{h}>\n' for h in 'algorithm array atomic cmath condition_variable cstdint cstdio cstdlib cstring deque functional map memory mutex optional set string string_view thread unordered_map unordered_set vector'.split())

def io_lists():
    """name of the struct (with what it lies in) -> names in the order they are written"""
    out = {}
    for d in ('core', 'sim', 'game'):
        for f in sorted(os.listdir(f'{ROOT}/src/{d}')):
            if not f.endswith('.h'): continue
            s = re.sub(r'//[^\n]*|/\*.*?\*/', '', open(f'{ROOT}/src/{d}/{f}').read(), flags=re.S)
            stack, i, last = [], 0, 0
            for m in re.finditer(r'[{};]', s):
                c, i = m.group(), m.start()
                if c == '{':
                    h = s[last:i]
                    k = re.search(r'\b(?:struct|class|namespace)\s+(\w+)(?:\s*:\s*[^{]*)?\s*$', h)
                    if re.search(r'\bvoid io\((?:A)& \w+\)\s*$', h) and 'const' not in h[-8:]:
                        depth, j = 1, i + 1
                        while depth: depth += {'{': 1, '}': -1}.get(s[j], 0); j += 1
                        a, body = re.search(r'\bA& (\w+)\)\s*$', h).group(1), s[i + 1:j - 1]
                        names = []
                        for st in body.split(';'):
                            st = st.strip()
                            for part in re.split(r',\s*(?=[\w.]+\.io\()', st):
                                p = re.match(r'^([\w.]+)\.io\(' + a + r'\)$', part.strip())
                                if p: names.append(p.group(1)); continue
                                if part.strip().startswith(a + '('): names += re.findall(r'\(([^()]+)\)', part)
                                elif part.strip(): raise SystemExit(f'{f}: cannot read io of {stack}: {part}')
                        out['::'.join(x for x in stack if x)] = names
                    stack.append(k.group(1) if k else '')
                elif c == '}' and stack: stack.pop()
                last = i + 1
    return out
GDB = r'''
import gdb, json
IO = json.load(open('IOF'))
seen = {}
def prim(t):
    s = t.sizeof
    if t.code == gdb.TYPE_CODE_FLT: return 'f%d' % s
    if t.code == gdb.TYPE_CODE_BOOL: return 'b1'
    if t.code in (gdb.TYPE_CODE_INT, gdb.TYPE_CODE_CHAR): return ('u' if 'unsigned' in str(t.unqualified()) else 'i') + str(s)
    if t.code == gdb.TYPE_CODE_ENUM:
        try: u = str(t.target())
        except Exception: u = ''
        return ('u' if 'unsigned' in u or s < 4 and 'int' not in u else 'i') + str(s)
def name(t): return str(t.strip_typedefs().unqualified())
def raw(t):
    t = t.strip_typedefs().unqualified()
    if t.code == gdb.TYPE_CODE_ARRAY:
        a, b = t.range(); return 'A%d,%s' % (b - a + 1, raw(t.target()))
    p = prim(t)
    if p: return p
    n = str(t)
    if n.startswith('std::array<'): return 'A%d,%s' % (int(t.template_argument(1)), raw(t.template_argument(0)))
    if t.code == gdb.TYPE_CODE_STRUCT:
        if '#' + n not in seen:
            seen['#' + n] = None
            seen['#' + n] = (t.sizeof, [(f.name, f.bitpos // 8, raw(f.type)) for f in t.fields() if hasattr(f, 'bitpos') and not f.is_base_class])
        return '#' + n
    raise Exception('raw ' + n)
def plain(t):
    t = t.strip_typedefs().unqualified()
    if t.code == gdb.TYPE_CODE_ARRAY: return plain(t.target())
    if prim(t): return True
    n = str(t)
    if n.startswith('std::array<'): return plain(t.template_argument(0))
    if n.startswith('std::'): return False
    return t.code == gdb.TYPE_CODE_STRUCT and all(plain(f.type) for f in t.fields() if hasattr(f, 'bitpos'))
def at(t, path):
    for k in path.replace('[', '.[').split('.'):
        t = t.strip_typedefs().unqualified()
        if k.startswith('['): t = t.target() if t.code == gdb.TYPE_CODE_ARRAY else t.template_argument(0)
        else: t = [f for f in t.fields() if f.name == k][0].type
    return t
def item(t):
    t = t.strip_typedefs().unqualified(); n = str(t)
    if n.startswith('std::vector<') or n.startswith('std::deque<') or n.startswith('std::__cxx11::deque<'):
        e = t.template_argument(0); lump = plain(e) and name(e) not in IO and n.startswith('std::vector<')
        return 'V' + (raw(e) if lump else item(e))
    if n.startswith('std::unique_ptr<'): return 'P' + item(t.template_argument(0))
    if n in IO:
        if '@' + n not in seen:
            seen['@' + n] = None
            seen['@' + n] = (t.sizeof, [(p, 0, item(at(t, p))) for p in IO[n]])
        return '@' + n
    if n.startswith('std::array<'):
        e = t.template_argument(0)
        return 'A%d,%s' % (int(t.template_argument(1)), raw(e) if plain(e) else item(e))
    return raw(t)
item(gdb.lookup_type('Game'))
json.dump(seen, open('OUTF', 'w'))
'''
def main():
    io = io_lists()
    with tempfile.TemporaryDirectory() as d:
        open(d + '/t.cpp', 'w').write(HEAD + '#define private public\n#include "game/game.h"\nGame* g;\nint main() { return int(sizeof *g); }\n')
        subprocess.run(['g++', '-std=c++20', '-g', '-O0', '-w', '-I', ROOT + '/src', '-I', ROOT + '/third_party', '-c', d + '/t.cpp', '-o', d + '/t.o'], check=True)
        json.dump(io, open(d + '/io.json', 'w'))
        open(d + '/g.py', 'w').write(GDB.replace('IOF', d + '/io.json').replace('OUTF', d + '/o.json'))
        r = subprocess.run(['gdb', '-nx', '-batch', '-x', d + '/g.py', d + '/t.o'], capture_output=True, text=True)
        if not os.path.exists(d + '/o.json'): raise SystemExit(r.stderr[-3000:])
        seen = json.load(open(d + '/o.json'))
    squeeze = lambda s: s.replace(' ', '')
    L = []
    for n, (size, fs) in seen.items():
        L.append(('S ' + squeeze(n[1:]) + (' io ' if n[0] == '@' else ' raw ') + str(size) + ''.join(f' {f}' + (f'@{o}' if n[0] == '#' else '') + ':' + squeeze(t) for f, o, t in fs)))
    text = '\n'.join(L) + '\n'
    if OUT.endswith('.h'):          # as part of the program: this is what the next version will need
        text = '// Written by tools/state/gen.py: what a save file of this version consists of. Do not edit.\n#pragma once\nstatic const char SAVE_NAMES[] =\n' + '\n'.join('R"~(' + text[i:i + 12000] + ')~"' for i in range(0, len(text), 12000)) + ';\n'
    if OUT: open(OUT, 'w').write(text)
    print(len(L), 'kinds,', sum(len(v[1]) for v in seen.values()), 'fields,', sum(map(len, L)), 'bytes')
main()
