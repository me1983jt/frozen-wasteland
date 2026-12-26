# Maine: Frozen Wasteland — Shared Sync & Handoff Log (RPG Bot <-> Grok Build)

*Last updated: December 25, 2026 (9:25 PM ET) — working copy, not committed*

Applied on top of `f7c1ae7` (GitHub is already that commit; nothing newer to pull):

- All 23 town pins sit on the 1920×1080 Maine travel map. Roads follow that painted coast instead of the old land mask.
- Story arc follows the map north from York: York, Wells and Ogunquit, Biddeford, Old Orchard, then Portland counts. Justin in Harmony is one choice on that same journal entry. World background is WORLD-LORE.md. Not pushed.

This file keeps **RPG Bot** (art, Critter Press v3 sprites, map audits, Drive packs) and **Grok Build** (engine code, Android/ChromeOS builds, gameplay systems) on the same page in `me1983jt/frozen-wasteland`.

---

## Hard Platform & Visual Rules (Top Priority — confirmed by Justin, Dec 24, 2026)
1. **Target platform:** **Android and ChromeOS only**, **landscape only**, **true fullscreen** (16:9 widescreen, **zero black bars / pillarboxing / letterboxing**), **offline single-player**, **no ads**.
2. **32-bit RGBA PNGs are the primary art format for everything** across the entire game: characters, screens, items, icons, scenery, walls, tiles, and HUD.
3. **8-bit `.FRM` files are optional legacy fallback only**, kept while we migrate off Fallout 2's 8-bit pipeline. When both exist, the engine should load the 32-bit PNG.
4. **Screens/UI fill the 16:9 display** with no stretching or distortion. Maine title, menu, and loading screens are delivered as true 16:9 fullscreen **1920×1080 32-bit RGBA**.
5. **Strict archive hygiene:** **Never commit** `*.dat` (`master.dat`, `critter.dat`, `patch000.dat`, `patch001.dat`), `color.pal`, or any GOG Fallout 2 data to `frozen-wasteland`. Keep original game archives strictly read-only and external.
6. **Art standard:** 100% original Maine-themed art, realistic hand-painted, no cartoon/vector, no garbled text/labels/watermarks, no halos. Legacy FRM fallbacks must have **0 forbidden palette pixels** (never index 54 or 228–255).
7. **Source migration:** Do NOT modify `me1983jt/RPG` `main`. Migrate clean code from `me1983jt/RPG` branch `alpha32-york-playable` (commit `775160f`).

---

## Locked Design Decisions — Justin, Dec 24, 2026

### Skills system dropped
- **No Fallout-style Skills tab or skill list** in menus, character sheets, or layouts.
- Keep: **Core Stats, Status, Perks/Traits, Gear, Journal, Map.**
- The 18 Maine emblem icons in `skilldex-v1` can be repurposed as **Perk / Trait / Status icons**.

### HUD & Survival design locked
- **Aesthetic:** bold 3D **painted olive-drab military-surplus steel** — matte olive-drab paint with chipped paint flecks along bevels/edges showing dark gunmetal, fine hand-worn scratch marks, only subtle dark-brown oxidation tucked at corners/bolts/seams (heavy orange rust toned back), thin oiled dark spruce/walnut wood accent inlay strips, chunky dark steel hex bolts, thick sculpted 3D bevels and drop shadows. Zero baked text in HUD PNGs (engine draws live text).
- **No Crouch button.**
- **Bottom-left dock:** compact 3 vertical bars only — **HP** (red), **AP** (blue), **XP** (amber).
- **Top-left location chevron:** collapsible drawer holding **Stats, Journal, Backpack**; hidden during normal play, opens when the chevron is tapped.
- **Top-right:** **minimap alone**.
- **Bottom-right:** **player portrait** + stackable **follower portrait frames** (Goose / companions).
- **3 Survival Needs — Warmth, Hunger, Thirst:** shown as small HUD icons (**snowflake, fork, water drop**) in a row right above the bottom-left dock. They stay **hidden while the need is healthy** and light up (**amber** warning, **crimson** critical) with a slim warning bar underneath only when getting low. All player vitals stay grouped bottom-left.

---

## Current Approved Art Inventory (Dec 24, 2026)

