"""For each story flag: the usecode functions that set it and the lines of
dialogue just before, as JSON, to write or check its autonote
(data/bg/autonotes.txt).  Usage: python3 -I flag_context.py out.json"""
import sys, os, re, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ucread
funcs = ucread.read_functions()
names = {}
for line in open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'data', 'bg', 'autonotes.txt')):
    m = re.match(r'^(#?)0x([0-9A-Fa-f]+):(.*)$', line.rstrip('\n'))
    if m:
        names[int(m.group(2), 16)] = (m.group(1) == '#', m.group(3))
sets = {}
for fid, f in funcs.items():
    ins = list(ucread.disasm(f))
    recent = []
    for k, (off, name, vals) in enumerate(ins):
        if name in ('UC_PUSHS', 'UC_ADDSI'):
            s = ucread.string_at(f, vals[0]).strip()
            if len(s) > 3:
                recent.append(s)
                recent = recent[-3:]
        if name == 'UC_POPF':
            prev = ins[k-1] if k else None
            val = prev[2][0] if prev and prev[1] in ('UC_PUSHB','UC_PUSHI','UC_PUSHTRUE') and prev[2] else (1 if prev and prev[1]=='UC_PUSHTRUE' else None)
            if prev and prev[1] == 'UC_PUSHFALSE': val = 0
            if val == 0: continue
            sets.setdefault(vals[0], []).append((fid, list(recent)))
first = {}
for fid, f in funcs.items():
    ss = [s for s in f.strings.split(b'\0') if len(s) > 3]
    first[fid] = ss[0].decode('latin-1')[:50] if ss else ''
out = []
for flag in sorted(set(names) | set(sets)):
    silent, text = names.get(flag, (True, ''))
    out.append({'flag': flag, 'name': text, 'silent': silent,
                'sets': [{'fn': '%04X' % fid, 'fn_first': first[fid], 'before': r} for fid, r in sets.get(flag, [])[:4]]})
json.dump(out, open(sys.argv[1], 'w'), indent=1)
print(len(out), sum(1 for o in out if o['sets']))
