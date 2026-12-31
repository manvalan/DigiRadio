"""Post-processing of the USB HS SI runs: S-matrix assembly, L8/L9 models,
mixed-mode S, TDR, eye diagrams vs USB 2.0 HS templates, disconnect check.

usage: post.py runs_dir outdir [--l8 acm2012.s4p] [--blocks A,B] [--v2 dir]
Everything is linear: the eye is the superposition of edge responses
computed from the frequency-domain chain (driver Thevenin 45 ohm per line).
"""
import os, sys, json, glob, argparse
import numpy as np
import skrf as rf
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt

UI = 1 / 480e6
Z0SE = 45.0


# ------------------------------------------------------------------ S data
def load_block(d, prefix):
    cols = sorted(glob.glob(os.path.join(d, prefix + '_e*', 'sparam_col.json')))
    cs = [json.load(open(c)) for c in cols]
    n = len(cs[0]['ports'])
    assert len(cs) == n, (prefix, len(cs), n)
    f = np.array(cs[0]['f'])
    S = np.zeros((len(f), n, n), complex)
    for c in cs:
        j = c['exc']
        for i in range(n):
            p = c['p%d' % (i + 1)]
            S[:, i, j] = np.array(p['re_ref']) + 1j * np.array(p['im_ref'])
    names = [p['name'] for p in cs[0]['ports']]
    nw = rf.Network(frequency=rf.Frequency.from_f(f, unit='hz'), s=S, z0=50)
    nw.port_names = names
    return nw, names


def passivity_report(nw):
    ev = np.linalg.svd(nw.s, compute_uv=False).max(axis=1)
    return float(ev.max())


# ------------------------------------------------------------------ models
def l8_model(freq, s4p=None):
    """4-port: 0 in-A, 1 out-A, 2 in-B, 3 out-B (in = connector side)."""
    if s4p and os.path.exists(s4p):
        n = rf.Network(s4p).interpolate(freq, kind='linear',
                                        fill_value='extrapolate')
        return n, 'TDK ACM2012-900-2P s4p (equivalente di L8)'
    # TDK equivalent circuit (research file): L1 3.7 nH leakage, L2 216 nH,
    # K ~1, C 1.01 pF; Rdc 0.35 ohm (Sunlord SDCW2012C)
    w = 2 * np.pi * freq.f
    L1, L2, K, C, R = 3.7e-9, 216e-9, 0.998, 1.01e-12, 0.35
    Y = np.zeros((len(w), 4, 4), complex)
    for k, wk in enumerate(w):
        Zb = np.array([[R + 1j * wk * (L1 + L2), 1j * wk * K * L2],
                       [1j * wk * K * L2, R + 1j * wk * (L1 + L2)]])
        Yb = np.linalg.inv(Zb) + 1j * wk * C * np.eye(2)
        # ports order in-A, out-A, in-B, out-B
        idx_in, idx_out = [0, 2], [1, 3]
        for a in range(2):
            for b in range(2):
                Y[k, idx_in[a], idx_in[b]] += Yb[a, b]
                Y[k, idx_out[a], idx_out[b]] += Yb[a, b]
                Y[k, idx_in[a], idx_out[b]] -= Yb[a, b]
                Y[k, idx_out[a], idx_in[b]] -= Yb[a, b]
    n = rf.Network(frequency=freq, y=Y, z0=50)
    return n, 'circuito equivalente TDK ACM2012-900 (L 3.7 nH + 216 nH, K 0.998, 1 pF)'


def thru_4port(freq):
    """ideal L8 bypass (0 ohm links): ports in-A,out-A,in-B,out-B"""
    S = np.zeros((len(freq.f), 4, 4), complex)
    S[:, 0, 1] = S[:, 1, 0] = S[:, 2, 3] = S[:, 3, 2] = 1
    return rf.Network(frequency=freq, s=S, z0=50)


