"""Build an openEMS model of a DigiRadio board (.kicad_pcb) and run it.

Coupling from noise-source points to the antenna port J2, 50-300 MHz.
One run: the antenna port is excited, every other port is a passive load;
by reciprocity |S(k,ant)| = |S(ant,k)| = source -> antenna transfer.

usage: build_model.py board.kicad_pcb outdir [--steps N] [--dry]
"""
import sys, os, math, re, argparse, json
sys.path.insert(0, os.path.dirname(__file__))
from kpcb import parse, kids, kid, val
import numpy as np
from shapely.geometry import Polygon, Point, LineString, MultiPolygon, box
from shapely.ops import unary_union, split
from CSXCAD import ContinuousStructure
from CSXCAD.SmoothMeshLines import SmoothMeshLines
from openEMS import openEMS
from openEMS.physical_constants import EPS0

G = 0.5          # board grid (mm)
ZL = {'F.Cu': 1.37, 'In1.Cu': 1.27, 'In2.Cu': 0.735, 'In3.Cu': 0.635,
      'In4.Cu': 0.1, 'B.Cu': 0.0}
CU = list(ZL)
ZF = ZL['F.Cu']
BASE_NETS = {'GND', 'V_USB', 'VSYS', '3V3_DIGITAL', '3V3_AUDIO',
             '3V3_AUDIO_SRC', '3V3_BT1058', '1V8_SI4684', '1V2',
             '/Power Engine/SW', 'Net-(U4-SW)', 'Net-(U5-L1)', 'Net-(U5-L2)',
             'Net-(U11-L1)', 'Net-(U11-L2)', '/AudioDomain/SPDIFOUT',
             'Net-(J5-VIN)', '/Power Engine/BAT', '/Power Engine/PMID',
             'PMID'}
# source ports: name -> (ref, pad number or net)
SOURCES = [('U5_sw', 'L4', 'Net-(U5-L1)'), ('U11_sw', 'L6', 'Net-(U11-L1)'),
           ('U4_sw', 'L7', 'Net-(U4-SW)'), ('U10_sw', 'L5', '/Power Engine/SW'),
           ('SPDIF', 'U13', '/AudioDomain/SPDIFOUT')]


# bus sources (one run covers them all by reciprocity): name, driver-side
# ref whose pad on the net locates the port, net
# Adjacent bus traces (0.2 mm) cannot be resolved on the 0.5 mm grid, so
# nets that run side by side go in different runs (groups 1 and 2).
BUS_SOURCES = {
    '1': [('USB_Dp', 'U2', 'USB_D+'), ('SPI_SCLK', 'R49', 'SPI_SCLK'),
          ('I2C_SCL', 'U2', 'I2C_SCL'),
          ('I2S_BT_BCLK', 'R37', 'I2S_BT_BCLK'),
          ('I2S_ESP_BCLK', 'R41', 'I2S_ESP32_BCLK'),
          ('I2S_RADIO_BCLK', 'R42', 'I2S_RADIO_IN_BCLK')],
    '2': [('USB_Dm', 'U2', 'USB_D-'), ('SPI_MOSI', 'R45', 'SPI_MOSI'),
          ('FLASH_SCLK', 'R55', '/Esp32-S31/M_SPI_SCLK'),
          ('I2C_SDA', 'U2', 'I2C_SDA'),
          ('I2S_BT_LRCLK', 'R36', 'I2S_BT_LRCLK')]}
SPDIF_NETS = {'/AudioDomain/SPDIFOUT', 'Net-(J5-VIN)'}


def snap(v):
    return round(v / G) * G


def parse_value(s):
    m = re.match(r'([0-9.]+)\s*([pnuµm]?)', s or '')
    if not m:
        return None
    mul = {'p': 1e-12, 'n': 1e-9, 'u': 1e-6, 'µ': 1e-6, 'm': 1e-3, '': 1}
    return float(m.group(1)) * mul[m.group(2)]


