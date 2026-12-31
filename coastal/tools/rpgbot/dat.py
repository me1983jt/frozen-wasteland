"""Fallout 2 DAT2 archive reader and writer. Adapted from RPG Bot's custom map library."""
import os
import sys
import struct
import zlib
from pathlib import Path

from settings import check_output


def read_dat_entries(path):
    """Return tuples: (original name, normalized name, compressed flag, raw size, stored size, offset)."""
    with open(path, "rb") as f:
        f.seek(-8, os.SEEK_END)
        ts, fs = struct.unpack("<II", f.read(8))
        f.seek(fs - ts - 8)
        n = struct.unpack("<I", f.read(4))[0]
        raw = f.read(ts - 4)
    out = []
    p = 0
    for _ in range(n):
        nl = struct.unpack_from("<I", raw, p)[0]; p += 4
        name = raw[p:p+nl].decode("latin1"); p += nl
        comp, orig, pack, off = struct.unpack_from("<BIII", raw, p); p += 13
        out.append((name, name.replace("\\", "/").lower(), comp, orig, pack, off))
    return out


def get_entry_bytes(path, e):
    _, _, comp, orig, pack, off = e
    with open(path, "rb") as f:
        f.seek(off); d = f.read(pack)
    return zlib.decompress(d) if comp == 1 else d


def index(path):
    return {e[1]: e for e in read_dat_entries(path)}


def read(path, name):
    key = name.replace("\\", "/").lower()
    return get_entry_bytes(path, index(path)[key])


def _payload(raw):
    z = zlib.compress(raw, 6)
    return (1, len(raw), len(z), z) if len(z) < len(raw) else (0, len(raw), len(raw), raw)


def write_dat(out_path, src_path, overrides=None, additions=None):
    """Write a NEW DAT2 archive from src_path.

    overrides: {normalized path: bytes} replacing existing entries.
    additions: {normalized path: (name stored in archive, bytes)} adding new entries.
    Existing entries are preserved. Adding a new color.pal or overriding one is refused.
    The output can therefore contain proprietary data: keep it out of Git commits.
    """
    overrides = {k.replace("\\", "/").lower(): v for k, v in (overrides or {}).items()}
    additions = {k.replace("\\", "/").lower(): v for k, v in (additions or {}).items()}
    out_path = check_output(out_path, (src_path,))
    entries = read_dat_entries(src_path)
    by_name = {e[1] for e in entries}
    for k in list(overrides) + list(additions):
        if k == "color.pal" or k.endswith("/color.pal"):
            raise ValueError("writing color.pal into a patch is not allowed")
    if any(k == "color.pal" or k.endswith("/color.pal") for k in by_name):
        print("warning: source archive contains color.pal; it is preserved in the local output. Do not commit this output.", file=sys.stderr)
    unknown = set(overrides) - by_name
    if unknown:
        raise KeyError(f"cannot override missing entries: {sorted(unknown)}")
    clash = set(additions) & by_name
    if clash:
        raise KeyError(f"cannot add existing entries (use overrides): {sorted(clash)}")

    items = []
    for name, norm, comp, orig, pack, off in entries:
        items.append((name, norm, (comp, orig, pack, off), False))
    for norm, (name, raw) in sorted(additions.items()):
        items.append((name, norm, raw, True))

    new_entries = []
    try:
        with open(src_path, "rb") as sf, open(out_path, "xb") as df:
            for name, norm, info, new in items:
                if new:
                    c, orig, pk, payload = _payload(info)
                elif norm in overrides:
                    c, orig, pk, payload = _payload(overrides[norm])
                else:
                    c, orig, pk, off = info
                    sf.seek(off)
                    payload = sf.read(pk)
                pos = df.tell()
                df.write(payload)
                new_entries.append((name, c, orig, pk, pos))
            new_entries.sort(key=lambda x: x[0].lower())
            tree = bytearray(struct.pack("<I", len(new_entries)))
            for name, c, orig, pk, pos in new_entries:
                nb = name.encode("latin1")
                tree += struct.pack("<I", len(nb)) + nb + struct.pack("<BIII", c, orig, pk, pos)
            df.write(tree)
            df.write(struct.pack("<II", len(tree), df.tell() + 8))
    except FileExistsError:
        raise
    except Exception:
        if Path(out_path).exists():
            os.unlink(out_path)
        raise
    return len(new_entries), Path(out_path).stat().st_size
