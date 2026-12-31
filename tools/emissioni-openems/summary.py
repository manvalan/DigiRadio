import sys, math, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kpcb import *
b = parse(sys.argv[1])
nets = {}
# stackup
st = kid(kid(b,'setup'),'stackup')
for l in kids(st,'layer'):
    print('STACK', l[1], val(l,'type'), val(l,'thickness'), val(l,'epsilon_r'))
# edge bbox
xs=[];ys=[]
for g in b:
    if isinstance(g,list) and g[0] in ('gr_line','gr_rect','gr_arc','gr_poly') and val(g,'layer')=='Edge.Cuts':
        for k in ('start','end','mid'):
            p=kid(g,k)
            if p: xs.append(float(p[1])); ys.append(float(p[2]))
        pts=kid(g,'pts')
        if pts:
            for xy in kids(pts,'xy'): xs.append(float(xy[1])); ys.append(float(xy[2]))
print('EDGE bbox', min(xs),min(ys),max(xs),max(ys))
# zones
for z in kids(b,'zone'):
    layers = val(z,'layer') or ' '.join(kid(z,'layers')[1:])
    fp = kids(z,'filled_polygon')
    area=0
    for f in fp:
        pts=[(float(p[1]),float(p[2])) for p in kids(kid(f,'pts'),'xy')]
        a=0
        for i in range(len(pts)):
            x1,y1=pts[i];x2,y2=pts[(i+1)%len(pts)];a+=x1*y2-x2*y1
        area+=abs(a)/2
    ko = 'KEEPOUT' if kid(z,'keepout') else ''
    print('ZONE', val(z,'net_name'), layers, 'filled_mm2=%.0f'%area, len(fp), ko)
# vias
from collections import Counter
vc=Counter(); 
for v in kids(b,'via'):
    vc[v[ [i for i,c in enumerate(v) if isinstance(c,list) and c[0]=='net'][0] ][1] if kid(v,'net') else '?']+=1
print('VIAS', sum(vc.values()), vc.most_common(8))
for fp in kids(b,'footprint'):
    ref=None
    for p in kids(fp,'property'):
        if p[1]=='Reference': ref=p[2]
    if ref is None:
        for t in kids(fp,'fp_text'):
            if t[1]=='reference': ref=t[2]
    at=kid(fp,'at')
    if ref and (ref.split('_')[0] in sys.argv[2:]):
        print('FP',ref,fp[1],at[1:],val(fp,'layer'))
