import sys,os; sys.path.insert(0,os.path.dirname(__file__))
from geom import Board, CU
import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
from shapely.geometry import MultiPolygon
b=Board(sys.argv[1]); bb=tuple(map(float,sys.argv[2].split(','))); out=sys.argv[3]
cu,vias=b.copper(bb)
col={'GND':'#999','/Esp32-S31/GND_J1':'#2a2','/Esp32-S31/VBUS_J1':'#d80','V_USB':'#fa0','/Esp32-S31/SHIELD_J1':'#80c'}
fig,ax=plt.subplots(2,3,figsize=(18,13))
for a,l in zip(ax.flat,CU):
    for n,g in cu[l].items():
        c=col.get(n,'#c00' if ('D+' in n or 'D-' in n or 'DA' in n or 'DC' in n) else '#36c')
        gs=g.geoms if hasattr(g,'geoms') else [g]
        for p in gs:
            if p.geom_type!='Polygon': continue
            x,y=p.exterior.xy; a.fill(x,y,color=c,alpha=0.6,lw=0)
            for i in p.interiors:
                x,y=i.xy; a.fill(x,y,color='w',lw=0)
    for v in vias: a.plot(v['x'],v['y'],'k.',ms=3)
    a.set_title(l); a.set_xlim(bb[0],bb[2]); a.set_ylim(bb[3],bb[1]); a.set_aspect('equal'); a.grid(alpha=.3)
plt.tight_layout(); plt.savefig(out,dpi=80)
for l in CU: print(l, sorted(cu[l].keys())[:30])
