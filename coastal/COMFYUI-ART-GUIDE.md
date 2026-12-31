# ComfyUI art guide — Linux Mint, for Justin's local AI

Written Dec 31, 2026. For Linux Mint 27 x86_64, 64 GB RAM, Intel integrated graphics and an NVIDIA RTX 3050.
Keep ComfyUI, its Python environment, models and master images outside the game repository.

## 1. Check the GPU first

```bash
nvidia-smi --query-gpu=name,memory.total --format=csv
```

Choose the row matching the reported VRAM. Reported totals are usually slightly below the advertised size.

| RTX 3050 VRAM | Start with | ControlNet | Run mode |
|---|---|---|---|
| 4 GB | SD 1.5 at 512×512 or 512×768 | SD 1.5 Canny/Lineart | Batch 1. Start without memory flags. Try SDXL only for single tests. |
| 6 GB | SD 1.5 for quick work; SDXL at 768×768–1024×1024 with offloading | Matching SD 1.5 or SDXL Canny | Batch 1, tiled VAE decoding for SDXL. |
| 8 GB | SDXL base at 1024×1024 | SDXL Canny | Batch 1 or 2. Still stop Ollama use of the GPU before rendering. |

SDXL weights alone are a 6.94 GB file (SD 1.5 FP16 is 2.13 GB). ComfyUI can stream weights from
the 64 GB of system RAM, so SDXL can run on smaller cards, but slowly. The above are practical starting
points, not measured limits on Justin's machine.

## Rules

- Check before installing. Do not reinstall or upgrade a working installation.
- Unload Ollama models before image generation, and close ComfyUI before using Ollama, so they do not compete for VRAM.
- Model downloads can be several gigabytes. Use Wi-Fi where possible and download only the chosen models.
- Never modify original Fallout 2 data (`master.dat`, `critter.dat`, `patch000.dat`). Never commit `.dat` files, `color.pal`, or extracted Fallout data.
- Do not push to GitHub without Justin's OK.
- Use local nodes and models only. ComfyUI also offers paid cloud "Partner nodes"; do not use them.

## 2. Check existing ComfyUI

```bash
ss -ltnp | grep -E ':8188\b' || true
pgrep -af 'ComfyUI|main.py.*8188' || true
ls -d ~/ComfyUI ~/mfw-tools/ComfyUI ~/Projects/ComfyUI 2>/dev/null
flatpak list 2>/dev/null | grep -i comfy || true
docker ps -a 2>/dev/null | grep -i comfy || true
python3 --version
```

The default manual-install address is `http://127.0.0.1:8188`.
If an existing installation works, use its folder and environment and skip to section 4.
If it is already installed but broken, check its PyTorch build (section 3) before changing anything.

## 3. Install ComfyUI if missing

