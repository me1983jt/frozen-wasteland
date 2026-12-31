"""Render maps with gecko-cli and build contact sheets."""
import subprocess

from PIL import Image

from settings import gecko, gecko_data, check_output


def render(mp, out, dat=None, hx=None, ext=None, maxdim=1400, extra=()):
    out = check_output(out)
    name = "maps/" + mp + ".map"
    cmd = [gecko(), "map", "render", "--map", name, "--out", str(out), "--max-dim", str(maxdim)]
    if hx is not None:
        cmd += ["--crop-hex", str(hx), "--crop-extent", str(ext)]
    cmd += list(extra) + gecko_data(dat)
    p = subprocess.run(cmd, capture_output=True, text=True)
    if p.returncode:
        raise RuntimeError((p.stderr or p.stdout)[-1000:] or f"gecko-cli exited with {p.returncode}")
    with Image.open(out) as im:
        return im.convert("RGB")


def sheet(ims, cols, cell, out):
    out = check_output(out)
    w, h = cell
    rows = (len(ims) + cols - 1) // cols
    s = Image.new("RGB", (w * cols, h * rows), (20, 20, 20))
    for i, src in enumerate(ims):
        im = src.copy()
        im.thumbnail((w, h))
        s.paste(im, ((i % cols) * w, (i // cols) * h))
    s.save(out)
    return out
