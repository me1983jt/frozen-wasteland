# Maine: Frozen Wasteland — Shared Sync & Handoff Log (RPG Bot <-> Grok Build)

*Last updated: December 24, 2026 (12:05 PM ET)*

This file keeps **RPG Bot** (art, Critter Press v3 sprites, map audits, Drive packs) and **Grok Build** (engine code, Android/ChromeOS builds, gameplay systems) on the same page in `me1983jt/frozen-wasteland`.

---

## Hard Rules (Both Agents Must Follow)
1. **Target platform:** Android & ChromeOS ONLY, landscape-only, true fullscreen with no wasted bars when possible, offline single-player, NO ads.
2. **Strict archive hygiene:** NEVER commit or push `color.pal`, `master.dat`, `critter.dat`, `patch000.dat`, `patch001.dat`, or any extracted original Fallout 2 art/data to GitHub. Keep original game archives strictly read-only and external.
3. **Art standard:** 100% original Maine-themed art — realistic hand-painted 32-bit RGBA + validated 8-bit FRMs with **0 forbidden palette pixels** (never index 54 or 228–255), calibrated to ~63–70 px Fallout 2 isometric scale, no cartoon/vector, no garbled text/labels, no halos.
4. **Source migration:** Do NOT modify `me1983jt/RPG` `main`. Migrate clean code from `me1983jt/RPG` branch `alpha32-york-playable` (commit `775160f`).

---

## Current Live Assets on GitHub & Google Drive
- **Previous repo source:** `https://github.com/me1983jt/RPG` branch `alpha32-york-playable` (HEAD `775160f`)
  - Latest 32-bit art packs in repo: `Drive-RPG/NEWEST-Maine-32bit-Art-2026-12-21/` (`36669e7`)
  - Critter Press v3 HTML in repo: `Drive-RPG/Critter-Press-v3-html/` (`3351b27`)
- **Google Drive (RPG root folder `1noPLJAD19W_JdUDhnPPIW6SaZPYRqbQP`):**
  - `NEWEST-Maine-32bit-Art-2026-12-21` folder: `1G0FI-1ZxcHrDrEcV49cFci5ZOs1Gv7gD`
    - `NEWEST-southern-coast-32bit-art-pack-v1.zip` (137 `sc_*.frm`, art 2443–2466 / protos 2523–2546): `1MzNjNwFpwc4XwEgiVEukI5669yfXny0F`
    - `NEWEST-central-north-maine-32bit-props-v1.zip` (24 `cn_*.frm`, art 2467–2490 / protos 2547–2570): `18LU0NmOtNwCfjOQAPI3rjIAuzL4GKlES`
    - `NEWEST-maine-32bit-nature-vehicles-v1.zip` (24 `nv_*.frm`, art 2491–2514 / protos 2571–2594): `1xLYL6ALpyktJJX4QfocgqI3pHwGYMZmB`
    - `NEWEST-maine-32bit-indoor-furniture-v1.zip` (24 `in_*.frm`, art 2515–2538 / protos 2595–2618, no snow; `in_rug01` `blocks_movement: false`): `1iwehvskDlHQV27F3l6ufyl70uE7ilTrx`
    - `NEWEST-maine-32bit-inventory-icons-v1.zip` (30 `mi_*.frm`): `13MeS0oq9kwRHowOBsPnyvEBVv0IN6iGv`
    - `NEWEST-maine-32bit-shared-walls-tiles-v1.zip` (225 walls + 190 floor/ground/roof tiles): `1a07dIu4Xojr-u92rSYY1YtFmLQ8fjq3F`
    - `NEWEST-ART-INDEX.md`: `1kCPFlfsB6bS9-sRuNoLXYQT5GOK0W87-`
  - `Critter-Press-v3-web.zip` (16.4 MB, no `color.pal`/`.dat`): `1EasK_1h0cMpJJjazESZLveZL9tfplSj3`
  - Dec 21 dressed-town checkpoint `patch001.dat`: `1tuErJjf59kPRpoWeZVszBuEV89SHBNoC`

---

## Finished & Validated Locally by RPG Bot (Ready for Upload/Push on Justin's Go-Ahead)
1. **All 197 Maine Town Maps Dressed & Verified:**
   - Dressed the remaining 18 starter shell maps (`meaug`, `mebang`, `meeast`, `meells`, `mefort`, `megreen`, `meharmkt`, `meind`, `mejack`, `melew`, `memach`, `memill`, `mepresq`, `merange`, `merum`, `meskow`, `mewater`, `junkent`; +360 region-matched Maine32 props).
   - 197/197 `.map` files pass `gecko-cli` with 0 missing resources, 0 script lint errors, 0 blocked spawns/exits.
2. **All 12 Core Maine Characters Rendered in Critter Press v3 (0 Forbidden Palette Pixels):**
   - **Town Humans (7):** `MF3DCV` (Civilian Man), `MFCIVF` (Civilian Woman), `MFBSEM` (Elder Man), `MFBSEF` (Elder Woman), `MFBSKD` (Kid), `MFLOBS` (Lobsterman), `MFMECH` (Mechanic) — full 6-dir `AA`, `AB`, `AT`, `AK`, `AL`, `AN`, `AO`, `AP`, `AQ`, `BA`, `BB`, `CH`, `CJ`, `RA`, `RB`.
   - **Armed Humans (3):** `MFGRDM` (Maine Guard/Ranger), `MFHUNT` (Hunter), `MFRAID` (Winter Raider) — full 6-dir `AA`, `AB`, `JH`, `JJ` (with 6-dir muzzle flash), `AT`, `AN`, `AO`, `AP`, `AQ`, `JC`, `JD`, `BA`, `CJ`, `BH`, `BK`.
   - **Maine Wildlife (3):** `MFGOSE` (Goose — slim all-black dog, upright pointed ears, curled tail, knee-high), `MFMOOS` (Bull Moose), `MFBEAR` (Black Bear) — full 6-dir `AA`, `AB`, `AT`, `AQ`, `AO`, `BK`.

---

## Currently In Progress (RPG Bot — Dec 24, 2026)
- **`art/backgrnd` (8 Maine screens):** Title/splash, main menu, and 6 Maine regional loading screens (32-bit RGBA + 640×480 validated FRMs, zero text/labels).
- **`art/items` (24 Maine ground-loot sprites):** Rifles, winter gear, food/syrup, tools, firewood, ammo, lantern, snowshoes, bear trap (32-bit RGBA + validated FRMs).

---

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
- Dropped unused Fallout sheet skills (heavy weapons, energy weapons, theft, traps, books, gambling), new radiation, poison ticks, the cash bank, and Fallout perks with no Maine use.
- Maine names now in play: Meth, steroids, coffee, moonshine, iodine, soda, homebrew. Town pay is goods. Bar Harbor titles are Lab Tech, Watch, Local, and Trader.


