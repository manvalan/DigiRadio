"""Run all post-processing variants and write plots + summary.json.

usage: analyze.py runs_dir outdir [--l8 file.s4p] [--tag v21]
"""
import os, sys, json, argparse
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import skrf as rf
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from post import *


def mm_line(freq, mm, z=45.0, er_eff=3.4):
    """two uncoupled SE lines (module internal routing, unknown length)"""
    f = freq.f
    g = 1j * 2 * np.pi * f * mm * 1e-3 * np.sqrt(er_eff) / 3e8
    e = np.exp(-g); r = (z - 50) / (z + 50); d = 1 - r ** 2 * e ** 2
    s11 = r * (1 - e ** 2) / d; s21 = (1 - r ** 2) * e / d
    S = np.zeros((len(f), 4, 4), complex)
    for a, b in ((0, 2), (1, 3)):
        S[:, a, a] = S[:, b, b] = s11; S[:, a, b] = S[:, b, a] = s21
    return rf.Network(frequency=freq, s=S, z0=50)


def with_module(board, mm):
    if mm <= 0:
        return board
    fq = board.frequency
    P = [rf.circuit.Circuit.Port(fq, 'p%d' % i, z0=50) for i in range(4)]
    bd = board.copy(); bd.name = 'bd'
    ml = mm_line(fq, mm); ml.name = 'ml'
    cnx = [[(P[0], 0), (bd, 0)], [(P[1], 0), (bd, 1)],
           [(bd, 2), (ml, 0)], [(bd, 3), (ml, 1)],
           [(ml, 2), (P[2], 0)], [(ml, 3), (P[3], 0)]]
    return rf.circuit.Circuit(cnx).network