def fp_ref(fp):
    for p in kids(fp, 'property'):
        if p[1] == 'Reference':
            return p[2]
    return None


def fp_value(fp):
    for p in kids(fp, 'property'):
        if p[1] == 'Value':
            return p[2]
    return None


def pad_layers(p):
    ls = kid(p, 'layers')[1:]
    out = []
    for l in ls:
        if l == '*.Cu':
            out += CU
        elif l in ZL:
            out.append(l)
        elif l == 'F&B.Cu':
            out += ['F.Cu', 'B.Cu']
    return out


def read_board(path):
    b = parse(path)
    pads = []      # dict(ref, num, net, x, y, poly, layers)
    fps = {}
    for fp in kids(b, 'footprint'):
        ref = fp_ref(fp)
        at = kid(fp, 'at')
        fx, fy = float(at[1]), float(at[2])
        th = math.radians(float(at[3])) if len(at) > 3 else 0.0
        fps[ref] = dict(value=fp_value(fp), pads=[])
        for p in kids(fp, 'pad'):
            pa = kid(p, 'at')
            px, py = float(pa[1]), float(pa[2])
            pang = math.radians(float(pa[3])) if len(pa) > 3 else 0.0
            x = fx + px * math.cos(th) + py * math.sin(th)
            y = fy - px * math.sin(th) + py * math.cos(th)
            sz = kid(p, 'size')
            w, h = max(float(sz[1]), 0.6), max(float(sz[2]), 0.6)
            r = Polygon([(-w/2, -h/2), (w/2, -h/2), (w/2, h/2), (-w/2, h/2)])
            c, s = math.cos(pang), math.sin(pang)
            poly = Polygon([(x + u*c + v*s, y - u*s + v*c)
                            for u, v in r.exterior.coords])
            d = dict(ref=ref, num=p[1], net=val(p, 'net'), x=x, y=y,
                     poly=poly, layers=pad_layers(p))
            pads.append(d)
            fps[ref]['pads'].append(d)
    tracks = []
    for t in kids(b, 'segment') + kids(b, 'arc'):
        pts = [kid(t, 'start'), kid(t, 'mid'), kid(t, 'end')]
        pts = [(float(q[1]), float(q[2])) for q in pts if q]
        tracks.append(dict(net=val(t, 'net'), layer=val(t, 'layer'),
                           pts=pts))
    vias = []
    for v in kids(b, 'via'):
        a = kid(v, 'at')
        ls = kid(v, 'layers')[1:]
        zs = sorted(ZL[l] for l in ls)
        vias.append(dict(net=val(v, 'net'), x=float(a[1]), y=float(a[2]),
                         z0=zs[0], z1=zs[-1]))
    zones = {}
    for z in kids(b, 'zone'):
        net = val(z, 'net')
        if not net or kid(z, 'keepout'):
            continue
        for f in kids(z, 'filled_polygon'):
            pts = [(float(q[1]), float(q[2])) for q in kids(kid(f, 'pts'), 'xy')]
            if len(pts) < 3:
                continue
            zones.setdefault((val(f, 'layer'), net), []).append(
                Polygon(pts).buffer(0))
    return dict(pads=pads, fps=fps, tracks=tracks, vias=vias, zones=zones)


def closure_nets(bd):
    nets = set(BASE_NETS)
    for _ in range(3):
        for ref, f in bd['fps'].items():
            if not ref or ref[0] not in 'CLF' or len(f['pads']) != 2:
                continue
            n = {p['net'] for p in f['pads']}
            if n & nets and None not in n:
                if ref[0] == 'C' and (parse_value(f['value']) or 0) < 1e-9:
                    continue
                nets |= n
    return nets


