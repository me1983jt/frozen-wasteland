#!/usr/bin/env python3
"""frm-workshop.py - standalone Fallout 1/2 FRM workshop CLI (Frame Animator / FRM Workshop style).

Subcommands: inspect, edit, split, combine, preview, validate.
Pure standard library except 'preview' (uses Pillow for GIF output).
Palette files (color.pal) are only READ for preview rendering and are never written into outputs.
"""
import argparse, json, os, re, struct, sys

DIRS = ["NE", "E", "SE", "SW", "W", "NW"]
HEADER = 62
FORBIDDEN = {54} | set(range(228, 256))
SHADOW_INDEX = 1  # used by some pipelines for contact shadows (informational)


class FrmError(Exception):
    pass


class Frame:
    __slots__ = ("w", "h", "ox", "oy", "pixels", "size_field")

    def __init__(self, w, h, ox, oy, pixels, size_field=None):
        self.w, self.h, self.ox, self.oy, self.pixels = w, h, ox, oy, pixels
        self.size_field = w * h if size_field is None else size_field

    def pack(self):
        return struct.pack(">HHIhh", self.w, self.h, self.size_field, self.ox, self.oy) + self.pixels


class Frm:
    def __init__(self):
        self.version = 4
        self.fps = 0
        self.action_frame = 0
        self.fpd = 1
        self.shift_x = [0] * 6
        self.shift_y = [0] * 6
        self.dir_offsets = [0] * 6
        self.data_size = 0
        self.dirs = [[] for _ in range(6)]  # list of Frame per direction (shared lists if offsets alias)
        self.present = [False] * 6
        self.trailing = 0
        self.path = ""

    @property
    def n_dirs(self):
        return sum(1 for p in self.present if p)


def ext_direction(path):
    m = re.search(r"\.fr([0-5])$", os.path.basename(path), re.I)
    return int(m.group(1)) if m else None


def parse(path):
    with open(path, "rb") as f:
        b = f.read()
    fr = Frm()
    fr.path = path
    if len(b) < HEADER:
        raise FrmError(f"{path}: shorter than the 62-byte FRM header ({len(b)} bytes)")
    fr.version, fr.fps, fr.action_frame, fr.fpd = struct.unpack(">IHHH", b[:10])
    fr.shift_x = list(struct.unpack(">6h", b[10:22]))
    fr.shift_y = list(struct.unpack(">6h", b[22:34]))
    fr.dir_offsets = list(struct.unpack(">6I", b[34:58]))
    fr.data_size = struct.unpack(">I", b[58:62])[0]
    if fr.fpd < 1:
        raise FrmError(f"{path}: frames per direction is 0")
    single = ext_direction(path)
    ndirs = 1 if single is not None else 6
    cache = {}
    for d in range(ndirs):
        off = fr.dir_offsets[d]
        if off in cache:
            fr.dirs[d] = cache[off]
            fr.present[d] = True
            continue
        p = HEADER + off
        frames = []
        for i in range(fr.fpd):
            if p + 12 > len(b):
                raise FrmError(f"{path}: truncated frame header at direction {d} frame {i}")
            w, h, size, ox, oy = struct.unpack(">HHIhh", b[p:p + 12])
            if w * h != size:
                raise FrmError(f"{path}: direction {d} frame {i}: size {size} != {w}x{h}")
            if p + 12 + size > len(b):
                raise FrmError(f"{path}: truncated pixels at direction {d} frame {i}")
            frames.append(Frame(w, h, ox, oy, b[p + 12:p + 12 + size], size))
            p += 12 + size
        fr.dirs[d] = frames
        fr.present[d] = True
        cache[off] = frames
        fr.trailing = max(fr.trailing, 0)
    end = len(b) - HEADER
    fr.trailing = end - fr.data_size
    if single is not None:
        # normalise: the facing stored in a .FRn goes into slot n for editing/preview purposes
        fr.dirs[single] = fr.dirs[0]
        fr.present = [i == single for i in range(6)]
        if single != 0:
            fr.dirs[0] = []
    fr._single = single
    return fr


