"""Offene Clipblende. Einheit mm, Sichtseite auf dem Bett, +Y oben.
X aus Sicht der Rückseite. Clippositionen vor Montage am Gerät prüfen.
"""
from math import cos, sin, pi, sqrt
from collections import Counter
from struct import pack
from pathlib import Path

stop_height = 5.6  # Blendeninnenseite bis Platinenfront
pcb_thickness = 1.6  # Annahme bis zur Messung
pcb_back = stop_height + pcb_thickness
depth = 12.6    # 0,4 mm kürzer als 1 mm Front plus 12 mm Modul
# Von vorn links, in Drucklage +X. Zur Wand hin offen für die Montage.
plug_edge = 29.6  # Platinenoberkante bis Oberkante des Steckergehäuses
plug_width_max = 12.35  # USB-IF Type-C Compliance, Tabelle B-2
usb_hi = 73.8/2 - (plug_edge - 0.6)
usb_lo = 73.8/2 - (plug_edge + plug_width_max + 0.65)
usb_floor = depth - 7.2
assert -18 < usb_lo < usb_hi < 18
clips = {1: (-38,38), -1: (-22,25)}
half_tab = 2.8
slot = 0.8
tip = 1 + pcb_back + 0.4 + 0.1  # 45°-Flanke, 0,4 mm Übergriff, 0,1 mm Spiel
tab_profile=[(1.4,0),(2,0.6),(tip-1.4,0.6),(tip,-0.8),
             (tip+0.2,-0.8),(tip+1.6,0.6),(depth,0.6)]
assert 4 < tip-1.4 and tip+1.6 < depth

# Gemeinsame Teilung der Konturen für die Schlitze der Federzungen.
def ring(w,h,r,z,y0=0):
    for k,(sx,sy) in enumerate(((1,1),(-1,1),(-1,-1),(1,-1))):
        for i in range(13):
            a=(k+i/12)*pi/2
            if r==0:
                # 12 Abschnitte über die beiden geraden Schenkel der Ecke
                u,v=(i,12-i) if k%2==0 else (12-i,i)
                yield (sx*(w/2-max(0,u-6)/6),y0+sy*(h/2-max(0,v-6)/6),z)
            else:
                yield (sx*(w/2-r)+r*cos(a),y0+sy*(h/2-r)+r*sin(a),z)
        if k in (0,2):
            cuts=[x+d for x in clips[sy] for d in (-half_tab-slot,-half_tab,half_tab,half_tab+slot)]
            for x in sorted(cuts,reverse=sy==1):
                yield (x,y0+sy*h/2,z)
        else:
            marks=[-26,-18,18,26]
            if sx==1:
                marks.extend((usb_lo,usb_hi))
            for y in sorted(marks,reverse=sy==1):
                yield (sx*w/2,y,z)

def outer(z): return list(ring(127,77.8,2,z))
def inner(z): return list(ring(123.8,74.6,0.4,z))
# Abstände von vorn gemessen. In Drucklage ist nur X gespiegelt.
left,right,top,bottom = 8.7,9.0,3.6,3.2
# Direkt gemessene Glasgröße in der Querformat-Druckdatei.
# Die Randdifferenzen bestimmen die Lage der Glasmitte.
glass_w,glass_h = 105.5,67.2
cx,cy = (right-left)/2,(bottom-top)/2
overlap = 1.0
assert 57 - (glass_w/2 + abs(cx)) >= 4
def window(z):
    contour=ring(glass_w-2*overlap,glass_h-2*overlap,0,z,cy)
    return [(x+cx,y,h) for x,y,h in contour]
faces=[]
def quad(a,b,c,d):
    faces.extend([(a,b,c),(a,c,d)])

# Vier Auflagen auf den freien Seitenstreifen, außerhalb des Glases.
def pad(a,b,c,d):
    base=[a,b,c,d]
    top=[(x,y,z+stop_height) for x,y,z in base]
    for j in range(4):
        quad(base[j-1],base[j],top[j],top[j-1])
    quad(*top)

rim=list(ring(121.6,72,1,1))
ledge=list(ring(114,69,1,1))
rings=[inner(1.4),inner(1),rim,ledge,window(1),window(0),outer(0),outer(1.4)]
for lo,hi in zip(rings,rings[1:]):
    for i in range(len(lo)):
        surface=pad if lo is rim and {abs(lo[i][1]),abs(lo[i-1][1])}=={18,26} else quad
        surface(lo[i-1],lo[i],hi[i],hi[i-1])

