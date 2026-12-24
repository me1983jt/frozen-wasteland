"""Original town kit layout planner; neutral square coordinates, not a MAP exporter."""
import json
import argparse

KITS = {
    "house": (6, 5), "store": (9, 6), "clinic": (8, 6),
    "town_hall": (10, 7), "workshop": (9, 7), "barn": (10, 8),
    "warehouse": (12, 8),
}

def plan():
    roads = {(x,y) for x in range(100) for y in range(48,52)}
    roads |= {(x,y) for x in range(48,52) for y in range(100)}
    occupied = set(roads)
    buildings = []
    for kind,x,y,side in [
        ("town_hall",34,40,"south"), ("store",55,41,"south"),
        ("clinic",34,53,"north"), ("workshop",55,53,"north"),
        ("house",20,42,"south"), ("house",70,42,"south"),
        ("house",20,53,"north"), ("barn",70,53,"north"),
        ("warehouse",83,39,"south")]:
        w,h = KITS[kind]
        cells = {(a,b) for a in range(x,x+w) for b in range(y,y+h)}
        if any(not (0<=a<100 and 0<=b<100) for a,b in cells) or cells & occupied:
            raise ValueError("Invalid building placement: "+kind)
        door = (x+w//2, y+h-1 if side=="south" else y)
        step = 1 if side=="south" else -1
        path = []
        p = (door[0],door[1]+step)
        while p not in roads:
            if p in occupied or p in cells or not 0<=p[1]<100:
                raise ValueError("Blocked entrance: "+kind)
            path.append(p)
            p = (p[0],p[1]+step)
        occupied |= cells | set(path)
        buildings.append(dict(kit=kind, origin=[x,y], size=[w,h], door=door, path=path))
    return dict(schema=1, size=[100,100], buildings=buildings,
                roads=sorted(roads), exits=[[49,0],[49,99],[0,49],[99,49]])

if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output",required=True)
    args=parser.parse_args()
    with open(args.output,"w",encoding="utf-8") as f:
        json.dump(plan(),f,indent=2)
