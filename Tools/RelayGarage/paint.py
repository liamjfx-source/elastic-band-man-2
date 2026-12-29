"""Relay Garage. Permanent personal colours for the two assigned cars."""
from math import tau,cos,sin

# Bodywork, signal and inlay. All three are readable by shape as well.
STYLES=(('lagoon','mint','ivory'),('plum','ice','rose'),('gold','sun','navy'))


def door(m,side,index,ink,signal):
    # Thin relief in the door skin, clear of the stock rotors and handles.
    def p(x,z):return (x,side*(.962-.085*(x+.19)**2),z)
    def stroke(line,r,c):
        for a,b in zip(line,line[1:]):m.tube(p(*a),p(*b),r,c,7)
    if index==1:
        for j in range(2):
            stroke([(-.52+.082*k,-.228-.056*j+.025*sin(.84*k)) for k in range(12)],
                   .012,ink if j==0 else signal)
    elif index==2:
        points=((-.49,-.248),(-.264,-.199),(-.126,-.264),(.103,-.184),(.34,-.253))
        stroke(points,.009,ink)
        for k,(x,z) in enumerate(points):
            a,b,c=p(x,z)
            m.tube((a,b-.011,c),(a,b+.011,c),.031 if k%2 else .022,signal,8)
    else:
        stroke([(-.08+.128*cos(k*tau/20),-.24+.109*sin(k*tau/20)) for k in range(11)],.015,ink)
        for i in range(3):
            half=.44-.076*i
            stroke([(-.08-half,-.252-.038*i),(-.08+half,-.252-.038*i)],.01,signal if i==1 else ink)


def make(f,cockpit):
    models={}
    for air,model in ((False,'Swift'),(True,'Skylark')):
        for index,(coat,signal,ink) in enumerate(STYLES,1):
            open_car=cockpit.body(f,air,(coat,signal))
            for side in (-1,1):door(open_car,side,index,ink,signal)
            # Bright roof fillet visible from the current chase camera.
            path=[(x,.048,h+.013) for x,w,z,h,a in cockpit.GLAZING[2:6]]
            cockpit.line(open_car,path,.012,signal)
            for i in range(index):
                y=(i-.5*(index-1))*.127
                open_car.box((-1.804,y,.227),(.19,.058,.021),ink)
            parked=f.Mesh()
            parked.paste(open_car)
            canopy=cockpit.canopy(f)
            canopy.colours=['canopy' if air else 'tint']*len(canopy.colours)
            parked.paste(canopy)
            models[model+'Park'+str(index)]=parked
            models[model+'Open'+str(index)]=open_car
    return models