def l9_gnd_z(f, variant):
    w = 2 * np.pi * f
    if variant == 'short':
        return np.full(len(f), 0.01 + 0j)
    if variant == 'open':
        return np.full(len(f), 1e6 + 0j)
    # ACP3225-102 one winding: L 2530 nH // R 2700 // C 2.95 pF (TDK ECM)
    Y = 1 / 2700 + 1 / (1j * w * 2530e-9 + 0.05) + 1j * w * 2.95e-12
    return 1 / Y


def load_1port(freq, z):
    g = (z - 50) / (z + 50)
    return rf.Network(frequency=freq, s=g.reshape(-1, 1, 1), z0=50)


def open_1port(freq):
    return load_1port(freq, np.full(len(freq.f), 1e9 + 0j))


# ------------------------------------------------------------------ chain
def board_4port(A, B, L8, l9var, orient='A'):
    """Return 4-port [J1 D+, J1 D-, chip D+, chip D-] (z0 50)."""
    fq = A.frequency
    # A ports: 0 A6 D+, 1 A7 D-, 2 L8_2 DC-, 3 L8_3 DC+, 4 L9 (GND winding)
    # B ports: 0 L8_4 D+, 1 L8_1 D-, 2 U2_40 D+, 3 U2_41 D-
    # L8: winding A = pin2(in) -> pin1(out) = D- ; winding B = pin3 -> pin4 = D+
    pa = rf.circuit.Circuit.Port(fq, 'Jp', z0=50)
    pb = rf.circuit.Circuit.Port(fq, 'Jm', z0=50)
    pc = rf.circuit.Circuit.Port(fq, 'Cp', z0=50)
    pd = rf.circuit.Circuit.Port(fq, 'Cm', z0=50)
    A = A.copy(); A.name = 'A'
    B = B.copy(); B.name = 'B'
    L8 = L8.copy(); L8.name = 'L8'
    o1 = open_1port(fq); o1.name = 'o1'
    o2 = open_1port(fq); o2.name = 'o2'
    l9 = load_1port(fq, l9_gnd_z(fq.f, l9var)); l9.name = 'L9'
    cnx = [[(pa, 0), (A, 0)], [(pb, 0), (A, 1)],
           [(A, 4), (l9, 0)],
           [(A, 2), (L8, 0)], [(L8, 1), (B, 1)],
           [(A, 3), (L8, 2)], [(L8, 3), (B, 0)],
           [(B, 2), (pc, 0)], [(B, 3), (pd, 0)]]
    return rf.circuit.Circuit(cnx).network


def board_v2(V, orient='A'):
    """v2: 6 ports [A6 D+, A7 D-, B6 D+, B7 D-, U2_40, U2_41] -> 4-port"""
    fq = V.frequency
    P = [rf.circuit.Circuit.Port(fq, 'p%d' % i, z0=50) for i in range(4)]
    V = V.copy(); V.name = 'V'
    o1 = open_1port(fq); o1.name = 'o1'
    o2 = open_1port(fq); o2.name = 'o2'
    jp, jm, sp, sm = (0, 1, 2, 3) if orient == 'A' else (2, 3, 0, 1)
    cnx = [[(P[0], 0), (V, jp)], [(P[1], 0), (V, jm)],
           [(V, sp), (o1, 0)], [(V, sm), (o2, 0)],
           [(V, 4), (P[2], 0)], [(V, 5), (P[3], 0)]]
    return rf.circuit.Circuit(cnx).network


