import json, sys, numpy as np
def bands(path):
    r = json.load(open(path)); f = np.array(r['f']); out = {}
    for k, s in r.items():
        if k == 'f': continue
        s = np.array(s); v = []
        for a, b in ((88e6, 108e6), (174e6, 240e6)):
            m = (f >= a) & (f <= b)
            v.append(10 * np.log10(np.mean(10 ** (s[m] / 10))))
        out[k] = v
    return out
if __name__ == '__main__':
    A = bands(sys.argv[1]); B = bands(sys.argv[2]) if len(sys.argv) > 2 else None
    for k, v in A.items():
        line = '%-16s FM %7.1f DAB %7.1f' % (k, v[0], v[1])
        if B and k in B:
            line += '   | ref %7.1f %7.1f  diff %+5.1f %+5.1f' % (B[k][0], B[k][1], v[0]-B[k][0], v[1]-B[k][1])
        print(line)
