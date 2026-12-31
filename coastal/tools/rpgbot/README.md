# RPG Bot helper scripts

Custom scripts written for RPG Bot's Frozen Wasteland work, adapted for Justin's Linux Mint computer.
See [TOOLS-LOCAL-LINUX.md](../../TOOLS-LOCAL-LINUX.md) for installation.
No palette, sprite, map or archive data is included.

## Setup

```bash
cd ~/Projects/frozen-wasteland
source ~/mfw-tools/venv/bin/activate
export FO2_DIR="/path/to/your/Fallout 2"     # replace with Justin's own Fallout 2 folder
export MFW_GECKO_COMPAT=1                   # needed for Gecko with the current standalone patch
mkdir -p ~/mfw-work
cd coastal/tools/rpgbot
```

| Variable | Meaning |
|---|---|
| `FO2_DIR` | Required for game data. Folder containing Justin's `master.dat`, `critter.dat` and, if present, `patch000.dat`. Opened read-only. |
| `MFW_PATCH` | Optional mod archive. Default: `coastal/Game-Data/patch001.dat` in this repository. |
| `FO2_PALETTE` | Optional private copy of `color.pal`. If unset, the library and Blender converters read the palette directly from `FO2_DIR/master.dat`. |
| `GECKO_CLI` | Optional gecko-cli path. Default: `gecko-cli` on PATH, then `~/.local/bin/gecko-cli`. |
| `MFW_GECKO_COMPAT=1` | Give Gecko a temporary preview copy in which the standalone patch's replacement files for original Fallout paths fall back to the original Fallout 2 installation. Does not change the patch or the game files. |
| `MFW_RENDER_DEVICE` | Blender renderer: `CPU` (default), `CUDA` or `OPTIX`. |

The current repository archive (replaced Dec 26, 2026) is a standalone game pack.
Gecko at the pinned commit cannot load its maps directly. Set `MFW_GECKO_COMPAT=1` for that archive.
Leave it unset for an older overlay-style patch such as the original v14.
Compatibility mode is only an approximation for previewing and checking maps: it falls back to original
Fallout art, prototypes and shortened lists, so it does not show every replacement made by the standalone pack.

Write outputs to `~/mfw-work` or another folder outside the repository and outside the original game folder.

## Commands

```bash
python3 mfw.py list --filter maps/
python3 mfw.py extract ../../Game-Data/patch001.dat art/walls/walls.lst ~/mfw-work/walls.lst
python3 mfw.py palette ~/mfw-work/color.pal
export FO2_PALETTE=~/mfw-work/color.pal

python3 mfw.py map aub1
python3 mfw.py sprite art/walls/acavcol1.frm ~/mfw-work/wall.png
python3 mfw.py render aub1 ~/mfw-work/aub1.png
python3 validate_maps.py --map aub1
python3 validate_maps.py --report ~/mfw-work/validation.json

python3 mfw.py extract ../../Game-Data/patch001.dat art/walls/acavcol1.frm ~/mfw-work/sprite.frm
python3 frm-workshop.py inspect ~/mfw-work/sprite.frm
python3 frm-workshop.py validate ~/mfw-work/sprite.frm
python3 frm-workshop.py preview ~/mfw-work/sprite.frm ~/mfw-work/sprite.gif --palette "$FO2_PALETTE"

python3 mfw.py indexes ~/mfw-work/maine-indexes.dat
```

`frm-workshop.py` also has `edit`, `split` and `combine`; run `python3 frm-workshop.py --help`.
The main `mfw.py` and `dat.py` output commands refuse to overwrite files. FRM Workshop and the preview
scripts may overwrite existing files, so always choose new output names.

The `indexes` command copies all 18 startup lists when the patch already contains them.
The existing `coastal/tools/build_startup_indexes.py` builds only missing lists and refuses in that case.
Keep the generated `maine-indexes.dat` local.

## Python library

Run from this directory, or add this directory to `sys.path`.

```python
import os
import dat
from lib import Resources, serialize_map
from settings import patch

r = Resources()                         # master, critter, patch000, then the Maine patch
p = patch()
key = "maps/aub1.map"
m = r.parse_map(dat.read(p, key))
# Edit m["floor"], m["roof"], etc. here. The parser covers the first elevation;
# other elevations are preserved as raw bytes.
dat.write_dat(os.path.expanduser("~/mfw-work/patch001-edited.dat"), p,
              overrides={key: serialize_map(m)}, additions={})
```

`additions` maps a normalized path to `(name stored in the archive, bytes)`, for example
`{"art/walls/new.frm": ("art\\walls\\new.frm", data)}`.
The writer preserves other existing entries. The current standalone archive already contains its own
`color.pal`; a rewritten copy preserves it and prints a warning. Do not commit such copies.

`lib.frm_decode()` reads the first frame. `lib.quantize(rgb, r.pal)` converts RGB images to indices
1–227, skipping 54.

## Blender

```bash
cd ~/Projects/frozen-wasteland/coastal/tools/rpgbot
ARGS=$(python3 -c 'import json,os; print(json.dumps(dict(out=os.path.expanduser("~/mfw-work/render-stand"),action="act_stand",dirs=[0])))')
MFW_RENDER_DEVICE=OPTIX blender -b "$HOME/mfw-work/character.blend" --python-exit-code 1 \
  --python blender/render_action.py -- "$ARGS"
python3 blender/post3d.py ~/mfw-work/render-stand ~/mfw-work/stand.frm --frames 1 --fps 10
python3 blender/preview3d.py ~/mfw-work/stand.frm ~/mfw-work/stand-preview
```

The Blender file must contain a compatible `CivRig` armature. `blender/act_stand.py` is a one-frame
standing action. Preserve approved designs and existing animation.

The previous walk-cycle script contains offset tables taken from original Fallout animation,
so it is not included. The character-building scripts are also not included because they depend on
local models and textures.

## Files

| File | Used for |
|---|---|
| `settings.py` | Environment-based paths and output checks |
| `dat.py` | Read and write Fallout 2 DAT2 archives (standard library only) |
| `lib.py` | Layered resources, palette access, FRM decoding, map parsing |
| `render_lib.py` | Gecko map rendering and contact sheets |
| `mfw.py` | Command-line interface |
| `validate_maps.py` | Gecko analysis, missing-resource and reachability checks |
| `gecko_compat.py` | Optional temporary compatibility copy for Gecko |
| `frm-workshop.py` | Inspect, edit, split, combine, preview and validate FRM files |
| `blender/` | Blender Cycles rendering and conversion of renders to FRM and previews |
| `patches/` | Build changes applied to pinned upstream tools |
| `requirements.txt` | Python package versions used by RPG Bot |
