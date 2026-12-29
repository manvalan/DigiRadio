"""Block ("a blocchi") model for zone/placement studies (v3).

Start from the detailed v2.1 board, cut it into zone cells (rectangles),
move/mirror each cell rigidly, replace every GND pour by full-board
planes, the In2 power partition by rectangles from the layout, and
re-route every net that joins two cells with a Manhattan route
(vertical legs on In2, horizontal legs on In3, unique offsets per net,
vias at the corners).  Then run the usual coupling model (build()).

usage: blocks.py layout.json outdir [--steps N] [--dry]
"""
import sys, os, json, math, argparse, copy
sys.path.insert(0, os.path.dirname(__file__))
import numpy as np
from shapely.geometry import Polygon, Point, LineString, box
from shapely.affinity import translate, scale
from build_model import (read_board, closure_nets, BUS_SOURCES, SOURCES,
                         SPDIF_NETS, ZL, build)

MIRROR = {'F.Cu': 'B.Cu', 'B.Cu': 'F.Cu', 'In1.Cu': 'In4.Cu',
          'In4.Cu': 'In1.Cu', 'In2.Cu': 'In3.Cu', 'In3.Cu': 'In2.Cu'}
GND_LAYERS = ['F.Cu', 'In1.Cu', 'In3.Cu', 'In4.Cu', 'B.Cu']
BOARD = (25.0, 100.0, 85.0, 180.0)
Z = {l: z for l, z in ZL.items()}


def snap(v, g=0.5):
    return round(v / g) * g


class Cell:
    def __init__(self, name, rect, dx=0.0, dy=0.0, bottom=False,
                 flipx=False):
        self.name, self.rect = name, rect
        self.dx, self.dy, self.bottom, self.flipx = dx, dy, bottom, flipx
        self.cx = (rect[0] + rect[2]) / 2

    def has(self, x, y):
        x0, y0, x1, y1 = self.rect
        return x0 <= x <= x1 and y0 <= y <= y1

    def xy(self, x, y):
        if self.flipx:
            x = 2 * self.cx - x
        return x + self.dx, y + self.dy

    def layer(self, l):
        return MIRROR.get(l, l) if self.bottom else l

    def poly(self, p):
        if self.flipx:
            p = scale(p, -1, 1, origin=(self.cx, 0))
        return translate(p, self.dx, self.dy)

    def z(self, z0, z1):
        if not self.bottom:
            return z0, z1
        zf = Z['F.Cu']
        return sorted((zf - z1, zf - z0))


def load(layout_path):
    return json.load(open(layout_path))


