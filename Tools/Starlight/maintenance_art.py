"""Original meshes for the orbital maintenance bay. Units are centimetres."""
from math import cos, sin, pi
from random import Random

# Slot names are also the material asset names under /Game/Starlight/Art.
PALETTE = {
    "M_FlaskGlass": ((.13, .55, .62), (.003,.012,.014), .13, .15),
    "M_Gunmetal": ((.048, .072, .091), (.001, .002, .003), .49, .66),
    "M_Ceramic": ((.33, .39, .38), (.004, .006, .006), .6, .28),
    "M_SafetyPaint": ((.54, .16, .026), (.022, .004, .001), .48, .43),
    "M_CopperTube": ((.29, .106, .045), (.005, .002, .001), .32, .68),
    "M_Grille": ((.016, .025, .033), (.0005, .001, .0014), .69, .31),
    "M_WorkLight": ((.95, .62, .25), (1.8, .62, .12), .28, .23),
    "M_Obsidian": ((.033, .048, .060), (.0004, .001, .002), .83, .12),
    "M_Shale": ((.083, .104, .112), (.001, .002, .003), .72, .18),
    "M_Azurite": ((.008, .096, .142), (.001, .016, .032), .32, .33),
    "M_JadeFacet": ((.015, .26, .255), (.003, .077, .079), .25, .27),
    "M_PolarFacet": ((.055, .45, .46), (.009, .135, .16), .21, .31),
    "M_StarLine": ((.24, .80, .72), (.12, .95, .69), .26, .15),
    "M_Fracture": ((.9, .68, .25), (2.3, .94, .18), .27, .08),
}


def beam(model, a, b, radius, mat, sides=8):
    """Straight tube along an arbitrary segment."""
    delta = [b[i] - a[i] for i in range(3)]
    length = sum(x*x for x in delta) ** .5
    axis = [x / length for x in delta]
    ref = (0, 0, 1) if abs(axis[2]) < .9 else (0, 1, 0)

    def cross(u, v):
        return (u[1]*v[2] - u[2]*v[1], u[2]*v[0] - u[0]*v[2], u[0]*v[1] - u[1]*v[0])

    u = cross(axis, ref)
    norm = sum(x*x for x in u) ** .5
    u = [x / norm for x in u]
    v = cross(axis, u)
    ring = [tuple(radius*(u[k]*cos(2*pi*j/sides) + v[k]*sin(2*pi*j/sides)) for k in range(3))
            for j in range(sides)]
    verts = [tuple(p[k] + d[k] for k in range(3)) for p in (a, b) for d in ring]
    faces = [(j, (j+1) % sides, sides+(j+1) % sides, sides+j) for j in range(sides)]
    model.add(verts, faces + [tuple(reversed(range(sides))), tuple(range(sides, 2*sides))], mat)


