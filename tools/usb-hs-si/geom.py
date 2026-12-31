"""Copper geometry of a .kicad_pcb inside a box, per layer and net.

Read-only: the board file is never written.
"""
import math, sys, os
sys.path.insert(0, os.path.dirname(__file__))
from sx import parse, find, get
from shapely.geometry import Polygon, LineString, Point, box
from shapely.affinity import rotate, translate
from shapely.ops import unary_union

CU = ['F.Cu', 'In1.Cu', 'In2.Cu', 'In3.Cu', 'In4.Cu', 'B.Cu']


def kxy(fx, fy, fa, x, y):
    """footprint-local -> board coords (KiCad, y down)"""
    t = math.radians(fa)
    return (fx + x * math.cos(t) + y * math.sin(t),
            fy - x * math.sin(t) + y * math.cos(t))


def pad_shape(shape, cx, cy, sx, sy, ang):
    if shape == 'circle':
        return Point(cx, cy).buffer(sx / 2, 16)
    if shape == 'oval':
        r = min(sx, sy) / 2
        if sx >= sy:
            g = LineString([(-sx / 2 + r, 0), (sx / 2 - r, 0)]).buffer(r, 8)
        else:
            g = LineString([(0, -sy / 2 + r), (0, sy / 2 - r)]).buffer(r, 8)
    else:
        g = box(-sx / 2, -sy / 2, sx / 2, sy / 2)
    # KiCad angle is CCW on screen with y down -> clockwise in math coords
    g = rotate(g, -ang, origin=(0, 0))
    return translate(g, cx, cy)


def pad_layers(lst):
    out = []
    for l in lst:
        if l in ('*.Cu', 'F&B.Cu'):
            out += CU
        elif l in CU:
            out.append(l)
    return out


class Board:
    def __init__(self, path):
        self.pcb = parse(open(path, encoding='utf-8').read())
        self.pads = []   # dict(ref, num, net, layers, geom, cx, cy, tht, drill)
        for fp in find(self.pcb, 'footprint'):
            ref = [p[2] for p in find(fp, 'property') if p[1] == 'Reference'][0]
            at = get(fp, 'at')
            fx, fy = float(at[1]), float(at[2])
            fa = float(at[3]) if len(at) > 3 else 0.0
            for p in find(fp, 'pad'):
                pat = get(p, 'at')
                lx, ly = float(pat[1]), float(pat[2])
                pa = float(pat[3]) if len(pat) > 3 else 0.0
                cx, cy = kxy(fx, fy, fa, lx, ly)
                sz = get(p, 'size')
                n = get(p, 'net')
                lays = pad_layers(get(p, 'layers')[1:])
                dr = get(p, 'drill')
                if p[2] == 'np_thru_hole' or not lays:
                    continue
                g = pad_shape(p[3], cx, cy, float(sz[1]), float(sz[2]), pa)
                self.pads.append(dict(ref=ref, num=p[1], net=n[1] if n else '',
                                      layers=lays, geom=g, cx=cx, cy=cy,
                                      tht=p[2] == 'thru_hole',
                                      drill=float(dr[1]) if dr and len(dr) > 1
                                      and dr[1] != 'oval' else (float(dr[2]) if dr and len(dr) > 2 else 0)))

    def pad(self, ref, num):
        r = [p for p in self.pads if p['ref'] == ref and p['num'] == num]
        return r

    def copper(self, bb):
        """{layer: {net: geometry}} clipped to bb=(x0,y0,x1,y1); vias list"""
        clip = box(*bb)
        acc = {l: {} for l in CU}

        def add(l, net, g):
            if l in acc and g.intersects(clip):
                acc[l].setdefault(net, []).append(g.intersection(clip))
        for s in find(self.pcb, 'segment') + find(self.pcb, 'arc'):
            a, b = get(s, 'start'), get(s, 'end')
            pts = [(float(a[1]), float(a[2]))]
            m = get(s, 'mid')
            if m:
                pts.append((float(m[1]), float(m[2])))
            pts.append((float(b[1]), float(b[2])))
            w = float(get(s, 'width')[1])
            add(get(s, 'layer')[1], get(s, 'net')[1],
                LineString(pts).buffer(w / 2, 8))
        vias = []
        for v in find(self.pcb, 'via'):
            at = get(v, 'at'); x, y = float(at[1]), float(at[2])
            d = float(get(v, 'size')[1]); dr = float(get(v, 'drill')[1])
            net = get(v, 'net')[1]
            ls = get(v, 'layers')[1:]
            i0, i1 = CU.index(ls[0]), CU.index(ls[1])
            for l in CU[min(i0, i1):max(i0, i1) + 1]:
                add(l, net, Point(x, y).buffer(d / 2, 8))
            if clip.contains(Point(x, y)):
                vias.append(dict(x=x, y=y, d=d, drill=dr, net=net,
                                 l0=CU[min(i0, i1)], l1=CU[max(i0, i1)]))
        for z in find(self.pcb, 'zone'):
            net = get(z, 'net')
            net = net[1] if net else ''
            for fpoly in find(z, 'filled_polygon'):
                l = get(fpoly, 'layer')[1]
                pts = [(float(p[1]), float(p[2])) for p in get(fpoly, 'pts')[1:]
                       if p[0] == 'xy']
                if len(pts) > 2:
                    add(l, net, Polygon(pts).buffer(0))
        for p in self.pads:
            for l in p['layers']:
                add(l, p['net'], p['geom'])
            if p['tht'] and clip.contains(Point(p['cx'], p['cy'])):
                vias.append(dict(x=p['cx'], y=p['cy'], d=p['drill'] or 0.6,
                                 drill=p['drill'], net=p['net'], l0='F.Cu',
                                 l1='B.Cu'))
        out = {}
        for l in CU:
            out[l] = {n: unary_union(g) for n, g in acc[l].items()}
        return out, vias