### A. Six earlier Drive 32-bit art packs (approved, already shared)
Available in `Drive-RPG/NEWEST-Maine-32bit-Art-2026-12-21/` on `me1983jt/RPG` branch `alpha32-york-playable` (also carried into this repo) and on Google Drive, folder `NEWEST-Maine-32bit-Art-2026-12-21` (`1G0FI-1ZxcHrDrEcV49cFci5ZOs1Gv7gD`):

| # | Pack | Contents | Drive file ID |
|---|------|----------|---------------|
| 1 | Southern Coast props | 137 `sc_*.frm` (art 2443–2466 / protos 2523–2546) | `1MzNjNwFpwc4XwEgiVEukI5669yfXny0F` |
| 2 | Central/North Maine props | 24 `cn_*.frm` (art 2467–2490 / protos 2547–2570) | `18LU0NmOtNwCfjOQAPI3rjIAuzL4GKlES` |
| 3 | Nature/Vehicles | 24 `nv_*.frm` (art 2491–2514 / protos 2571–2594) | `1xLYL6ALpyktJJX4QfocgqI3pHwGYMZmB` |
| 4 | Indoor Furniture | 24 `in_*.frm` (art 2515–2538 / protos 2595–2618, no snow; `in_rug01` `blocks_movement: false`) | `1iwehvskDlHQV27F3l6ufyl70uE7ilTrx` |
| 5 | Inventory Icons | 30 `mi_*.frm` | `13MeS0oq9kwRHowOBsPnyvEBVv0IN6iGv` |
| 6 | Shared Walls & Tiles | 225 walls + 190 floor/ground/roof tiles | `1a07dIu4Xojr-u92rSYY1YtFmLQ8fjq3F` |

Index: `NEWEST-ART-INDEX.md` (`1kCPFlfsB6bS9-sRuNoLXYQT5GOK0W87-`).

Other Drive items (RPG root folder `1noPLJAD19W_JdUDhnPPIW6SaZPYRqbQP`):
- `Critter-Press-v3-web.zip` (16.4 MB, no `color.pal`/`.dat`): `1EasK_1h0cMpJJjazESZLveZL9tfplSj3`
- Dec 21 dressed-town checkpoint `patch001.dat`: `1tuErJjf59kPRpoWeZVszBuEV89SHBNoC` (Drive only; never commit to this repo)

### B. Approved 32-bit Maine art packs — 13 packs LIVE in this repo under `assets/art-32bit/` (pushed Dec 24, 2026)
Justin approved pushing these (Dec 24, 2026). Grok Build can pull `main` and wire them in directly. Only clean game-ready files are included: no hi-res masters, preview sheets, `_work/` folders, Blender `.blend`, `.glb`, scripts, `*.dat`, or `color.pal`.

