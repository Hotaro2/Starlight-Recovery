"""The broken conservatory. Coordinates in centimetres, with Z up."""
from math import cos, sin, pi, sqrt
from random import Random
from maintenance_art import beam


PALETTE = {
    "M_Verdigris": ((.068,.148,.113),(.003,.013,.008),.57,.54),
    "M_RoofGlass": ((.15,.44,.38),(.034,.11,.087),.18,.08),
    "M_CloudedGlass": ((.32,.58,.48),(.065,.15,.12),.38,.06),
    "M_CutGlassEdge": ((.43,.79,.65),(.14,.42,.29),.26,.19),
    "M_RootBark": ((.115,.048,.026),(.003,.001,.0004),.86,.04),
    "M_BarkRidge": ((.27,.13,.046),(.008,.004,.001),.74,.05),
    "M_FernShadow": ((.025,.14,.087),(.002,.013,.006),.63,.04),
    "M_FernLeaf": ((.089,.31,.118),(.008,.032,.007),.47,.05),
    "M_YoungLeaf": ((.25,.46,.12),(.022,.047,.007),.45,.06),
    "M_Pollen": ((.91,.47,.09),(.83,.30,.03),.42,.11),
    "M_ViridianOre": ((.008,.14,.075),(.002,.045,.022),.24,.33),
    "M_JadeOre": ((.038,.38,.19),(.009,.10,.041),.22,.26),
    "M_CitronOre": ((.21,.57,.22),(.037,.14,.039),.22,.23),
}


def unit(v):
    n = sqrt(sum(x*x for x in v))
    return tuple(x / n for x in v)


def cross(a, b):
    return (a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0])


def tendril(mesh, points, radii, mat="M_RootBark", sides=7):
    """Continuous tapered bark with a parallel-transported frame at each bend."""
    verts, faces = [], []
    normal = (.86, .37, .35)
    for i, (p,r) in enumerate(zip(points, radii)):
        before, after = points[max(i-1,0)], points[min(i+1,len(points)-1)]
        tangent = unit(tuple(b-a for a,b in zip(before,after)))
        bitangent = unit(cross(tangent,normal))
        normal = unit(cross(bitangent,tangent))
        for j in range(sides):
            a = 2*pi*j/sides
            verts.append(tuple(p[k]+r*(normal[k]*cos(a)+bitangent[k]*sin(a)) for k in range(3)))
        if i:
            base = (i-1)*sides
            faces.extend((base+j,base+(j+1)%sides,base+sides+(j+1)%sides,base+sides+j) for j in range(sides))
    faces.extend([tuple(reversed(range(sides))),tuple(range(len(verts)-sides,len(verts)))])
    mesh.add(verts,faces,mat)


def leaf(mesh, origin, angle, length, width, rise, droop, tint):
    # A folded blade with a pointed tip and an off-centre midrib.
    rings = []
    for t in (0,.22,.53,.79,1):
        bell = max(.015,sin(pi*t)**.78)
        reach = length*t
        h = origin[2]+rise*t+droop*sin(pi*t)
        rings.append([(origin[0]+cos(angle)*reach-sin(angle)*w*width*bell,
                       origin[1]+sin(angle)*reach+cos(angle)*w*width*bell,
                       h + (width*.24 if w==0 else -width*.13)*bell)
                      for w in (-1,0,1)])
    for a,b in zip(rings,rings[1:]):
        mesh.add([a[0],b[0],b[1],a[1]],[(0,1,2,3)],tint)
        mesh.add([a[1],b[1],b[2],a[2]],[(0,1,2,3)],"M_FernLeaf" if tint!="M_FernLeaf" else "M_YoungLeaf")


def fern(Model):
    mesh = Model("SM_ConservatoryFern")
    rng = Random(41)
    for n in range(9):
        a = n*2*pi/9+rng.uniform(-.15,.15)
        length = rng.uniform(60,103)
        height = rng.uniform(42,83)
        def spine(t):
            return (cos(a)*length*t, sin(a)*length*t, 7+height*sin(t*pi*.84)+9*t)
        ts = [i/9 for i in range(10)]
        tendril(mesh,[spine(t) for t in ts],[2.1*(1-t)+.33 for t in ts],"M_YoungLeaf",5)
        for j in range(1,8):
            t=j/9
            for side in (-1,1):
                l = length*(.30*sin(pi*t)+.07)
                leaf(mesh,spine(t),a+side*(1.19-.57*t),l,.19*l,5+6*t,5,
                     "M_FernShadow" if n%3 else "M_FernLeaf")
    return mesh