def cable_4port(freq, scale=1.0, length_ns=20.0, zdiff=90.0, zcm=30.0):
    """[near D+, near D-, far D+, far D-]; loss fit to USB Type-C 2.0 cable
    limit (-1.02/-1.43/-2.40/-4.35 dB at 50/100/200/400 MHz), x scale."""
    f = np.maximum(freq.f, 1.0)
    a_db = scale * (6.85e-5 * np.sqrt(f) + 7.45e-9 * f)
    g = a_db / 8.686 + 1j * 2 * np.pi * f * length_ns * 1e-9
    out = np.zeros((len(f), 4, 4), complex)
    # modal lines -> SE: odd mode Zo = zdiff/2, even mode Ze = 2*zcm
    for Z in (zdiff / 2, 2 * zcm):
        pass
    Zo, Ze = zdiff / 2, 2 * zcm

    def line_s(Zl):
        e = np.exp(-g)
        r = (Zl - 50) / (Zl + 50)
        d = 1 - r ** 2 * e ** 2
        s11 = r * (1 - e ** 2) / d
        s21 = (1 - r ** 2) * e / d
        return s11, s21
    so11, so21 = line_s(Zo)
    se11, se21 = line_s(Ze)
    # SE ports: lines 1 (D+) and 2 (D-), near n1,n2 far f1,f2
    # S_se = 1/2 [[e+o, e-o],[e-o, e+o]] per block
    def blk(se, so):
        return 0.5 * np.array([[se + so, se - so], [se - so, se + so]])
    S11 = blk(se11, so11).transpose(2, 0, 1)
    S21 = blk(se21, so21).transpose(2, 0, 1)
    out[:, 0:2, 0:2] = S11; out[:, 2:4, 2:4] = S11
    out[:, 0:2, 2:4] = S21; out[:, 2:4, 0:2] = S21
    return rf.Network(frequency=freq, s=out, z0=50)


def chip_load(freq, cpad):
    """chip pad: 45 ohm // C per line -> as 1-port loads"""
    w = 2 * np.pi * freq.f
    z = 1 / (1 / Z0SE + 1j * w * cpad)
    return z


def chain_transfer(board, cable, cpad, direction):
    """Voltage transfer matrices H[f, rx(2), src(2)] for unit Thevenin
    sources (45 ohm) at the source end; direction 'rx' = host->chip with
    cable; 'tx' = chip -> J1 into 45 ohm fixture (no cable)."""
    fq = board.frequency
    if direction == 'rx':
        net = rf.cascade if False else None
        # connect cable far end to board J1
        P = [rf.circuit.Circuit.Port(fq, 'h%d' % i, z0=50) for i in range(2)]
        Q = [rf.circuit.Circuit.Port(fq, 'c%d' % i, z0=50) for i in range(2)]
        bd = board.copy(); bd.name = 'bd'
        cb = cable.copy(); cb.name = 'cb'
        cnx = [[(P[0], 0), (cb, 0)], [(P[1], 0), (cb, 1)],
               [(cb, 2), (bd, 0)], [(cb, 3), (bd, 1)],
               [(bd, 2), (Q[0], 0)], [(bd, 3), (Q[1], 0)]]
        full = rf.circuit.Circuit(cnx).network   # [host+, host-, chip+, chip-]
    else:
        full = board.copy()               # [J1+, J1-, chip+, chip-]
    return full


def port_voltages(full, src_idx, zsrc, zload):
    """Solve node voltages at all 4 ports of 'full' (z0 50) when ports in
    src_idx are driven by unit Thevenin sources with impedance zsrc and
    the others are terminated in zload (arrays per freq). Returns
    V[f, port, src] (port voltage per unit source)."""
    S = full.s
    nf, n, _ = S.shape
    Z = np.array(full.z)
    V = np.zeros((nf, n, len(src_idx)), complex)
    for k in range(nf):
        Zk = Z[k]
        # port i: V_i = sum Z_ij I_j ; termination: V_i = Es_i - Zt_i I_i
        Zt = np.diag([zsrc[k] if i in src_idx else zload[k] for i in range(n)])
        M = Zk + Zt
        for c, s in enumerate(src_idx):
            E = np.zeros(n, complex); E[s] = 1.0
            I = np.linalg.solve(M, E)
            V[k, :, c] = Zk @ I
    return V


# ------------------------------------------------------------------ time domain
def extend_dc(f, H):
    """add DC by flat extrapolation of the lowest point (real part)"""
    f2 = np.concatenate([[0.0], f])
    H2 = np.concatenate([[H[0].real], H])
    return f2, H2