def dir_blob(frames):
    return b"".join(fr.pack() for fr in frames)


def pack_frm(fr, single_slot=None):
    out_dirs = []
    if single_slot is None:
        blobs = []
        offsets = [0] * 6
        seen = {}
        run = 0
        chunks = []
        for d in range(6):
            key = id(fr.dirs[d])
            if key in seen:
                offsets[d] = seen[key]
                continue
            blob = dir_blob(fr.dirs[d])
            seen[key] = run
            offsets[d] = run
            chunks.append(blob)
            run += len(blob)
        sx, sy = fr.shift_x, fr.shift_y
    else:
        blob = dir_blob(fr.dirs[single_slot])
        chunks = [blob]
        offsets = [0] * 6
        run = len(blob)
        sx, sy = fr.shift_x, fr.shift_y
    head = struct.pack(">IHHH", fr.version, fr.fps, fr.action_frame, fr.fpd)
    head += struct.pack(">6h", *sx) + struct.pack(">6h", *sy)
    head += struct.pack(">6I", *offsets) + struct.pack(">I", run)
    return head + b"".join(chunks)


def palette_audit(fr):
    counts = {}
    for d in range(6):
        if not fr.present[d]:
            continue
        for f in fr.dirs[d]:
            for px in f.pixels:
                counts[px] = counts.get(px, 0) + 1
    bad = {i: c for i, c in counts.items() if i in FORBIDDEN}
    return counts, bad


def frame_positions(fr, d):
    """Cumulative per-frame offsets (Fallout adds each frame's offset to the running position)."""
    x = y = 0
    out = []
    for f in fr.dirs[d]:
        x += f.ox
        y += f.oy
        out.append((x, y))
    return out


def summary(fr):
    counts, bad = palette_audit(fr)
    info = {
        "file": os.path.basename(fr.path),
        "kind": "split .FR%d" % fr._single if fr._single is not None else "combined .FRM",
        "version": fr.version, "fps": fr.fps, "action_frame": fr.action_frame,
        "frames_per_direction": fr.fpd, "directions_present": fr.n_dirs,
        "shift_x": fr.shift_x if fr._single is None else [fr.shift_x[0]],
        "shift_y": fr.shift_y if fr._single is None else [fr.shift_y[0]],
        "direction_offsets": fr.dir_offsets, "data_size": fr.data_size,
        "directions": {},
        "palette": {
            "distinct_indices": len(counts),
            "transparent_pixels": counts.get(0, 0),
            "shadow_index1_pixels": counts.get(SHADOW_INDEX, 0),
            "forbidden": {str(k): v for k, v in sorted(bad.items())},
        },
    }
    for d in range(6):
        if not fr.present[d]:
            continue
        pos = frame_positions(fr, d)
        info["directions"][DIRS[d]] = [
            {"frame": i, "w": f.w, "h": f.h, "offset_x": f.ox, "offset_y": f.oy,
             "cumulative_x": pos[i][0], "cumulative_y": pos[i][1]}
            for i, f in enumerate(fr.dirs[d])]
    return info


def cmd_inspect(a):
    fr = parse(a.file)
    info = summary(fr)
    if a.json:
        print(json.dumps(info, indent=2))
        return 0
    print(f"{info['file']}  ({info['kind']})")
    print(f"  version {fr.version}  fps {fr.fps}  action frame {fr.action_frame}  frames/dir {fr.fpd}  directions {fr.n_dirs}")
    for d in range(6):
        if fr.present[d]:
            print(f"  {DIRS[d]}: shift ({fr.shift_x[d] if fr._single is None else fr.shift_x[0]}, {fr.shift_y[d] if fr._single is None else fr.shift_y[0]})  data offset {fr.dir_offsets[d] if fr._single is None else 0}")
            for e in info["directions"][DIRS[d]]:
                print(f"     f{e['frame']:<2} {e['w']}x{e['h']}  offset ({e['offset_x']}, {e['offset_y']})  cumulative ({e['cumulative_x']}, {e['cumulative_y']})")
    p = info["palette"]
    print(f"  palette: {p['distinct_indices']} distinct indices, {p['transparent_pixels']} transparent px, {p['shadow_index1_pixels']} shadow(index 1) px")
    if p["forbidden"]:
        print("  WARNING forbidden palette indices (54, 228-255): " + ", ".join(f"{k}x{v}" for k, v in p["forbidden"].items()))
    else:
        print("  palette: no forbidden indices (54, 228-255)")
    return 0


