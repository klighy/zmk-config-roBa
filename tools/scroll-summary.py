"""Summarize scroll-probe output. Use just one scroll device while recording."""
from collections import Counter
from statistics import median
import sys

batches = []
mouse = []
for line in sys.stdin:
    parts = line.split()
    if len(parts) < 4 or parts[1] not in ('CG', 'HID'):
        continue
    t, kind = float(parts[0]), parts[1]
    if kind == 'HID':
        mouse.append(t)
        if parts[2:4] == ['0', '0']:
            continue
    if not batches or t - batches[-1][-1][0] > 1000:
        batches.append([])
    batches[-1].append((t, kind, list(map(float, parts[2:4 if kind == 'HID' else 9]))))

def timing(ts):
    gaps = [b-a for a,b in zip(ts, ts[1:])]
    separated = [g for g in gaps if 3 < g < 50]
    print(f'n={len(ts)} <1ms={sum(g<1 for g in gaps)}',
          'median(3..50ms)=', round(median(separated), 3) if separated else '-')

print('Mouse reports (including non-scroll)')
timing(mouse)
for b in batches:
    print(f'\n{b[0][0]:.1f}..{b[-1][0]:.1f} ms')
    for kind in ('HID','CG'):
        rows = [(t,v) for t,k,v in b if k == kind]
        print(kind, end=' ')
        timing([t for t,v in rows])
        print('totals', [round(sum(c),4) for c in zip(*(v[:6] for t,v in rows))])
        print('most common', Counter(tuple(v) for t,v in rows).most_common(4))