def impulse(f, H, dt, n):
    """time response to unit impulse with uniform grid resampling"""
    fs = 1 / dt
    fg = np.fft.rfftfreq(n, dt)
    f2, H2 = extend_dc(f, H)
    Hr = np.interp(fg, f2, H2.real, right=0) + 1j * np.interp(fg, f2, H2.imag, right=0)
    # raised-cosine window above 3.5 GHz to suppress FDTD band edge
    win = np.where(fg < 3.0e9, 1.0, np.where(fg < f[-1],
                   0.5 * (1 + np.cos(np.pi * (fg - 3.0e9) / (f[-1] - 3.0e9))), 0))
    return np.fft.irfft(Hr * win, n)


def edge_wave(bits, dt, tr, n):
    """NRZ waveform (0/1) with Gaussian-shaped edges, 10-90 rise tr"""
    spb = UI / dt
    t = np.arange(n) * dt
    w = np.zeros(n)
    sig = tr / 2.563
    from scipy.special import erf
    prev = bits[0]
    w[:] = prev
    for i, b in enumerate(bits[1:], 1):
        if b != prev:
            t0 = i * UI
            step = 0.5 * (1 + erf((t - t0) / (np.sqrt(2) * sig)))
            w += (b - prev) * step
            prev = b
    return w


def prbs7(n):
    s = 0x7F; out = []
    for _ in range(n):
        b = ((s >> 6) ^ (s >> 5)) & 1
        s = ((s << 1) | b) & 0x7F
        out.append(b)
    return np.array(out)


def run_eye(f, Hp, Hm, tr, nbits=1200, dt=5e-12, amp=0.8):
    """Hp/Hm: diff voltage at rx per unit source on line + / line -.
    Line + Thevenin = amp*b, line - = amp*(1-b) (current steering
    17.78 mA x 45 ohm = 0.8 V)."""
    bits = prbs7(nbits)
    n = int(2 ** np.ceil(np.log2((nbits + 40) * UI / dt)))
    w = edge_wave(np.concatenate([bits, np.zeros(40, int)]), dt, tr, n)
    hp = impulse(f, Hp, dt, n); hm = impulse(f, Hm, dt, n)
    vp = np.fft.irfft(np.fft.rfft(amp * w) * np.fft.rfft(hp), n)
    vm = np.fft.irfft(np.fft.rfft(amp * (1 - w)) * np.fft.rfft(hm), n)
    # (1-w) has a DC term: its response is the DC gain, included by FFT
    return np.arange(n) * dt, vp + vm, bits


TEMPL = {
    # USB 2.0 Fig 7-13 Template 1 (device TX at TP3) and 7-16 Template 4
    # (RX), from research file usb-s31/si-hs/1-ricerca.md
    'T1': dict(pts=[(0.075, 0), (0.375, 0.300), (0.625, 0.300), (0.925, 0),
                    (0.625, -0.300), (0.375, -0.300)], outer=0.525),
    'T4': dict(pts=[(0.15, 0), (0.35, 0.150), (0.65, 0.150), (0.85, 0),
                    (0.65, -0.150), (0.35, -0.150)], outer=0.575),
}


def fold_eye(t, v, nbits, skip=30):
    spb = UI / (t[1] - t[0])
    # align window start on the mean zero crossing (circular mean)
    dt = t[1] - t[0]
    i0, i1 = int(skip * spb), int((nbits - 5) * spb)
    vv = v[i0:i1]
    zc = np.where(np.sign(vv[:-1]) != np.sign(vv[1:]))[0]
    tc = (zc + vv[zc] / (vv[zc] - vv[zc + 1])) + i0     # samples
    ph = 2 * np.pi * (tc / spb % 1)
    ph0 = (np.angle(np.mean(np.exp(1j * ph))) / (2 * np.pi)) % 1 if len(ph) else 0.0
    T, Vv = [], []
    for k in range(skip, nbits - 5):
        a = int(round((k + ph0) * spb)); b = a + int(round(spb))
        T.append(((np.arange(b - a)) + (a - (k + ph0) * spb)) / spb); Vv.append(v[a:b])
    return T, Vv