O,I=outer(1.4),inner(1.4)
for i,b in enumerate(O):
    a=O[i-1]
    kind='wall'
    sy=1 if b[1]>0 else -1
    if a[1]==b[1] and abs(b[1])==38.9:
        d=min(abs((a[0]+b[0])/2-x) for x in clips[sy])
        if d<half_tab: kind='tab'
        elif d<half_tab+slot: kind='gap'
    if kind=='gap':
        quad(a,b,I[i],I[i-1])
        continue
    profile=[(1.4,0),(usb_floor,0),(depth,0)]
    left_side=a[0]==b[0]==63.5
    if left_side and (a[1],b[1])==(usb_lo,usb_hi):
        profile.pop()
    if kind=='tab':
        profile=tab_profile
    def section(z,offset):
        def at(p,d): return (p[0],p[1]+sy*d,z)
        return at(a,0),at(b,0),at(I[i],offset),at(I[i-1],offset)
    sections=[section(*p) for p in profile]
    for (p,q,r,s),(P,Q,R,S) in zip(sections,sections[1:]):
        quad(p,q,Q,P)
        quad(r,s,S,R)
        if left_side and p[2]==usb_floor:
            if a[1]==usb_hi:
                quad(s,p,P,S)
            if b[1]==usb_lo:
                quad(q,r,R,Q)
        if kind=='tab' or (a[0] in [x-sy*(half_tab+slot) for x in clips[sy]] and abs(a[1])==38.9):
            quad(s,p,P,S)
        if kind=='tab' or (b[0] in [x+sy*(half_tab+slot) for x in clips[sy]] and abs(b[1])==38.9):
            quad(q,r,R,Q)
    quad(*sections[-1])

def export(name):
    edges = Counter((a,b) for tri in faces for a,b in zip(tri,tri[1:]+tri[:1]))
    assert all(n==edges[b,a]==1 for (a,b),n in edges.items())
    volume = 0
    with Path(__file__).with_name(name).open('wb') as f:
        f.write(pack('<80sI', b'ESP32-4827S043 front fit test mm',len(faces)))
        for a,b,c in faces:
            u,v = [[x-y for x,y in zip(p,a)] for p in (b,c)]
            n = [u[i-2]*v[i-1]-u[i-1]*v[i-2] for i in range(3)]
            length = sqrt(sum(x*x for x in n))
            volume += sum(x*y for x,y in zip(a,n))/6
            f.write(pack('<12fH',*(x/length for x in n),*a,*b,*c,0))
    assert volume > 0
    print(name,len(faces),round(volume,1),'mm3')

export('Clipblende-v7.stl')

# Schmaler U-Bügel mit demselben Querschnitt wie beide Rastzungen.
faces.clear()
def bridge(y,z):
    return [(-half_tab,y,z),(half_tab,y,z)]
def strip(y1,y2,z1,z2,top=True,bottom=True,front=True,back=True):
    a,b=bridge(y1,z1)
    d,c=bridge(y2,z1)
    A,B=bridge(y1,z2)
    D,C=bridge(y2,z2)
    if bottom: quad(a,d,c,b)
    if top: quad(A,B,C,D)
    if front: quad(a,b,B,A)
    if back: quad(c,d,D,C)
    quad(d,a,A,D)
    quad(b,c,C,B)

strip(-37.3,37.3,0,1,front=False,back=False)
for sign in (-1,1):
    y1,y2=sorted([sign*37.3,sign*38.9])
    strip(y1,y2,0,1,top=False,front=sign<0,back=sign>0)
    strip(y1,y2,1,1.4,top=False,bottom=False)
    for (z1,d1),(z2,d2) in zip(tab_profile,tab_profile[1:]):
        lo,hi=sorted([sign*(37.3+d1),sign*38.9])
        L,H=sorted([sign*(37.3+d2),sign*38.9])
        a,b=bridge(lo,z1)
        d,c=bridge(hi,z1)
        A,B=bridge(L,z2)
        D,C=bridge(H,z2)
        quad(a,b,B,A)
        quad(b,c,C,B)
        quad(c,d,D,C)
        quad(d,a,A,D)
    quad(A,B,C,D)
export('Clipprobe-v7.stl')