Official instructions: [ComfyUI installation](https://github.com/Comfy-Org/ComfyUI/blob/master/docs/installation.md).
ComfyUI recommends Python 3.12–3.14; Python 3.13 is very well supported. Some custom nodes still work best on 3.12.

```bash
# Install only the packages that are missing
sudo apt install git curl python3-venv python3-pip
mkdir -p ~/mfw-tools
cd ~/mfw-tools
git clone https://github.com/Comfy-Org/ComfyUI.git
cd ComfyUI
python3 -m venv venv
source venv/bin/activate
python -m pip install torch torchvision torchaudio --extra-index-url https://download.pytorch.org/whl/cu135
python -m pip install -r requirements.txt
```

The CUDA package command above is the one in ComfyUI's current installation document.
If it has changed, use the current official command. The current ComfyUI release requires a recent
CUDA build of PyTorch (cu130 or newer) on NVIDIA 20-series and newer cards.
Do not install a separate CUDA toolkit, and do not remove the existing NVIDIA driver.
If PyTorch reports a driver error, stop and report it.

Verify the NVIDIA card is used (not the Intel GPU):

```bash
cd ~/mfw-tools/ComfyUI
source venv/bin/activate
python -c 'import torch; print(torch.__version__, torch.version.cuda, torch.cuda.is_available()); print(torch.cuda.get_device_name(0) if torch.cuda.is_available() else "no CUDA")'
```

Start ComfyUI, unloading any Ollama model first (`ollama ps`, then `ollama stop MODEL`):

```bash
cd ~/mfw-tools/ComfyUI
source venv/bin/activate
python main.py --listen 127.0.0.1 --port 8188
```

Open `http://127.0.0.1:8188`. Check the terminal for the NVIDIA device, or run `nvidia-smi` during a render.

### Memory settings by VRAM

Current ComfyUI uses dynamic VRAM management automatically, including on 4 GB cards.
Its own troubleshooting notes say to start without extra command-line flags.

- **4 GB:** start normally at batch size 1. Use SD 1.5 and `VAE Decode (Tiled)`. If memory runs out, reduce image size first.
- **6 GB:** start normally. For SDXL, use batch size 1 and tiled VAE decoding.
- **8 GB:** start normally with SDXL. Use tiled decoding if upscaling or full sheets run out of memory.

Older advice commonly adds `--lowvram`. In current ComfyUI, `--lowvram` does nothing when dynamic VRAM
is enabled. On an older ComfyUI without dynamic VRAM, add `--lowvram` for 4–6 GB cards.
`--novram` exists for cases where low-VRAM mode is still not enough, and is much slower.
`--reserve-vram 0.5` leaves extra VRAM for the desktop if Cinnamon stutters.
Check the flags of the installed version with `python main.py --help`.

ComfyUI-Manager is optional: `python -m pip install -r manager_requirements.txt`, then start with
`--enable-manager`. This guide uses built-in nodes.

## 4. Download models

Create folders and a download helper. It refuses to overwrite an existing model.

```bash
cd ~/mfw-tools/ComfyUI
mkdir -p models/checkpoints models/controlnet models/background_removal models/upscale_models

get_model() {
  url="$1"; dest="$2"
  if [ -s "$dest" ]; then echo "Already present: $dest"; return 0; fi
  curl -fL --retry 3 -C - -o "$dest.part" "$url" && mv "$dest.part" "$dest"
}
```

Choose **one** starting checkpoint.

**4 GB, or fallback on any tier — Stable Diffusion 1.5**

```bash
get_model https://huggingface.co/Comfy-Org/stable-diffusion-1.5/resolve/main/v1-5-pruned-emaonly-fp16.safetensors models/checkpoints/v1-5-pruned-emaonly-fp16.safetensors
get_model https://huggingface.co/comfyanonymous/ControlNet-v1-1_fp16_safetensors/resolve/main/control_v11p_sd15_canny_fp16.safetensors models/controlnet/control_v11p_sd15_canny_fp16.safetensors
```

**6 GB and 8 GB — Stable Diffusion XL base 1.0** (8 GB recommended; 6 GB can start with SD 1.5 and add SDXL later)

```bash
get_model https://huggingface.co/stabilityai/stable-diffusion-xl-base-1.0/resolve/main/sd_xl_base_1.0.safetensors models/checkpoints/sd_xl_base_1.0.safetensors
get_model https://huggingface.co/diffusers/controlnet-canny-sdxl-1.0/resolve/main/diffusion_pytorch_model.fp16.safetensors models/controlnet/controlnet-canny-sdxl-1.0.fp16.safetensors
```

**All tiers — background removal and upscaling**

```bash
get_model https://huggingface.co/Comfy-Org/BiRefNet/resolve/main/background_removal/birefnet.safetensors models/background_removal/birefnet.safetensors
get_model https://huggingface.co/Comfy-Org/Real-ESRGAN/resolve/main/RealESRGAN_x4plus.safetensors models/upscale_models/RealESRGAN_x4plus.safetensors
```

Refresh the browser (or press **R** in ComfyUI) to show new model files.

| Model | Source and license | Notes |
|---|---|---|
| SDXL base 1.0 | [stabilityai/stable-diffusion-xl-base-1.0](https://huggingface.co/stabilityai/stable-diffusion-xl-base-1.0), CreativeML Open RAIL++-M | Best default for detailed painted textures. No refiner needed. 6.94 GB. |
| SD 1.5 | [Comfy-Org/stable-diffusion-1.5](https://huggingface.co/Comfy-Org/stable-diffusion-1.5), CreativeML OpenRAIL-M | 2.13 GB FP16. Older and less consistent; good for 4 GB and fast tests. |
| SDXL Canny ControlNet | [diffusers/controlnet-canny-sdxl-1.0](https://huggingface.co/diffusers/controlnet-canny-sdxl-1.0), Open RAIL++ | 2.50 GB. Match to SDXL only. |
| SD 1.5 Canny ControlNet | [FP16 repack](https://huggingface.co/comfyanonymous/ControlNet-v1-1_fp16_safetensors) of [lllyasviel/ControlNet-v1-1](https://huggingface.co/lllyasviel/ControlNet-v1-1), OpenRAIL | 0.72 GB. The same repack has `control_v11p_sd15_lineart_fp16.safetensors`. |
| BiRefNet | [Comfy-Org/BiRefNet](https://huggingface.co/Comfy-Org/BiRefNet), MIT | Built-in background removal, 0.44 GB. |
| Real-ESRGAN x4plus | [Comfy-Org/Real-ESRGAN](https://huggingface.co/Comfy-Org/Real-ESRGAN), BSD-3-Clause | 4× upscaler for photos and general images. |

Open RAIL licenses allow use subject to their restrictions; read the model page before publishing or
selling assets. Do not add random community checkpoints without checking their license.
SDXL and SD 1.5 do not produce transparent images by themselves; transparency comes from the cleanup step.

### Useful built-in nodes

- **Load Background Removal Model** (`birefnet.safetensors`) → **Remove Background**. This outputs a foreground mask. Connect that mask to **Invert Mask**, then connect the inverted mask and the original image to **Join Image with Alpha** → **Save Image**. See [ComfyUI's BiRefNet v1 workflow](https://docs.comfy.org/tutorials/utility/remove-background-birefnet). Use the v1 workflow for this model file. If an older ComfyUI lacks these nodes, report that before updating it.
- **Invert Mask** is needed because **Join Image with Alpha** interprets its mask as transparency.
- **Grow Mask** with a negative value shrinks the mask slightly; use only if an edge halo remains.
- **Load Upscale Model** → **Upscale Image (using Model)** with Real-ESRGAN. Upscaling is optional; generate at native model resolution and downscale for game sprites. On 4 GB, upscale as a separate job.
- **Detect Edges (Canny)**, **Load ControlNet Model**, **Apply ControlNet** preserve shapes.
- Save approved workflows with the workflow menu so settings can be reused.

## 5. Art standard

- Realistic, hand-painted, detailed 32-bit RGBA art.
- Fallout 2-style isometric camera: approximately 2:1 dimetric, with ground edges running about 2 pixels across for every 1 pixel down. Parallel verticals, no strong perspective.
- Scale objects relative to the Fallout 2 player sprite, about **63–70 px tall**.
- Maine winter, post-apocalyptic: snow, ice, weathered wood, granite, brick, rusted metal, spruce and pine. Worn and lived-in.
- Original designs only. Do not copy Fallout characters, logos, factions, architecture or assets.
- No cartoon, anime or flat vector style.
- No text, letters, numbers, signs with writing, or license plates.
- No white/colored halos or magenta fringe around cutouts.
- No baked-in grids, borders or labels.

The camera in RPG Bot's Blender pipeline is orthographic at 25.4° elevation. A render from an original
Blender blockout is a useful ControlNet underlay when exact geometry matters.

## 6. Prompts

### Positive prompt — new prop or building

```text
realistic hand-painted digital painting of a single [OBJECT], original design,
Maine winter post-apocalyptic setting, [MATERIALS AND WEATHERING], dusting of snow and ice,
muted gray-brown, olive and cold blue-gray colors, weathered rusty metal and old wood,
isometric dimetric game asset, orthographic view, elevated three-quarter camera,
ground edges at a 2 to 1 slope, vertical edges straight and parallel,
soft overcast daylight from upper left, detailed natural textures,
entire object centered and fully visible, generous empty margin,
isolated on a plain uniform neutral medium-gray background, no other objects
```

Example objects: an original snow-covered wooden fishing shack, a rusted stack of lobster traps,
a patched granite and concrete wall segment, an indoor cast-iron stove.
Make interior walls and furniture distinct from exterior walls.

### Negative prompt

```text
cartoon, anime, flat vector, cel shading, chibi, glossy 3d plastic, toy,
oversaturated, summer greenery, tropical plants, modern clean showroom,
text, letters, words, numbers, typography, signs, labels, watermark, logo, license plate,
grid, checkerboard background, border, frame, multiple objects, cropped, cut off,
front view, side view, top-down view, wide-angle perspective, fisheye,
blurry, low detail, deformed shapes, extra limbs, duplicate parts,
magenta, pink background, green screen, glowing outline, white halo
```

### Positive prompt — redrawing a character frame

```text
realistic hand-painted digital painting of the same original character,
[EXACT APPROVED DESIGN: clothing, colors, headwear, carried items],
same pose, same facing direction and same silhouette as the input,
weathered winter clothing, Maine post-apocalyptic setting,
isometric dimetric game sprite, natural proportions, detailed fabric and leather,
soft overcast lighting, plain uniform neutral medium-gray background,
entire character visible
```

Use the same character description for every frame. Add negative terms if needed:
`changed clothing, different character, new pose, different direction, extra fingers, extra limbs`.

SD 1.5 and SDXL truncate long prompts in some setups; if the end seems ignored, shorten the prompt
and put the most important details first.

## 7. Generate a new static asset

1. Prepare a simple underlay when the shape or angle matters: an original Blender render or a rough painting in the correct 2:1 view. Free text-to-image often misses the camera angle.
2. **Load Checkpoint** → positive and negative **CLIP Text Encode** nodes.
3. For a new design without an underlay: **Empty Latent Image** → **KSampler**. For an underlay: **Load Image** → **Detect Edges (Canny)** → **Apply ControlNet**, with **Load ControlNet Model**.
4. Starting settings (not universal): batch size 1, fixed seed when comparing.
   - SD 1.5: 512×512, 25–30 steps, CFG 6–7, `dpmpp_2m` with `karras` or `euler`.
   - SDXL: 1024×1024 (or 832×1216 / 1216×832), 25–30 steps, CFG 5–7, `dpmpp_2m` with `karras`.
   - Denoise 1.0 for a new image; 0.35–0.55 for img2img over a rough underlay.
   - ControlNet strength about 0.6–0.9.
5. **VAE Decode** (or **VAE Decode (Tiled)**) → **Save Image**. Generate one candidate at a time, or a few with different seeds.
6. Save the chosen full-resolution image and workflow in `~/mfw-art/masters/<asset>/`.

Ground tiles should fill the whole image if they are textures. For a diamond-shaped floor tile,
cut the diamond mask separately at exactly 2:1; do not use background removal. Test that neighboring
tiles meet without visible seams.

## 8. Character animations: redraw over existing templates

**Every action frame must be redrawn over the corresponding working sprite frame.**
Do not generate new character poses from text, and never regenerate a whole animation sheet from scratch.
Preserve the approved character design, source motion, frame order, directions and timing.
If anything about the design or a frame is uncertain, ask Justin instead of assuming.

1. Record the source FRM or sheet: frame count, FPS, action frame, direction order (**NE, E, SE, SW, W, NW**), directional shifts and per-frame offsets. With FRM Workshop: `python3 ~/Projects/frozen-wasteland/coastal/tools/rpgbot/frm-workshop.py inspect SOURCE.frm`.
2. Use the approved original working sheet. If the only motion reference is an original Fallout sprite, ask Justin before using it; keep it private and local and do not commit extracted data.
3. Split the sheet into individual frames without changing order. Keep a record of each frame's filename, direction, frame number and anchor.
4. For each frame, scale up with nearest-neighbor by the same integer factor and place it on the same padded canvas. Composite transparency onto neutral medium gray. Keep dimensions divisible by 8: for example 512×768 (SD 1.5) or 768×1024 (SDXL).
5. **Load Image** → **VAE Encode** → **KSampler** latent input (img2img). Start at denoise **0.30–0.45**.
6. Feed the same underlay to **Detect Edges (Canny)** → **Apply ControlNet**. Start at strength **0.7–0.9**, from 0.0 to about 0.8–1.0 of the sampling range.
7. Use the same checkpoint, prompt, seed and settings for all frames of that character and action where practical.
8. Test existing frames using their templates, starting with a short sequence. Show the resulting test GIF to Justin first and let him judge it before processing the full animation.
9. Remove backgrounds frame by frame. Use the original frame's silhouette as a check. Do not let the model add or erase body parts.
10. Undo the padding and scaling, and restore each frame to the original canvas and anchor. Use one common scale for the whole animation; **do not crop and resize each frame independently**.
11. Rebuild with the original frame order, directions, offsets and timing. Overlay old and new frames, then play the animation to check for flicker and sliding.
12. Export a GIF from the rebuilt output and show it to Justin first, without commentary, so he can judge it himself.

If a frame drifts, lower denoise, raise ControlNet strength, or fix it by hand. Do not replace it with a newly generated pose.

## 9. Cleanup to a transparent game-size PNG

1. Keep the full-resolution generated image as a local master outside Git.
2. In ComfyUI, save a full-resolution RGBA cutout with BiRefNet. Check the cutout over both dark gray and snow white.
3. Remove any leftover background by hand. If there is a fringe, slightly contract the alpha and replace the colors of semi-transparent edge pixels with nearby foreground colors (the script below does this).
4. Downscale once with premultiplied alpha. For a static prop, choose its height relative to a 63–70 px player: a crate should be well below that height; a doorway should be taller than the player. Place a preview beside an approved player sprite.
5. Save the final file as a 32-bit RGBA PNG (8 bits per channel). Keep the full-color 32-bit PNG as the main game asset; make an 8-bit FRM only if the game needs a legacy fallback.

The following script cleans up **one static prop** or resizes **one animation frame**.
If the script already exists, keep the existing copy. The cleanup script will not overwrite an existing output.

```bash
mkdir -p ~/mfw-art/masters ~/mfw-art/delivery
if [ -e ~/mfw-art/cleanup.py ]; then
  echo 'cleanup.py already exists; keeping it'
else
cat > ~/mfw-art/cleanup.py <<'PY'
#!/usr/bin/env python3
"""Clean an RGBA cutout and save a game-size PNG.

Static prop:     cleanup.py cutout.png out.png --height 40
Animation frame: cleanup.py cutout.png out.png --canvas 56 88
  --canvas rescales the entire padded frame canvas, without cropping or recentering.
"""
import argparse
from pathlib import Path
import numpy as np
from PIL import Image
from scipy import ndimage as ndi

ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
ap.add_argument("input", type=Path)
ap.add_argument("output", type=Path)
g = ap.add_mutually_exclusive_group(required=True)
g.add_argument("--height", type=int)
g.add_argument("--canvas", type=int, nargs=2, metavar=("W", "H"))
a = ap.parse_args()

if a.output.exists():
    raise SystemExit(f"output already exists: {a.output}")

im = Image.open(a.input)
if im.mode != "RGBA":
    raise SystemExit("input must be an RGBA cutout; run background removal first")
arr = np.array(im)
alpha = arr[:, :, 3]
if alpha.min() == 255:
    raise SystemExit("input has no transparent pixels; run background removal first")

# Extend solid foreground colors into the edge band to remove background contamination.
solid = alpha >= 250
if not solid.any():
    raise SystemExit("no solid foreground pixels found")
_, (yy, xx) = ndi.distance_transform_edt(~solid, return_indices=True)
edge = (alpha > 0) & ~solid
arr[edge, :3] = arr[yy[edge], xx[edge], :3]
arr[alpha <= 3] = 0

im = Image.fromarray(arr, "RGBA")
if a.height:
    box = im.getchannel("A").getbbox()
    if box is None:
        raise SystemExit("empty image")
    im = im.crop(box)
    w = max(1, round(im.width * a.height / im.height))
    size = (w, a.height)
else:
    size = tuple(a.canvas)

# Resize premultiplied, then unpremultiply.
f = np.array(im).astype(np.float32) / 255.0
f[:, :, :3] *= f[:, :, 3:4]
channels = []
for c in range(4):
    ch = Image.fromarray(f[:, :, c], mode="F").resize(size, Image.Resampling.LANCZOS)
    channels.append(np.asarray(ch))
r = np.clip(np.stack(channels, axis=2), 0, 1)
al = r[:, :, 3:4]
rgb = np.divide(r[:, :, :3], al, out=np.zeros_like(r[:, :, :3]), where=al > 0)
out = np.concatenate([np.clip(rgb, 0, 1), al], axis=2)
out = np.round(out * 255).astype(np.uint8)
out[out[:, :, 3] <= 3] = 0
result = Image.fromarray(out, "RGBA")

if a.height:
    framed = Image.new("RGBA", (result.width + 2, result.height + 2), (0, 0, 0, 0))
    framed.paste(result, (1, 1))
    result = framed

a.output.parent.mkdir(parents=True, exist_ok=True)
result.save(a.output, format="PNG", optimize=True)   # saves pixels only, no ComfyUI metadata
print(f"{a.output}: {result.width}x{result.height} {result.mode}")
PY
fi


source ~/mfw-tools/venv/bin/activate
python ~/mfw-art/cleanup.py ~/mfw-art/masters/crate/cutout.png ~/mfw-art/delivery/crate.png --height 32

# Animation frame already padded back to the original canvas proportions:
python ~/mfw-art/cleanup.py ~/mfw-art/masters/walk/NE_000.png ~/mfw-art/delivery/walk/NE_000.png --canvas 56 88
```

## 10. Optional FRM conversion

The existing `blender/post3d.py` expects Blender's separate character and shadow renders, so it is not
a direct converter for arbitrary ComfyUI images. Use the lower-level FRM codec in
[tools/rpgbot/blender/frm_codec.py](tools/rpgbot/blender/frm_codec.py) and
`quantize()` in [tools/rpgbot/lib.py](tools/rpgbot/lib.py).

For an animation, copy the approved working FRM to `template.frm` and save the redrawn frames locally,
with one game-size PNG per direction and frame, on exactly that frame's canvas.
The script below writes a **new** FRM and copies the original timing and offsets.
Update the input paths before running.

```bash
source ~/mfw-tools/venv/bin/activate
export FO2_DIR="/path/to/your/Fallout 2"
cd ~/Projects/frozen-wasteland/coastal/tools/rpgbot
python - <<'PY'
import os, sys
from pathlib import Path
import numpy as np
from PIL import Image

sys.path.insert(0, os.getcwd())
sys.path.insert(0, os.path.join(os.getcwd(), "blender"))
import frm_codec
from lib import quantize
from settings import check_output

template = Path.home() / "mfw-art/masters/walk/template.frm"
frames = Path.home() / "mfw-art/delivery/walk"
out = check_output(Path.home() / "mfw-art/delivery/walk.frm", (template,))

src = frm_codec.read_frm(str(template))
pal = frm_codec.configured_palette()
names = ["NE", "E", "SE", "SW", "W", "NW"]

new_dirs = []
cache = {}
for d in range(6):
    original = src["dirs"][d]
    # Preserve shared direction lists.
    if id(original) in cache:
        new_dirs.append(cache[id(original)])
        continue
    converted = []
    for i, fr in enumerate(original):
        path = frames / f"{names[d]}_{i:03d}.png"
        rgba = np.array(Image.open(path).convert("RGBA"))
        h, w = fr["px"].shape
        if rgba.shape[:2] != (h, w):
            raise SystemExit(f"{path}: expected {w}x{h}, got {rgba.shape[1]}x{rgba.shape[0]}")
        idx = quantize(rgba[:, :, :3], pal)
        idx[rgba[:, :, 3] < 128] = 0
        converted.append(dict(ox=fr["ox"], oy=fr["oy"], px=idx.astype(np.uint8)))
    cache[id(original)] = converted
    new_dirs.append(converted)

single = len(set(src["offs"])) == 1
frm_codec.write_frm(str(out), src["fps"], src["action"], new_dirs, single=single,
                    sx=src["sx"], sy=src["sy"], version=src["version"])
print(out)
PY
python frm-workshop.py validate ~/mfw-art/delivery/walk.frm
```

FRM images are 8-bit indexed: pixels with alpha below 128 become transparent (index 0).
This conversion does not reproduce the template's separate shadow pixels; restore the approved shadow
if the template had one, and check the decoded result. Legacy FRM art must not use palette index 54
or 228–255; `lib.quantize()` avoids those indices.

For a **new static prop**, use `frm_codec.write_frm()` directly with `single=True` for a one-frame image shared by all directions, and check its offset on a test map. Do not invent offsets for an existing animation.

## 11. Delivery

- Keep high-resolution masters, masks and ComfyUI workflows in `~/mfw-art/masters/`. ComfyUI saves workflow metadata in its PNGs; the cleanup script writes clean PNGs.
- Deliver only 1× game-ready 32-bit RGBA PNGs, validated 8-bit FRMs if needed, a manifest and a README.
- Keep previews with labels or grids separate from game files. Do not upload failed drafts unless Justin asks.
- Show Justin the preview sheet first. For animations, show the test GIF first and let him judge it.
- Show the exact ZIP size before uploading to Drive, and upload only with Justin's approval.

## 12. QA checklist

- [ ] Original design; no copied Fallout assets, logos or recognizable characters.
- [ ] Realistic hand-painted detail; not cartoon, anime or flat vector.
- [ ] Matches Maine winter post-apocalyptic surroundings and nearby approved art.
- [ ] 2:1 dimetric camera; verticals are parallel; lighting agrees with neighboring assets.
- [ ] Scale checked beside a 63–70 px player sprite; ground anchor is correct.
- [ ] No text, letters, numbers, license plates, signatures or watermarks, even at full zoom.
- [ ] No grid, border, checkerboard or label baked into the game file.
- [ ] PNG is RGBA; background is actually transparent.
- [ ] Checked on dark and light backgrounds: no halo, white edge or magenta/green fringe.
- [ ] Floor tiles, if applicable, connect cleanly with adjacent tiles.
- [ ] Animation: every frame overlays its template; approved design, frame count, order, all six directions, offsets and timing are unchanged.
- [ ] Animation plays without flicker, jumping or sliding; decoded FRM passes FRM Workshop if an FRM was made.
- [ ] Game export is 1× and free of unnecessary metadata; master remains local.
- [ ] Preview shown to Justin, and Justin approved it.
