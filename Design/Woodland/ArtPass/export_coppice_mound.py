"""Versioned, triangulated original knoll geometry for native Unreal intake."""
import argparse
import math
from pathlib import Path

ROWS = 21
COLS = 27


def height(x,y):
    # Smooth tapered edges, with an off-centre crown and a lower lobe.
    edge=max(0.0,1.0-x*x)**2 * max(0.0,1.0-y*y)**2
    lumps=.73+.15*math.cos(4.4*x+2.2*y)+.12*math.sin(5.2*y-1.6*x)
    return edge*lumps


def records():
    # OBJ uses Y-up for common interchange. Sample normalisation in Unreal
    # depends on an upright import; the intake checklist verifies orientation.
    lines=["# EBM V2 original source art, CoppiceMound v1","o CoppiceMound","s 1"]
    for j in range(ROWS):
        y=2*j/(ROWS-1)-1
        for i in range(COLS):
            x=2*i/(COLS-1)-1
            lines.append(f"v {x*550:.6f} {height(x,y)*140:.6f} {-y*350:.6f}")
    for j in range(ROWS):
        for i in range(COLS):
            lines.append(f"vt {i/(COLS-1):.6f} {j/(ROWS-1):.6f}")
    for j in range(ROWS-1):
        for i in range(COLS-1):
            a=j*COLS+i+1
            b,c,d=a+1,a+COLS,a+COLS+1
            for f in ((a,b,d),(a,d,c)):
                lines.append("f "+" ".join(f"{v}/{v}" for v in f))
    return lines


def export(path):
    if path.suffix.lower()!=".obj":
        raise ValueError("Expected a new .obj file")
    with path.open("x",encoding="utf-8",newline="\n") as out:
        out.write("\n".join(records())+"\n")


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("destination",type=Path)
    export(p.parse_args().destination)