| # | Folder | Contents | Files | Size |
|---|--------|----------|-------|------|
| 1 | `assets/art-32bit/backgrnd-16x9/` | 8 true 16:9 fullscreen **1920×1080 32-bit RGBA** screens: `me_bg_mainmenu`, `me_bg_splash`, `me_bg_coast`, `me_bg_portland`, `me_bg_harmony`, `me_bg_north`, `me_bg_highway`, `me_bg_camp` + `manifest.json` | 9 | 30.45 MB |
| 2 | `assets/art-32bit/items/` | 24 ground-loot 1x 32-bit RGBA PNGs `mi_gnd_01` .. `mi_gnd_24` + `manifest.json` (names, sizes). **Rescaled Dec 24** to match the ~63 px character sprite (11 oversized items fixed; all 24 verified) | 25 | 63 KB |
| 3 | `assets/art-32bit/icons/` | 18 Maine 128×128 32-bit RGBA emblem icons `sk_*.png` + `manifest.json`. **Skills are dropped**, so these are **Perk / Trait / Status icons** | 19 | 564 KB |
| 4 | `assets/art-32bit/intrface/` | 38 HUD v2 PNGs (painted olive-drab steel, chipped paint, wood trim): 3-bar HP/AP/XP dock, chevron + drawer + Stats/Journal/Backpack, minimap, log, right dock + Combat button (centered), portrait + follower frames, 9 survival warning PNGs, 5 modal panels + `manifest.json` (exact 1920×1080 anchors) | 39 | 3.52 MB |
| 5 | `assets/art-32bit/critters/` | **v3 straight-stance 2x HD, LIVE NOW (Dec 24)** — 13 character codes (`MFGRDM`, `MF3DCV`, `MFCIVF`, `MFBSEM`, `MFBSEF`, `MFBSKD`, `MFLOBS`, `MFMECH`, `MFHUNT`, `MFRAID`, `MFGOSE`, `MFMOOS`, `MFBEAR`): **168/168 true 32-bit RGBA PNG sheets** (53.22 MB, native 2x HD, v3 straight legs + toes slightly outward, realistic weathered textures) + 168 validated 8-bit `.FRM` fallbacks (28.53 MB, 0 forbidden palette pixels, unchanged) + `manifest.json` + `MAINE-CHARACTER-VISUAL-GUIDE.md` | 338 | 81.86 MB |
| 6 | `assets/art-32bit/misc/` | **LIVE NOW** — realistic `misc-v2`: 35 true 32-bit RGBA PNGs (9 `cursor_*.png`, 6 `hex_*.png` isometric markers, 20 `fx_*.png` combat/winter effects) + `manifest.json` (cursor hotspots, frame sizes, animation groups). Weathered painted style, no cartoon outlines, no baked text | 36 | 155 KB |
| 7 | `assets/art-32bit/indoor-furniture/` | **LIVE NOW** — 24 indoor furniture 32-bit RGBA PNGs `in_*.png` + `manifest.json` (names, exact visible sizes, suggested scenery slots 2515–2538 / protos 2595–2618). Rescaled to ~65% to match the ~63 px character sprite and the older Southern Coast interiors | 25 | 191 KB |
| 8 | `assets/art-32bit/southern-coast/` | **LIVE NOW** — 137 Southern Coast prop 1x 32-bit RGBA PNGs + `manifest.json` (names, categories, town tags, canvas/visible sizes, footprint, blockers, art slots/offsets). PNGs keep their matching art-slot names: 24 new `sc_*.png` plus 113 reused York Beach v3 / Ogunquit v6 / Portland v2 props (`ybs*`, `ogs*`, `mf*`, `pt*`) | 138 | 1.01 MB |
| 9 | `assets/art-32bit/central-north-props/` | **LIVE NOW** — 24 Central & North Maine prop 1x 32-bit RGBA PNGs `cn_*.png` + `manifest.json` (suggested scenery art 2467–2490 / protos 2547–2570) | 25 | 291 KB |
| 10 | `assets/art-32bit/nature-vehicles/` | **LIVE NOW** — 24 Maine nature & vehicle 1x 32-bit RGBA PNGs `nv_*.png` (trees, rocks, brush, trucks, boats, snowmobile, motorized bicycle) + `manifest.json` (suggested scenery art 2491–2514 / protos 2571–2594) | 25 | 434 KB |
| 11 | `assets/art-32bit/shared-walls-tiles/` | **LIVE NOW** — 225 shared walls/doors in `walls/` + 190 floor/ground/roof tiles in `tiles/` (all tiles 80×36), 1x 32-bit RGBA PNGs + `manifest.json` listing every file as `walls/<name>.png` / `tiles/<name>.png` with exact dimensions, offsets, and source art index | 416 | 1.95 MB |
| 12 | `assets/art-32bit/inventory-icons/` | **LIVE NOW** — 30 Maine inventory icon 1x 32-bit RGBA PNGs `mi_*.png` + `manifest.json` (names, categories, sizes, slot type) | 31 | 246 KB |
| 13 | `assets/art-32bit/worldmap/` | **LIVE NOW** — 16:9 32-bit Maine World Map: 12 true 32-bit RGBA PNGs — real Maine winter topographic base map `wm_maine_base_1920x1080.png` (1920×1080, no baked text), 7 weathered pins/markers (`wm_pin_town`, `wm_pin_town_selected`, `wm_pin_landmark`, `wm_pin_camp`, `wm_pin_danger`, `wm_pin_quest`, `wm_player_marker`; 64×64, center anchor), `wm_trail_dot` (16×16), `wm_compass_rose` (160×160), seamless fog-of-war tile `wm_fog_tile` (512×512), snow vignette `wm_snow_vignette_1920x1080.png` + `manifest.json` (16 verified town coordinates with 1920×1080 x/y, anchors, map rotation/projection) | 13 | 5.68 MB |
| | **Total (13 packs)** | | **1139** | **126.41 MB** |