def ore_models(Model):
    cluster = Model("SM_ServiceOre")
    cracks = [Model("SM_OreFault%d" % (i+1)) for i in range(3)]
    # Crack ribbons are built directly on each different crystal face.
    def prism(x, y, z, radius, height, tilt_x, tilt_y, phase, seed, faults):
        rng = Random(seed)
        sides = 6
        points = [(cos(phase+i*pi/3)*radius*rng.uniform(.88, 1.09),
                   sin(phase+i*pi/3)*radius*rng.uniform(.88, 1.09)) for i in range(sides)]
        shoulders = [rng.uniform(.65, .79) for i in range(sides)]
        def face_point(i, t, h, outset=1):
            j = (i+1) % sides
            u = points[i][0]*(1-t) + points[j][0]*t
            v = points[i][1]*(1-t) + points[j][1]*t
            return (x + tilt_x*h + u*outset, y + tilt_y*h + v*outset, z + height*h)
        seams = [rng.uniform(.19,.39) for _ in range(sides)]
        tip = (x+tilt_x+radius*.21, y+tilt_y-radius*.08, z+height)
        colors = ["M_Azurite", "M_JadeFacet", "M_PolarFacet", "M_Azurite", "M_JadeFacet", "M_PolarFacet"]
        for i in range(sides):
            j = (i+1) % sides
            l, r = face_point(i, 0, 0), face_point(i, 1, 0)
            top_l, top_r = face_point(i, 0, shoulders[i]), face_point(i, 1, shoulders[j])
            cluster.add([l, r, top_r, top_l], [(0,1,2,3)], colors[(i+seed) % sides])
            cluster.add([top_l, top_r, tip], [(0,1,2)], colors[(i+seed+1) % sides])
            if i % 2 == 0:
                # Slender natural internal striations stay much dimmer than damage.
                for u, low, high, width, tint in ((.17,.17,.54,.07,"M_Azurite"), (.23,.31,.64,.035,"M_PolarFacet"),
                                                  (.72,.11,.36,.08,"M_JadeFacet")):
                    cluster.add([face_point(i,u,low,1.009),face_point(i,u+width,low+.08,1.009),
                                 face_point(i,u+width*.57,high,1.009)], [(0,1,2)], tint)
            if faults:
                shift = rng.uniform(-.04,.04)
                p = (.47, .39+shift)
                paths = [[(0,seams[i]),(.23,.31+shift),(.34,.43+shift),p],
                         [p,(.61,.33),(.78,.36+shift),(1,seams[j])],
                         [p,(.51,.51),(.43,.55),(.50,.68)]]
                for stage, path in enumerate(paths):
                    for (u,v),(s,t) in zip(path, path[1:]):
                        # Dark lip and hot interior with an outward-facing double winding.
                        du, dv = (s-u)*radius, (t-v)*height
                        distance = (du*du + dv*dv)**.5
                        for width, outset, mat in ((1.55,1.021,"M_Obsidian"),(.70,1.037,"M_Fracture")):
                            ux, vy = width*dv/(distance*radius), -width*du/(distance*height)
                            corners = [face_point(i,u+ux,v+vy,outset),face_point(i,s+ux,t+vy,outset),
                                       face_point(i,s-ux,t-vy,outset),face_point(i,u-ux,v-vy,outset)]
                            cracks[stage].add(corners, [(0,1,2,3)], mat)
    prism(-5, 0, -36, 29, 112, 6, -4, .18, 4, True)
    prism(20,-12,-38, 17, 70, 20,-13, .41, 1, True)
    prism(-25,10,-38, 15, 62,-19, 9, .11, 5, True)
    prism(8,20,-38, 12, 47, 4, 16, .53, 6, False)
    bed = Model("SM_ServiceBed")
    rng = Random(16)
    # One continuous outcrop reaches below the deck even at the tallest spawn.
    # Its broken upper rim and sloping sides remain exposed after extraction.
    rim = []
    for i in range(13):
        a = i*2*pi/13
        r = rng.uniform(.85, 1.13)
        rim.append((52*r*cos(a), 39*r*sin(a), rng.uniform(-41,-22)))
    for i, (x,y,z) in enumerate(rim):
        u,v,h = rim[(i+1) % len(rim)]
        foot, next_foot = (x*1.26,y*1.26,-90), (u*1.26,v*1.26,-90)
        lip, next_lip = (x*.79+4,y*.81,z), (u*.79+4,v*.81,h)
        crown = (5,1,-22)
        bed.add([foot,next_foot,lip],[(0,1,2)],"M_Obsidian")
        bed.add([next_foot,next_lip,lip],[(0,1,2)],"M_Shale" if i%3 else "M_Obsidian")
        bed.add([lip,next_lip,crown],[(0,1,2)],"M_Shale" if i%2 else "M_Obsidian")
    return [cluster, bed, *cracks]


def pack_model(Model):
    pack = Model("SM_RecoveryFlask")
    pack.box((5,0,-.5),(8,28,38),"M_Gunmetal")
    pack.box((0,0,-1),(6,24,30),"M_Ceramic")
    # Clear viewing slots between an armored collar, bars, and the dark teal vessel.
    pack.section([(-17,6,6,.2),(-13,9,9,.2),(12,9,9,.2),(15,6.5,6.5,.2)],
                 12, material="M_JadeFacet", offset=(-4,0))
    pack.section([(-10,9.6,9.6,.2),(10,9.6,9.6,.2)], 16, cap=False, material="M_FlaskGlass", offset=(-4,0))
    for z in (-17, -11, 11, 16):
        pack.section([(z-1.8,8.7,9,.2),(z-.8,10,10,.2),(z+1.3,10,10,.2),(z+2,8,8,.2)],
                     12, material="M_SafetyPaint" if abs(z)>13 else "M_Gunmetal", offset=(-4,0))
    for y in (-11,11):
        beam(pack, (-3,y,-15),(-3,y,15),1.8,"M_Ceramic")
        pack.box((.5,y,-17),(9,5,3),"M_Grille")
    for z in (-5,0,5):
        pack.box((-12.7,0,z),(1,6,1.25),"M_StarLine")
    pack.section([(17.5,5,5,0),(19,5,5,0)],12,material="M_StarLine",offset=(-4,0))
    for y in (-14,14):
        beam(pack,(1,y,-12),(1,y,11),2,"M_CopperTube")
    return pack


