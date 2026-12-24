"""Build the Southern Coast public-space update from a pre-update Coastal DAT."""
import argparse
from collections import deque
from pathlib import Path
import re
import struct

from audit_district_objects import NAMES, parse
from improve_district_surfaces import pack, read, root

COAST = NAMES[:18]
GROWING_DISTRICTS = {
    'y1vill', 'y3rtext', 'y4cape', 'y5out', 'k2town', 'k3rtext',
    'p3west', 'p4east', 'bid1', 'bid2', 'wells1', 'og1', 'oob2',
}
# Working pole and water point styles observed in Redding. The Den's
# street-edge fences and Modoc's rows inform the layout of the new parcels.
LAMP = (0x20000F8, 0x2000079, -1610579936, 5, 32768)
WELL = (0x20001C2, 0x20001CC, 32768, 0, 0)
BENCH = (0x2000643, 0x2000650, -1610579968, 0, 0)
FENCE = tuple((0x3000000 + pid, 0x3000000 + art, -1610579968, 0, 0)
              for pid, art in ((801, 334), (805, 338), (804, 337), (803, 336)))
CROPS = tuple((0x2000000 + pid, 0x2000000 + pid + 1, 536903696, 0, 0)
              for pid in (369, 370, 371))


def neighbors(tile):
    x = tile % 200
    offsets = (-201, -1, 200, 1, -199, -200) if x % 2 else (-1, 199, 200, 201, 1, -200)
    return (tile + offset for offset in offsets)


def distance(a, b):
    ay, ax = divmod(a, 200)
    by, bx = divmod(b, 200)
    return max(abs(ax - bx), abs(ay - by))


def reachable(seed, blocked):
    if seed in blocked:
        return set()
    seen = {seed}
    pending = deque([seed])
    while pending:
        for tile in neighbors(pending.popleft()):
            if (200 <= tile < 39800 and 0 < tile % 200 < 199
                    and tile not in seen and tile not in blocked):
                pending.append(tile)
                seen.add(tile)
    return seen


def square(tile):
    y, x = divmod(tile, 200)
    return y // 2 * 100 + x // 2


def record(object_id, tile, spec):
    pid, art, flags, radius, intensity = spec
    return (object_id, tile, 0, 0, 0, 0, 0, 0, art, flags, 0,
            pid, -1, radius, intensity, 0, -1, -1, 0, 0, 0, 0)


def detail(name, data, work, evening):
    header, objects = parse(data)
    offset = 236 + 4 * (header[3] + header[7])
    assert header[5] == 12
    floors = struct.unpack_from('>10000I', data, offset)
    occupied = {row[1] for row in objects}
    if any(row[0] >= 1_100_000 for row in objects):
        raise ValueError(f'{name}: public-space pass already applied')
    transitions = {row[1] for row in objects if len(row) == 26}
    protected = transitions | {work, evening, header[0]}
    # Keep two hexes around arrivals, exits and the existing activity points.
    clearance = {p + dy * 200 + dx for p in protected
                 for dy in range(-2, 3) for dx in range(-2, 3)}
    blocked = {r[1] for r in objects if r[11] >> 24 in (1, 2, 3) and not r[9] & 0x10}
    before = reachable(header[0], blocked)
    additions = []

    def floor(tile):
        value = floors[square(tile)]
        return (value & 4095) if value >> 16 & 4095 <= 1 else -1

    def free(tile):
        return (8 <= tile // 200 < 192 and 8 <= tile % 200 < 192
                and tile in before and tile not in occupied and tile not in clearance
                and floor(tile) == 2289)

    def near_road(tile):
        return any(floor(tile + dy * 200 + dx) == 18
                   for dy in range(-3, 4) for dx in range(-3, 4))

    def place(tile, spec):
        occupied.add(tile)
        additions.append(record(1_100_000 + len(additions), tile, spec))

    candidates = [p for p in before if free(p)]
    # Two lamp posts on opposite sides of the public area, set back from the
    # road tiles. Seat and water point are reachable from the road.
    public_points = []
    for anchor, spec, separation in ((work, LAMP, 0), (evening, LAMP, 10),
                                     (work, BENCH, 4), (evening, WELL, 5)):
        search = sorted(candidates, key=lambda p: (distance(anchor, p), p))
        location = next(p for p in search if free(p) and near_road(p)
                        and all(distance(p, q) >= separation for q in public_points))
        place(location, spec)
        public_points.append(location)

    # A fenced lot with an open approach. Production and residential
    # districts get two planting rows. Docks and beach fronts get service lots.
    growing = name in GROWING_DISTRICTS
    for start in sorted(candidates, key=lambda p: (distance(evening, p), p)):
        if start % 200 >= 185 or start // 200 >= 185:
            continue
        fence = [start + x for x in range(8)]
        plants = [start + 200 * y + x for y in (2, 4) for x in (1, 3, 5, 7)] if growing else []
        yard = [start + 200 * y + x for y in range(6) for x in range(8)]
        if (not all(free(tile) for tile in yard) or
                any(distance(start, p) < 7 for p in public_points)):
            continue
        if not before - set(fence) <= reachable(header[0], blocked | set(fence)):
            continue
        for i, tile in enumerate(fence):
            place(tile, FENCE[i % len(FENCE)])
        for i, tile in enumerate(plants):
            place(tile, CROPS[i % len(CROPS)])
        break
    else:
        raise ValueError(f'{name}: no clear parcel for fencing')

    solid = {r[1] for r in additions if not r[9] & 0x10}
    if not before - solid <= reachable(header[0], blocked | solid):
        raise ValueError(f'{name}: new scenery cuts off a reachable area')

    count_offset = offset + 40000 + 20
    result = (data[:count_offset] + struct.pack('>2i', *([len(objects) + len(additions)] * 2))
              + data[count_offset + 8:-8]
              + b''.join(struct.pack('>22i', *row) for row in additions) + data[-8:])
    assert parse(result) == (header, objects + additions)
    print(f'{name}: 2 lights, 1 bench, 1 well, 8 fence panels, {len(plants)} crops')
    return result


def main():
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument('output', type=Path)
    args.add_argument('--source', type=Path, required=True)
    options = args.parse_args()
    files = read(options.source.read_bytes())
    registry = files['data\\maps.txt'].decode('latin1')
    ids = {name.strip().lower(): int(map_id) for map_id, name in re.findall(
        r'^\[Map (\d+)\].*?^map_name\s*=\s*([^\r\n;]+)', registry, re.M | re.S)}
    life = (root / 'engine/src/maine/town-life.h').read_text()
    activities = {int(i): (int(work), int(evening)) for i, work, evening in re.findall(
        r'^    \{(\d+), (\d+), (\d+), "', life, re.M)}
    for name in COAST:
        key = f'maps\\{name}.map'
        files[key] = detail(name, files[key], *activities[ids[name]])
    archive = pack(files)
    assert read(archive) == files
    options.output.write_bytes(archive)


if __name__ == '__main__':
    main()