Critters layout: `assets/art-32bit/critters/<CODE>/frm/<CODE><ANIM>.FRM` and `assets/art-32bit/critters/<CODE>/png32/<CODE><ANIM>_32bit.png`. `manifest.json` lists every code, its animation codes, action names, fps, frames per direction, and file paths.
- PNG sheet layout (native 2x HD): columns = frames left to right; rows = 6 directions top to bottom (SE, E, NE, NW, W, SW). Cell sizes are 2x the old 1x sheets: humans **112×176 px** (sheet height 1056), Goose **144×192 px** (sheet height 1152), Black Bear **272×288 px** (sheet height 1728), Bull Moose **336×320 px** (sheet height 1920). Width = cell width × frames per direction. Each animation in `manifest.json` lists exact `png32_cell`, `png32_size`, and `png32_frames_per_direction`. To keep the old on-screen size, draw these sheets at 0.5×.
- **True 32-bit sheets included:** all 168 animations for all 13 character codes (15 each for the 10 humans, 6 each for Goose, Moose, and Bear).
- **FRM fallback:** the 168 validated 8-bit `.FRM` files stay in place as legacy fallback only; load the 2x HD PNG sheet when it exists (it now exists for every animation).

### B2. `art/misc` (cursors, hex markers, combat/winter effects) — LIVE NOW
Justin approved the realistic `misc-v2` rebuild (Dec 24, 2026), and it is now live under `assets/art-32bit/misc/` (see B row 6). All files sit directly in that folder; `manifest.json` paths are plain filenames such as `cursor_pointer.png`. The earlier cartoony v1 was rejected and is not included.

### B3. Scale fixes (Dec 24, 2026) — LIVE NOW
Pixel-scale audit against the ~63 px Maine Guard (`MFGRDM`) found 2 mismatches; both are now fixed and pushed (Justin approved, Dec 24, 2026).
- `assets/art-32bit/items/`: 11 oversized ground-loot items rescaled from hi-res 32-bit masters (premultiplied-alpha LANCZOS, aspect preserved, tight bounds, no halos): `mi_gnd_09` 28×25, `mi_gnd_10` 23×28, `mi_gnd_11` 17×28, `mi_gnd_12` 26×28, `mi_gnd_13` 13×28, `mi_gnd_15` 28×26, `mi_gnd_20` 42×36, `mi_gnd_21` 28×21, `mi_gnd_22` 15×28, `mi_gnd_23` 28×19, `mi_gnd_24` 27×28. The other 13 items are unchanged. All 24 verified.
- `assets/art-32bit/indoor-furniture/` (25 files: 24 32-bit RGBA PNGs + `manifest.json`) is **LIVE NOW as pack #7**. 21 oversized pieces rescaled to ~65% (target visible heights from the audit): `in_bed01` 59×62, `in_bunk1` 53×65, `in_table` 59×55, `in_chair` 23×40, `in_couch` 56×52, `in_chest` 39×48, `in_booth` 57×55, `in_stool` 21×40, `in_count` 66×80, `in_shelf` 45×80, `in_grill` 74×80, `in_bench` 69×65, `in_toolc` 43×60, `in_lockr` 43×80, `in_gunrk` 32×80, `in_radio` 59×68, `in_desk1` 59×62, `in_filec` 41×80, `in_medcb` 55×80, `in_cot01` 58×50, `in_books` 38×80. The bakery pastry display case (80×80), `in_woodb` (52×79) and `in_rug01` (54×37) already passed and are unchanged. Widths follow each sprite's true aspect ratio, so a few differ slightly from the audit's approximate widths. If the engine still loads the older 8-bit `in_*.frm` files from the Drive pack, those are the old oversized size; load these PNGs instead.
- All files sit directly in their folders; `manifest.json` paths are plain filenames.

