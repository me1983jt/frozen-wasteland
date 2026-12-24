#!/usr/bin/env python3
"""Build the Dec 21 clean-install patch002.dat from local game data."""
import argparse
import hashlib
import struct
from pathlib import Path


ENTRY = struct.Struct("<BIII")
UINT = struct.Struct("<I")
PAIR = struct.Struct("<II")
PATCH001_SHA256 = "a536169b5b564eb0b874f14bdb3161ee26975fb7871b370daf04614ca3201eed"
DRESSED_PATCH001_SHA256 = "5b478bef9ae59b3784274592f844c1e8b2b587a83768c544a57be2684608cd67"
ART_PATCH_SHA256 = "f525b80cead824c646690e3e3c4da094a832cb13bd4913ad892b5c0776621308"
PATCH000_SHA256 = "16122a47d9fa1fb2f490d1fb38bb1b7eb8ca8edcf2c06a2c9d78beed812ff564"


def index(data):
    end = len(data) - PAIR.size
    tree_size, total_size = PAIR.unpack_from(data, end)
    pos = end - tree_size
    if pos < 0 or total_size != len(data) or tree_size < UINT.size:
        raise ValueError("Invalid DAT footer")
    count, = UINT.unpack_from(data, pos)
    pos += UINT.size
    records = {}
    for _ in range(count):
        name_size, = UINT.unpack_from(data, pos)
        pos += UINT.size
        name = data[pos:pos + name_size]
        pos += name_size
        flag, raw, packed, offset = ENTRY.unpack_from(data, pos)
        pos += ENTRY.size
        key = name.lower().replace(b"/", b"\\")
        if key in records or not name or flag > 1 or offset + packed > end - tree_size:
            raise ValueError(f"Invalid DAT entry: {name!r}")
        records[key] = (name, flag, raw, data[offset:offset + packed])
    if pos != end:
        raise ValueError("Invalid DAT index size")
    return records


def assemble(records):
    payload = bytearray()
    tree = bytearray(UINT.pack(len(records)))
    for key in sorted(records):
        name, flag, raw, packed = records[key]
        tree.extend(UINT.pack(len(name)))
        tree.extend(name)
        tree.extend(ENTRY.pack(flag, raw, len(packed), len(payload)))
        payload.extend(packed)
    return bytes(payload + tree + PAIR.pack(len(tree), len(payload) + len(tree) + PAIR.size))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game_data", type=Path)
    parser.add_argument("art_patch", type=Path, nargs="?", help="Entrance Fit only: patch002.dat from the art ZIP")
    parser.add_argument("output", type=Path, help="new file named patch002.dat")
    args = parser.parse_args()
    if args.output.name != "patch002.dat":
        parser.error("Output must be named patch002.dat.")
    patch0 = (args.game_data / "patch000.dat").read_bytes()
    patch1 = (args.game_data / "patch001.dat").read_bytes()
    if hashlib.sha256(patch0).hexdigest() != PATCH000_SHA256:
        parser.error("patch000.dat does not match the audited installation.")
    patch1_hash = hashlib.sha256(patch1).hexdigest()
    art = {}
    if patch1_hash == PATCH001_SHA256:
        if args.art_patch is None:
            parser.error("Entrance Fit requires patch002.dat from the Dec 21 32-bit inventory ZIP.")
        art_patch = args.art_patch.read_bytes()
        if hashlib.sha256(art_patch).hexdigest() != ART_PATCH_SHA256:
            parser.error("Use patch002.dat from the Dec 21 32-bit inventory ZIP.")
        art = index(art_patch)
    elif patch1_hash == DRESSED_PATCH001_SHA256:
        if args.art_patch is not None:
            parser.error("The dressed-town checkpoint does not use an Entrance Fit art patch.")
    else:
        parser.error("patch001.dat does not match an audited installation.")
    original, maine = map(index, [patch0, patch1])
    migrated = {key: value for key, value in original.items() if key not in maine and key not in art}
    combined = {**migrated, **art}
    result = assemble(combined)
    assert index(result) == combined
    assert {**maine, **combined} == {**original, **maine, **art}
    with args.output.open("xb") as output:
        output.write(result)
    print(f"Preserved {len(migrated)} legacy entries in the consolidated overlay.")
    print(f"SHA-256 {hashlib.sha256(result).hexdigest()}")


if __name__ == "__main__":
    main()
