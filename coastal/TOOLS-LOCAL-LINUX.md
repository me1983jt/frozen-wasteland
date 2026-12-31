# Frozen Wasteland map, sprite and 3D tools (Linux Mint) — for Justin's local AI

Written Dec 31, 2026. This sets up the tools RPG Bot used for Maine: Frozen Wasteland.
Linux Mint 27, x86_64, RTX 3050. Repository: `~/Projects/frozen-wasteland`.
For the Android APK itself, see [BUILD-LOCAL-LINUX.md](BUILD-LOCAL-LINUX.md).

Local AI guides:

- [COMFYUI-ART-GUIDE.md](COMFYUI-ART-GUIDE.md) — ComfyUI on the NVIDIA GPU, art models, prompts and sprite cleanup.
- [OLLAMA-LOCAL-SETUP.md](OLLAMA-LOCAL-SETUP.md) — Ollama, GPT-OSS 20B, OpenCode and Open WebUI.

## Rules for the AI

- Check first. **Do not reinstall or upgrade tools that already work.** Install only what is missing.
- **Never modify original Fallout 2 data**: `master.dat`, `critter.dat`, `patch000.dat`. Open them read-only and write outputs to `~/mfw-work`.
- **Never commit** `.dat` files, `color.pal`, or FRM, palette or other data extracted from Fallout 2. The repository already contains one exception approved earlier by Justin, `coastal/Game-Data/patch001.dat`; changing that tracked file still needs Justin's approval.
- **Do not push to GitHub without Justin's OK.**
- Install tools outside the repository, under `~/mfw-tools`. Optional downloads can be large; ask Justin before large downloads if he is on mobile data.
- Stop and report the exact error if a step fails.

## 1. Check what is already installed

```bash
cd ~/Projects/frozen-wasteland && git status && git pull --ff-only
uname -m
for c in git curl wget tar xz unzip patch python3 gcc g++ cmake ninja pkg-config ffmpeg xvfb-run blender node npm gh adb gecko-cli frm2png sslc32 nvidia-smi; do
  printf '%-12s ' "$c"; command -v "$c" || echo MISSING
done
python3 --version
cmake --version 2>/dev/null | head -1
python3 -c 'import PIL, numpy, scipy; print("Pillow", PIL.__version__, "numpy", numpy.__version__, "scipy", scipy.__version__)'
ls "$ANDROID_HOME/cmake" 2>/dev/null
nvidia-smi --query-gpu=name,driver_version --format=csv 2>/dev/null || nvidia-smi
```

Checklist:

- [ ] Base build tools, with CMake 3.24 or newer
- [ ] Python environment with Pillow, NumPy and SciPy
- [ ] Gecko `gecko-cli` (map validation and rendering)
- [ ] `frm2png` and `frm-workshop.py` (FRM sprites)
- [ ] FFmpeg (animated previews)
- [ ] Paths to Justin's own Fallout 2 data
- [ ] Blender (3D sprite rendering)
- [ ] Optional only if needed: MPFB, Critter Press/Playwright, SSL compiler, MediaPipe, TripoSR

If an existing command works, use it. Point the helper scripts at existing tools with the environment
variables listed in [tools/rpgbot/README.md](tools/rpgbot/README.md).

## 2. Base packages

Remove already-installed packages from this list before running it, or check with `dpkg -s PACKAGE`.
This list covers the core tools.

```bash
sudo apt update
sudo apt install git curl ca-certificates tar xz-utils unzip patch build-essential \
  cmake ninja-build pkg-config python3 python3-venv python3-pip \
  libspdlog-dev zlib1g-dev libgl1-mesa-dev libgl1 libx11-6 libxrender1 libxxf86vm1 \
  libxfixes3 libxkbcommon0 libsm6 libxrandr-dev libxcursor-dev libxi-dev libudev-dev \
  libfreetype6-dev xvfb xauth ffmpeg
mkdir -p ~/mfw-tools/{src,downloads,gecko} ~/mfw-work ~/.local/bin
export PATH="$HOME/.local/bin:$PATH"
```