def root_crown(Model):
    mesh = Model("SM_RootboundBed")
    coils = Model("SM_OreTendrils")
    # Soil mound, buttress roots and coils hug the existing faceted mining cluster.
    mesh.section([(-100,59,53,.16),(-47,54,45,.2),(-34,44,37,.34),(-22,18,19,.41)],9,
                 material="M_RootBark")
    for j in range(3):
        angle = j*2*pi/3+.35
        points, radii = [], []
        for k in range(22):
            t=k/21
            a=angle+t*(5.9+j*.25)
            r=31-3*t+1.7*sin(t*pi*3)
            p=(-5+6*t+r*cos(a),-4*t+r*.94*sin(a),-42+t*(90-j*9))
            points.append(p)
            radii.append(5.7*(1-t)**.67+.65)
            if k in (7,13,17):
                leaf(coils,p,a+.23,14-k*.18,3.0,4,2,"M_FernLeaf")
        tendril(coils,points,radii,"M_RootBark" if j!=1 else "M_BarkRidge")
        for k in (7,15):
            branch=points[k:k+5]
            shoot=[(x+cos(angle)*i*1.5,y+sin(angle)*i*1.6,z+i*2.1) for i,(x,y,z) in enumerate(branch)]
            tendril(coils,shoot,[2.3,1.8,1.45,.9,.35],"M_BarkRidge",5)
    for j in range(8):
        a=j*pi/4
        pts=[(r*cos(a+d),r*sin(a+d),z) for r,d,z in [(19,0,-27),(37,.12,-35),(52,-.02,-46),(63,.14,-64),(77,.28,-88)]]
        tendril(mesh,pts,[6.8,6,4.2,2.7,.55])
    return mesh, coils


def roof(Model,variant):
    mesh=Model("SM_ConservatoryRoof%d" % (variant+1))
    rng=Random(130+variant)
    ys=(-1090,-1000,-775,-440,0,440,775,1000,1090)
    zs=(212,420,532,612,656,612,532,420,212)
    for i,(y0,y1,z0,z1) in enumerate(zip(ys,ys[1:],zs,zs[1:])):
        def surface(u,v):
            return (-198+396*u, y0+(y1-y0)*v, z0+(z1-z0)*v)
        beam(mesh,surface(0,0),surface(0,1),7.8,"M_Verdigris")
        beam(mesh,surface(.5,0),surface(.5,1),2.3,"M_Verdigris",6)
        beam(mesh,surface(0,0),surface(1,0),4.4,"M_Verdigris",6)
        if i==7:
            beam(mesh,surface(0,1),surface(1,1),4.4,"M_Verdigris",6)
        for col in range(2):
            left=col*.5+.009
            right=(col+1)*.5-.009
            def point(u,v):
                return surface(left+(right-left)*u,.012+.976*v)
            pane="M_CloudedGlass" if (i+col+variant)%4==0 else "M_RoofGlass"
            if (i,col) not in ({(1,1),(2,0),(3,0),(4,1),(6,1)},
                                 {(0,1),(3,0),(4,0),(4,1),(5,1),(6,1)},
                                 {(1,0),(2,0),(3,1),(5,0),(7,1)})[variant]:
                mesh.add([point(0,0),point(1,0),point(1,1),point(0,1)],[(0,1,2,3)],pane)
                continue
            # Each surviving shard runs from the gasket to an irregular edge around a real opening.
            outline=[(0,0),(.53,0),(1,0),(1,.47),(1,1),(.49,1),(0,1),(0,.52)]
            inner=[]
            for u,v in outline:
                radius=rng.uniform(.26,.81)
                inner.append(point(.48+(u-.48)*radius,.52+(v-.52)*radius))
            for k in range(8):
                if k==(i+variant)%8:
                    continue
                j=(k+1)%8
                outer=point(*outline[k])
                mesh.add([outer,point(*outline[j]),inner[j],inner[k]],[(0,1,2,3)],pane)
                beam(mesh,inner[k],inner[j],1.15,"M_CutGlassEdge",5)
                if k%3==1:
                    beam(mesh,inner[k],outer,.68,"M_CutGlassEdge",4)
    return mesh


