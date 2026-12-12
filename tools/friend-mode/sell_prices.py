"""Print the C++ table of what Black Gate's weapon, armour and jewelry
merchants buy back (friend_sell_lists in exult.cc).

Each merchant buys what they sell, at half their own price, so nothing can
be bought cheaply and sold dear.  Reads each shop routine's item, frame and
price arrays from the usecode with ucread.py.  Arrows and bolts are left
out (shops price them by the dozen), and so are Rayburt's gems (he already
buys them himself, under "gems").
Usage: U7_USECODE=.../static/usecode python3 -I sell_prices.py
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ucread

# NPC number: their weapon, armour or jewelry shop routines (from
# shops_and_trainers.py; 59 is Britain's jeweler, who buys gems himself).
MERCHANTS = {
    18: ['0872', '0873'],
    54: ['0863'],
    55: ['0897', '0898'],
    59: ['08E3'],
    87: ['0952', '0953'],
    121: ['08AA', '08A9'],
    181: ['089C'],
    196: ['08D3', '08D4'],
    198: ['08A4'],
    229: ['0858', '0859'],
}
LEAVE_OUT = {722, 723, 760}    # Arrows, bolts, gems.
ANY = 65177    # -359: any frame.

funcs = ucread.read_functions()

def int_arrays(fid):
    out, cur = [], []
    for ins in ucread.disasm(funcs[fid]):
        op = ins[1]
        if op == 'UC_PUSHI':
            cur.append(ins[2][0])
        elif op == 'UC_ARRC':
            n = ins[2][0]
            if n > 1 and len(cur) >= n and None not in cur[-n:]:
                out.append(cur[-n:])
            cur = []
        elif op == 'UC_PUSHS':
            cur.append(None)
        else:
            cur = []
        if len(out) >= 3:
            break
    return out

def shop(fid):
    arrs = int_arrays(fid)
    shapes, rest = arrs[0], arrs[1:]
    frames = [ANY] * len(shapes)
    if len(rest) > 1 and len(rest[0]) == len(shapes) and (ANY in rest[0] or max(rest[0]) < 40):
        frames, rest = rest[0], rest[1:]
    return [(s, -1 if f == ANY else f, p) for s, f, p in zip(shapes, frames, rest[0]) if s and s not in LEAVE_OUT]

print('static const std::map<int, std::vector<Friend_sell_price>> friend_sell_lists{')
for npc, routines in MERCHANTS.items():
    rows = [r for fid in routines for r in shop(int(fid, 16))]
    print('\t\t{%d, {%s}},' % (npc, ', '.join('{%d, %d, %d}' % (s, f, p // 2) for s, f, p in rows)))
print('};')
