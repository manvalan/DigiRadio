#!/usr/bin/env python3
"""Clash check of the v2.1 shells. No v2.1 board STEP exists yet, so it uses
the v2 board STEP with the SMA moved to its v2.1 place (+0.2 x, -16.1 y).

Usage: check_fit_v21.py ../../v2.0/3d/digiradio-v2.step .
"""
import sys, cadquery as cq
step, outdir = sys.argv[1], sys.argv[2]
sol = cq.importers.importStep(step).val().Solids()
moved=[]; kept=[]
for s in sol:
    b=s.BoundingBox()
    if b.xmin < 31 and -124.5 < b.ymin and b.ymax < -114 and b.zmax < 6 and b.xmax < 31.5:
        moved.append(s)
    else: kept.append(s)
print('SMA solids', len(moved), [ (round(s.BoundingBox().xmin,2),round(s.BoundingBox().xmax,2),round(s.BoundingBox().ymin,2),round(s.BoundingBox().ymax,2),round(s.BoundingBox().zmin,2),round(s.BoundingBox().zmax,2)) for s in moved])
board = kept + [s.translate(cq.Vector(0.2,-16.1,0)) for s in moved]
def touch(a,b):
    p,q=a.BoundingBox(),b.BoundingBox()
    return p.xmin<q.xmax and q.xmin<p.xmax and p.ymin<q.ymax and q.ymin<p.ymax and p.zmin<q.zmax and q.zmin<p.zmax
sh={n:cq.importers.importStep(f"{outdir}/step/{n}.step").val() for n in ("lower_body","upper_body","upper_light_pipe")}
for n,s in sh.items():
    v=sum(s.intersect(b).Volume() for b in board if touch(s,b))
    vs=sum(s.intersect(b).Volume() for b in board[len(kept):] if touch(s,b))
    print(n,'board clash %.4f mm3 (SMA %.4f), valid %s'%(v,vs,s.isValid()))
print('upper/lower clash %.4f'%sh['upper_body'].intersect(sh['lower_body']).Volume())
for name,(x0,x1,y0,y1) in {"60 along x":(25,85,-171.4,-121.4),"60 along y":(30,80,-171.4,-111.4)}.items():
    c=cq.Workplane("XY").box(x1-x0,y1-y0,7.5,centered=False).translate((x0,y0,-9.75)).val()
    print('battery',name,'shell %.4f board %.4f'%(c.intersect(sh['lower_body']).Volume(), sum(c.intersect(b).Volume() for b in board if touch(c,b))))