def banyan(Model):
    mesh=Model("SM_ConservatoryFig")
    rng=Random(73)
    # Braided stems give the tree a hollow centre; its crown spreads above the player's view.
    for j in range(5):
        a=2*pi*j/5
        def trunk(t):
            r=19+48*(1-t)**3
            return (r*cos(a+t*2.8)+30*t,r*sin(a+t*2.8)-13*t,365*t)
        ts=[i/11 for i in range(12)]
        tendril(mesh,[trunk(t) for t in ts],[18*(1-t)+6 for t in ts])
        for layer in (0,1):
            start=trunk(.50+layer*.27)
            branch_angle=a+layer*.68
            reach=146 if not layer else 97
            def branch(t):
                r=reach*t
                return (start[0]+r*cos(branch_angle),start[1]+r*sin(branch_angle),start[2]+82*t+38*sin(pi*t))
            tendril(mesh,[branch(t) for t in ts],[11*(1-t)+1.2 for t in ts],"M_BarkRidge")
            for k in range(3,12):
                t=k/11
                for side in (-1,1):
                    leaf(mesh,branch(t),branch_angle+side*rng.uniform(.65,1.5),
                         rng.uniform(31,68),rng.uniform(8,16),rng.uniform(-15,14),10,"M_FernShadow")
            end=branch(.83)
            fall=rng.uniform(72,176)
            vine=[(end[0]+6*sin(t*6+a),end[1]+5*sin(t*7),end[2]-fall*t) for t in ts]
            tendril(mesh,vine,[2.8-1.9*t for t in ts],"M_BarkRidge",5)
            for k in (2,4,7):
                leaf(mesh,vine[k],branch_angle+k,21,6,-8,5,"M_YoungLeaf")
    return mesh


def fanlight(Model):
    mesh=Model("SM_ConservatoryFanlight")
    def rim(t,r):
        return (0, 235*r*cos(t), 155*r*sin(t))
    for i in range(12):
        a, b = pi*i/12, pi*(i+1)/12
        beam(mesh,rim(a,1),rim(b,1),4.5,"M_Verdigris")
        beam(mesh,rim(a,.49),rim(b,.49),2,"M_CutGlassEdge")
        beam(mesh,rim(a,.12),rim(a,1),1.8,"M_Verdigris")
        if i not in (2,3):
            mesh.add([rim(a,.49),rim(a,1),rim(b,1),rim(b,.49)],[(0,1,2,3)],"M_CloudedGlass" if i%2 else "M_RoofGlass")
        mesh.add([rim(a,.12),rim(a,.49),rim(b,.49),rim(b,.12)],[(0,1,2,3)],"M_CloudedGlass")
    beam(mesh,rim(0,1),rim(pi,1),4.5,"M_Verdigris")
    return mesh


def hanging_garden(Model):
    mesh = Model("SM_GlasshouseCreeper")
    rng = Random(329)
    for stem in range(8):
        a = rng.uniform(0,2*pi)
        drop = rng.uniform(58,180)
        y = -128 + stem*36
        pts = [(10*cos(a+t*.48), y+9*sin(a+t*.47), -drop*t/12) for t in range(13)]
        tendril(mesh,pts,[2.7-t*.18 for t in range(13)],"M_RootBark",5)
        for t,p in enumerate(pts[1:]):
            angle = a + t*2.4
            size = rng.uniform(16,33) * (1-t*.045)
            leaf(mesh,p,angle,size,.43*size,-size*.45,5,"M_FernShadow" if t%3 else "M_FernLeaf")
        if stem % 3 == 0:
            x,y,z = pts[-1]
            mesh.section([(z-16,1,1,0),(z-7,5,5,.2),(z,2,2,0)],6,material="M_Pollen",offset=(x,y))
    return mesh


def make_models(Model):
    return [*(roof(Model,i) for i in range(3)), *root_crown(Model), fern(Model), banyan(Model),
            fanlight(Model), hanging_garden(Model)]