def _parse_triple(s, n):
    parts = s.split(":")
    if len(parts) != n:
        raise argparse.ArgumentTypeError(f"expected {n} colon-separated numbers, got {s!r}")
    return [int(x) for x in parts]


def cmd_edit(a):
    fr = parse(a.infile)
    single = fr._single
    changes = []
    if a.fps is not None:
        if not 0 <= a.fps <= 65535:
            raise FrmError("fps out of range 0-65535")
        changes.append(f"fps {fr.fps} -> {a.fps}")
        fr.fps = a.fps
    if a.action_frame is not None:
        if not 0 <= a.action_frame < fr.fpd:
            raise FrmError(f"action frame must be 0..{fr.fpd - 1}")
        changes.append(f"action frame {fr.action_frame} -> {a.action_frame}")
        fr.action_frame = a.action_frame
    for s in a.shift_x or []:
        d, x = _parse_triple(s, 2)
        if single is not None:
            fr.shift_x = [x] * 6
        else:
            if not 0 <= d <= 5:
                raise FrmError("direction must be 0..5")
            fr.shift_x[d] = x
        changes.append(f"shift x dir {d} = {x}")
    for s in a.shift_y or []:
        d, y = _parse_triple(s, 2)
        if single is not None:
            fr.shift_y = [y] * 6
        else:
            if not 0 <= d <= 5:
                raise FrmError("direction must be 0..5")
            fr.shift_y[d] = y
        changes.append(f"shift y dir {d} = {y}")
    for s in a.frame_offset or []:
        d, fi, ox, oy = _parse_triple(s, 4)
        if single is not None:
            d = single
        if not 0 <= d <= 5 or not fr.present[d]:
            raise FrmError(f"direction {d} not present")
        if not 0 <= fi < len(fr.dirs[d]):
            raise FrmError(f"frame {fi} out of range")
        f = fr.dirs[d][fi]
        # copy-on-write if this direction list is shared with another direction
        if single is None and sum(1 for k in range(6) if fr.dirs[k] is fr.dirs[d]) > 1:
            fr.dirs[d] = [Frame(g.w, g.h, g.ox, g.oy, g.pixels, g.size_field) for g in fr.dirs[d]]
            f = fr.dirs[d][fi]
        changes.append(f"dir {d} frame {fi} offset ({f.ox}, {f.oy}) -> ({ox}, {oy})")
        f.ox, f.oy = ox, oy
    for s in a.nudge or []:
        d, fi, dx, dy = _parse_triple(s, 4)
        if single is not None:
            d = single
        targets = range(len(fr.dirs[d])) if fi < 0 else [fi]
        for t in targets:
            f = fr.dirs[d][t]
            f.ox += dx
            f.oy += dy
        changes.append(f"dir {d} frame {'all' if fi < 0 else fi} nudged by ({dx}, {dy})")
    for s in a.move_frame or []:
        d, src, dst = _parse_triple(s, 3)
        if single is not None:
            d = single
        lst = fr.dirs[d]
        if not (0 <= src < len(lst) and 0 <= dst < len(lst)):
            raise FrmError("move-frame index out of range")
        lst.insert(dst, lst.pop(src))
        changes.append(f"dir {d} moved frame {src} -> {dst}")
    if os.path.abspath(a.infile) == os.path.abspath(a.outfile):
        raise FrmError("refusing to overwrite the input file; choose a different output path")
    data = pack_frm(fr, single_slot=single)
    with open(a.outfile, "wb") as f:
        f.write(data)
    print(f"wrote {a.outfile} ({len(data)} bytes)")
    for c in changes:
        print("  " + c)
    if not changes:
        print("  (no changes requested; copied)")
    return 0