def fracture(poly):
    if poly.is_empty:
        return []
    if isinstance(poly, MultiPolygon):
        return [q for g in poly.geoms for q in fracture(g)]
    if poly.geom_type != 'Polygon' or poly.area < 0.05:
        return []
    if not poly.interiors:
        return [poly]
    x = Polygon(poly.interiors[0]).centroid.x
    minx, miny, maxx, maxy = poly.bounds
    left = poly.intersection(box(minx - 1, miny - 1, x, maxy + 1))
    right = poly.intersection(box(x, miny - 1, maxx + 1, maxy + 1))
    return fracture(left) + fracture(right)


def as_polys(g):
    if g.is_empty:
        return []
    if g.geom_type == 'Polygon':
        return [g]
    return [q for q in getattr(g, 'geoms', []) if q.geom_type == 'Polygon']


# common-mode impedance models (series R + L), |Z| ~ datasheet at 100 MHz
CHOKE = {'none': None,
         'dlw': dict(R=300.0, L=0.6e-6, LEtype=1),   # DLW5BTM501SQ2L ~500 ohm
         'acp1k': dict(R=600.0, L=1.3e-6, LEtype=1),  # ACP3225-102-2P ~1 kohm
         }
SHIELD = {'short': dict(R=0.01),                   # R58 0 ohm
          'fb': dict(R=450.0, L=0.6e-6, LEtype=1),  # BLM18 600R
          'rc': dict(C=10e-9, R=0.05, LEtype=1),    # 1 Mohm // 10 nF (RF)
          'he1k5': dict(R=1000.0, L=1.8e-6, LEtype=1),  # BLM18HE152 1.5k
          'open': None}                             # shield not bonded


def add_split_cable(CSX, FDTD, metal, ports, usb, udx=0.0):
    """Cable = inner bundle (VBUS+GND) at x=46 and shield at x=47,
    joined at the charger, which is a metal box driven by port CHARGER."""
    choke, shield = usb
    for x, kw, tag in ((46 + udx, CHOKE[choke], 'choke'),
                       (47 + udx, SHIELD[shield], 'shield')):
        if tag == 'shield' and kw is None:
            continue
        if kw is None:
            metal.AddCurve([[x, x], [97.5, 99.5], [ZF, ZF]], priority=10)
        else:
            le = CSX.AddLumpedElement('usb_' + tag, ny=1, caps=True, **kw)
            le.AddBox([x, 97.5, ZF], [x, 99.5, ZF], priority=20)
        metal.AddCurve([[x, x], [97.5, -900], [ZF, ZF]], priority=10)
    metal.AddCurve([[46 + udx, 47 + udx], [-900, -900], [ZF, ZF]], priority=10)
    ports.append(('CHARGER', FDTD.AddLumpedPort(2, 50, [46 + udx, -902, ZF],
                                                [46 + udx, -900, ZF], 'y', 0,
                                                priority=50)))
    metal.AddBox([21 + udx, -952, ZF - 15], [71 + udx, -902, ZF + 15], priority=10)


