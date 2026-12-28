import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kpcb import *
from collections import defaultdict
b = parse(sys.argv[1]); acc=defaultdict(float)
def area(pts):
    a=0
    for i in range(len(pts)):
        x1,y1=pts[i];x2,y2=pts[(i+1)%len(pts)];a+=x1*y2-x2*y1
    return abs(a)/2
for z in kids(b,'zone'):
    net=val(z,'net')
    for f in kids(z,'filled_polygon'):
        pts=[(float(p[1]),float(p[2])) for p in kids(kid(f,'pts'),'xy')]
        acc[(val(f,'layer'),net)]+=area(pts)
for k in sorted(acc): print(k, round(acc[k]))
