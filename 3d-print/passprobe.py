"""Druckprobe in mm. In Drucklage liegt die Sichtseite unten, oben ist +Y."""
from math import cos, sin, pi, sqrt
from collections import Counter
from struct import pack
from pathlib import Path

board = (123, 73.8)
play = 0.4
wall = 1.6

def ring(w, h, r, z, y0=0):
    for k, (sx, sy) in enumerate(((1,1),(-1,1),(-1,-1),(1,-1))):
        for i in range(13):
            a = (k+i/12)*pi/2
            yield (sx*(w/2-r)+r*cos(a), y0+sy*(h/2-r)+r*sin(a), z)

w,h = (d+2*play for d in board)
outer = (w+2*wall,h+2*wall,2)
layers = [list(ring(*outer,0)), list(ring(*outer,6)),
          list(ring(w,h,0.4,6)),list(ring(w,h,0.4,1)),
          list(ring(105,63,1,1,1.5)),list(ring(105,63,1,0,1.5))]
faces = []
for lo,hi in zip(layers,layers[1:]+layers[:1]):
    for i in range(len(lo)):
        faces.extend([(lo[i-1],lo[i],hi[i]),(lo[i-1],hi[i],hi[i-1])])

edges = Counter((a,b) for tri in faces for a,b in zip(tri,tri[1:]+tri[:1]))
assert all(n==edges[b,a]==1 for (a,b),n in edges.items())
volume = 0
with Path(__file__).with_name('Passprobe.stl').open('wb') as f:
    f.write(pack('<80sI', b'ESP32-4827S043 front fit test mm',len(faces)))
    for a,b,c in faces:
        u,v = [[x-y for x,y in zip(p,a)] for p in (b,c)]
        n = [u[i-2]*v[i-1]-u[i-1]*v[i-2] for i in range(3)]
        length = sqrt(sum(x*x for x in n))
        volume += sum(x*y for x,y in zip(a,n))/6
        f.write(pack('<12fH',*(x/length for x in n),*a,*b,*c,0))
assert volume > 0
print(len(faces),round(volume,1),'mm3')
