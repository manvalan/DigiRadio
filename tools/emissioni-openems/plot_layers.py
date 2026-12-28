import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build_model as bm
from shapely.ops import unary_union
import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
fig,axs=plt.subplots(2,6,figsize=(24,9))
for r,b in enumerate(['v2','v21']):
    bd=bm.read_board(f'pcb/{b}.kicad_pcb'); nets=bm.closure_nets(bd)
    for c,l in enumerate(['F.Cu','In1.Cu','In2.Cu','In3.Cu','In4.Cu','B.Cu']):
        ax=axs[r,c]; ax.set_title(f'{b} {l}'); ax.set_aspect('equal'); ax.invert_yaxis()
        for (layer,net),polys in bd['zones'].items():
            if layer!=l or net not in nets: continue
            g=unary_union(polys)
            for q in bm.as_polys(g) if g.geom_type!='MultiPolygon' else list(g.geoms):
                x,y=q.exterior.xy; ax.fill(x,y,alpha=.4,color='g' if net=='GND' else 'r')
        for t in bd['tracks']:
            if t['layer']==l and t['net'] in nets:
                ax.plot([p[0] for p in t['pts']],[p[1] for p in t['pts']],'b-',lw=.5)
        ax.set_xlim(20,90); ax.set_ylim(185,95)
plt.tight_layout(); plt.savefig('runs/layers.png',dpi=60)