def eye_case(board, case):
    fq = board.frequency
    f = fq.f
    zc = chip_load(fq, case['cpad'])
    z45 = np.full(len(f), Z0SE + 0j)
    out = {}
    if case['dir'] == 'rx':
        cab = cable_4port(fq, scale=case['cable'])
        full = chain_transfer(board, cab, case['cpad'], 'rx')
        # loads: host ports are sources (45), chip ports 45//C
        V = port_voltages(full, [0, 1], z45, zc)
        Hp = V[:, 2, 0] - V[:, 3, 0]; Hm = V[:, 2, 1] - V[:, 3, 1]
        Gp = V[:, 0, 0] - V[:, 1, 0]; Gm = V[:, 0, 1] - V[:, 1, 1]
        t, v, bits = run_eye(f, Hp, Hm, case['tr'])
        t2, vh, _ = run_eye(f, Gp, Gm, case['tr'])
        out['host_peak_mV'] = float(1000 * np.max(np.abs(vh[int(40 * UI / (t[1] - t[0])):int((len(bits) - 5) * UI / (t[1] - t[0]))])))
        tmpl = 'T4'
    else:
        # chip drives (Norton 17.78 mA // 45 ohm // Cpad), J1 into 45 ohm
        V = port_voltages(board, [2, 3], zc, z45)
        k = zc / Z0SE
        Hp = (V[:, 0, 0] - V[:, 1, 0]) * k; Hm = (V[:, 0, 1] - V[:, 1, 1]) * k
        t, v, bits = run_eye(f, Hp, Hm, case['tr'])
        tmpl = 'T1'
    T, Vv = fold_eye(t, v, len(bits))
    out.update(mask_margin(T, Vv, tmpl))
    out['template'] = tmpl
    return out, (T, Vv, tmpl)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('runs'); ap.add_argument('out')
    ap.add_argument('--l8', default=None); ap.add_argument('--tag', default='v21')
    ap.add_argument('--v2', action='store_true')
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    boards = {}
    if a.v2:
        V, nv = load_block(a.runs, 'V2')
        summ = dict(tag=a.tag, ports=nv, passivity=passivity_report(V), cases=[])
        L9S = ('none',)
        for o in ('A', 'B'):
            boards[('none', o)] = board_v2(V, o)
    else:
        A, na = load_block(a.runs, 'A')
        B, nb = load_block(a.runs, 'B')
        B = B.interpolate(A.frequency)
        L8, l8desc = l8_model(A.frequency, a.l8)
        summ = dict(tag=a.tag, ports_A=na, ports_B=nb, l8=l8desc,
                    passivity_A=passivity_report(A),
                    passivity_B=passivity_report(B), cases=[])
        L9S = ('choke', 'short', 'open')
        for l9 in L9S:
            boards[(l9, 'A')] = board_4port(A, B, L8, l9, 'A')
        # L8 replaced by 0 ohm links (what L8 costs)
        boards[('choke-senzaL8', 'A')] = board_4port(A, B, thru_4port(A.frequency), 'choke', 'A')
        L9S = L9S + ('choke-senzaL8',)
    ref = boards[(L9S[0], 'A')]
    # ---- mixed-mode plots
    fig, ax = plt.subplots(1, 2, figsize=(12, 4.5))
    for (l9, o), bd in boards.items():
        if o != 'A':
            continue
        m = bd.copy(); m.renormalize(Z0SE)
        m.se2gmm(p=2)   # ports: d1 d2 c1 c2
        ax[0].plot(m.f / 1e6, 20 * np.log10(np.abs(m.s[:, 1, 0]) + 1e-12), label='Sdd21 L9 ' + l9)
        ax[0].plot(m.f / 1e6, 20 * np.log10(np.abs(m.s[:, 0, 0]) + 1e-12), '--', label='Sdd11 L9 ' + l9)
        ax[1].plot(m.f / 1e6, 20 * np.log10(np.abs(m.s[:, 3, 0]) + 1e-12), label='Scd21 L9 ' + l9)
        ax[1].plot(m.f / 1e6, 20 * np.log10(np.abs(m.s[:, 2, 2]) + 1e-12), '--', label='Scc11 L9 ' + l9)
    for x in ax:
        x.set_xlabel('MHz'); x.set_ylabel('dB'); x.grid(alpha=.3); x.legend(fontsize=7)
        x.axvline(240, color='k', lw=.6); x.axvline(720, color='k', lw=.6, ls=':')
    ax[0].set_ylim(-40, 1); ax[1].set_ylim(-80, 0)
    ax[0].set_title('Differenziale: trasmissione e riflessione (90 ohm)')
    ax[1].set_title('Conversione di modo e modo comune')
    fig.tight_layout(); fig.savefig(os.path.join(a.out, 'sparam.png'), dpi=110); plt.close(fig)
    # loss numbers
    m = ref.copy(); m.renormalize(Z0SE); m.se2gmm(p=2)
    for fx in (240e6, 480e6, 720e6, 1e9):
        k = np.argmin(np.abs(m.f - fx))
        summ['Sdd21_dB_%dMHz' % (fx / 1e6)] = float(20 * np.log10(abs(m.s[k, 1, 0])))
        summ['Sdd11_dB_%dMHz' % (fx / 1e6)] = float(20 * np.log10(abs(m.s[k, 0, 0])))
        summ['Scd21_dB_%dMHz' % (fx / 1e6)] = float(20 * np.log10(abs(m.s[k, 3, 0])))
    # ---- TDR
    fig, ax = plt.subplots(figsize=(8, 4))
    for (l9, o), bd in boards.items():
        if l9 != L9S[0]:
            continue
        t, Z = tdr_diff(bd)
        sel = (t > -0.2e-9) & (t < 1.0e-9)
        ax.plot(t[sel] * 1e12, Z[sel], label='verso spina ' + o)
        summ['tdr_min_%s' % o] = float(Z[(t > 0) & (t < 0.45e-9)].min())
        summ['tdr_max_%s' % o] = float(Z[(t > 0) & (t < 0.45e-9)].max())
    ax.axhspan(90 * 0.85, 90 * 1.15, color='g', alpha=.1, label='90 ohm +-15 %')
    ax.set_xlabel('ps (andata e ritorno, gradino 400 ps 10-90 %)'); ax.set_ylabel('Zdiff ohm')
    ax.set_title('TDR differenziale da J1 verso il modulo (pad 45 ohm)')
    ax.grid(alpha=.3); ax.legend(fontsize=8)
    fig.tight_layout(); fig.savefig(os.path.join(a.out, 'tdr.png'), dpi=110); plt.close(fig)
    # ---- eyes
    cases = []
    for d in ('rx', 'tx'):
        for l9 in L9S:
            for o in sorted(set(k[1] for k in boards)):
                cases.append(dict(dir=d, l9=l9, orient=o, cable=1.33, tr=500e-12,
                                  cpad=2e-12, module_mm=10))
    for tr in (300e-12, 800e-12):
        for d in ('rx', 'tx'):
            cases.append(dict(dir=d, l9=L9S[0], orient='A', cable=1.33, tr=tr,
                              cpad=2e-12, module_mm=10))
    for cp, mmod in ((0.5e-12, 0), (4e-12, 20)):
        for d in ('rx', 'tx'):
            cases.append(dict(dir=d, l9=L9S[0], orient='A', cable=1.33,
                              tr=500e-12, cpad=cp, module_mm=mmod))
    for d in ('rx',):
        cases.append(dict(dir=d, l9=L9S[0], orient='A', cable=1.0, tr=500e-12,
                          cpad=2e-12, module_mm=10))
    for i, c in enumerate(cases):
        bd = with_module(boards[(c['l9'], c['orient'])], c['module_mm'])
        r, eye = eye_case(bd, c)
        r.update(c); r['tr_ps'] = c['tr'] * 1e12; r['cpad_pF'] = c['cpad'] * 1e12
        del r['tr'], r['cpad']
        summ['cases'].append(r)
        if i < 12 or True:
            title = ('%s %s | L9 %s, spina %s, cavo x%.2f, salita %d ps, Cpad %.1f pF, modulo %d mm'
                     % (a.tag, 'RICEZIONE ai pin (T4)' if c['dir'] == 'rx' else 'TRASMISSIONE a J1 (T1)',
                        c['l9'], c['orient'], c['cable'], c['tr'] * 1e12, c['cpad'] * 1e12, c['module_mm']))
            plot_eye(*eye, title, os.path.join(a.out, 'eye_%02d_%s.png' % (i, c['dir'])))
        print(i, json.dumps({k: r[k] for k in ('dir', 'l9', 'orient', 'tr_ps', 'cpad_pF', 'module_mm', 'hits', 'inner_margin_mV', 'peak_mV') }), r.get('host_peak_mV'))
    json.dump(summ, open(os.path.join(a.out, 'summary.json'), 'w'), indent=1)


if __name__ == '__main__':
    main()
