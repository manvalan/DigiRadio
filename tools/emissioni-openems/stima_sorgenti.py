"""Stima del rumore all'antenna: spettro trapezoidale delle sorgenti x S21."""
import json, numpy as np, sys
import os
R = os.environ.get('EMS_RUNS', 'runs')
def load(r):
    d = json.load(open(f'{R}/{r}/sparams.json')); return np.array(d['f']), d
# name: (port, A [V], f_sw [Hz], duty, tr [s])
SRC = {'U5':  ('U5_sw', 3.8, 2.4e6, 0.87),
       'U11': ('U11_sw', 3.8, 2.4e6, 0.87),
       'U4':  ('U4_sw', 3.8, 1.5e6, 0.32),
       'U10': ('U10_sw', 5.0, 1.5e6, 0.76),
       'SPDIF': ('SPDIF', 3.3, 3.072e6, 0.5)}
BANDS = {'FM': (88e6, 108e6), 'DAB': (174e6, 240e6)}
def harm(A, f0, d, tr, f):
    n = f / f0
    c = 2*A*d*np.abs(np.sinc(n*d))*np.abs(np.sinc(n*tr*f0))   # peak
    # envelope (ignore sinc zeros of duty: worst line near f)
    env = 2*A*d*np.minimum(1, 1/(np.pi*n*d))*np.minimum(1, 1/(np.pi*n*tr*f0))
    return env/np.sqrt(2)
def run(r, trs=(2e-9, 5e-9, 10e-9)):
    f, d = load(r); out = {}
    for name, (port, A, f0, du) in SRC.items():
        s21 = 10**(np.array(d[port])/20)
        for b, (lo, hi) in BANDS.items():
            fh = np.arange(np.ceil(lo/f0), np.floor(hi/f0)+1)*f0
            m = (f >= lo) & (f <= hi)
            s = np.sqrt(np.mean(s21[m]**2))   # band power average
            row = []
            for tr in trs:
                t = 2e-9 if name == 'SPDIF' else tr
                v = harm(A, f0, du, t, fh)*s
                row.append(20*np.log10(v.max()/1e-6))
            out[(name, b)] = row
    return out
for r in sys.argv[1:]:
    o = run(r); print('==', r, '(riga tipica in banda con S21 medio, dBuV, tr 2/5/10 ns)')
    for k, v in o.items(): print(k[0], k[1], ' '.join('%6.1f' % x for x in v))
