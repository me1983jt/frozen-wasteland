# Maine: Frozen Wasteland — Shared Sync & Handoff Log (RPG Bot <-> Grok Build)

*Last updated: December 24, 2026 (12:52 PM ET) by RPG Bot*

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

### B. Five brand-new approved 32-bit art packs — ready locally, pending Justin's go-ahead to push/upload
**Do not commit or upload these until Justin says go.**

1. **12 Maine Characters + Core Animations**
   - `MFGRDM` Armed Guard v2.
   - 5 Civilians: `MF3DCV` Civilian Man, `MFCIVF` Civilian Woman, `MFBSEM` Elder Man, `MFBSEF` Elder Woman, `MFBSKD` Kid.
   - 4 Maine Human Roles: `MFLOBS` Lobsterman, `MFMECH` Mechanic, `MFHUNT` Hunter, `MFRAID` Winter Raider.
   - 3 Wildlife: `MFGOSE` Goose (slim all-black dog, upright pointed ears, curled tail, knee-high), `MFMOOS` Bull Moose, `MFBEAR` Black Bear.
   - Idle / walk / attack / hit / death animations validated, 0 forbidden palette pixels.
2. **8 Maine Title/Menu/Loading Screens (`art/backgrnd` & splashes)** — approved by Justin Dec 24, 2026.
   - **Primary: true 16:9 fullscreen 1920×1080 32-bit RGBA PNGs**: `me_bg_mainmenu`, `me_bg_splash`, `me_bg_coast`, `me_bg_portland`, `me_bg_harmony`, `me_bg_north`, `me_bg_highway`, `me_bg_camp`. No black bars, no stretching, no text.
   - Fallback: 640×480 8-bit FRMs (validated, 0 forbidden palette pixels) and 640×480 32-bit PNGs.
3. **24 Maine Ground-Loot Item Sprites (`art/items`)** — approved by Justin Dec 24, 2026.
   - `mi_gnd_01` .. `mi_gnd_24`: 1x 32-bit RGBA PNGs (primary) + hi-res masters + validated FRMs (0 forbidden palette pixels).

4. **18 Maine 32-bit emblem icons (`art/skilldex`, `skilldex-v1`)** — approved by Justin Dec 24, 2026.
   - `sk_barter`, `sk_doctor`, `sk_energy`, `sk_firearms`, `sk_first_aid`, `sk_gambling`, `sk_heavy`, `sk_lockpick`, `sk_melee`, `sk_outdoorsman`, `sk_repair`, `sk_scavenge`, `sk_science`, `sk_sneak`, `sk_speech`, `sk_throwing`, `sk_traps`, `sk_unarmed`: 128×128 32-bit RGBA PNGs + 256×256 masters, no baked text, no Vault Boy.
   - **Skills are dropped**, so these are repurposed as **Perk / Trait / Status icons**.
5. **Maine HUD & UI kit v2 (`art/intrface`, `intrface-v2`)** — bold 3D painted olive-drab steel with chipped paint, scratches and dark wood trim; approved direction from Justin Dec 24, 2026, latest material refinement awaiting his review.
   - 38 files, all 32-bit RGBA PNG, zero baked text: bottom-left 3-bar dock (`hud_left_dock`, HP/AP/XP) + `meter_vert_hp/ap/xp`, log box, right dock + Combat button, top-left chevron (collapsed/open) + drawer + Stats/Journal/Backpack buttons, minimap frame, player portrait frame, follower slot (+selected/active), 9 survival warning PNGs (`surv_cold/hunger/thirst_warn/_crit`, `surv_mini_bar_frame/warn/crit`), blank rect buttons, and 5 modal panels (inventory, character, dialog, map, pause).
   - `manifest.json` holds exact 1920×1080 anchors, including the survival badge slots.

### C. Earlier local work (pending Justin's go-ahead)
- **All 197 Maine Town Maps Dressed & Verified:** 197/197 `.map` files pass `gecko-cli` with 0 missing resources, 0 script lint errors, 0 blocked spawns/exits.

### D. Next in the art pipeline (to finish dropping Fallout 2 assets)
1. ~~True 16:9 fullscreen 32-bit Maine HUD/UI (`art/intrface`)~~ — done as `intrface-v2` (see B5).
2. ~~32-bit Maine skill/perk icons (`art/skilldex`, no Vault Boy)~~ — done as `skilldex-v1` (see B4; repurposed for Perks/Traits/Status).
3. **Cursors/effects** (`art/misc`).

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

