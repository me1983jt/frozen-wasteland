"""Make a temporary, preview-only copy of the standalone Maine archive for Gecko."""
import atexit
import struct
import sys
import tempfile
from pathlib import Path

import dat

_cache = {}


def compatible_copy(archive, game):
    key = (str(Path(archive).resolve()), str(Path(game).resolve()))
    if key in _cache:
        return _cache[key]
    original = {}
    for name in ("master.dat", "critter.dat", "patch000.dat"):
        f = Path(game) / name
        if f.is_file():
            for k, e in dat.index(f).items():
                original[k] = (f, e)

    retained = []
    omitted = 0
    with open(archive, "rb") as src:
        selected = []
        for e in dat.read_dat_entries(archive):
            k = e[1]
            keep = True
            if k in original and not k.startswith(("maps/", "scripts/", "text/", "data/")):
                keep = False
                if k.endswith(".lst"):
                    old = dat.get_entry_bytes(*original[k]).splitlines()
                    new = dat.get_entry_bytes(archive, e).splitlines()
                    keep = len(new) >= len(old)
            if k == "color.pal" or k.endswith("/color.pal"):
                keep = False
            if keep:
                selected.append(e)
            else:
                omitted += 1

        tmp = tempfile.TemporaryDirectory(prefix="mfw-gecko-")
        atexit.register(tmp.cleanup)
        out = Path(tmp.name) / "preview.dat"
        with open(out, "wb") as dst:
            tree = []
            for name, k, comp, size, packed, off in selected:
                src.seek(off)
                data = src.read(packed)
                tree.append((name, comp, size, packed, dst.tell()))
                dst.write(data)
            directory = bytearray(struct.pack("<I", len(tree)))
            for name, comp, size, packed, off in tree:
                nb = name.encode("latin1")
                directory += struct.pack("<I", len(nb)) + nb + struct.pack("<BIII", comp, size, packed, off)
            dst.write(directory)
            dst.write(struct.pack("<II", len(directory), dst.tell() + 8))
    print(f"Gecko compatibility mode: temporary preview copy omits {omitted} entries "
          "and uses original Fallout 2 files for those paths.", file=sys.stderr)
    _cache[key] = out
    return out