def make_bd(lay, pcb):
    bd = read_board(pcb)
    nets = closure_nets(bd)
    srcs = list(SOURCES)
    for g in ('1', '2'):
        nets |= {n for _, _, n in BUS_SOURCES[g]}
        srcs += BUS_SOURCES[g]
    if lay.get('no_spdif'):
        nets -= SPDIF_NETS
        srcs = [s for s in srcs if s[0] != 'SPDIF']
    drop_src = set(lay.get('drop_sources', []))
    srcs = [s for s in srcs if s[0] not in drop_src]
    cells = [Cell(c['name'], c['rect'], c.get('dx', 0), c.get('dy', 0),
                  c.get('bottom', False), c.get('flipx', False))
             for c in lay['cells']]
    ident = Cell('rest', BOARD)

    def cell_of(x, y):
        for c in cells:
            if c.has(x, y):
                return c
        if not cells:
            return ident
        # not inside any cell: the nearest cell takes it
        pt = Point(x, y)
        return min(cells, key=lambda c: box(*c.rect).distance(pt))

    # footprints -> cells (by pad centroid)
    fcell = {}
    for ref, f in bd['fps'].items():
        if not f['pads']:
            continue
        mx = np.mean([p['x'] for p in f['pads']])
        my = np.mean([p['y'] for p in f['pads']])
        fcell[ref] = cell_of(mx, my)
    if lay.get('forced'):
        byname = {c.name: c for c in cells}
        for ref, cn in lay['forced'].items():
            fcell[ref] = byname[cn] if cn in byname else ident

    plane_nets = {r['net'] for r in lay.get('in2', [])} | {'GND'}
    # net -> cells of its pads
    ncells = {}
    for p in bd['pads']:
        if p['net'] in nets and p['ref'] in fcell:
            ncells.setdefault(p['net'], set()).add(fcell[p['ref']].name)
    # a net is local if all its pads and all its track points are in one
    # cell (and it is not a plane net)
    local = {}
    for n, cs in ncells.items():
        if n in plane_nets or len(cs) != 1:
            continue
        cname = next(iter(cs))
        c = next((q for q in cells if q.name == cname), ident)
        ok = all(c.has(x, y) for t in bd['tracks'] if t['net'] == n
                 for x, y in t['pts'])
        ok = ok and all(c.has(v['x'], v['y']) for v in bd['vias']
                        if v['net'] == n)
        if ok or c is ident:
            local[n] = c

    out = dict(pads=[], fps={}, tracks=[], vias=[], zones={},
               sources=srcs, nets=sorted(nets))
    # pads / footprints
    for ref, f in bd['fps'].items():
        c = fcell.get(ref, ident)
        nf = dict(value=f['value'], pads=[])
        for p in f['pads']:
            x, y = c.xy(p['x'], p['y'])
            q = dict(p, x=x, y=y, poly=c.poly(p['poly']),
                     layers=[c.layer(l) for l in p['layers']])
            nf['pads'].append(q)
            out['pads'].append(q)
        out['fps'][ref] = nf
    # local copper
    for t in bd['tracks']:
        c = local.get(t['net'])
        if c is None or t['net'] not in nets:
            continue
        out['tracks'].append(dict(net=t['net'], layer=c.layer(t['layer']),
                                  pts=[c.xy(x, y) for x, y in t['pts']]))
    for v in bd['vias']:
        c = local.get(v['net'])
        if c is None or v['net'] not in nets:
            continue
        x, y = c.xy(v['x'], v['y'])
        z0, z1 = c.z(v['z0'], v['z1'])
        out['vias'].append(dict(net=v['net'], x=x, y=y, z0=z0, z1=z1))

    # planes
    x0, y0, x1, y1 = BOARD
    board = box(x0 + 0.3, y0 + 0.3, x1 - 0.3, y1 - 0.3)
    keep = {}
    for k in lay.get('keepouts', []):
        for l in k['layers']:
            keep.setdefault(l, []).append(box(*k['rect']))
    slot = None
    if lay.get('gnd_split'):
        gs = lay['gnd_split']
        slot = LineString(gs['line']).buffer(gs.get('width', 1.0) / 2,
                                             cap_style=2)
        for bx, by, bw in gs.get('bridges', []):
            slot = slot.difference(box(bx - bw / 2, by - bw / 2,
                                       bx + bw / 2, by + bw / 2))
    pw = {}
    for r in lay.get('in2', []):
        pw.setdefault(r['net'], []).append(box(*r['rect']))
    in2_power = None
    if pw:
        from shapely.ops import unary_union
        in2_power = unary_union([q for v in pw.values() for q in v])
    for l in GND_LAYERS + ['In2.Cu']:
        g = board
        if l == 'In2.Cu':
            if not lay.get('in2_gnd', True):
                g = None
            elif in2_power is not None:
                g = g.difference(in2_power.buffer(0.5))
        if g is None:
            continue
        for k in keep.get(l, []):
            g = g.difference(k)
        if slot is not None:
            g = g.difference(slot)
        out['zones'][(l, 'GND')] = [g]
    for n, rs in pw.items():
        for r in rs:
            g = r
            if slot is not None:
                g = g.difference(slot)
            out['zones'].setdefault(('In2.Cu', n), []).append(g)
    # GND stitching grid (all layers), avoiding foreign copper
    pitch = lay.get('stitch', 4.0)
    foreign = [Point(p['x'], p['y']).buffer(1.0).union(
                   p['poly'].buffer(0.6)) for p in out['pads']
               if p['net'] != 'GND']
    foreign += [LineString(t['pts']).buffer(1.0) for t in out['tracks']
                if t['net'] != 'GND' and len(t['pts']) > 1]
    from shapely.ops import unary_union
    fu = unary_union(foreign) if foreign else None
    planes_all = {l: out['zones'][(l, 'GND')][0] for l in GND_LAYERS}
    nst = 0
    for sx in np.arange(x0 + 2, x1 - 1, pitch):
        for sy in np.arange(y0 + 2, y1 - 1, pitch):
            pt = Point(snap(sx), snap(sy))
            if fu is not None and fu.contains(pt):
                continue
            if not all(planes_all[l].buffer(-0.6).contains(pt)
                       for l in GND_LAYERS):
                continue
            if in2_power is not None and in2_power.buffer(0.8).contains(pt):
                # through via would hit a power island: stop at In1/In3
                out['vias'].append(dict(net='GND', x=pt.x, y=pt.y,
                                        z0=Z['In1.Cu'], z1=Z['F.Cu']))
                out['vias'].append(dict(net='GND', x=pt.x, y=pt.y,
                                        z0=Z['B.Cu'], z1=Z['In3.Cu']))
            else:
                out['vias'].append(dict(net='GND', x=pt.x, y=pt.y,
                                        z0=Z['B.Cu'], z1=Z['F.Cu']))
            nst += 1
    # re-route nets that join cells (greedy, collision-free on the grid)
    from collections import defaultdict
    occ = defaultdict(set)

    def mark(layer, P, net):
        for (xa, ya), (xb, yb) in zip(P[:-1], P[1:]):
            n_ = int(max(abs(xb - xa), abs(yb - ya)) / 0.5) + 1
            for i in range(n_ + 1):
                occ[(layer, snap(xa + (xb - xa) * i / n_),
                     snap(ya + (yb - ya) * i / n_))].add(net)

    def free(layer, P, net, halo=0):
        for (xa, ya), (xb, yb) in zip(P[:-1], P[1:]):
            n_ = int(max(abs(xb - xa), abs(yb - ya)) / 0.5) + 1
            for i in range(n_ + 1):
                x_ = snap(xa + (xb - xa) * i / n_)
                y_ = snap(ya + (yb - ya) * i / n_)
                for ddx in range(-halo, halo + 1):
                    for ddy in range(-halo, halo + 1):
                        o = occ.get((layer, snap(x_ + 0.5 * ddx),
                                     snap(y_ + 0.5 * ddy)))
                        if o and (o - {net}):
                            return False
        return True

    for t in out['tracks']:
        mark(t['layer'], [(snap(x), snap(y)) for x, y in t['pts']], t['net'])
    for p in out['pads']:
        g = p['poly'].buffer(0.3)
        bx0, by0, bx1, by1 = g.bounds
        pts = [(snap(x), snap(y))
               for x in np.arange(snap(bx0) - 0.5, bx1 + 0.5, 0.5)
               for y in np.arange(snap(by0) - 0.5, by1 + 0.5, 0.5)
               if g.contains(Point(snap(x), snap(y)))]
        pts.append((snap(p['x']), snap(p['y'])))
        for l in p['layers']:
            for q in pts:
                mark(l, [q, q], p['net'])
    for v in out['vias']:
        for l, zl in Z.items():
            if v['z0'] <= zl <= v['z1']:
                mark(l, [(snap(v['x']), snap(v['y']))] * 2, v['net'])

    def vmark(n, x, y, z0, z1):
        out['vias'].append(dict(net=n, x=x, y=y, z0=z0, z1=z1))
        for l, zl in Z.items():
            if z0 <= zl <= z1:
                mark(l, [(x, y)] * 2, n)

    def vfree(n, x, y, z0, z1):
        return all(free(l, [(x, y)] * 2, n, 0) for l, zl in Z.items()
                   if z0 < zl < z1)

    import heapq
    unrouted = []
    GX0, GY0 = BOARD[0] + 0.5, BOARD[1] + 0.5
    NX = int((BOARD[2] - BOARD[0] - 1) / 0.5) + 1
    NY = int((BOARD[3] - BOARD[1] - 1) / 0.5) + 1
    RL = ['In2.Cu', 'In3.Cu']

    def blocked(l, x, y, n):
        o = occ.get((l, snap(x), snap(y)))
        return bool(o and (o - {n}))

    def stub(n, px, py, lo):
        """free point near the pad on its outer layer, joined by a track,
        where a via down to the routing layers fits"""
        zo = Z[lo]
        for d in (2.5, 3.0, 2.0, 3.5, 1.5, 4.0, 5.0, 6.0, 1.0, 0.5, 0.0):
            for ux, uy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                qx, qy = snap(px + ux * d), snap(py + uy * d)
                if not (BOARD[0] + 1 < qx < BOARD[2] - 1
                        and BOARD[1] + 1 < qy < BOARD[3] - 1):
                    continue
                if not free(lo, [(px, py), (qx, qy)], n):
                    continue
                zi = Z['In2.Cu'] if lo == 'F.Cu' else Z['In3.Cu']
                if not vfree(n, qx, qy, min(zo, zi), max(zo, zi)):
                    continue
                if blocked(RL[0] if lo == 'F.Cu' else RL[1], qx, qy, n):
                    continue
                return qx, qy, (0 if lo == 'F.Cu' else 1)
        return None

    def maze(n, srcs, goal):
        """srcs: list of (layer index, x, y); goal(li, x, y) -> bool"""
        dist = {}
        prev = {}
        hq = []
        for li, x, y in srcs:
            k = (li, int(round((x - GX0) / 0.5)), int(round((y - GY0) / 0.5)))
            dist[k] = 0
            heapq.heappush(hq, (0, k))
        while hq:
            d, k = heapq.heappop(hq)
            if d > dist.get(k, 1e9):
                continue
            li, ix, iy = k
            x, y = GX0 + ix * 0.5, GY0 + iy * 0.5
            if goal(li, x, y) and d > 0:
                path = [k]
                while path[-1] in prev:
                    path.append(prev[path[-1]])
                return path[::-1]
            nb = [((li, ix + 1, iy), 1), ((li, ix - 1, iy), 1),
                  ((li, ix, iy + 1), 1), ((li, ix, iy - 1), 1),
                  ((1 - li, ix, iy), 6)]
            for q, c in nb:
                ql, qx, qy = q
                if not (0 <= qx < NX and 0 <= qy < NY):
                    continue
                xx, yy = GX0 + qx * 0.5, GY0 + qy * 0.5
                if blocked(RL[ql], xx, yy, n):
                    continue
                if ql != li and blocked(RL[li], xx, yy, n):
                    continue
                nd = d + c
                if nd < dist.get(q, 1e9):
                    dist[q] = nd
                    prev[q] = k
                    heapq.heappush(hq, (nd, q))
        return None

    def commit(n, path):
        segs = []
        for k0, k1 in zip(path[:-1], path[1:]):
            x0_, y0_ = GX0 + k0[1] * 0.5, GY0 + k0[2] * 0.5
            x1_, y1_ = GX0 + k1[1] * 0.5, GY0 + k1[2] * 0.5
            if k0[0] != k1[0]:
                vmark(n, x0_, y0_, Z['In3.Cu'], Z['In2.Cu'])
            else:
                segs.append((RL[k0[0]], (x0_, y0_), (x1_, y1_)))
        # merge collinear unit steps
        for l, p0, p1 in segs:
            out['tracks'].append(dict(net=n, layer=l, pts=[p0, p1]))
            mark(l, [p0, p1], n)

    def attach(n, p):
        lo = 'F.Cu' if 'F.Cu' in p['layers'] else 'B.Cu'
        px, py = snap(p['x']), snap(p['y'])
        st = stub(n, px, py, lo)
        if st is None:
            return None
        qx, qy, li = st
        zo = Z[lo]
        zi = Z[RL[li]]
        out['tracks'].append(dict(net=n, layer=lo, pts=[(px, py), (qx, qy)]))
        mark(lo, [(px, py), (qx, qy)], n)
        vmark(n, qx, qy, min(zo, zi), max(zo, zi))
        return (li, qx, qy)

    def route(n, pa, pb=None, rect=None):
        A = attach(n, pa)
        if A is None:
            unrouted.append((n, pa['ref'], 'stub'))
            return False
        if pb is not None:
            B = attach(n, pb)
            if B is None:
                unrouted.append((n, pb['ref'], 'stub'))
                return False
            goal = lambda li, x, y: (li, x, y) == B
        else:
            rr = rect.buffer(-0.8)

            def goal(li, x, y):
                return li == 0 and rr.contains(Point(x, y))
        path = maze(n, [A], goal)
        if path is None:
            unrouted.append((n, pa['ref'], 'maze'))
            return False
        commit(n, path)
        return True

    def outer_z(p):
        return Z['F.Cu'] if 'F.Cu' in p['layers'] else Z['B.Cu']

    routed = []
    for n in sorted(nets):
        if n in local or n in plane_nets or n not in ncells:
            continue
        byref = {}
        for p in out['pads']:
            if p['net'] == n:
                byref.setdefault(p['ref'], p)
        P = sorted(byref.values(), key=lambda p: (p['y'], p['x']))
        # tree: join each pad to the nearest pad already connected;
        # a pad whose stub fails is skipped, it does not break the net
        done = [P[0]]
        todo = P[1:]
        while todo:
            b_ = min(todo, key=lambda q: min(math.dist((q['x'], q['y']),
                                                       (d['x'], d['y']))
                                             for d in done))
            todo.remove(b_)
            cand = sorted(done, key=lambda d: math.dist((b_['x'], b_['y']),
                                                        (d['x'], d['y'])))
            for a_ in cand[:3]:
                if route(n, a_, b_):
                    done.append(b_)
                    break
        routed.append(n)
    # plane-net pads outside their rectangles: route to the rectangle
    nfar = 0
    for p in out['pads']:
        n = p['net']
        if n not in pw or len(p['layers']) > 2:
            continue
        pt = Point(p['x'], p['y'])
        inside = any(r.buffer(-0.5).contains(pt) for r in pw[n])
        px, py = snap(p['x']), snap(p['y'])
        if inside:
            zo = outer_z(p)
            vmark(n, px, py, min(zo, Z['In2.Cu']), max(zo, Z['In2.Cu']))
            continue
        r = min(pw[n], key=lambda r: r.distance(pt))
        route(n, p, rect=r)
        nfar += 1
    out['report_blocks'] = dict(routed=routed, local=sorted(local),
                                unrouted=unrouted, plane_far=nfar,
                                stitch=nst,
                                cells={c.name: c.rect for c in cells})
    # antenna and USB
    j2 = [p for p in out['fps']['J2']['pads'] if p['num'] == '1'][0]
    a = lay.get('antenna', {'edge': 'left'})
    e = a['edge']
    jx, jy = snap(j2['x']), snap(j2['y'])
    if e == 'left':
        ant = dict(x=BOARD[0] - 1.5, y=jy,
                   tab=(BOARD[0] - 2, jy - 3, BOARD[0] + 2, jy + 3))
    elif e == 'right':
        ant = dict(x=BOARD[2] + 1.5, y=jy,
                   tab=(BOARD[2] - 2, jy - 3, BOARD[2] + 2, jy + 3))
    elif e == 'bottom':   # far edge from USB (y = 180)
        ant = dict(x=jx, y=BOARD[3] + 1.5,
                   tab=(jx - 3, BOARD[3] - 2, jx + 3, BOARD[3] + 2))
    else:
        raise ValueError(e)
    out['ant'] = ant
    out['usb_dx'] = lay.get('usb_dx', 0.0)
    return out


