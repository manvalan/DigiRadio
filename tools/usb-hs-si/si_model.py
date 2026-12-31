"""openEMS SI model of the DigiRadio v2.1 USB HS pair (read-only on the PCB).

Block A: J1 pads (A6/A7/B6/B7) -> U15 USBLC6 -> L8 input pads, with GND_J1
         (cable ground, reaches board GND only through L9) and the J1 shell.
Block B: L8 output pads -> ESP32-S31 module pads 40/41.
L8 and L9 are NOT in the FDTD: their pads are ports, the parts are added in
post-processing (so choke / bypass / open variants cost no extra run).

usage: si_model.py board.kicad_pcb A|B outdir --exc N [--threads 3] [--dry]
"""
import sys, os, math, json, argparse
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from shapely.geometry import Polygon, MultiPolygon, box, Point
from geom import Board, CU, kxy

ZL = {'F.Cu': 1.37, 'In1.Cu': 1.27, 'In2.Cu': 0.735, 'In3.Cu': 0.635,
      'In4.Cu': 0.1, 'B.Cu': 0.0}
ZF = ZL['F.Cu']
ER, TAND = 4.5, 0.02          # KiCad stackup FR4; tan d typical JLC FR4
BLOCK = {
    'A': dict(bb=(37.5, 98.0, 54.5, 117.5),
              fine=[(44.6, 104.8, 50.9, 112.7, 0.05),
                    (42.2, 113.6, 46.8, 116.0, 0.1),
                    (38.9, 101.8, 40.2, 104.2, 0.1),
                    (52.0, 102.8, 53.2, 106.6, 0.1),
                    (42.4, 105.6, 44.6, 106.6, 0.1)]),
    'V2': dict(bb=(37.5, 98.0, 58.5, 127.5),
               fine=[(43.6, 103.3, 48.4, 109.6, 0.05),
                     (44.6, 109.6, 48.0, 118.6, 0.05),
                     (47.6, 117.6, 56.3, 125.4, 0.05)]),
    'B': dict(bb=(47.0, 109.0, 58.5, 127.0),
              fine=[(48.4, 110.3, 56.3, 125.4, 0.05)]),
}
FMAX = 4e9


def fracture(poly):
    if poly.is_empty:
        return []
    if isinstance(poly, MultiPolygon) or poly.geom_type == 'GeometryCollection':
        return [q for g in poly.geoms for q in fracture(g)]
    if poly.geom_type != 'Polygon' or poly.area < 1e-4:
        return []
    if not poly.interiors:
        return [poly]
    x = Polygon(poly.interiors[0]).centroid.x
    x0, y0, x1, y1 = poly.bounds
    return (fracture(poly.intersection(box(x0 - 1, y0 - 1, x, y1 + 1))) +
            fracture(poly.intersection(box(x, y0 - 1, x1 + 1, y1 + 1))))


Q = 0.05   # element/port anchor grid (keeps forced mesh lines >= Q apart)


def qg(v):
    return round(round(v / Q) * Q, 4)


def padc(bd, ref, num):
    p = bd.pad(ref, num)[0]
    return qg(p["cx"]), qg(p["cy"]), p


def ports_A(bd):
    """(name, kind, data). kind 'up' = pad -> cable-GND bar above J1,
    'down' = pad -> In1 GND, 'hor' = between two pad posts at ZF+h."""
    P = []
    # plug in orientation A (contacts A6/A7); B6/B7 stay as open stubs
    for nm, num in (('J1_A6_Dp', 'A6'), ('J1_A7_Dm', 'A7')):
        x, y, _ = padc(bd, 'J1', num)
        P.append((nm, 'up', (x, y)))
    for nm, num in (('L8_2_DCm', '2'), ('L8_3_DCp', '3')):
        x, y, _ = padc(bd, 'L8', num)
        P.append((nm, 'down', (x, y)))
    a = padc(bd, 'L9', '2'); b = padc(bd, 'L9', '3')
    P.append(('L9_gnd', 'hor', (a[0], a[1], b[0], b[1])))
    return P