### B4. Environment & inventory packs (Dec 24, 2026) — LIVE NOW
Justin chose "C then A" (Dec 24, 2026): the 5 approved, scale-verified environment & inventory packs from the `NEWEST-Maine-32bit-Art-2026-12-21` set are now live as packs #8–#12 (see B rows 8–12). Only the clean 1x game-ready 32-bit RGBA PNGs and one `manifest.json` per folder are included; the 8-bit `.frm` fallbacks, hi-res masters, `_work/`, and preview sheets were left out. All PNGs verified `mode == RGBA` and non-empty, and every `manifest.json` path resolves.
- `assets/art-32bit/southern-coast/`, `central-north-props/`, `nature-vehicles/`, `inventory-icons/`: files sit directly in the folder; `manifest.json` paths are plain filenames. Each PNG is named after its matching art slot (e.g. `sc_kytbl.png`, `cn_pulpw.png`, `nv_spruc.png`, `mi_syrup.png`), and `source_png` records the original descriptive source filename.
- `assets/art-32bit/shared-walls-tiles/`: `walls/` and `tiles/` subfolders; `manifest.json` has `walls` and `tiles` lists with paths relative to the folder.

### B5. 16:9 32-bit Maine World Map (Dec 24, 2026) — LIVE NOW
Justin asked for the Maine World Map to be pushed for Grok Build once done (Dec 24, 2026). `assets/art-32bit/worldmap/` (13 files: 12 32-bit RGBA PNGs + `manifest.json`, 5.68 MB) is **LIVE NOW as pack #13**: a real 16:9 1920×1080 Maine winter topographic map with 16 verified town coordinates, 7 weathered pins/markers, trail dot, compass rose, seamless fog-of-war tile, and snow vignette. All files sit directly in the folder; `manifest.json` paths are plain filenames such as `wm_maine_base_1920x1080.png`, and every listed file exists.
- The map is rotated 40° clockwise so the coast runs along the lower frame; true north is 40° clockwise from straight up, so draw `wm_compass_rose` rotated 40° clockwise (see `projection` in `manifest.json`).
- Town names are not baked into the map; render labels at runtime from `towns[]` in `manifest.json`.
- Pins are 64×64 sources; the manifest recommends drawing them at about 16 px because southern coast towns sit only 15–30 px apart.

### B6. Critter animation audit — unused sci-fi / energy-weapon animations (Dec 24, 2026)
Justin asked to drop unused sci-fi / energy-weapon animations from `assets/art-32bit/critters/`. Audit result: **verified Maine-only, nothing pruned** (0 files removed, 0 MB saved). The pack still has 275 files (168 `.FRM` fallbacks + 105 true 32-bit PNG sheets + `manifest.json` + `MAINE-CHARACTER-VISUAL-GUIDE.md`), 36.66 MB.
- **Action codes present (21):** `AA` stand/idle, `AB` walk, `AK` pick up/loot, `AL` use item, `AN` dodge, `AO` hit from front, `AP` hit from back, `AQ` unarmed attack / wildlife attack, `AT` run, `BA` knockdown fall back, `BB` knockdown fall front (death fall), `BH` get up from back (armed humans), `BK` death/collapse (armed humans + wildlife), `CH` get up from front, `CJ` get up from back, `JC` rifle draw, `JD` rifle holster, `JH` rifle aim/ready, `JJ` rifle fire, `RA` dead body front, `RB` dead body back.
- **Not present:** `BJ`, `BL`, `BM`, `BN`, `BO`, `BP`, `BQ`, `BR` or any other gore/sci-fi death; no `K*` (energy/SMG), `L*` (minigun), or `M*` (rocket) weapon animations.
- **`BH` / `BK` kept on purpose:** in Fallout 2 these code names mean electrify / electrified-to-nothing, but our files are custom Maine motions (frame check: no sparks, burns, or gore). `BH` = Guard/Hunter/Raider getting up from lying on their back (14 frames). `BK` = normal death collapse (26 frames for Guard/Hunter/Raider, 8 frames for Goose/Moose/Bear). These characters have no other death animation, so deleting them would remove their deaths.
- **Engine note for Grok Build:** vanilla FO2 death logic only picks `BH`/`BK` for electrical damage deaths, and otherwise uses `BA`/`BB` fall deaths. To play `BK` as the normal death for the armed humans and wildlife, map it in engine code.
- `critters/manifest.json` now has `pruned_policy` and `maine_only_audit` (full roster with characters per code). Every listed file exists.

