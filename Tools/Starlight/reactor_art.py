"""Orbital dynamo components. Ring axis is local X. Dimensions in centimetres."""
from math import cos, sin, pi, tau
from random import Random
from maintenance_art import beam

PALETTE = {
    "M_ReactorIron": ((.034,.028,.067),(.004,.002,.009),.45,.65),
    "M_ReactorAlloy": ((.18,.154,.23),(.012,.008,.019),.39,.64),
    "M_Brass": ((.52,.225,.048),(.04,.009,.001),.32,.62),
    "M_Plasma": ((.98,.46,.11),(2.5,.46,.045),.27,.23),
    "M_HotFilament": ((.99,.89,.54),(4.1,2.25,.8),.2,.04),
    "M_Ember": ((.55,.05,.009),(.31,.015,.002),.21,.38),
    "M_Sunstone": ((.92,.31,.018),(.75,.15,.003),.17,.26),
    "M_GoldenFacet": ((.95,.56,.041),(1.37,.58,.024),.25,.37),
    "M_FieldPane": ((.03,.23,.64),(.014,.16,.53),.17,.13),
    "M_FieldEdge": ((.11,.54,.92),(.035,.5,1.42),.2,.24),
    "M_IonWake": ((.1,.5,1.),(.06,1.8,4.6),.21,.1),
}


def point(x,r,a):
    return (x,r*cos(a),r*sin(a))


def arc(mesh, x, depth, inner, outer, start, end, mat, steps):
    vertices, faces = [], []
    for i in range(steps+1):
        a = start + (end-start)*i/steps
        vertices.extend([point(x+d, r, a) for d,r in (
            (-depth/2,inner),(-depth/2,outer),(depth/2,outer),(depth/2,inner))])
        if i:
            base=(i-1)*4
            for j in range(4):
                k=(j+1)%4
                faces.append((base+j,base+j+4,base+k+4,base+k))
    if end-start < tau-.0001:
        faces.extend([(0,1,2,3),tuple(range(steps*4+3,steps*4-1,-1))])
    mesh.add(vertices,faces,mat)


def rotor(Model):
    mesh=Model("SM_DynamoRotor")
    arc(mesh,0,17,203,230,0,tau,"M_ReactorIron",96)
    arc(mesh,0,22,200,204,0,tau,"M_Brass",96)
    arc(mesh,0,20,230,234,0,tau,"M_Brass",96)
    for i in range(12):
        a=tau*i/12
        arc(mesh,-12,10,207,228,a+.023,a+.492,"M_ReactorAlloy",6)
        arc(mesh,-18,3,209,214,a+.043,a+.40,"M_Plasma",6)
        arc(mesh,-18,4,218,225,a+.418,a+.472,"M_HotFilament",2)
        arc(mesh,0,30,234,246,a-.025,a+.025,"M_Brass",2)
        if i%3==0:
            arc(mesh,0,36,195,254,a-.076,a+.076,"M_ReactorIron",4)
            arc(mesh,-21,9,203,247,a-.058,a+.058,"M_Brass",3)
            arc(mesh,-27,5,208,243,a-.012,a+.012,"M_HotFilament",2)
    return mesh


def core(Model):
    mesh=Model("SM_HelioCore")
    # A split, pointed crystal surrounding a white-hot vertical seam.
    for j in range(8):
        a=tau*j/8
        b=a+tau/8
        def facet_point(r,angle,z):
            return (r*cos(angle),r*sin(angle),z)
        bottom=facet_point(5,a,-112)
        left=facet_point(64,a,-18)
        right=facet_point(64,b,-18)
        shoulder=facet_point(57,(a+b)/2,47)
        next_shoulder=facet_point(57,b+pi/8,47)
        top=facet_point(4,a,116)
        mesh.add([bottom,right,left],[(0,1,2)],"M_Ember" if j%2 else "M_Sunstone")
        mesh.add([left,right,shoulder],[(0,1,2)],"M_Sunstone" if j%2 else "M_GoldenFacet")
        mesh.add([shoulder,right,next_shoulder],[(0,1,2)],"M_GoldenFacet" if j%3 else "M_Ember")
        mesh.add([shoulder,next_shoulder,top],[(0,1,2)],"M_Sunstone" if j%3 else "M_GoldenFacet")
        beam(mesh,left,shoulder,1.5,"M_HotFilament",5)
        beam(mesh,shoulder,top,1.25,"M_Plasma",5)
        beam(mesh,bottom,left,1.1,"M_Plasma",5)
    mesh.section([(-111,6,6,0),(0,49,49,0),(116,6,6,0)],8,material="M_HotFilament")
    return mesh