def check_shorts(bd):
    """different-net copper touching on the same layer (0.5 mm grid)"""
    from collections import defaultdict
    occ = defaultdict(set)
    for t in bd['tracks']:
        P = [(snap(x), snap(y)) for x, y in t['pts']]
        for (xa, ya), (xb, yb) in zip(P[:-1], P[1:]):
            n = int(max(abs(xb - xa), abs(ya - yb)) / 0.5) + 1
            for i in range(n + 1):
                q = (snap(xa + (xb - xa) * i / n), snap(ya + (yb - ya) * i / n))
                occ[(t['layer'], q)].add(t['net'])
    bad = [(k, v) for k, v in occ.items() if len(v) > 1]
    return bad


if __name__ == '__main__':
    ap = argparse.ArgumentParser()
    ap.add_argument('layout')
    ap.add_argument('out')
    ap.add_argument('--pcb', default='/home/claude/ems/pcb/v21d.kicad_pcb')
    ap.add_argument('--steps', type=int, default=260000)
    ap.add_argument('--dry', action='store_true')
    ap.add_argument('--usb', default='acp1k,he1k5')
    a = ap.parse_args()
    lay = load(a.layout)
    bd = make_bd(lay, a.pcb)
    bad = check_shorts(bd)
    os.makedirs(a.out, exist_ok=True)
    json.dump(dict(bd['report_blocks'], shorts=[[k[0], k[1], sorted(v)]
                                                for k, v in bad][:200],
                   nshorts=len(bad)),
              open(os.path.join(a.out, 'blocks.json'), 'w'), indent=1)
    print('routed', len(bd['report_blocks']['routed']), 'shorts', len(bad))
    build(bd, os.path.abspath(a.out), a.steps, a.dry,
          usb=a.usb.split(','))