def ports_V2(bd):
    P = []
    for nm, num in (('J1_A6_Dp', 'A6'), ('J1_A7_Dm', 'A7'),
                    ('J1_B6_Dp', 'B6'), ('J1_B7_Dm', 'B7')):
        x, y, _ = padc(bd, 'J1', num)
        P.append((nm, 'up', (x, y)))
    for nm, num in (('U2_40_Dp', '40'), ('U2_41_Dm', '41')):
        x, y, _ = padc(bd, 'U2', num)
        P.append((nm, 'down', (x, y)))
    return P


def ports_B(bd):
    P = []
    for nm, ref, num in (('L8_4_Dp', 'L8', '4'), ('L8_1_Dm', 'L8', '1'),
                         ('U2_40_Dp', 'U2', '40'), ('U2_41_Dm', 'U2', '41')):
        x, y, _ = padc(bd, ref, num)
        P.append((nm, 'down', (x, y)))
    return P


def build(args):
    from CSXCAD import ContinuousStructure
    from CSXCAD.SmoothMeshLines import SmoothMeshLines
    from openEMS import openEMS
    from openEMS.physical_constants import EPS0

    args.out = os.path.abspath(args.out)
    bd = Board(args.pcb)
    blk = BLOCK[args.block]
    x0, y0, x1, y1 = blk['bb']
    cu, vias = bd.copper(blk['bb'])
    FDTD = openEMS(NrTS=args.steps, EndCriteria=args.endc)
    FDTD.SetGaussExcite(FMAX / 2, FMAX / 2)
    FDTD.SetBoundaryCond(['PML_8'] * 6)
    CSX = ContinuousStructure()
    FDTD.SetCSX(CSX)
    mesh = CSX.GetGrid()
    mesh.SetDeltaUnit(1e-3)
    fr4 = CSX.AddMaterial('fr4', epsilon=ER,
                          kappa=2 * math.pi * 1e9 * EPS0 * ER * TAND)
    fr4.AddBox([x0, y0, 0], [x1, y1, ZF], priority=1)
    metal = CSX.AddMetal('cu')
    npoly = 0
    for l in CU:
        for net, g in cu[l].items():
            for q in fracture(g):
                q = q.simplify(0.005)
                if q.geom_type != 'Polygon' or q.area < 1e-4:
                    continue
                xy = np.array(q.exterior.coords[:-1])
                metal.AddPolygon([xy[:, 0], xy[:, 1]], 'z', ZL[l],
                                 priority=10)
                npoly += 1
    for v in vias:
        h = max(v['drill'], 0.2) / 2
        metal.AddBox([v['x'] - h, v['y'] - h, ZL[v['l1']]],
                     [v['x'] + h, v['y'] + h, ZL[v['l0']]], priority=10)

    report = dict(block=args.block, polys=npoly, vias=len(vias), ports=[],
                  lumped=[])
    FX, FY, FZ = [], [], []

    def force(x=None, y=None, z=None):
        if x is not None: FX.append(round(x, 4))
        if y is not None: FY.append(round(y, 4))
        if z is not None: FZ.append(round(z, 4))

    def post(x, y, h, w=0.12):
        force(x, y, ZF + h)
        metal.AddBox([x - w / 2, y - w / 2, ZF], [x + w / 2, y + w / 2, ZF + h],
                     priority=12)

    def lumped(name, a, b, h, **kw):
        """element between pads a, b (centres) on posts of height h"""
        (xa, ya), (xb, yb) = a, b
        post(xa, ya, h); post(xb, yb, h)
        d = 0 if abs(xb - xa) >= abs(yb - ya) else 1
        # element spans post to post (short metal legs vanish on the mesh)
        if d == 0:
            ym = (ya + yb) / 2
            force(y=ym, z=ZF + h)
            s, e = [min(xa, xb), ym, ZF + h], [max(xa, xb), ym, ZF + h]
            for xp, yp in ((xa, ya), (xb, yb)):
                if abs(yp - ym) > 1e-3:
                    metal.AddBox([xp, min(yp, ym), ZF + h], [xp, max(yp, ym), ZF + h], priority=12)
        else:
            xm = (xa + xb) / 2
            force(x=xm, z=ZF + h)
            s, e = [xm, min(ya, yb), ZF + h], [xm, max(ya, yb), ZF + h]
            for xp, yp in ((xa, ya), (xb, yb)):
                if abs(xp - xm) > 1e-3:
                    metal.AddBox([min(xp, xm), yp, ZF + h], [max(xp, xm), yp, ZF + h], priority=12)
        le = CSX.AddLumpedElement(name, ny=d, caps=True, **kw)
        le.AddBox(s, e, priority=20)
        report['lumped'].append(dict(name=name, a=a, b=b, **kw))
        return s, e

    def vlumped(name, x, y, **kw):
        """element from a F.Cu pad down to In1 GND"""
        force(x, y)
        le = CSX.AddLumpedElement(name, ny=2, caps=True, **kw)
        le.AddBox([x - 0.05, y - 0.05, ZL['In1.Cu']], [x + 0.05, y + 0.05, ZF],
                  priority=20)
        report['lumped'].append(dict(name=name, x=x, y=y, **kw))

    if args.block == 'A':
        # U15 USBLC6-2P6: I/O1 = pins 1,6 (DA-/DC-), I/O2 = 3,4 (DA+/DC+),
        # internal link modelled as a strap (lead frame), C_io-gnd 2.5 pF
        # (split on both pins); C_io-io is not added (see below)
        p = {n: padc(bd, 'U15', n)[:2] for n in '123456'}
        hU = 0.2
        for a, b in (('1', '6'), ('3', '4')):
            post(*p[a], hU); post(*p[b], hU)
            (xa, ya), (xb, yb) = p[a], p[b]
            force(x=xa, z=ZF + hU)
            metal.AddBox([min(xa, xb), min(ya, yb) - 0.04, ZF + hU],
                         [max(xa, xb), max(ya, yb) + 0.04, ZF + hU], priority=12)
        for n in '1346':
            vlumped('U15_c' + n, *p[n], C=1.25e-12)
        # C_io-io (1.2 pF) of the datasheet is the series path through the
        # two C_io-gnd (2.5/2 ~ 1.25 pF): not an extra capacitor
        # L9 VBUS winding (pins 1-4): ~1 kohm resistive at HF (coupling to the
        # GND winding neglected: VBUS winding carries ~no HF current)
        lumped('L9_vbus', padc(bd, 'L9', '1')[:2], padc(bd, 'L9', '4')[:2],
               0.3, R=1000.0)
        # D2 SMF6V0A (VBUS_J1-GND_J1): hundreds of pF -> ~short at HF
        lumped('D2', padc(bd, 'D2', '1')[:2], padc(bd, 'D2', '2')[:2], 0.3,
               R=1.0)
        # L10 BLM18HE152 shield ferrite ~1.5 kohm resistive 100 MHz-1 GHz
        lumped('L10', padc(bd, 'L10', '1')[:2], padc(bd, 'L10', '2')[:2],
               0.3, R=1500.0)
    if args.block in ('A', 'V2'):
        if args.block == 'V2':
            # D1/D2 PESD5V0X1BL (v2 ESD), ~0.9 pF each line to GND
            for ref in ('D1', 'D2'):
                lumped(ref, padc(bd, ref, '2')[:2], padc(bd, ref, '1')[:2],
                       0.2, C=0.9e-12)
        # J1 shell: metal tube on the shield pads (HRO TYPE-C-31-M-12 ~8.94 x
        # 3.26 mm), mating face at the board edge
        sh = bd.pad('J1', 'SH')
        xs = sorted(set(qg(p["cx"]) for p in sh))
        ys = [qg(p["cy"]) for p in sh]
        sx0, sx1 = xs[0] + 0.0, xs[-1] - 0.0
        sy0, sy1 = y0 + 0.5, max(ys)
        for z in (ZF + 0.1, ZF + 3.2):
            metal.AddBox([sx0, sy0, z], [sx1, sy1, z], priority=11)
        for x in (sx0, sx1):
            metal.AddBox([x, sy0, ZF + 0.1], [x, sy1, ZF + 3.2], priority=11)
        report['shell'] = [sx0, sy0, sx1, sy1]
        force(sx0, sy0, ZF + 0.1); force(sx1, sy1, ZF + 3.2)
        # cable ground: bar over the J1 pad row joined to the GND_J1 pads
        g = bd.pad('J1', 'A1') + bd.pad('J1', 'A12')
        gy = qg(g[0]["cy"])
        gx = sorted(qg(p["cx"]) for p in g)
        hb = 0.4
        force(y=gy, z=ZF + hb)
        metal.AddBox([gx[0], gy - 0.1, ZF + hb], [gx[-1], gy + 0.1, ZF + hb],
                     priority=12)
        for x in gx:
            post(x, gy, hb, 0.2)
        report['cable_gnd_bar'] = [gx[0], gx[-1], gy, ZF + hb]
        # cable shield/GND path beyond the plug: 50 ohm from the shell roof
        # to the bar (USB-C cable bonds shield and GND at the far end; the
        # resistor stands for that lossy path and damps the shell cavity)
        for x in (sx0 + 0.6, sx1 - 0.6):
            force(x=x)
            le = CSX.AddLumpedElement('cable_sh_%d' % int(x * 10), ny=1,
                                      caps=True, R=100.0)
            le.AddBox([x, sy1, ZF + hb], [x, gy, ZF + hb], priority=20)
            metal.AddBox([x, sy1, ZF + hb], [x, sy1, ZF + 3.2], priority=12)
            xe = gx[0] if x < gx[0] else (gx[-1] if x > gx[-1] else x)
            metal.AddBox([x, gy - 0.1, ZF + hb], [xe, gy + 0.1, ZF + hb], priority=12)
        report['cable_shield_R'] = '2 x 100 ohm shell -> bar'
        # cable VBUS wire: seen from the plug it is a lossy line to the
        # host's VBUS capacitors -> 100 ohm from each VBUS contact to the bar
        if args.block == 'A':
            for num in ('A4', 'A9'):
                xv, yv, _ = padc(bd, 'J1', num)
                force(xv, yv)
                le = CSX.AddLumpedElement('cable_vbus_' + num, ny=2,
                                          caps=True, R=100.0)
                le.AddBox([xv - 0.05, yv - 0.05, ZF], [xv + 0.05, yv + 0.05,
                          ZF + hb], priority=20)
            report['cable_vbus_R'] = '2 x 100 ohm VBUS contacts -> bar'
        P = ports_A(bd) if args.block == 'A' else ports_V2(bd)
    else:
        P = ports_B(bd)

    ports = []
    for i, (nm, kind, d) in enumerate(P):
        exc = 1 if i == args.exc else 0
        force(d[0], d[1])
        if kind == 'up':
            x, y = d
            pt = FDTD.AddLumpedPort(i + 1, 50, [x - 0.06, y - 0.06, ZF],
                                    [x + 0.06, y + 0.06, ZF + 0.4], 'z', exc,
                                    priority=30)
        elif kind == 'down':
            x, y = d
            pt = FDTD.AddLumpedPort(i + 1, 50, [x - 0.06, y - 0.06, ZL['In1.Cu']],
                                    [x + 0.06, y + 0.06, ZF], 'z', exc,
                                    priority=30)
        else:
            xa, ya, xb, yb = d
            h = 0.3
            force(xa + 0.5, (ya + yb) / 2); force(xb - 0.5)
            post(xa, ya, h); post(xb, yb, h)
            ym = (ya + yb) / 2
            metal.AddBox([xa, ym, ZF + h], [xa + 0.5, ym, ZF + h], priority=12)
            metal.AddBox([xb - 0.5, ym, ZF + h], [xb, ym, ZF + h], priority=12)
            pt = FDTD.AddLumpedPort(i + 1, 50, [xa + 0.5, ym - 0.06, ZF + h],
                                    [xb - 0.5, ym + 0.06, ZF + h], 'x', exc,
                                    priority=30)
        ports.append(pt)
        report['ports'].append(dict(n=i + 1, name=nm, kind=kind, at=d))

    # ---- mesh: uniform fine grids + forced lines (element/port/post
    # coordinates); neighbours closer than dmin to a forced line are dropped
    def clean(L, forced, dmin):
        forced = sorted(set(forced))
        L = sorted(set([round(float(v), 4) for v in L] + forced))
        out = []
        for v in L:
            if v in forced:
                while out and v - out[-1] < dmin and out[-1] not in forced:
                    out.pop()
                out.append(v)
            elif not out or v - out[-1] >= dmin:
                out.append(v)
        # drop a non-forced line just before a forced one if too close
        res = [out[0]]
        for v in out[1:]:
            if v - res[-1] < dmin and v not in forced and res[-1] in forced:
                continue
            res.append(v)
        return np.array(res)

    def axis_lines(lo, hi, fines, idx, forced):
        L = [lo - 3.0, hi + 3.0, lo, hi]
        for f in fines:
            a, b, r = f[idx], f[idx + 2], max(f[4], args.res) if f[4] <= 0.05 else f[4]
            L += list(np.arange(a, b + r / 2, r))
        L = clean(np.round(L, 4), forced, 0.04)
        return clean(SmoothMeshLines(list(L), 0.4, 1.3), forced, 0.04)
    mx = axis_lines(x0, x1, blk['fine'], 0, [v for v in FX if x0 <= v <= x1])
    my = axis_lines(y0, y1, blk['fine'], 1, [v for v in FY if y0 <= v <= y1])
    zl = [0.0, 0.1, 0.1 + 0.535 / 4, 0.1 + 0.535 / 2, 0.1 + 0.535 * 3 / 4,
          0.635, 0.735, 0.735 + 0.535 / 4, 0.735 + 0.535 / 2,
          0.735 + 0.535 * 3 / 4, 1.27, 1.32, ZF, ZF + 0.1, ZF + 0.2,
          ZF + 0.3, ZF + 0.4, ZF + 3.2, -2.5, ZF + 5.0]
    zf = [round(v, 4) for v in zl[:-2] + FZ]
    mz = clean(SmoothMeshLines(sorted(set(np.round(zl + FZ, 4))), 0.4, 1.3),
               zf, 0.02)
    mesh.AddLine('x', mx); mesh.AddLine('y', my); mesh.AddLine('z', mz)
    ncell = len(mx) * len(my) * len(mz)
    report['mesh'] = [len(mx), len(my), len(mz), ncell]
    os.makedirs(args.out, exist_ok=True)
    json.dump(report, open(os.path.join(args.out, 'model.json'), 'w'), indent=1)
    print(json.dumps(report['mesh']), report['polys'], 'polys', len(ports), 'ports')
    if args.dry:
        CSX.Write2XML(os.path.join(args.out, 'model.xml'))
        return
    FDTD.Run(args.out, cleanup=True, verbose=1, numThreads=args.threads)
    f = np.linspace(5e6, FMAX, 800)
    res = dict(f=f.tolist(), exc=args.exc, ports=report['ports'])
    a_inc = None
    for i, pt in enumerate(ports):
        pt.CalcPort(args.out, f, ref_impedance=50)
        if i == args.exc:
            a_inc = pt.uf_inc
    for i, pt in enumerate(ports):
        s = pt.uf_ref / a_inc if i == args.exc else pt.uf_inc / a_inc
        # outgoing wave at a passive port = its 'incident' voltage in openEMS
        # convention is ambiguous; store both, post-processing uses b = uf_ref
        res['p%d' % (i + 1)] = dict(
            re_ref=(pt.uf_ref / a_inc).real.tolist(),
            im_ref=(pt.uf_ref / a_inc).imag.tolist(),
            re_inc=(pt.uf_inc / a_inc).real.tolist(),
            im_inc=(pt.uf_inc / a_inc).imag.tolist())
    json.dump(res, open(os.path.join(args.out, 'sparam_col.json'), 'w'))
    for fn in os.listdir(args.out):
        if fn.endswith('.h5') or fn.startswith('et') or fn.startswith('ht'):
            os.remove(os.path.join(args.out, fn))


if __name__ == '__main__':
    ap = argparse.ArgumentParser()
    ap.add_argument('pcb'); ap.add_argument('block'); ap.add_argument('out')
    ap.add_argument('--exc', type=int, default=0)
    ap.add_argument('--threads', type=int, default=3)
    ap.add_argument('--steps', type=int, default=200000)
    ap.add_argument('--endc', type=float, default=1e-4)
    ap.add_argument('--dry', action='store_true')
    ap.add_argument('--res', type=float, default=0.075)
    build(ap.parse_args())
