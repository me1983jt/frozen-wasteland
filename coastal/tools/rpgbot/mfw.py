#!/usr/bin/env python3
"""Command-line access to local DAT, map and sprite helpers."""
import argparse
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import dat
from settings import check_output, patch, need


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    sub = ap.add_subparsers(dest="cmd", required=True)

    s = sub.add_parser("list", help="list files in a DAT archive")
    s.add_argument("archive", nargs="?", default=None)
    s.add_argument("--filter", default="", help="only names containing this text")

    s = sub.add_parser("extract", help="extract one file from a DAT archive")
    s.add_argument("archive")
    s.add_argument("entry")
    s.add_argument("out")

    s = sub.add_parser("sprite", help="save the first frame of an FRM resource as PNG")
    s.add_argument("entry", help="for example art/walls/name.frm")
    s.add_argument("out")
    s.add_argument("--scale", type=int, default=1)

    s = sub.add_parser("map", help="print a summary of a map in the configured patch")
    s.add_argument("name", help="map name, for example aub1")

    s = sub.add_parser("render", help="render a map preview with gecko-cli")
    s.add_argument("name")
    s.add_argument("out")
    s.add_argument("--max-dim", type=int, default=1400)
    s.add_argument("--hex", type=int)
    s.add_argument("--extent", type=int, default=300)

    s = sub.add_parser("indexes", help="copy the 18 startup lists from a patch into a new index-only DAT")
    s.add_argument("out")

    s = sub.add_parser("palette", help="make a private local palette copy outside the repository")
    s.add_argument("out", help="for example ~/mfw-work/color.pal")

    a = ap.parse_args()
    if a.cmd == "palette":
        from settings import REPO, fo2_dir
        out = Path(a.out).expanduser()
        target = out.resolve()
        f = fo2_dir()
        for protected in (f, REPO):
            if target == protected or protected in target.parents:
                raise SystemExit("save the palette outside the repository and the original Fallout 2 folder")
        if out.exists() or out.is_symlink():
            raise SystemExit(f"output already exists: {out}")
        data = dat.read(f / "master.dat", "color.pal")
        with open(out, "xb") as fh:
            fh.write(data)
        print(f"wrote {out}")
        return 0
    if a.cmd == "list":
        for e in dat.read_dat_entries(need(Path(a.archive).expanduser()) if a.archive else need(patch())):
            if a.filter.lower() in e[1]:
                print(e[1])
    elif a.cmd == "extract":
        archive = Path(a.archive).expanduser()
        entry = a.entry.replace("\\", "/").lower()
        if entry == "color.pal" or entry.endswith("/color.pal"):
            raise SystemExit("use the palette command to make a local palette copy outside the repository")
        out = check_output(a.out, (archive,))
        data = dat.read(archive, entry)
        with open(out, "xb") as f:
            f.write(data)
        print(f"wrote {out}")
    elif a.cmd in ("sprite", "map"):
        from lib import Resources, serialize_map
        r = Resources()
        if a.cmd == "sprite":
            b = r.get(a.entry)
            if b is None:
                raise SystemExit(f"not found: {a.entry}")
            out = check_output(a.out)
            im, _ = r.frm_img(b, max(1, a.scale))
            im.save(out)
            print(f"wrote {out}")
        else:
            p = need(patch())
            key = f"maps/{a.name.lower().removesuffix('.map')}.map"
            b = dat.read(p, key)
            m = r.parse_map(b)
            print(f"{key}: start hex {m['start_hex']}, {len(m['objs'])} objects on first elevation")
            print("round trip:", "OK" if serialize_map(m) == b else "MISMATCH")
            if serialize_map(m) != b:
                return 1
    elif a.cmd == "render":
        from render_lib import render
        render(a.name.lower().removesuffix(".map"), a.out, hx=a.hex, ext=a.extent, maxdim=a.max_dim)
        print(f"wrote {a.out}")
    elif a.cmd == "indexes":
        sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
        import build_startup_indexes as bsi
        p = need(patch())
        indexes = bsi.read_indexes(p, bsi.INDEX_PATHS)
        missing = set(bsi.INDEX_PATHS) - indexes.keys()
        if missing:
            raise SystemExit("patch is missing startup lists; use coastal/tools/build_startup_indexes.py: "
                             + ", ".join(sorted(missing)))
        out = check_output(a.out, (p,))
        with open(out, "xb") as f:
            f.write(bsi.encode_indexes(indexes))
        if bsi.read_indexes(out, bsi.INDEX_PATHS) != indexes:
            out.unlink()
            raise SystemExit("index verification failed")
        print(f"wrote {out}: {len(indexes)} startup lists verified")
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError, KeyError, RuntimeError) as e:
        print(f"error: {e}", file=sys.stderr)
        sys.exit(1)
