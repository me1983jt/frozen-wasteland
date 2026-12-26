# Maine Frozen Wasteland

The active Android source is in [coastal/](coastal/). The complete v30 checkpoint was imported in `1645011` under that directory. Its files were checked against the original archive with SHA-256 `b8dfb9abde6b71dc0caa60a0415631a81e0e31463f26aa0c34ee740f3ff49047`.

Read the [current handoff](coastal/HANDOFF-LATEST.md) and [cumulative notes](coastal/READ-FIRST.txt) before editing. From the repository root, run `cd coastal && python3 tests/preflight.py` with Python, g++ and a JDK installed. The [coastal Android workflow](.github/workflows/maine-coastal.yml) runs that preflight before compiling an ARM64 debug APK and stages the matching game data.

On Dec 4 the imported source matched the archive byte for byte. [GitHub Actions run 47392888462](https://github.com/me1983jt/RPG/actions/runs/47392888462) passed the full preflight, built and signature-checked the ARM64 debug APK, and uploaded the APK with its matching game data. Device behavior still needs verification. Test Begin Journey through character creation, touch controls, coastal travel, visible NPCs and greetings, flooring and save/load with a fresh character.

The recovery branch is [archive/pre-cleanup-2026-12-04](https://github.com/me1983jt/RPG/tree/archive/pre-cleanup-2026-12-04). The [v30](backups/MFW-LATEST-V30-READ-FIRST.md) and [v29](backups/MFW-LATEST-V29-READ-FIRST.md) backup notes describe the state before import.

## Android UI pass

The HUD reference is [Landscape game HUD with cleared bottom-right corner](https://chatgpt.com/library?file_id=libfile_6a772f4eb2508191861a5e2142809d03&account_id=personal). The latest HUD target shows individual cards in the lower-right for recruited companions only. The source now uses warm oxidized metal on the HUD, rounded bevels on shared menu plates, rust and patina on legacy panel art, brown atlas trim, and a dark Android importer theme. Check the HUD and menus against the reference on a phone, including contrast, button states, minimap readability and touch behavior. The [UI build](https://github.com/me1983jt/RPG/actions/runs/47400137211) contains this pass.

The [character creation reference](https://chatgpt.com/library?file_id=libfile_48753f3b944c81918ae373454563fccf&account_id=personal) sets the direction for the in-game UI. Shared metal panels use recessed surfaces, shaded bevels and native-pixel rivet artwork. The HUD minimap and display wells use that renderer. The options, preferences, inventory, save/load, Pip-Boy and character selector use the warmer palette. Check layout, legibility and touch states on Android. Legacy artwork still uses the existing palette treatment.

The UI redesign now includes Field Skills, a two-column touch panel with the original skill-use events and current skill percentages. The local map has full-face Scanner and Close controls. The tabbed character editor handles unnamed-character confirmation directly. In creation, More Options opens Maine's Character Setup window with age, gender, a derived-stat summary, and the existing save, load, export, and reset operations. The classic editor remains a fallback and still serves the in-game detailed character record. Remaining work includes original layouts and larger touch targets for inventory, dialogue, and the combat HUD.

The [current UI artwork checkpoint](coastal/maine/art/ui/README.md) includes the final HUD reference, packaged components and the mapping for button and screen integration.


## Story and town references

For narrative work, read [WORLD-LORE.md](WORLD-LORE.md), [Maine-Frozen-Wasteland-Development-Note.md](Maine-Frozen-Wasteland-Development-Note.md), the [town-by-town backstory atlas](TOWN-BACKSTORY-ATLAS.md), and the [recovered story and town archive](STORY-AND-TOWN-ARCHIVE.md). The archive preserves older planning and brainstorms; the current world lore and development note take precedence where details differ. See [GROK-HANDOFF.md](GROK-HANDOFF.md) for the current repository, branch, reading order, and collaboration rules.