def bay_models(Model):
    # These modules face -X. A wall module can be rotated to either flank.
    fan = Model("SM_ExtractorWall")
    fan.box((0,0,0),(19,173,120),"M_Gunmetal")
    fan.box((-11,0,0),(5,157,107),"M_Grille")
    for y in (-80,80):
        fan.box((-13,y,0),(12,7,117),"M_Ceramic")
    for z in (-55,55):
        fan.box((-14,0,z),(10,164,6),"M_Ceramic")
    for y in (-45,45):
        beam(fan,(-15,y,0),(-21,y,0),38,"M_CopperTube",24)
        beam(fan,(-22,y,0),(-24,y,0),34.5,"M_Grille",24)
        for j in range(9):
            a = j*2*pi/9
            pts=[(-26,y+cos(a+w)*r,sin(a+w)*r) for r,w in [(9,0),(30,.09),(32,.44),(14,.27)]]
            fan.add(pts,[(3,2,1,0)],"M_Ceramic")
        beam(fan,(-25,y,0),(-30,y,0),8,"M_Gunmetal",12)
    for z in (-43,43):
        fan.box((-19,0,z),(4,137,3),"M_SafetyPaint")
    truss = Model("SM_ServiceGantry")
    for z in (-24,24):
        truss.box((0,0,z),(19,205,7),"M_Gunmetal")
    for j in range(5):
        y = -100+j*40
        beam(truss,(0,y,-21),(0,y+20,21),3.4,"M_CopperTube",5)
        beam(truss,(0,y+20,21),(0,y+40,-21),3.4,"M_CopperTube",5)
    truss.box((-8,0,-25),(16,82,7),"M_Ceramic")
    truss.box((-10,0,-29),(14,72,2.8),"M_WorkLight")
    conduit = Model("SM_ReturnManifold")
    for z, radius, mat in ((-16,5,"M_CopperTube"),(0,7,"M_Gunmetal"),(18,4,"M_CopperTube")):
        beam(conduit,(0,-100,z),(0,100,z),radius,mat)
        for y in (-80,0,80):
            beam(conduit,(0,y-2,z),(0,y+2,z),radius+2,"M_Ceramic")
    grate = Model("SM_WalkwayGrate")
    grate.box((0,0,0),(196,104,2),"M_Grille")
    for y in (-50,50):
        grate.box((0,y,1.1),(196,4,2),"M_Gunmetal")
    for x in range(-90,91,12):
        grate.box((x,0,1.5),(6,97,2),"M_Gunmetal")
    for x in (-83,83):
        for y in (-43,43):
            grate.box((x,y,2.8),(14,4,1),"M_SafetyPaint")
    hoist = Model("SM_BayHoist")
    hoist.box((0,0,48),(68,124,19),"M_Gunmetal")
    hoist.box((0,0,59),(78,142,10),"M_SafetyPaint")
    for y in (-53,53):
        hoist.box((0,y,11),(54,9,69),"M_Ceramic")
        beam(hoist,(0,y-7,-4),(0,y+7,-4),26,"M_SafetyPaint",16)
    beam(hoist,(0,-45,-4),(0,45,-4),22,"M_Gunmetal",20)
    for y in range(-42,43,7):
        beam(hoist,(0,y,-4),(0,y+3,-4),23,"M_CopperTube",18)
    for y in (-12,12):
        beam(hoist,(-18,y,-7),(-18,y,-132),1.9,"M_CopperTube")
    hoist.box((-18,0,-137),(17,44,15),"M_SafetyPaint")
    for a,b in zip([(-18,0,-142),(-18,0,-153),(-18,8,-159)],
                   [(-18,0,-153),(-18,8,-159),(-18,15,-152)]):
        beam(hoist,a,b,3.6,"M_Gunmetal")
    cabinet = Model("SM_DockSwitchboard")
    cabinet.box((0,0,0),(21,152,111),"M_Gunmetal")
    cabinet.box((-12,-33,0),(7,73,97),"M_Ceramic")
    cabinet.box((-17,-33,19),(6,49,32),"M_Grille")
    for y in (-47,-34,-21):
        cabinet.box((-21,y,19),(2,7,19),"M_StarLine")
    for z in (-25,-31,-37):
        cabinet.box((-17,-34,z),(3,49,2),"M_Grille")
    for y in (17,42,67):
        cabinet.box((-14,y,0),(10,18,89),"M_CopperTube")
        for z in (-24,0,24):
            cabinet.box((-22,y,z),(9,11,13),"M_Gunmetal")
    return [fan,truss,conduit,grate,hoist,cabinet]


def make_models(Model):
    return [*ore_models(Model), pack_model(Model), *bay_models(Model)]


