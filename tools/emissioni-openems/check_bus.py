import sys, math, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build_model as bm
from shapely.geometry import LineString, Point
from shapely.ops import unary_union
pcb, grp = sys.argv[1], sys.argv[2]
bd = bm.read_board(pcb); nets = bm.closure_nets(bd) | {n for _, _, n in bm.BUS_SOURCES[grp]}
if grp == '2': nets -= bm.SPDIF_NETS
pads = [p for p in bd['pads'] if p['net'] in nets and 25 <= p['x'] <= 85 and 100 <= p['y'] <= 180]
drop = [p for p in pads if any(q['net'] != p['net'] and math.dist((p['x'], p['y']), (q['x'], q['y'])) < 0.8 for q in bd['fps'][p['ref']]['pads'])]
pads = [p for p in pads if p not in drop]
clip = unary_union([p['poly'].buffer(0.5) for p in drop])
def geom(net, layer):
    g = []
    for t in bd['tracks']:
        if t['net'] == net and t['layer'] == layer:
            l = LineString(t['pts']).difference(clip)
            for part in getattr(l, 'geoms', [l]):
                if not part.is_empty and part.length > 0.3:
                    g.append(LineString([(bm.snap(x), bm.snap(y)) for x, y in part.coords]))
    g += [p['poly'] for p in pads if p['net'] == net and layer in p['layers']]
    g += [Point(bm.snap(v['x']), bm.snap(v['y'])) for v in bd['vias'] if v['net'] == net]
    return unary_union(g)
G = {(n, l): geom(n, l) for l in bm.ZL for n in nets}
for _, _, net in bm.BUS_SOURCES[grp]:
    for l in bm.ZL:
        s = G[(net, l)]
        if s.is_empty: continue
        for o in nets - {net}:
            g = G[(o, l)]
            if not g.is_empty and s.distance(g) < 0.2:
                print(grp, net, l, o, round(s.distance(g), 2))