def base_prefix(path):
    b = os.path.basename(path)
    return re.sub(r"\.fr[m0-5]$", "", b, flags=re.I)


def cmd_split(a):
    fr = parse(a.file)
    if fr._single is not None:
        raise FrmError("input is already a split .FRn file")
    os.makedirs(a.out_dir, exist_ok=True)
    stem = base_prefix(a.file)
    for d in range(6):
        sub = Frm()
        sub.version, sub.fps, sub.action_frame, sub.fpd = fr.version, fr.fps, fr.action_frame, fr.fpd
        sub.shift_x = [fr.shift_x[d]] * 6
        sub.shift_y = [fr.shift_y[d]] * 6
        sub.dirs = [fr.dirs[d]] + [[] for _ in range(5)]
        data = pack_frm(sub, single_slot=0)
        out = os.path.join(a.out_dir, f"{stem}.FR{d}")
        with open(out, "wb") as f:
            f.write(data)
        print(f"wrote {out} ({len(data)} bytes)")
    return 0


def cmd_combine(a):
    prefix = a.base_prefix
    folder = os.path.dirname(prefix) or "."
    stem = os.path.basename(prefix)
    parts = []
    for d in range(6):
        cand = None
        for ext in (f".FR{d}", f".fr{d}"):
            p = os.path.join(folder, stem + ext)
            if os.path.exists(p):
                cand = p
                break
        if not cand:
            raise FrmError(f"missing {stem}.FR{d} in {folder}")
        parts.append(parse(cand))
    first = parts[0]
    for d, p in enumerate(parts):
        if (p.fpd, p.fps, p.action_frame, p.version) != (first.fpd, first.fps, first.action_frame, first.version):
            print(f"WARNING: .FR{d} header differs from .FR0 (frames/fps/action/version)", file=sys.stderr)
    out = Frm()
    out.version, out.fps, out.action_frame, out.fpd = first.version, first.fps, first.action_frame, first.fpd
    out.shift_x = [p.shift_x[0] for p in parts]
    out.shift_y = [p.shift_y[0] for p in parts]
    out.dirs = [p.dirs[p._single if p._single is not None else 0] for p in parts]
    data = pack_frm(out)
    with open(a.outfile, "wb") as f:
        f.write(data)
    print(f"wrote {a.outfile} ({len(data)} bytes)")
    return 0


def load_palette(path):
    with open(path, "rb") as f:
        b = f.read()
    if len(b) < 768:
        raise FrmError("palette file too short")
    return [tuple(min(255, v * 4) for v in b[i * 3:i * 3 + 3]) for i in range(256)]


def find_palette(explicit):
    if explicit:
        return explicit
    p = os.environ.get("FO2_PALETTE")
    if p:
        return os.path.expanduser(p)
    raise FrmError("no palette found; pass --palette path/to/color.pal or set FO2_PALETTE (read-only)")


def render_direction_frames(fr, d, pal, bg):
    from PIL import Image
    frames = fr.dirs[d]
    pos = frame_positions(fr, d)
    sx = fr.shift_x[d] if fr._single is None else fr.shift_x[0]
    sy = fr.shift_y[d] if fr._single is None else fr.shift_y[0]
    # bounding box across the animation
    left = top = 10 ** 6
    right = bottom = -10 ** 6
    for f, (cx, cy) in zip(frames, pos):
        x0 = cx + sx - f.w // 2
        y0 = cy + sy - f.h + 1
        left, top = min(left, x0), min(top, y0)
        right, bottom = max(right, x0 + f.w), max(bottom, y0 + f.h)
    if not frames:
        return [], (0, 0), (0, 0)
    W, H = right - left, bottom - top
    imgs = []
    for f, (cx, cy) in zip(frames, pos):
        img = Image.new("RGBA", (W, H), bg)
        px = img.load()
        x0 = cx + sx - f.w // 2 - left
        y0 = cy + sy - f.h + 1 - top
        for yy in range(f.h):
            for xx in range(f.w):
                v = f.pixels[yy * f.w + xx]
                if v == 0:
                    continue
                c = pal[v]
                px[x0 + xx, y0 + yy] = (c[0], c[1], c[2], 255)
        imgs.append(img)
    anchor = (-left, -top)  # where the hex centre / ground anchor is inside the tile
    return imgs, (W, H), anchor