Verify: `git --version; gcc --version; g++ --version; cmake --version; ninja --version`.
Gecko 1.0.0 needs **CMake >= 3.24**. The Android SDK's CMake 3.22.1 is too old for Gecko;
keep that older Android copy for Android builds and install a separate newer CMake.
If the system CMake is missing or too old, create the Python environment in section 3 and use:

```bash
~/mfw-tools/venv/bin/python -m pip install cmake ninja
export PATH="$HOME/mfw-tools/venv/bin:$PATH"
cmake --version
```

Origin: [CMake](https://pypi.org/project/cmake/) and [Ninja](https://pypi.org/project/ninja/) packages.
RPG Bot built these tools with CMake 4.4.4 and Ninja 1.13.2.

To keep `~/.local/bin` on PATH in new terminals, add `export PATH="$HOME/.local/bin:$PATH"` to `~/.bashrc`
only if it is not already there.

## 3. Python libraries

Origin: PyPI packages [Pillow](https://pypi.org/project/Pillow/), [NumPy](https://pypi.org/project/numpy/)
and [SciPy](https://pypi.org/project/scipy/). Used for image work, PAL/FRM conversion, map previews and contact sheets.
RPG Bot used Python 3.13.5. An existing virtual environment with these packages can be reused;
otherwise create this separate one. Later commands assume this environment is active.

```bash
python3 -m venv ~/mfw-tools/venv
source ~/mfw-tools/venv/bin/activate
python -m pip install -r ~/Projects/frozen-wasteland/coastal/tools/rpgbot/requirements.txt
```

Pinned versions are Pillow 12.3.0, NumPy 2.5.5 and SciPy 1.18.1.
If a pinned wheel is unavailable for the installed Python, report the error; do not change system Python.

Verify:

```bash
source ~/mfw-tools/venv/bin/activate
python -c 'from PIL import Image; import numpy, scipy; print("Python tools OK")'
```

Optional extra image tools used for some art and world-map work:
[OpenCV](https://pypi.org/project/opencv-python-headless/) and [Shapely](https://pypi.org/project/shapely/).
Install only if needed: `python -m pip install opencv-python-headless==5.0.0.93 shapely==2.2.0`
(RPG Bot versions). Verify with `python -c 'import cv2, shapely'`.

## 4. Gecko: gecko-cli

Analyzes, renders and checks Fallout 2 maps. Upstream:
[JanSimek/gecko](https://github.com/JanSimek/gecko), version 1.0.0,
commit `468ce3afa624a2ed85e77295e262671cd668f581`. RPG Bot built this from source with a local patch
that allows a headless build without the Qt editor. Luau scripting is enabled for `map generate`.

```bash
command -v gecko-cli || echo "gecko-cli is missing"
```

Install if missing:

```bash
source ~/mfw-tools/venv/bin/activate
cd ~/mfw-tools/src
git clone https://github.com/JanSimek/gecko.git
cd gecko
git checkout 468ce3afa624a2ed85e77295e262671cd668f581
git submodule update --init --recursive
git apply ~/Projects/frozen-wasteland/coastal/tools/rpgbot/patches/gecko-headless.patch
cmake -S . -B build-cli -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DGECK_BUILD_EDITOR=OFF -DGECK_BUILD_CLI=ON -DGECK_BUILD_MCP=OFF \
  -DGECK_BUILD_TESTS=OFF -DGECK_ENABLE_SCRIPTING=ON \
  -DGECK_INSTALL_GIT_HOOKS=OFF -DGECK_USE_SYSTEM_LIBS=ON
cmake --build build-cli --target gecko-cli --parallel
install -m 755 build-cli/gecko-cli ~/mfw-tools/gecko/gecko-cli
cp -a build-cli/resources ~/mfw-tools/gecko/
ln -s ~/mfw-tools/gecko/gecko-cli ~/.local/bin/gecko-cli
```

Keep `resources/` next to the real binary. If `~/.local/bin/gecko-cli` already exists, do not replace it.
For the full Qt map editor instead, follow the Linux instructions in the upstream README (Qt 6 is required).

Verify:

```bash
~/mfw-tools/gecko/gecko-cli --help
```

## 5. frm2png and FRM Workshop

**frm2png** converts FRM sprites to PNG. Upstream:
[rotators/frm2png](https://github.com/rotators/frm2png), version 0.1.5r,
commit `a409d0609e28877c188e3521f4da06b21cbca0ea`.
The included patch fixes old C++ constructor syntax for current compilers.

```bash
source ~/mfw-tools/venv/bin/activate
cd ~/mfw-tools/src
git clone https://github.com/rotators/frm2png.git
cd frm2png
git checkout a409d0609e28877c188e3521f4da06b21cbca0ea
git submodule update --init --recursive
git apply ~/Projects/frozen-wasteland/coastal/tools/rpgbot/patches/frm2png-modern-cpp.patch
cmake -S Source -B build-cli -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DCMAKE_CXX_FLAGS=-Wno-error
cmake --build build-cli --parallel
install -m 755 build-cli/frm2png ~/mfw-tools/frm2png
ln -s ~/mfw-tools/frm2png ~/.local/bin/frm2png
```

Verify: `frm2png --version`.
Use it as `frm2png -p "$FO2_PALETTE" -o ~/mfw-work/sprite.png ~/mfw-work/sprite.frm`.
The output path must be given with `-o`.

**FRM Workshop** is a custom RPG Bot script for inspecting, editing, splitting, combining and validating
FRM files, and making GIF previews. No separate install:
`coastal/tools/rpgbot/frm-workshop.py`. Verify:
`python3 ~/Projects/frozen-wasteland/coastal/tools/rpgbot/frm-workshop.py --help`.

## 6. Game data and verification

Ask Justin where his own Fallout 2 installation is. Set the path in each terminal:

```bash
export FO2_DIR="/path/to/your/Fallout 2"
ls -l "$FO2_DIR/master.dat" "$FO2_DIR/critter.dat"
mkdir -p ~/mfw-work
source ~/mfw-tools/venv/bin/activate
cd ~/Projects/frozen-wasteland/coastal/tools/rpgbot
python3 mfw.py palette ~/mfw-work/color.pal
export FO2_PALETTE="$HOME/mfw-work/color.pal"
export MFW_GECKO_COMPAT=1

python3 mfw.py map aub1
python3 validate_maps.py --map aub1
python3 mfw.py render aub1 ~/mfw-work/aub1.png
```

If `~/mfw-work/color.pal` already exists, reuse it.
DAT packing uses Python's standard library; no separate DAT program is needed.
See [tools/rpgbot/README.md](tools/rpgbot/README.md) for packing, extraction and startup indexes.

Gecko rendering needs OpenGL. On the Cinnamon desktop, rendering can use the existing display;
otherwise prefix the command with `xvfb-run -a`, for example
`xvfb-run -a python3 mfw.py render aub1 ~/mfw-work/aub1-xvfb.png`.

**Known limit:** the current standalone `coastal/Game-Data/patch001.dat` (Dec 26) cannot be loaded
directly by this Gecko version. `MFW_GECKO_COMPAT=1` creates a temporary preview copy backed by the
original Fallout 2 data. Unset it when checking an older overlay-style patch. See the helper README.

## 7. Preview video and image commands

- [FFmpeg](https://ffmpeg.org/): `ffmpeg`, installed with apt above. Verify: `ffmpeg -version`.
- [ImageMagick](https://imagemagick.org/): used occasionally for image conversion and checking.
  Check: `command -v magick || command -v convert`. Install if missing: `sudo apt install imagemagick`.
  Verify: `magick -version` or `convert -version`.
- Xvfb provides a virtual display for headless rendering. Verify: `xvfb-run -a true`.

## 8. Blender: 3D sprite rendering

Upstream: official Blender downloads, [Blender 4.2 release directory](https://download.blender.org/release/Blender4.2/).
RPG Bot used **Blender 4.2.23 LTS**, Linux x64. The included scripts were written for this version.
Keep an existing Blender if it works; this portable copy can sit beside it.

Check: `command -v blender; blender --version` and `ls ~/.config/blender`.

```bash
cd ~/mfw-tools/downloads
curl -fLO https://download.blender.org/release/Blender4.2/blender-4.2.23-linux-x64.tar.xz
echo "bea0eb3146be13eae6225409a117b215184f41b7f79e799f97cb3abb8f6dc404  blender-4.2.23-linux-x64.tar.xz" | sha256sum -c -
```

Continue only if the checksum prints `OK`:

```bash
tar -xJf ~/mfw-tools/downloads/blender-4.2.23-linux-x64.tar.xz -C ~/mfw-tools
# Skip creating this link if another Blender command already exists; run the full path instead.
ln -s ~/mfw-tools/blender-4.2.23-linux-x64/blender ~/.local/bin/blender
```

Verify: `~/mfw-tools/blender-4.2.23-linux-x64/blender --version`.

### RTX 3050

The original sprite script rendered with Cycles on the CPU. Justin's RTX 3050 can render Cycles scenes
with **OptiX** or **CUDA**, using the already installed NVIDIA driver.
See [Blender 4.2 GPU rendering](https://docs.blender.org/manual/en/4.2/render/cycles/gpu_rendering.html).
In Blender, open **Edit → Preferences → System → Cycles Render Devices** and choose OptiX or CUDA.

The copied renderer in `coastal/tools/rpgbot/blender/civlib.py` selects the device through
`MFW_RENDER_DEVICE`. Use `OPTIX`, or `CUDA` if OptiX fails. Run without a change to keep CPU rendering.

```bash
~/mfw-tools/blender-4.2.23-linux-x64/blender -b --python-exit-code 1 --python-expr '
import bpy
p = bpy.context.preferences.addons["cycles"].preferences
for backend in ("OPTIX", "CUDA"):
    try:
        p.compute_device_type = backend
        p.get_devices()
        print(backend, [(d.name, d.type) for d in p.devices if d.type == backend])
    except Exception as e:
        print(backend, e)
'
```

Rendering commands are in [tools/rpgbot/README.md](tools/rpgbot/README.md#blender).
Compare one GPU-rendered frame with the previous look before rendering a whole animation.

## 9. Optional tools

### MPFB and character assets

MPFB 2.0.18 is the Blender add-on used to make rigged human characters.
Source: [MPFB getting started](https://static.makehumancommunity.org/mpfb/docs/getting_started.html),
[Blender Extensions](https://extensions.blender.org/add-ons/mpfb/),
[MPFB 2.0.18 release notes](https://static.makehumancommunity.org/mpfb/releases/release_2018.html).

Check: `ls ~/.config/blender/4.2/extensions/user_default/mpfb`.
Install in Blender: **Edit → Preferences → Get Extensions**, search for MPFB, install and enable it.
The newer version may differ from 2.0.18.

For the CC0 skins, hair and clothes, download **makehuman system assets** from the
[MakeHuman asset packs page](https://static.makehumancommunity.org/assets/assetpacks.html)
(the pack is about 267 MB). RPG Bot had `mh_system_assets_cc0.zip`.
In Blender's MPFB sidebar, use **Apply assets → Library settings → Load pack from zip file**, then restart Blender.

Verify by opening Blender and checking that the **MPFB** tab appears in the 3D viewport sidebar (N key).

CMU motion capture was used for walking animation. Source:
[CMU Graphics Lab Motion Capture Database](http://mocap.cs.cmu.edu/).
RPG Bot had Bruce Hahne's BVH conversions (the original CMU files are ASF/AMC).
The exact download used for the BVH files is unknown. Only obtain these if new motion capture is needed.

### Critter Press and Playwright

Critter Press is a custom sprite studio (React, Vite, Three.js). A ready-built web copy is in
`Drive-RPG/Critter-Press-v3-html/`. It needs only Python:

```bash
cd ~/Projects/frozen-wasteland/Drive-RPG/Critter-Press-v3-html
python3 -m http.server 8000 --bind 127.0.0.1
```

Open `http://127.0.0.1:8000` and load the local `color.pal` in the app. Stop the server with Ctrl+C.
The Critter Press v3 source project was not found in this repository and is not copied here.

[Playwright for Python](https://playwright.dev/python/docs/intro) was used to render Critter Press pages
in a browser. RPG Bot used Playwright 1.64.0. Install only if browser rendering tests are needed:

```bash
source ~/mfw-tools/venv/bin/activate
python -m pip install playwright==1.64.0
python -m playwright install --with-deps chromium
python -c 'from playwright.sync_api import sync_playwright; p=sync_playwright().start(); b=p.chromium.launch(); print(b.version); b.close(); p.stop()'
```

### SSL script compiler (only for quest scripts)

Compiles Fallout 2 `.ssl` scripts to `.int`. Upstream:
[sfall-team/sslc](https://github.com/sfall-team/sslc), version 4.5.1,
commit `3991207639c133bd14948fae6c18df59310b5287`.
RPG Bot had a 32-bit static compiler; 32-bit builds used [Zig](https://pypi.org/project/ziglang/) 0.17.1.
The build commands below are based on those Zig wrappers; the original configure command was not recorded.
Upstream CMake uses 32-bit because the compiler can crash as a 64-bit build.

Check: `command -v sslc32 sslc`.

```bash
python3 -m venv ~/mfw-tools/venv-zig
~/mfw-tools/venv-zig/bin/python -m pip install ziglang==0.17.1 cmake ninja
mkdir -p ~/mfw-tools/zigcc
cat > ~/mfw-tools/zigcc/cc <<'EOF'
#!/bin/sh
exec "$HOME/mfw-tools/venv-zig/bin/python" -m ziglang cc -target x86-linux-musl "$`"
EOF
chmod +x ~/mfw-tools/zigcc/cc

cd ~/mfw-tools/src
git clone https://github.com/sfall-team/sslc.git
cd sslc
git checkout 3991207639c133bd14948fae6c18df59310b5287
export PATH="$HOME/mfw-tools/venv-zig/bin:$PATH"
cmake -S . -B build-cli -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_COMPILER="$HOME/mfw-tools/zigcc/cc" -DCMAKE_C_FLAGS=-static
cmake --build build-cli --parallel
install -m 755 build-cli/bin/sslc ~/mfw-tools/sslc32
ln -s ~/mfw-tools/sslc32 ~/.local/bin/sslc32
```

Verify: `sslc32 2>&1 | head` should print the compiler banner.
Compile with `sslc32 -q -l -n -p -b -O1 script.ssl -o script.int`.

### MediaPipe and TripoSR

- [MediaPipe](https://pypi.org/project/mediapipe/) 1.3.0 was used to detect body keypoints for motion work.
  Check: `python -c 'import mediapipe'`. Install in a separate environment if needed:
  `python3 -m venv ~/mfw-tools/venv-mp && ~/mfw-tools/venv-mp/bin/python -m pip install mediapipe==1.3.0`.
  Verify with the same import in that environment.
- [TripoSR](https://github.com/VAST-AI-Research/TripoSR), commit
  `107cefdc244c39106fa830359024f6a2f1c78871`, turns a picture into a 3D model.
  RPG Bot ran it on CPU, with [a local patch](tools/rpgbot/patches/triposr-fallback.patch) that replaces
  the missing torchmcubes extension with scikit-image. The model weights come from
  [stabilityai/TripoSR](https://huggingface.co/stabilityai/TripoSR); the first run downloads them.
  Upstream says default inference takes about 6 GB of VRAM.

To install TripoSR, only when needed:

```bash
cd ~/mfw-tools/src
git clone https://github.com/VAST-AI-Research/TripoSR.git
cd TripoSR
git checkout 107cefdc244c39106fa830359024f6a2f1c78871
git apply ~/Projects/frozen-wasteland/coastal/tools/rpgbot/patches/triposr-fallback.patch
python3 -m venv ~/mfw-tools/venv-triposr
source ~/mfw-tools/venv-triposr/bin/activate
```

Install PyTorch for the NVIDIA GPU using the selector at
[PyTorch installation](https://pytorch.org/get-started/locally/), then install the remaining dependencies:

```bash
python -m pip install numpy Pillow einops omegaconf transformers==4.49.0 trimesh rembg \
  huggingface_hub imageio xatlas scipy scikit-image
python -c 'import torch; print(torch.__version__, torch.cuda.is_available())'
python run.py --help
python run.py examples/chair.png --output-dir ~/mfw-work/triposr --device cuda
```

The fallback patch calls `.numpy()` on the input tensor. With this patch, use `--device cpu`,
or install torchmcubes following the upstream instructions for GPU use.
Run `deactivate` when finished.
The upstream requirements file still lists torchmcubes, which is needed for the standard installation
and for baked textures.

## 10. Scripts already in this repository

| Path | Purpose |
|---|---|
| `coastal/tools/rpgbot/` | Portable DAT, map, FRM, validation and Blender helpers copied from RPG Bot |
| `coastal/tools/build_startup_indexes.py` | Build an index-only DAT for startup lists missing from a patch |
| `coastal/tools/build_york_prototypes.py` | Package traced York prototypes |
| `coastal/tools/audit_asset_trace.py` | List files supplied by an archive in an engine trace |
| `coastal/tools/dec21-art/merge_patch000.py` | Build the older Dec 21 clean-install patch002.dat; checks specific input hashes |
| `coastal/tools/original_town_plan.py`, `project_building_kit.py` | Plan and project original building kits |
| `coastal/tests/` | Floor art, district and surface scripts, and regression checks |
| `coastal/tests/preflight.py` | C++ and Python pre-APK checks, plus Java checks; needs g++, JDK, Pillow, NumPy and SciPy |
| `coastal/population/` | Prototype and population scripts |
| `coastal/engine/` | Game engine source included in this project. RPG Bot also kept [fallout2-ce](https://github.com/alexbatalov/fallout2-ce) at `e97087b` as a reference; no separate copy is needed. |

Run preflight with the Python environment active:
```bash
cd ~/Projects/frozen-wasteland/coastal
source ~/mfw-tools/venv/bin/activate
python3 tests/preflight.py
```

Read a script before running it; some older scripts in `coastal/tests` expect specific input files.

## 11. GitHub CLI

Optional, for checking the repository. Check: `gh --version` (skip the second command if `gh` is missing)
and `gh auth status`. If missing, follow the official
[GitHub CLI Linux installation instructions](https://github.com/cli/cli/blob/trunk/docs/install_linux.md).
Verify read access: `gh repo view me1983jt/frozen-wasteland --json name,updatedAt`.

## Final checklist

- [ ] Core checks in sections 2–6 pass.
- [ ] Blender starts, and GPU availability was checked if 3D work is needed.
- [ ] Record which tools were already present, which were newly installed, and any errors.
- [ ] `git -C ~/Projects/frozen-wasteland status --short` shows no unintended files.
- [ ] Report the result to Justin. Do not push.