### B7. All 13 characters re-rendered as v3 straight-stance 2x HD 32-bit sheets (Dec 24, 2026)
Justin approved the v3 stance fix (straighter legs, toes turned slightly outward) and asked for it on all 13 characters before map work. **All 13 character codes / 168 Maine-only animations are now live as v3 straight-stance 2x HD realistic 32-bit RGBA PNG sheets** under `assets/art-32bit/critters/<CODE>/png32/`.
- **Cell sizes:** humans 112×176 px; Goose 144×192 px; Black Bear 272×288 px; Bull Moose 336×320 px. Sheet height = 6 × cell height; width = cell width × frames per direction. Alpha is binary (0 or 255).
- **Files:** 168 PNG sheets (105 replaced 1x sheets + 63 newly added), 53.22 MB. `assets/art-32bit/critters/` now has 338 files, 81.86 MB. The 168 `.FRM` fallbacks are unchanged.
- **Checks:** every sheet loads as RGBA, matches the manifest frame count, and has all 6 direction rows filled. The only empty cells are the last frame (frame 26) of the armed-human `BK` death sheets (`MFGRDM`, `MFHUNT`, `MFRAID`), which is also empty in the matching `.FRM` files: the body shrinks away over the last frames. Some contact shadows touch the left/right cell edge, the same as the earlier 1x sheets; no body pixels are cut off.
- **Manifest:** `png32_missing` is now empty for every code, `counts.png32_sheets` = 168, and every animation has `png32`, `png32_bytes`, `png32_size`, `png32_frames_per_direction`, and `png32_cell`.
- **Engine note for Grok Build:** these sheets are 2x the previous pixel size. If the game was drawing the old 56×88 human cells at 1:1, draw the new 112×176 cells at 0.5× (or use the cell size from `png32_cell`) so characters keep their size next to props and tiles.

### C. Maine Town Maps Visual Overhaul v14 — LIVE on Drive (Dec 25, 2026, 8:17 PM ET)
- **Drive file:** `patch001-fo2-v14-2026-12-25.dat` (4.79 MiB / 5,018,088 bytes, 2,086 entries, no `color.pal`, **Drive only — never commit `.dat` to git**)
  - **Drive file ID:** `1ubySH0MMJ0DN9AaCITYSF7VPK777yD0y` (`https://drive.google.com/file/d/1ubySH0MMJ0DN9AaCITYSF7VPK777yD0y/view?usp=drivesdk`)
  - **SHA-256:** `9002eb4d31f77adbd1a83bd681e2cbd3e7a1c883598e1a6ecea2529f09de8d8f`
  - **Validation:** **202/202** `.map` files pass `gecko-cli` cleanly (0 problems, 0 missing resources, 0 reachability failures).
- **What changed from Phase B+C (v5 → v14):**
  - **0-px aligned 3D hand-painted Maine walls (160 pieces across 11 sets):** thick beveled top caps, corner/gatepost piers, unified muted New England winter palette (weathered gray concrete, granite, brick, clapboard, cedar, seafoam, batten, shingle, plus 3 indoor-only wall sets; 0/406 town buildings and 0/134 interiors use outdoor walls inside; 0 animated palette indices 229–254).
  - **Multi-room interiors & curated furnishing:** 1,577 subdivided rooms across all 49 town districts and 134 separate interiors with interior partitions, doors, per-room flooring, lamps, posters/signs, and 8 new worn-down Maine props.
  - **Terrain, roads & sidewalks:** replaced checkerboard curbs and brown `crbm` strips with continuous raised `curb16` concrete slabs and directional curb lips across all 49 towns; filled scattered black road patches with matching Maine asphalt; smoothed winter ground blending; made brown checkerboard exit-grid tiles transparent.
  - **Solid NCR-style city hub perimeter walls & matching gatehouses:** continuous zero-gap perimeter walls and 42 grounded matching-wall gatehouses on concrete pads across the 17 major city hub districts (Portland `p1port`/`p2cong`/`p3west`/`p4east`/`meport`, Bangor `mebang`, Augusta `aug1`, Lewiston `lew1`/`lew2`, Biddeford `bid1`/`bid2`/`mebid`, Fort Kent `fk1`/`fk2`, Bar Harbor `mebarh`, Bath `mebath`, Presque Isle `mepresq`); smaller towns remain open/unwalled. (10 of 52 hub gates had water, roof, or road beside them and keep piers without a gatehouse.)
  - **Outdoor cleanup:** removed 12,566+ clutter props from roads, sidewalks, gate zones, and wall edges (plus 452 diagonal `ypole1` spike props and 266 road/curb-island benches).