def cmd_preview(a):
    from PIL import Image, ImageDraw
    fr = parse(a.file)
    pal = load_palette(find_palette(a.palette))
    scale = max(1, a.scale)
    bg = (95, 90, 80, 255)
    tiles = []
    for d in range(6):
        if fr.present[d]:
            tiles.append((d,) + render_direction_frames(fr, d, pal, bg))
    if not tiles:
        raise FrmError("no directions to preview")
    n = max(fr.fpd, max(len(fr.dirs[d]) for d, *_ in tiles))
    tw = max(t[2][0] for t in tiles) + 8
    th = max(t[2][1] for t in tiles) + 14
    cols = len(tiles) if not a.grid else 3
    rows = 1 if not a.grid else (len(tiles) + 2) // 3
    out_frames = []
    for i in range(n):
        sheet = Image.new("RGBA", (tw * cols * scale, th * rows * scale), (30, 28, 26, 255))
        for k, (d, imgs, (W, H), anchor) in enumerate(tiles):
            if not imgs:
                continue
            tile = Image.new("RGBA", (tw, th), bg)
            img = imgs[i % len(imgs)]
            ox = (tw - W) // 2
            oy = (th - 14 - H) // 2
            tile.paste(img, (ox, oy), img)
            if a.anchor:
                dr = ImageDraw.Draw(tile)
                ax, ay = ox + anchor[0], oy + anchor[1]
                dr.line([(ax - 3, ay), (ax + 3, ay)], fill=(255, 60, 60, 255))
                dr.line([(ax, ay - 3), (ax, ay + 3)], fill=(255, 60, 60, 255))
            ImageDraw.Draw(tile).text((2, th - 12), f"{DIRS[d]} f{i % len(imgs)}", fill=(230, 220, 196, 255))
            tile = tile.resize((tw * scale, th * scale), Image.NEAREST)
            sheet.paste(tile, ((k % cols) * tw * scale, (k // cols) * th * scale))
        out_frames.append(sheet.convert("P", palette=Image.ADAPTIVE, colors=255))
    fps = a.fps or fr.fps or 10
    dur = max(20, int(round(1000 / max(1, fps))))
    out_frames[0].save(a.out, save_all=True, append_images=out_frames[1:], duration=dur, loop=0, disposal=2)
    print(f"wrote {a.out}: {len(out_frames)} frames, {len(tiles)} directions, {fps} fps, scale {scale}x")
    return 0


def validate_file(path):
    errors, warns = [], []
    try:
        fr = parse(path)
    except FrmError as e:
        return [str(e)], []
    raw = open(path, "rb").read()
    if fr.version != 4:
        warns.append(f"version {fr.version} (Fallout 2 expects 4)")
    if fr.trailing != 0:
        (errors if fr.trailing < 0 else warns).append(f"data size field {fr.data_size} vs {len(raw) - HEADER} bytes of frame data")
    if fr.fps > 60:
        warns.append(f"unusual fps {fr.fps}")
    if fr.action_frame >= fr.fpd:
        warns.append(f"action frame {fr.action_frame} >= frames per direction {fr.fpd}")
    for d in range(6):
        if not fr.present[d]:
            if fr._single is None:
                errors.append(f"direction {DIRS[d]} missing")
            continue
        if len(fr.dirs[d]) != fr.fpd:
            errors.append(f"direction {DIRS[d]} has {len(fr.dirs[d])} frames, header says {fr.fpd}")
        for i, f in enumerate(fr.dirs[d]):
            if f.w == 0 or f.h == 0:
                warns.append(f"{DIRS[d]} frame {i} is empty ({f.w}x{f.h})")
            if f.w > 2048 or f.h > 2048:
                errors.append(f"{DIRS[d]} frame {i} absurd size {f.w}x{f.h}")
    if fr._single is None:
        for d in range(6):
            if fr.dir_offsets[d] > fr.data_size:
                errors.append(f"direction offset {d} beyond data")
    counts, bad = palette_audit(fr)
    if bad:
        errors.append("forbidden palette indices: " + ", ".join(f"{k} ({v} px)" for k, v in sorted(bad.items())))
    # re-pack check: structural round trip
    try:
        if fr._single is None:
            again = pack_frm(fr)
        else:
            again = pack_frm(fr, single_slot=fr._single)
        if again != raw:
            warns.append("re-packed bytes differ from the file (non-standard layout, e.g. shared/aliased directions or padding)")
    except Exception as e:  # noqa
        errors.append(f"re-pack failed: {e}")
    return errors, warns


def cmd_validate(a):
    rc = 0
    for p in a.files:
        errors, warns = validate_file(p)
        status = "FAIL" if errors else ("WARN" if warns else "OK")
        if errors:
            rc = 1
        print(f"{status}  {p}")
        for e in errors:
            print("   error: " + e)
        for w in warns:
            print("   warn:  " + w)
    return rc


def main(argv=None):
    ap = argparse.ArgumentParser(prog="frm-workshop.py", description="Fallout 2 FRM workshop CLI (Frame Animator / FRM Workshop style).")
    sp = ap.add_subparsers(dest="cmd", required=True)
    s = sp.add_parser("inspect", help="show header, shifts, per-frame sizes/offsets, palette audit")
    s.add_argument("file")
    s.add_argument("--json", action="store_true")
    s.set_defaults(fn=cmd_inspect)

    s = sp.add_parser("edit", help="non-destructive timing/offset edits written to a new file")
    s.add_argument("infile")
    s.add_argument("outfile")
    s.add_argument("--fps", type=int)
    s.add_argument("--action-frame", type=int)
    s.add_argument("--shift-x", action="append", metavar="D:X", help="set direction shift X (repeatable)")
    s.add_argument("--shift-y", action="append", metavar="D:Y")
    s.add_argument("--frame-offset", action="append", metavar="D:F:OX:OY", help="set a frame's X/Y offset")
    s.add_argument("--nudge", action="append", metavar="D:F:DX:DY", help="nudge a frame offset (F=-1 for all frames)")
    s.add_argument("--move-frame", action="append", metavar="D:FROM:TO", help="reorder: move frame FROM to position TO")
    s.set_defaults(fn=cmd_edit)

    s = sp.add_parser("split", help="combined .FRM -> .FR0-.FR5")
    s.add_argument("file")
    s.add_argument("out_dir")
    s.set_defaults(fn=cmd_split)

    s = sp.add_parser("combine", help=".FR0-.FR5 -> combined .FRM")
    s.add_argument("base_prefix", help="e.g. out/MFCIVLBB (without extension)")
    s.add_argument("outfile")
    s.set_defaults(fn=cmd_combine)

    s = sp.add_parser("preview", help="animated GIF of all directions")
    s.add_argument("file")
    s.add_argument("out")
    s.add_argument("--fps", type=int)
    s.add_argument("--scale", type=int, default=2)
    s.add_argument("--palette", help="color.pal path (read-only)")
    s.add_argument("--anchor", action="store_true", help="draw ground-anchor crosshair")
    s.add_argument("--grid", action="store_true", help="3x2 layout instead of one row")
    s.set_defaults(fn=cmd_preview)

    s = sp.add_parser("validate", help="strict binary + palette + offset verification")
    s.add_argument("files", nargs="+")
    s.set_defaults(fn=cmd_validate)

    a = ap.parse_args(argv)
    try:
        return a.fn(a)
    except (FrmError, argparse.ArgumentTypeError) as e:
        print("error: " + str(e), file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
