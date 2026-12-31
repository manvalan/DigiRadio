import json, sys, numpy as np
import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
runs = sys.argv[1:]
import os
BASE = os.environ.get('EMS_RUNS', 'runs')
data = {r: json.load(open(os.path.join(BASE, r, 'sparams.json'))) for r in runs}
names = [k for k in data[runs[0]] if k not in ('f', 'ANT')]
f = np.array(data[runs[0]]['f']) / 1e6
bands = {'FM 88-108': (88, 108), 'DAB 174-240': (174, 240), '80-250': (80, 250)}
print('sorgente', *[f'{b}:{r}' for b in bands for r in runs])
for n in names:
    row = []
    for b, (lo, hi) in bands.items():
        m = (f >= lo) & (f <= hi)
        for r in runs:
            v = np.array(data[r][n])[m]
            row.append(10*np.log10(np.mean(10**(v/10))))  # power average
    print(n, ' '.join(f'{x:7.1f}' for x in row))
fig, axs = plt.subplots(len(names), 1, figsize=(9, 2.6*len(names)), sharex=True)
for ax, n in zip(axs, names):
    for r in runs:
        ax.plot(f, data[r][n], label=r)
    ax.set_title(n); ax.set_ylabel('dB'); ax.grid(alpha=.3)
    for lo, hi in [(88, 108), (174, 240)]:
        ax.axvspan(lo, hi, color='k', alpha=.06)
axs[0].legend(); axs[-1].set_xlabel('MHz'); axs[-1].set_xlim(60, 280)
plt.tight_layout(); plt.savefig(os.path.join(BASE, 'compare.png'), dpi=80)
