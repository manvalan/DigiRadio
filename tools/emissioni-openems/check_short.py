import sys,math,os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build_model as bm
from shapely.geometry import LineString, Point
from shapely.ops import unary_union
b=sys.argv[1]
bd=bm.read_board(f'pcb/{b}.kicad_pcb'); nets=bm.closure_nets(bd)
pads=[p for p in bd['pads'] if p['net'] in nets]
drop=[p for p in pads if any(q['net']!=p['net'] and math.dist((p['x'],p['y']),(q['x'],q['y']))<0.8 for q in bd['fps'][p['ref']]['pads'])]
pads=[p for p in pads if p not in drop]
clip=unary_union([p['poly'].buffer(0.5) for p in drop])
tracks=[]
for t in bd['tracks']:
    if t['net'] not in nets: continue
    l=LineString(t['pts']).difference(clip)
    for part in getattr(l,'geoms',[l]):
        if not part.is_empty and part.length>0.3: tracks.append(dict(t,pts=list(part.coords)))
vias=[dict(v,x=bm.snap(v['x']),y=bm.snap(v['y'])) for v in bd['vias'] if v['net'] in nets]
def carved(layer,net):
    polys=bd['zones'].get((layer,net))
    if not polys: return None
    g=unary_union(polys).buffer(-0.2)
    holes=[Point(v['x'],v['y']).buffer(0.8,8) for v in vias if v['net']!=net and v['z0']<=bm.ZL[layer]<=v['z1']]
    holes+=[LineString([(bm.snap(x),bm.snap(y)) for x,y in t['pts']]).buffer(0.8,4) for t in tracks if t['net']!=net and t['layer']==layer]
    holes+=[p['poly'].buffer(0.8) for p in pads if p['net']!=net and layer in p['layers']]
    return g.difference(unary_union(holes)) if holes else g
for name,ref,net in bm.SOURCES:
    for layer in ['F.Cu','B.Cu','In3.Cu']:
        g=carved(layer,'GND')
        if g is None: continue
        s=[LineString([(bm.snap(x),bm.snap(y)) for x,y in t['pts']]) for t in tracks if t['net']==net and t['layer']==layer]
        s+=[p['poly'] for p in pads if p['net']==net and layer in p['layers']]
        if not s: continue
        d=unary_union(s).distance(g)
        print(b,name,layer,'dist to GND pour %.2f'%d)
