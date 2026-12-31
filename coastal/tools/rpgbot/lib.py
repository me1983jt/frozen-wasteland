"""Read layered Maine game resources, decode FRM sprites, and parse maps.

Adapted from RPG Bot's v2/v14 map libraries. Palette data is read at runtime from
Justin's own Fallout 2 installation and is never bundled.
"""
import struct
import zlib
from pathlib import Path

import numpy as np
from PIL import Image

import dat
from dat import read_dat_entries, get_entry_bytes, write_dat
from settings import fo2_dir, patch, path_env, need, check_output


class Resources:
    def __init__(self, game_dir=None, mod_patch=None):
        f = Path(game_dir) if game_dir else fo2_dir()
        p = Path(mod_patch) if mod_patch else patch()
        self.master = f / "master.dat"
        files = [self.master]
        if (f / "critter.dat").is_file():
            files.append(f / "critter.dat")
        if (f / "patch000.dat").is_file():
            files.append(f / "patch000.dat")
        files.append(p)
        self.layers = {}
        self.sources = []
        for file in files:
            entries = dat.index(need(file))
            self.sources.append((file, entries))
            for key, e in entries.items():
                self.layers[key] = (file, e)
        self._protos = None
        self._pal = None

    def get(self, path):
        hit = self.layers.get(path.replace("\\", "/").lower())
        if hit is None:
            return None
        return get_entry_bytes(hit[0], hit[1])

    def lst(self, path):
        b = self.get(path)
        if b is None:
            raise KeyError(path)
        return [l.strip().lower().replace(".frm", "") for l in b.decode("latin1").splitlines()]

    def palette_bytes(self):
        explicit = path_env("FO2_PALETTE")
        raw = need(explicit).read_bytes() if explicit else dat.read(self.master, "color.pal")
        if len(raw) < 768:
            raise ValueError("palette file too short")
        return raw[:768]

    @property
    def pal(self):
        if self._pal is None:
            raw = np.frombuffer(self.palette_bytes(), dtype=np.uint8).reshape(256, 3).astype(np.int32)
            self._pal = np.minimum(255, raw * 4)
        return self._pal

    def frm_img(self, b, scale=1):
        fr = frm_decode(b)
        rgb = self.pal[fr["pix"]].astype(np.uint8)
        alpha = np.where(fr["pix"] == 0, 0, 255).astype(np.uint8)
        im = Image.fromarray(np.dstack([rgb, alpha]), "RGBA")
        if scale != 1:
            im = im.resize((im.width * scale, im.height * scale), Image.NEAREST)
        return im, fr

    @property
    def protos(self):
        if self._protos is None:
            # The PID stored inside each prototype record identifies it. The current
            # standalone Maine patch contains replacement prototypes whose filenames
            # do not always correspond to their internal PIDs.
            groups = {0: "items", 2: "scenery"}
            protos = {}
            for ot, kind in groups.items():
                prefix = f"proto/{kind}/"
                listing = self.get(prefix + kind + ".lst")
                if listing is not None:
                    for idx, fn in enumerate(listing.decode("latin1").splitlines(), 1):
                        pb = self.get(prefix + fn.strip().lower())
                        if pb is not None and len(pb) >= 36:
                            protos[(ot, idx)] = struct.unpack_from(">i", pb, 32)[0]
            for file, entries in self.sources:
                with open(file, "rb") as stream:
                    for k, (_, _, comp, _, packed, off) in entries.items():
                        if k.startswith(("proto/items/", "proto/scenery/")) and k.endswith(".pro"):
                            stream.seek(off)
                            pb = stream.read(packed)
                            if comp == 1:
                                pb = zlib.decompress(pb)
                            if len(pb) >= 36:
                                pid = struct.unpack_from(">I", pb, 0)[0]
                                ot = pid >> 24
                                if ot in groups:
                                    protos[(ot, pid & 0xffffff)] = struct.unpack_from(">i", pb, 32)[0]
            self._protos = protos
        return self._protos

    def parse_map(self, b):
        protos = self.protos

        def parse_scripts(b, off):
            for _ in range(5):
                cnt = struct.unpack_from(">i", b, off)[0]
                off += 4
                if cnt <= 0:
                    continue
                for _ in range((cnt + 15) // 16):
                    for _ in range(16):
                        pid = struct.unpack_from(">i", b, off)[0]
                        t = (pid >> 24) & 0xff
                        off += 72 if t == 1 else (68 if t == 2 else 64)
                    off += 8
            return off

        def read_object(b, off):
            start = off
            h = struct.unpack_from(">22i", b, off)
            off += 88
            pid = h[11]
            ot = (pid >> 24) & 0xff
            num = pid & 0xffffff
            inv = h[18]
            if ot == 0:
                st = protos.get((0, num), -1)
                off += 8 if st == 3 else (4 if st in (4, 5, 6) else 0)
            elif ot == 1:
                off += 40
            elif ot == 2:
                st = protos.get((2, num), 5)
                off += 4 if st == 0 else (8 if st in (1, 3, 4) else (12 if st == 2 else 0))
            elif ot == 5 and 16 <= num <= 23:
                off += 16
            for _ in range(inv):
                off += 4
                _, off = read_object(b, off)
            if off > len(b):
                raise ValueError("map object runs past end of file")
            return {"hex": h[1], "flags": h[9] & 0xffffffff, "fid": h[8], "rot": h[7],
                    "pid": pid, "ot": ot, "num": num, "raw": bytearray(b[start:off])}, off

        nl = struct.unpack_from(">i", b, 32)[0]
        fl = struct.unpack_from(">i", b, 40)[0]
        ng = struct.unpack_from(">i", b, 48)[0]
        ne = sum(1 for bit in (2, 4, 8) if (fl & bit) == 0)
        tile_off = 236 + ng * 4 + nl * 4
        roof = [0] * 10000
        floor = [0] * 10000
        for i in range(10000):
            roof[i], floor[i] = struct.unpack_from(">HH", b, tile_off + i * 4)
        sc_start = tile_off + ne * 40000
        sc_end = parse_scripts(b, sc_start)
        tot, e0 = struct.unpack_from(">2i", b, sc_end)
        off = sc_end + 8
        objs = []
        for _ in range(e0):
            o, off = read_object(b, off)
            objs.append(o)
        return {
            "header": bytearray(b[:tile_off]), "roof": roof, "floor": floor,
            "other_elev_tiles": b[tile_off + 40000:sc_start],
            "scripts_raw": b[sc_start:sc_end], "objs": objs, "tail_raw": b[off:],
            "other_obj_count": tot - e0, "start_hex": struct.unpack_from(">i", b, 20)[0],
        }


def serialize_map(m):
    out = bytearray(m["header"])
    tb = bytearray(40000)
    for i in range(10000):
        struct.pack_into(">HH", tb, i * 4, m["roof"][i], m["floor"][i])
    out += tb
    out += m["other_elev_tiles"]
    out += m["scripts_raw"]
    e0 = len(m["objs"])
    tot = e0 + m["other_obj_count"]
    out += struct.pack(">2i", tot, e0)
    for o in m["objs"]:
        out += o["raw"]
    out += m["tail_raw"]
    return bytes(out)


def frm_decode(b):
    """Decode the first frame of an FRM. Use frm_codec.py for every frame and direction."""
    sx = struct.unpack_from(">h", b, 10)[0]
    sy = struct.unpack_from(">h", b, 22)[0]
    w, h, size, ox, oy = struct.unpack_from(">HHIhh", b, 62)
    pix = np.frombuffer(b, dtype=np.uint8, count=w * h, offset=74).reshape(h, w).copy()
    return dict(w=w, h=h, ox=ox, oy=oy, sx=sx, sy=sy, pix=pix)


def quantize(rgb, pal):
    """Map RGB to static palette indices 1..227 (0 = transparent, 54 avoided)."""
    static = np.array([i for i in range(1, 228) if i != 54])
    pal = np.asarray(pal, dtype=np.float64)[static]
    flat = np.asarray(rgb).reshape(-1, 3).astype(np.float64)
    out = np.empty(len(flat), np.uint8)
    for i in range(0, len(flat), 4096):
        d = ((flat[i:i + 4096, None, :] - pal[None, :, :]) ** 2).sum(axis=2)
        out[i:i + 4096] = static[d.argmin(axis=1)]
    return out.reshape(np.asarray(rgb).shape[:2])