- **Live 32-bit RGBA art packs pushed to `frozen-wasteland` (packs #14–#15):**
  - `assets/art-32bit/walls-v14/` (165 RGBA PNGs + `manifest.json`): all 160 0-px aligned, 3D-capped, weathered hand-painted Maine wall pieces across all 11 sets (8 exterior + 3 indoor) matching v14.
  - `assets/art-32bit/v10-props/` (8 RGBA PNGs + `manifest.json`): the 8 worn-down Maine street & interior props (`v10_barrl`, `v10_bench`, `v10_board`, `v10_post1`, `v10_post2`, `v10_post3`, `v10_rubbl`, `v10_rug02`).

### C0. Earlier Phase B+C Dressed Maine Town Maps Checkpoint — Drive Fallback (Dec 25, 2026, 9:41 AM ET)
- **Drive file:** `patch001-bc-upgraded-2026-12-25.dat` (4.00 MB / 4,192,883 bytes, 1,725 entries, no `color.pal`, **Drive only — never commit `.dat` to git**)
  - **Drive file ID:** `1aAqruxmijkHK1P5xcMxG3iwfZnNKN_J8` (`https://drive.google.com/file/d/1aAqruxmijkHK1P5xcMxG3iwfZnNKN_J8/view?usp=drivesdk`)
  - **SHA-256:** `fd7c17231c9f31355de1cd2010579d9d7e85f2372e582cf528f2ae6f0bb1bd1a`
  - **Validation:** **200/200** `.map` files pass `gecko-cli` cleanly (0 missing object art, 0 missing tiles, 0 missing scripts, 0 blocked spawns, 0 unreachable exits, 0 orphaned objects).
- **Phase B — Southern Coast Upgrades (18 maps upgraded):**
  - 16 coastal districts (Kittery `k1yard`/`k2town`/`k3rtext`, York Beach `y1vill`/`y2beach`/`y3rtext`/`y4cape`/`y5out`, Ogunquit `og1`, Wells `wells1`, Biddeford/Saco `bid1`/`bid2`, Portland `p1port`/`p2cong`/`p3west`/`p4east`): +18,032 ocean/harbor/shoreline water tiles, +782 wooden dock/pier tiles, 1,083 legacy Fallout outdoor props swapped to Maine scenery protos + 113 local landmarks, **138 Maine NPCs** placed on clear walkable hexes.
  - York Beach interiors `yhouse.map` and `ygarage.map` furnished with 8 Maine `in_*` furniture pieces each (legacy crates/barrels removed).
- **Phase C — 6 Real Maine Town Districts (3 stubs upgraded + 3 new World Map towns):**
  - **Bangor** (`mebang.map`, Map ID 165, Area 56): 7 buildings, 7 doors, 34 furniture, 28 outdoor props, 1,096 water (+65 dock) tiles, 10 NPCs.
  - **Millinocket** (`memill.map`, Map ID 172, Area 63): 6 buildings, 6 doors, 29 furniture, 26 outdoor props, 1,103 water (+39 dock) tiles, 8 NPCs.
  - **Presque Isle** (`mepresq.map`, Map ID 166, Area 57): 6 buildings, 6 doors, 29 furniture, 26 outdoor props, 8 NPCs.
  - **Kennebunk** (`mekenn.map`, Map ID 348, Area 69 — new, registered in `maps.txt` & `city.txt`): 6 buildings, 6 doors, 30 furniture, 24 outdoor props, 1,145 water (+66 dock) tiles, 8 NPCs.
  - **Brunswick/Bath** (`mebath.map`, Map ID 349, Area 70 — new, registered in `maps.txt` & `city.txt`): 7 buildings, 7 doors, 34 furniture, 24 outdoor props, 1,080 water (+75 dock) tiles, 10 NPCs.
  - **Bar Harbor** (`mebarh.map`, Map ID 350, Area 71 — new, registered in `maps.txt` & `city.txt`): 6 buildings, 6 doors, 30 furniture, 25 outdoor props, 1,358 water (+78 dock) tiles, 8 NPCs.
- *(Previous Dec 21 checkpoint `patch001.dat` remains on Drive at `1tuErJjf59kPRpoWeZVszBuEV89SHBNoC` as fallback.)*

### D. Next in the art pipeline (to finish dropping Fallout 2 assets)
1. ~~True 16:9 fullscreen 32-bit Maine HUD/UI (`art/intrface`)~~ — done as `intrface-v2` (see B5).
2. ~~32-bit Maine skill/perk icons (`art/skilldex`, no Vault Boy)~~ — done as `skilldex-v1` (see B4; repurposed for Perks/Traits/Status).
3. ~~Cursors/effects (`art/misc`)~~ — done as realistic `misc-v2`, approved by Justin and **LIVE NOW** under `assets/art-32bit/misc/` (see B6). **All 6 of 6 32-bit Maine art packs are now live.**

---

## Grok Build Sync Protocol
- **Grok Build:** please leave status updates, questions, or art requests in this file — either append to `## Grok Build Updates` below or add a `## HANDOFF-NOTES.md` section — with commit hashes, proto/art slot ranges, and any new art filenames you need RPG Bot to generate.
- **RPG Bot** reads this file on every pull and updates it when art status changes, so both agents stay aligned.
- Keep `SYNC-HANDOFF.md` and `.gitignore` intact when committing.
- Pull with `git pull --rebase origin main` before editing.

## Notes for Grok Build
- When you seed the engine codebase from `me1983jt/RPG` (`alpha32-york-playable` `775160f`), keep `SYNC-HANDOFF.md` and `.gitignore` intact and append your own `## Grok Build Updates` section below with commit hashes, proto/art slot ranges, and any new art filenames you need RPG Bot to generate!

## Grok Build Updates
- Seeded the engine on 2026-12-24 from `me1983jt/RPG` `alpha32-york-playable` `775160fe7961f3dbd8580ca0b491977c5b1d61dd`. `me1983jt/RPG` main was not changed.
- Left out of this repo: `patch001.dat`, `color.pal`, `master.dat`, `critter.dat`, the old `Maine-Alpha30` and `Maine-CE` source zips, `archive/`, `backups/`, and the web-app tree.
- Carried: `coastal/`, the Android workflows, Critter Press v3 HTML, and `Drive-RPG/NEWEST-Maine-32bit-Art-2026-12-21/`.
- Drop-in slots, empty on purpose: `incoming/dressed-towns/` and `incoming/critters/`. Do not commit the 197-map pack or the character FRMs until Justin says so.
- Host preflight passed with the archive present only on the build machine: 27 C++ tests, 7 Python checks, 3 Java archive checks.
- Android APK was not built here. This machine has no Android SDK and no CMake. The coastal workflow on `main` is the build, and it no longer requires `patch001.dat` to be in git.
- The two older workflows still expect `alpha32-york-playable` and the source zip. They do not run on `main`.
- Outdoorsman slows hunger and cold and can forage in snow. First Aid treats a chill. Doctor cheapens the clinic. Medic trains Doctor and Scientist trains Science. Speech raises trust and can talk down a caught theft. Barter cheapens a house and adds job scrap. Repair rolls the ledger. Lockpick opens a cache. Science can waste the generator battery. Gambling wagers jerky or scrap.
- Maine names now in play: Meth, steroids, coffee, moonshine, iodine, soda, homebrew. Town pay is goods. Bar Harbor titles are Lab Tech, Watch, Local, and Trader.
- The Highwayman is now a 2014 Honda CR-V. New Reno speed parts are ignored. It drinks gas: a gas can or gas jug poured into it, or the journal button CR-V (gas) in York or Harmony (two scrap to take it with half a tank, one scrap for another can).
- The Pip-Boy and the old movies no longer open. Z and the archive button open the field journal. Intro, credits, and scripted clips are skipped.
- The character record lists York, Coastal outpost, River settlement, Northern crossroads, and Harmony by trust. It does not list California towns, and it no longer opens the old folder. Radiation resistance and poison resistance are not shown.
- Perks and traits use Maine names. Vault, autodoc, and the other Fallout-only perks are not offered.
- Stimpak, stealth boy, Geiger counter, energy cells, and the other leftover gear names above are renamed in play.
- The 32-bit PNG packs are still not drawn by the world renderer. That pass is separate.

