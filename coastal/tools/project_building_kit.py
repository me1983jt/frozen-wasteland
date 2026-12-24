"""Project original kit floor/roof squares using CE squareTileToScreenXY deltas.
Object anchors and collision are deliberately not exported as native hexes.
"""
import argparse
import json

def project(kit, origin):
    ox, oy = origin
    w,h = kit["size"]
    if not (0 <= ox <= 100-w and 0 <= oy <= 100-h):
        raise ValueError("Kit outside native square grid")
    def square(cell):
        x,y = cell
        if not (0 <= x < w and 0 <= y < h):
            raise ValueError("Invalid local square")
        gx,gy = ox+x,oy+y
        return {"square":gy*100+gx,"xy":[gx,gy],
                "screen_delta":[-48*x+32*y,12*x+24*y]}
    return {"schema":1,"kit":kit["id"],"origin":origin,
            "floor":[square(c) for c in kit["floor"]],
            "roof":[square(c) for c in kit["roof"]],
            "native_object_export":False}

def self_test():
    k={"id":"test","size":[2,2],"floor":[[0,0],[1,0],[0,1]],"roof":[]}
    p=project(k,[57,37])
    assert [c["square"] for c in p["floor"]]==[3757,3758,3857]
    assert [c["screen_delta"] for c in p["floor"]]==[[0,0],[-48,12],[32,24]]
    try:
        project(k,[99,99])
    except ValueError:
        pass
    else:
        raise AssertionError("Out of bounds accepted")

if __name__=="__main__":
    self_test()
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("kit")
    p.add_argument("x",type=int)
    p.add_argument("y",type=int)
    p.add_argument("--output",required=True)
    a=p.parse_args()
    with open(a.kit,encoding="utf-8") as f:
        result=project(json.load(f),[a.x,a.y])
    with open(a.output,"w",encoding="utf-8") as f:
        json.dump(result,f,indent=2)