def mask_margin(T, Vv, tmpl):
    """smallest scale s such that the mask scaled by s still fits: report
    inner margin in mV (vertical distance from mask polygon to traces at
    each mask x) and outer overshoot."""
    from matplotlib.path import Path
    pts = TEMPL[tmpl]['pts']
    poly = Path(np.array(pts + [pts[0]]))
    hits = 0
    vmin_in = []
    for t, v in zip(T, Vv):
        inside = poly.contains_points(np.c_[t, v])
        hits += int(inside.sum())
    # vertical eye opening at centre window 0.375..0.625 (T1) or 0.35..0.65
    x0, x1 = pts[1][0], pts[2][0]
    top, bot = [], []
    for t, v in zip(T, Vv):
        sel = (t >= x0) & (t <= x1)
        if sel.any():
            if v[sel].mean() > 0: top.append(v[sel].min())
            else: bot.append(v[sel].max())
    inner = min(min(top) - pts[1][1], -pts[4][1] - (-min(-np.array(bot)))) if top and bot else np.nan
    # horizontal: crossing spread
    peak = max(np.max(np.abs(v)) for v in Vv)
    return dict(hits=hits, inner_margin_mV=1000 * inner,
                open_top_mV=1000 * min(top) if top else None,
                open_bot_mV=1000 * max(bot) if bot else None,
                peak_mV=1000 * peak, outer_limit_mV=1000 * TEMPL[tmpl]['outer'])


def plot_eye(T, Vv, tmpl, title, path):
    fig, ax = plt.subplots(figsize=(7, 4.6))
    for t, v in zip(T, Vv):
        ax.plot(t, 1000 * v, color='#2a6fb0', alpha=0.08, lw=0.8)
    pts = TEMPL[tmpl]['pts']
    xs = [p[0] for p in pts] + [pts[0][0]]
    ys = [1000 * p[1] for p in pts] + [1000 * pts[0][1]]
    ax.fill(xs, ys, color='#d33', alpha=0.35, lw=1)
    o = 1000 * TEMPL[tmpl]['outer']
    ax.axhline(o, color='#d33', ls='--', lw=1); ax.axhline(-o, color='#d33', ls='--', lw=1)
    ax.set_xlim(0, 1); ax.set_ylim(-700, 700)
    ax.set_xlabel('UI (2,083 ns)'); ax.set_ylabel('mV differenziali')
    ax.set_title(title, fontsize=10); ax.grid(alpha=0.3)
    fig.tight_layout(); fig.savefig(path, dpi=110); plt.close(fig)


# ------------------------------------------------------------------ TDR
def tdr_diff(board, tr=400e-12, dt=2e-12):
    """differential impedance seen from J1 with chip side 45 ohm loads."""
    fq = board.frequency
    zl = np.full(len(fq.f), Z0SE + 0j)
    Vp = port_voltages(board, [0, 1], zl, zl)
    # port voltages per unit source on J1+ and J1-; diff drive +1/-1
    f = fq.f
    Vin = Vp[:, 0, 0] - Vp[:, 0, 1] - (Vp[:, 1, 0] - Vp[:, 1, 1])
    # incident diff voltage for matched 90 ohm = 1 (Es diff 2 -> 1 incident)
    rho = Vin / 1.0 - 1.0
    n = 2 ** 14
    h = impulse(f, rho, dt, n)
    t = np.arange(n) * dt
    from scipy.special import erf
    sig = tr / 2.563
    step = 0.5 * (1 + erf((t - 200e-12) / (np.sqrt(2) * sig)))
    r = np.fft.irfft(np.fft.rfft(step) * np.fft.rfft(h), n)
    Z = 90 * (1 + r) / (1 - r)
    return t - 200e-12, Z