def shield(Model):
    mesh=Model("SM_DynamoField")
    # Two transparent hemispheres with open seams along the latitudes.
    def globe(latitude,longitude):
        return (145*cos(latitude)*cos(longitude),145*cos(latitude)*sin(longitude),145*sin(latitude))
    for row in range(8):
        low=-pi/2+row*pi/8+.013
        high=low+pi/8-.026
        for i in range(14):
            a=tau*(i+.25*(row%2))/14+.007
            b=a+tau/14-.014
            panel=[globe(low,a),globe(low,b),globe(high,b),globe(high,a)]
            mesh.add(panel,[(0,1,2,3)],"M_FieldPane")
            beam(mesh,panel[0],panel[1],.55,"M_FieldEdge",4)
            beam(mesh,panel[1],panel[2],.48,"M_FieldEdge",4)
    return mesh


def lock(Model):
    mesh=Model("SM_DynamoDoor")
    mesh.box((0,0,0),(28,592,193),"M_ReactorIron")
    for side in (-1,1):
        mesh.box((-16,side*149,13),(11,258,126),"M_ReactorAlloy")
        mesh.box((-24,side*193,22),(6,161,67),"M_ReactorIron")
        for i in range(5):
            mesh.box((-29,side*(142+25*i),22),(6,9,48),"M_Brass")
        beam(mesh,(-30,side*28,-69),(-30,side*109,48),7,"M_Brass")
        beam(mesh,(-28,side*114,-57),(-28,side*261,-57),2.7,"M_Plasma")
    arc_start=len(mesh.vertices)
    arc(mesh,-31,12,49,73,.014,pi-.014,"M_Brass",32)
    arc(mesh,-39,6,55,64,.059,pi-.059,"M_Plasma",32)
    # Set the centre of the half-circle at the meeting edge of both shutters.
    mesh.vertices=[(x,y,z-95 if i>=arc_start else z) for i,(x,y,z) in enumerate(mesh.vertices)]
    return mesh


def wave(Model):
    mesh=Model("SM_DynamoWave")
    arc(mesh,0,1.5,98,100,0,tau,"M_HotFilament",96)
    for i in range(12):
        a=tau*i/12
        arc(mesh,0,.8,92,93,a,a+.37,"M_Plasma",6)
    return mesh


def corona(Model):
    mesh=Model("SM_CoronaStreaks")
    rng=Random(1147)
    for i in range(86):
        a=i*2.4
        radius=rng.uniform(46,109)
        x=rng.uniform(-.46,.46)
        start=rng.uniform(.46,.91)*radius
        width=rng.uniform(.16,.86)
        vertices=[point(x*start,start,a),point(x*radius,radius,a+width/radius),
                  point(x*radius,radius,a-width/radius),point(x*radius+width,radius,a)]
        mesh.add(vertices,[(0,1,2),(0,3,1),(0,2,3),(1,3,2)],
                 "M_HotFilament" if i%3 else "M_Plasma")
    return mesh


def stator(Model):
    mesh=Model("SM_Stator")
    arc(mesh,0,36,308,454,0,tau,"M_ReactorIron",128)
    arc(mesh,-20,9,336,342,0,tau,"M_Brass",128)
    arc(mesh,-19,6,451,454,0,tau,"M_Plasma",128)
    for i in range(36):
        a=tau*i/36
        arc(mesh,-26,18,354,442,a+.008,a+.163,"M_ReactorAlloy",4)
        arc(mesh,-38,10,369,433,a+.023,a+.148,"M_ReactorIron",4)
        arc(mesh,-40,15,347,390,a+.076,a+.095,"M_Brass",2)
        if i%3==0:
            arc(mesh,-45,8,413,419,a+.043,a+.129,"M_HotFilament",3)
        for j in range(3):
            b=a+j*.058
            arc(mesh,-23,10,313,327,b,b+.011,"M_Plasma" if j==0 else "M_Brass",1)
    return mesh


def capacitor(Model):
    mesh=Model("SM_Capacitor")
    for z1,z2,r,tint in [(-70,-51,36,"M_ReactorAlloy"),(-51,-43,33,"M_Brass"),
                         (-43,37,22,"M_ReactorIron"),(37,45,33,"M_Brass"),
                         (45,61,32,"M_ReactorAlloy"),(61,69,24,"M_Plasma")]:
        mesh.section([(z1,r,r,0),(z2,r,r,0)],12,material=tint)
    for i in range(8):
        a=tau*i/8
        x,y=26*cos(a),26*sin(a)
        beam(mesh,(x,y,-43),(x,y,37),4,"M_Brass" if i%2 else "M_Plasma",6)
    return mesh


def make_models(Model):
    return [rotor(Model),core(Model),shield(Model),lock(Model),wave(Model),corona(Model),
            stator(Model),capacitor(Model)]