def build(path, outdir, steps, dry, extra_lines=None, usb=None,
          post_only=False, buses=None):
    bd = read_board(path) if isinstance(path, str) else path
    nets = set(bd['nets']) if 'nets' in bd else closure_nets(bd)
    sources = list(bd.get('sources', SOURCES))
    if buses:
        nets |= {n for _, _, n in BUS_SOURCES[buses]}
        sources += BUS_SOURCES[buses]
        if buses == '2':
            nets -= SPDIF_NETS
            sources = [q for q in sources if q[0] != 'SPDIF']
    CSX = ContinuousStructure()
    FDTD = openEMS(NrTS=steps, EndCriteria=1e-3)
    f0, fc = 165e6, 165e6
    FDTD.SetGaussExcite(f0, fc)
    FDTD.SetBoundaryCond(['PML_8'] * 6)
    FDTD.SetCSX(CSX)
    mesh = CSX.GetGrid()
    mesh.SetDeltaUnit(1e-3)
    metal = CSX.AddMetal('pec')
    fr4 = CSX.AddMaterial('fr4', epsilon=4.5,
                          kappa=2*math.pi*f0*EPS0*4.5*0.02)
    fr4.AddBox([25, 100, 0], [85, 180, ZF], priority=1)
    report = dict(nets=sorted(nets))

    # included vias / tracks / pads (snapped)
    vias = [dict(v, x=snap(v['x']), y=snap(v['y'])) for v in bd['vias']
            if v['net'] in nets]
    pads = [p for p in bd['pads'] if p['net'] in nets
            and 25 <= p['x'] <= 85 and 100 <= p['y'] <= 180]
    # fine-pitch IC pads (ICs are not modelled): drop them, and clip the
    # tracks that reach them, so that 0.5 mm grid snapping cannot short nets
    drop = [p for p in pads if any(
        q['net'] != p['net'] and math.dist((p['x'], p['y']), (q['x'], q['y']))
        < 0.8 for q in bd['fps'][p['ref']]['pads'])]
    pads = [p for p in pads if p not in drop]
    clip = unary_union([p['poly'].buffer(0.5) for p in drop]) if drop else None
    tracks = []
    for t in bd['tracks']:
        if t['net'] not in nets:
            continue
        g = LineString(t['pts'])
        if clip is not None:
            g = g.difference(clip)
        for part in getattr(g, 'geoms', [g]):
            if not part.is_empty and part.length > 0.3:
                tracks.append(dict(t, pts=list(part.coords)))
    report['dropped_pads'] = len(drop)

    # planes: zones of included nets, carved around foreign conductors
    nplanes = 0
    gnd_ref = {}
    for (layer, net), polys in bd['zones'].items():
        if net not in nets or layer not in ZL:
            continue
        g = unary_union(polys).buffer(-0.2)
        holes = [Point(v['x'], v['y']).buffer(0.8, 8) for v in vias
                 if v['net'] != net and v['z0'] <= ZL[layer] <= v['z1']]
        holes += [LineString([(snap(x), snap(y)) for x, y in t['pts']])
                  .buffer(0.8, 4) for t in tracks
                  if t['net'] != net and t['layer'] == layer]
        holes += [p['poly'].buffer(0.8) for p in pads
                  if p['net'] != net and layer in p['layers']]
        if holes:
            g = g.difference(unary_union(holes))
        if net == 'GND' and layer in ('In1.Cu', 'In4.Cu'):
            gnd_ref[layer] = g
        for q in fracture(g):
            q = q.simplify(0.05)
            for qq in as_polys(q):
                xy = np.array(qq.exterior.coords[:-1])
                metal.AddPolygon([xy[:, 0], xy[:, 1]], 'z', ZL[layer],
                                 priority=10)
                nplanes += 1
    report['plane_polys'] = nplanes

    for t in tracks:
        if t['layer'] not in ZL:
            continue
        z = ZL[t['layer']]
        P = [(snap(x), snap(y)) for x, y in t['pts']]
        P = [q for i, q in enumerate(P) if i == 0 or q != P[i - 1]]
        if len(P) < 2:
            continue
        metal.AddCurve([[p[0] for p in P], [p[1] for p in P], [z]*len(P)],
                       priority=10)
    for v in vias:
        metal.AddCurve([[v['x']]*2, [v['y']]*2, [v['z0'], v['z1']]],
                       priority=10)
    for p in pads:
        xy = np.array(p['poly'].exterior.coords[:-1])
        for l in p['layers']:
            metal.AddPolygon([xy[:, 0], xy[:, 1]], 'z', ZL[l], priority=10)
    report.update(tracks=len(tracks), vias=len(vias), pads=len(pads))

    # lumped components between included nets
    nle = 0
    for ref, f in bd['fps'].items():
        if not ref or len(f['pads']) != 2:
            continue
        a, b2 = f['pads']
        if a['net'] not in nets or b2['net'] not in nets or a['net'] == b2['net']:
            continue
        if 'F.Cu' in a['layers']:
            zle = ZF
        elif 'B.Cu' in a['layers']:
            zle = 0.0
        else:
            continue
        v = parse_value(f['value'])
        kw = None
        if ref[0] == 'C' and v:
            kw = dict(C=v, R=0.05, LEtype=1)
        elif ref[0] == 'L' and v:
            kw = dict(L=v, R=0.1, LEtype=1)
        elif ref.startswith('FB'):
            kw = dict(R=120.0)
        elif ref[0] == 'R' and v is not None:
            kw = dict(R=max(v, 0.01))
        if not kw:
            continue
        x0, y0, x1, y1 = snap(a['x']), snap(a['y']), snap(b2['x']), snap(b2['y'])
        if abs(x1 - x0) >= abs(y1 - y0):
            d, ym = 0, snap((y0 + y1) / 2)
            s, e = [min(x0, x1), ym, zle], [max(x0, x1), ym, zle]
        else:
            d, xm = 1, snap((x0 + x1) / 2)
            s, e = [xm, min(y0, y1), zle], [xm, max(y0, y1), zle]
        if s[d] == e[d]:
            continue
        le = CSX.AddLumpedElement('le_' + ref, ny=d, caps=True, **kw)
        le.AddBox(s, e, priority=20)
        nle += 1
    report['lumped'] = nle

    # antenna position from the J2 centre pad (J2 moves between revisions)
    j2 = [p for p in bd['fps']['J2']['pads'] if p['num'] == '1'][0]
    ay = snap(j2['y'])
    report['antenna_y'] = ay
    # ground tabs + vias at J2 (antenna) and J1 (USB shell)
    ant = bd.get('ant')
    udx = bd.get('usb_dx', 0.0)
    tabs = [ant['tab'] if ant else (23, ay - 3, 27, ay + 3),
            (41.5 + udx, 99.5, 50.5 + udx, 103)]
    for (x0, y0, x1, y1) in tabs:
        metal.AddBox([x0, y0, ZF], [x1, y1, ZF], priority=10)
        metal.AddBox([x0, y0, 0], [x1, y1, 0], priority=10)
        for vx in (x0 + 0.5, x1 - 0.5):
            for vy in (y0 + 0.5, y1 - 0.5):
                metal.AddCurve([[vx, vx], [vy, vy], [0, ZF]], priority=10)

    ports = []
    # port 1 = antenna (excited)
    ax = ant['x'] if ant else 23.5
    if ant:
        ay = ant['y']
    ports.append(('ANT', FDTD.AddLumpedPort(1, 50, [ax, ay, ZF],
                                            [ax, ay, ZF + 2], 'z', 1.0,
                                            priority=50)))
    metal.AddCurve([[ax, ax], [ay, ay], [ZF + 2, 600]], priority=10)
    if usb is None:
        # USB cable (common mode) on J1
        ports.append(('USB_cm', FDTD.AddLumpedPort(2, 5, [46, 98, ZF],
                                                   [46, 99.5, ZF], 'y', 0,
                                                   priority=50)))
        metal.AddCurve([[46, 46], [98, -900], [ZF, ZF]], priority=10)
    else:
        add_split_cable(CSX, FDTD, metal, ports, usb, udx)
    # source ports: pad of the noisy net to the In1 GND plane below
    n = 3
    for name, ref, net in sources:
        cand = [p for p in bd['fps'].get(ref, {'pads': []})['pads']
                if p['net'] == net]
        if not cand:
            report.setdefault('missing', []).append(name)
            continue
        p = cand[0]
        # candidate points on the net's outer copper (snapped), keeping only
        # those with solid GND on the adjacent plane (not in a via antipad)
        for lay, ref_l in (('F.Cu', 'In1.Cu'), ('B.Cu', 'In4.Cu')):
            pts = [(snap(q['x']), snap(q['y'])) for q in pads
                   if q['net'] == net and lay in q['layers']]
            for t in tracks:
                if t['net'] == net and t['layer'] == lay:
                    ls = LineString([(snap(a), snap(b_)) for a, b_ in t['pts']])
                    k = max(int(ls.length / G), 1)
                    pts += [(snap(c.x), snap(c.y)) for c in
                            (ls.interpolate(i / k, normalized=True)
                             for i in range(k + 1))]
            solid = gnd_ref[ref_l].buffer(-0.45)
            ok = [q for q in pts if solid.contains(Point(q))]
            if ok:
                break
        if not ok:
            report.setdefault('noport', []).append(name)
            continue
        x, y = min(ok, key=lambda q: math.dist(q, (p['x'], p['y'])))
        z0, z1 = sorted((ZL[lay], ZL[ref_l]))
        report.setdefault('port_layer', {})[name] = lay
        report.setdefault('port_xy', {})[name] = [x, y]
        ports.append((name, FDTD.AddLumpedPort(n, 50, [x, y, z0],
                                               [x, y, z1], 'z', 0,
                                               priority=50)))
        n += 1
    report['ports'] = [p[0] for p in ports]

    # mesh
    xb = list(np.arange(20, 90.01, G))
    yb = list(np.arange(96, 184.01, G))
    zb = sorted(set(list(ZL.values()) + [0.3, 0.45, 0.92, 1.1, ZF + 2]))
    x = SmoothMeshLines(xb + [-300, 400], 25, 1.4)  # 21/71 box edges snap
    yx = [-1150, -952, -903, -902, -901, -900, -899] if usb else [-1000]
    y = SmoothMeshLines(yb + yx + [450], 25, 1.4)
    z = SmoothMeshLines(zb + [-350, 600, 950], 25, 1.4)
    mesh.SetLines('x', x)
    mesh.SetLines('y', y)
    mesh.SetLines('z', z)
    ncell = len(x) * len(y) * len(z)
    report['mesh'] = [len(x), len(y), len(z), ncell]
    os.makedirs(outdir, exist_ok=True)
    json.dump(report, open(os.path.join(outdir, 'report.json'), 'w'),
              indent=1)
    print(json.dumps({k: v for k, v in report.items() if k != 'nets'}))
    if dry:
        CSX.Write2XML(os.path.join(outdir, 'model.xml'))
        return
    if not post_only:
        FDTD.Run(outdir, cleanup=True, verbose=1,
                 numThreads=os.cpu_count())
    f = np.linspace(50e6, 300e6, 501)
    res = {'f': f.tolist()}
    for name, port in ports:
        port.CalcPort(outdir, f, ref_impedance=port.R)
    a1 = ports[0][1].uf_inc
    for name, port in ports:
        k = math.sqrt(50.0 / port.R)
        res[name] = (20*np.log10(k*np.abs(port.uf_ref) / np.abs(a1)
                                 + 1e-30)).tolist()
    json.dump(res, open(os.path.join(outdir, 'sparams.json'), 'w'))


if __name__ == '__main__':
    ap = argparse.ArgumentParser()
    ap.add_argument('pcb')
    ap.add_argument('out')
    ap.add_argument('--steps', type=int, default=400000)
    ap.add_argument('--dry', action='store_true')
    ap.add_argument('--buses', choices=['1', '2'], default=None,
                    help='add USB/SPI/I2C/I2S bus ports, group 1 or 2')
    ap.add_argument('--post', action='store_true',
                    help='only post-process existing probe files')
    ap.add_argument('--usb', default=None,
                    help='choke,shield e.g. dlw,short (split cable model)')
    a = ap.parse_args()
    a.out = os.path.abspath(a.out)
    build(a.pcb, a.out, a.steps, a.dry,
          usb=a.usb.split(',') if a.usb else None, post_only=a.post,
          buses=a.buses)
