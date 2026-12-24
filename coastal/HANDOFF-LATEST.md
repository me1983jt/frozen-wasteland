## Native render performance first pass

The base framebuffer texture uploads only changed rectangles. A palette change, clear, or new renderer still forces a full update. The enhanced 2× renderer keeps its own dirty state. Window visibility reuses the previous ownership map while screen size, visible bounds and window order match. The existing `[Maine] ProfileFrames=1` report now includes the number of intervals over 25 ms and base texture upload work per 300-frame sample.

A Linux SDL software harness rendered York with ten scripted camera steps. Before/after final screenshots matched byte for byte in both normal and enhanced display modes. A separate harness verified visibility ownership during overlapping window creation, hide, show and destruction. In the final 300-frame normal-display sample, the new renderer uploaded four rectangles totaling 1.23 million pixels versus 92.16 million pixels required by the old full-upload path at 640×480. Base work averaged 1.13 ms before and 0.90 ms after in that sample. Overall timings varied and camera-scroll spikes remained. These are synthetic desktop samples, with no Android frame-time measurement or gameplay-input benchmark yet.

## Stocking the York market without master.dat

Upgrade a private York prototype pack using the installed source archives. From the Coastal directory:

```sh
python3 tools/build_york_prototypes.py --extend /path/to/old/maine-york-prototypes.dat \
  --include-market --archive /path/to/master.dat --archive /path/to/patch000.dat \
  --output /path/to/new/maine-york-prototypes.dat
```

Use the upgraded pack in the game folder. The builder preserves prior entries and adds only the five market records (healing powder, stimpack, currency, and both flare states), validates the item IDs and checks the written archive. It does not package art. The source archives are only needed to build the compatibility pack.

The Linux archive-absent smoke used a 53-record upgraded pack. Jordan stocked four powders, four flares, two stimpacks and 80 caps. The native inventory routine transferred one stimpack, and a repeat market check preserved the remaining stock. The lit flare prototype also resolved. The test seeded delivery completion and exercised market hours. The full barter UI, inventory art, and Android remain unverified.

## York evening market

After Overdue Delivery is complete, Jordan trades from 08:00 to 18:00. Repairing the public well's streetlamp extends service to 21:00. His talk and ambient lines reflect the same schedule and explain the lamp repair when he closes at dusk. Delivery dialogue still runs outside shop hours. Stock still uses the existing one-time shipment flag.

The Linux smoke seeded the completed delivery state and verified the actual trader availability function before delivery, at opening, at dusk with the lamp broken, after using the lamp repair, at 20:59, at closing, and the following morning. The schedule passed with standard data and with master.dat absent. The archive-absent run logged missing merchandise prototypes, so it did not verify stocked barter. The barter window and Android were not exercised.

## York streetlamp recovery

Use the broken streetlamp beside the well in York Village (tile 20508) to repair it in 15 in-game minutes. The repaired lamp lights the lane from 18:00 to 06:00. The repair is one-time and stored in the next unused bit of the existing Maine travel-save payload. York's other lamp still responds to the existing delivery quest. A built-in lamp sprite supplies the missing scenery FRM during archive-absent play.

The Linux smoke tested ordinary object Use, daytime repair, no time cost on repeat use, increased tile light at dusk, reopening the save extension, returning from York Beach, and lights off at dawn. Both standard data and the existing compatibility packs without master.dat passed. Android touch and the full save-slot UI were not exercised.

## York well recovery loop

Examine the existing public well at tile 20702 in York Village for the repair hint. Use it beside the well outside combat to reseat the chain and tighten the crank. The repair takes 20 in-game minutes once. Casey and Robin approach the repaired well through regular civilian movement when the player is nearby. They face the well and have new dialogue while standing next to it. The well uses the existing Maine well art if the original FRM is missing.

The repair flag is stored in an unused bit of the existing Maine travel-save payload, so earlier Maine saves default to an unrepaired well. The Linux smoke invoked the normal object Use action, observed both residents walking to neighboring hexes, serialized and reopened the save extension, and traveled to York Beach and back. The smoke passed with normal data and with master.dat absent plus the existing compatibility packs. Android touch and the full save-slot UI were not exercised.

## York roof and animated General Store door without master.dat

The art cache now supplies original roof pixels for tile IDs 837, 838 and 845, and a seven-frame wooden door for scenery ID 408. The door preserves the original frame dimensions, movement offsets and 9 FPS timing. Installed art takes precedence.

The Linux software-render smoke loaded York 181 without master.dat, rendered the roof and closed door, and verified door state 0 → 1 → 0 through the normal door-use routine. The standard-data smoke also reached York and opened the door. The archive-absent screenshot still has a dark eave gap and visible palette artifacts, and the existing shop overlay still covers the authored siding. Opening and closing sounds and map music remain absent. No Android verification was performed.

## York storefront native render smoke

A Linux SDL software-render harness loaded York Village (181), locked all six spruce/storefront frames, and centered the camera on tile 18125 with both standard data and with master.dat physically absent. The latter used the index and prototype packs, critter.dat, patch000.dat, and patch001.dat. The wall runs and jambs drew around the opening, with the existing storefront overlay still visibly painting over the new siding. The roof rendered black, and character colors and UI text showed corruption with the fallback palette.

The door use call returned success in both setups, but the animated door changed state from closed to open only with standard data. The trace identifies the missing wdoor3.frm (seven frames, 9 FPS, shared +7/+12 offsets) and door sound SODOORSC.ACM. Missing tile requests include grof025.frm, grof026.frm and grof033.frm (all 80×36). The run logged 71 unique missing art paths, including requests satisfied by built-in fallbacks. Replace the actual door animation and roof tile pieces next and rerun the state-change and render checks. Android remains untested.

## Approved York spruce and General Store frame set

The approved York sheet now supplies the spruce, wide and narrow siding, corner and both doorway jambs in the art-cache fallback. The spruce trunk is centered at its original ground anchor. The wall textures are fitted to their existing frame footprints and preserve the transparent cutouts. Installed FRMs still take priority. The native fallback renders through the active indexed palette and the York storefront overlay remains active.

Syntax checking and a standalone undefined-behavior-sanitized test passed for all six registered frames, including original dimensions, timing, direction offsets, and transparency. The current workspace lacks CMake and SDL development headers. York rendering, the assembled seams and roofline, door interaction, and a fresh run without the master archive still require a full build.

## York tree and straight-wall art without the master archive

The art cache supplies the authored tree (scenery 262, 52×81, offset −5/+6) and wide straight wall (wall 395, 32×120, offset 0/+12) when their installed FRMs are absent. The engine maps the original PNG colors into the active palette and keeps the existing one-frame geometry, transparencies and anchors. Installed art takes priority. The York storefront painter still runs at draw time.

The portable frame test passed with undefined-behavior checks, including all direction offsets and the transparency mask with the fallback palette. In-game alignment, storefront appearance and door interaction still need a render smoke test. The local source frames confirmed the remaining art sizes: wall 396 is 16×120, corner 248 is 32×125, and the doorway jambs 393 and 394 are 57×111 and 24×102. The supplied corner and doorway images are 32×120, so matching frames are needed before adding those replacements.

## Begin Journey reaches York without the master archive

The preset selector supplies original Maine characters when installed preset data is missing. Skill names, descriptions, and attribute labels are available when the skill message table is absent. York can use the atlas town center without loading the legacy world-map sphere art.

A Linux SDL smoke drove the main menu, selected the first preset, confirmed a background and profession, and loaded York map 181 in both the standard data setup and with `master.dat` physically absent. The archive-absent run used the index and prototype packs, `critter.dat`, and `patch000.dat`. Map music did not start in either run. Custom character editing, Android touch, and save/load still need verification. Android import still requires the master archive, and York still needs replacement scenery, walls, and specialized tiles.

## Backpack opens without the master archive

The inventory loader supplies built-in labels and trade/transfer notices when `inventry.msg` is unavailable. The native art cache also supplies an original gloved cursor and transparent blank frame for inventory controls. Existing language files and cursor frames take priority. The item-inspect weight line now has a safe default when its prototype text entry is missing.

The Linux smoke loaded York map 181, opened and drew a 640x480 backpack window, then closed it with a queued Escape. This passed both with normal data and with the master archive absent plus the index and prototype packs. The test did not exercise equipping, transfer, barter, or frontend character creation. Continue with the normal Begin Journey path, York art integration, gameplay tests, and save compatibility before changing Android's required import files.

## Five York districts load without the master archive

Build an optional prototype compatibility pack from a user's local source archives with `python3 tools/build_york_prototypes.py york-*.log --archive /path/to/master.dat --archive /path/to/patch000.dat`. Supply archives in ascending load priority. The tool selects only actually observed prototype paths, excludes artwork, checks record types and verifies the output bytes before publishing. The app imports it alongside the other optional archives, and the engine mounts it below the existing game data so installed overrides retain priority.

A private pack of 48 records was verified in a separate SDL smoke run for each of York maps 181 through 185 with `master.dat` absent. All five map loads returned success. The original data remains needed for visible scenery, walls, and specialized tiles until Maine supplies replacements. In the archive-absent run the backpack call returned early on missing `inventry.msg`. Character creation, live navigation, conversation, combat, and save/load are still unverified.

## Archive-absent combat, death notice, and main menu

If `combat.msg` is absent, the engine uses original combat notices, readable target locations, and a typed formatter for hits, misses, damage, and major conditions. Normal localized combat text still takes priority. The fallback uses concise hit summaries in place of individual critical-hit descriptions. The portable test covers literal percent characters in actor names and bounded output.

Missing `enddeath.txt` no longer blocks startup. If the death art or narration configuration is absent, the regular death-screen window shows a Maine notice and returns to the menu on input or timeout. The original ending still runs when its configuration and art are available.

With `master.dat` physically absent, the Linux smoke initialized the game and main menu, then attempted to enter York. The Coastal map opened, but object loading stopped on `proto/scenery/00000317.pro` (tree art ID 262). Next, supply York's referenced scenery and wall prototype records while preserving their collision and object behavior. No archive-absent combat, death, or playable York session has been verified.

## Built-in perk, prototype, and atlas startup data

When the original tables are missing, the engine now supplies a text label for every perk ID, authored descriptions for selected perks and level/rank summaries for the rest, prototype category labels, and the three script diagnostic messages. Game rules and installed localized tables keep their existing paths. The archive-absent world map now builds its 20 slots from the existing Maine atlas data. This fallback uses two terrain speeds, no legacy random encounters, and no legacy high-detail tile lookup.

With the original master archive physically absent, the Linux smoke now passed prototype, script, atlas, character-editor, Pip-Boy, save-system and dialogue initialization. It stopped when the combat message table could not be opened. Combat messages include formatted hit, miss, and status strings. Supply compatible text and test that formatting before advancing through this blocker. Imported Android installs still require the original archives.

Startup now enumerates standard numbered patch names once and checks only matching entries, preserving ascending load order. Custom naming patterns and directory enumeration errors still use the previous probing path. The standard two-patch fixture needs two numbered archive existence checks instead of 1,000. The patch discovery preflight covers case-insensitive matching, numeric bounds, unrelated names, and enumeration failure.

## Built-in player setup and York prototype text

When the default `premade/player.gcd` cannot be loaded, the engine uses the existing character reset defaults, including unallocated character points. Named preset failures still report an error. For a missing scenery message table, Maine supplies authored names and inspect descriptions for the 25 scenery prototypes recorded in the York entry trace. Empty optional wall, tile, and misc text lists allow bootstrap to continue, without substituting the prototype records themselves. Built-in stat names, descriptions, and ratings cover the current stat IDs when `stat.msg` is unavailable. Installed message files take priority.

The Linux smoke run with the original master archive absent reached the perk-name validation in prototype initialization. The missing `perk.msg` is the next observed blocker. The current fallback is for bootstrapping. Other districts and actual character creation without the original archive are still unverified.

## Built-in action menu and world cursor art

The art cache now supplies original fallback frames for the action-menu canvas, inspect and hit overlays, normal and selected action rows, and the isometric hover cursors. The fallbacks preserve the frame sizes and anchors expected by the existing menu layout. Installed compatible artwork keeps priority. The portable test checks frame bounds, palette use and distinct normal and selected rows.

The Linux archive-absent smoke reached `gmouse_init` and opened all six prototype indexes before stopping at the missing `text/english/game/pro_scen.msg`. The missing `premade/player.gcd` also logged a player initialization error ahead of that stop. Together those are the next startup dependencies. A run with the full game data still reached York map 181 and returned from the backpack. The fallback art has not been visually checked in live play because the archive-absent run stopped before reaching the game.

## Archive-absent party and HUD startup

When `data/party.txt` is missing, the engine uses a player-only roster for bootstrap diagnostics. Existing party configuration takes priority. Save and load entry points reject the bootstrap roster because the legacy save stream contains level data in roster order. Missing `intrface.msg` no longer blocks the condition HUD, which uses built-in English labels where localized text is unavailable.

Fixed rewinding and repositioning uncompressed DAT entries. Previously the engine tried to reset a decoder on an uncompressed entry, so the second pass through the startup art indexes could produce empty filenames even though the rows were present. A native test read the first index row, consumed the entry, rewound, verified the same row, and verified a nonzero seek.

The Linux smoke run with the full data installed still reached York and returned from the backpack. With the master archive absent, startup now reaches game mouse initialization. The first observed fatal missing asset is `art/intrface/actmenu.frm`. The original archives remain required by Android setup.

## York master archive trace

With the installed source archives, a Linux SDL dummy-driver smoke harness initialized the engine, initialized the main menu, loaded York map 181 directly, rendered it, and called the backpack screen with a queued Escape. The trace observed 155 distinct files served by `master.dat`: 51 at initialization, 101 first seen during York entry, and four first seen during the backpack call. The larger categories were scenery art and prototypes (27/26), wall art and prototypes (25/12), interface art and indexes (10), and tile art and indexes (12). These counts include some files with fallbacks or index-pack replacements. The trace did not cover character creation, other districts, combat, or save/load. Loose music was omitted from the fixture.

A separate run with `master.dat` physically absent and the index pack, Coastal patch, official patch, and critter archive present got past font loading. The first observed fatal stop was the missing `data/party.txt` during party initialization. Missing `data/badwords.txt`, `skill.msg`, and `stat.msg` were also logged before that stop. Prioritize Maine-owned party configuration, then repeat the archive-absent run to expose the next boot dependency.

Run `python3 tools/audit_asset_trace.py path/to/game.log` from `coastal` to see the distinct files, categories, and first-read phases for `master.dat`. Pass `--archive` to inspect a different archive. Missing probes are counted separately.

## Standalone startup index pack

Run `python3 tools/build_startup_indexes.py /path/to/master.dat /path/to/critter.dat /path/to/patch000.dat` from `coastal` to create `maine-indexes.dat`. The tool copies only the startup list entries missing from the Coastal patch, using the source archives in their listed priority order. It preserves each list byte for byte, including blank rows, comments and art aliases, so map and save IDs retain their original positions. It verifies the output before publishing it.

Place the index pack beside the game archives or include it in a fresh Android import. The engine mounts it at lowest priority, followed by the existing archives and overrides. Together with Coastal's three lists, the pack supplies all 18 audited startup indexes. The pack contains no art frames or prototype records. The original archives are still required by current startup and for assets referenced by the indexes.

## Startup font and palette fallbacks

The native FON and AAF font managers now use bundled DejaVu Sans Condensed bitmap glyphs when their font files are missing. If the default `color.pal` is missing, the engine generates an indexed palette and RGB15 lookup, then rebuilds lighting and blending tables. Indexed legacy art can change color with this fallback. The normal asset paths still take priority when the files are present.

Run `python3 tests/audit_bootstrap_indexes.py` from `coastal` to list the startup indexes still supplied externally. The current patch includes the item, critter and script indexes. It supplies none of the eleven art lists or four remaining prototype lists. Keep entry order and numeric IDs stable when building replacements. The fallback font and palette do not make the current APK boot without the original archives.

## Android direct touch

Android starts with the software pointer suppressed. Finger taps are delivered at their logical viewport coordinates through the existing window buttons, and a physical mouse restores the cursor. World taps walk or interact with the item, character or usable scenery under the finger. A hold over an object opens the existing context menu, with slide and release to choose. Map drags move the camera in native scroll increments; drags elsewhere feed wheel-aware lists. During combat, choose attack mode with the equipment control, tap a target, then tap the equipment control to confirm. Target selection shows the AP cost and expires after ten seconds. The combat engine still checks range, ammo and available AP.

Host gesture smoke coverage checks exact tap coordinates, clamped viewport edge rejection, pan origin, and release/cancel handling. Android playtesting should cover Begin Journey, York walking and conversation, backpack scrolling and item drag, and touch combat selection and confirmation.

## Original cursor and district ground art

The 27 software cursor states now use Maine-drawn pixel shapes with bronze, ivory, iron, and warning-red colors, mapped through the currently loaded palette. The game no longer loads the old interface FRMs for those states. Inventory and world action art still uses its existing specialized paths.

Across the 37 authored exterior surface districts, common road and grass floor IDs 18 and 2289 now use Maine's terrain colors and a projected tile footprint without opening their legacy floor frames. Existing roof, indoor, specialized floor, and map data paths remain in use. The mapper lists and palette still load through the original data paths. Verify cursor alignment, movement targeting, scrolling, and York frontage transitions on Android before expanding the replacement to more assets.

## Master archive dependency trace

Set `TraceAssetSources=1` in the existing `[Maine]` section of the active `ddraw.ini` before launching. The SDL log records one line per distinct engine file read and source, with tab-separated fields after `MFW asset source`: source kind, archive or loose file path, and requested asset path. Filter for the configured master archive name to build a replacement list. Keep the missing entries separate because optional probes may fail during normal gameplay. This covers reads through the engine file layer. Direct filesystem reads and unvisited gameplay remain outside the trace.

Use a fresh data directory with the normal original archives installed and no leftover loose overrides. Start a new character and capture startup, the five York districts, conversation and barter, combat, and save/load before attempting a run without the original master archive. The trace defaults to off. Disable it for frame-time comparisons.

## Southern Coast runtime and round-trip baseline

With `[Maine] ProfileFrames=1`, the SDL log now reports frame intervals and separate base-layer, world, UI and presentation times. The terrain compositor combines clearing and compositing in one pass and copies fully lit colors directly. The map preflight verifies reciprocal exterior links and a world-map exit at each town entrance across the 18 Southern Coast districts.

For the live regression, start a new character in York and walk past the General Store twice. Talk to a resident, enter and leave turn-based combat, save and reload in York, then travel through all five York exteriors in both directions. Use the same gameplay checks at Kittery, Portland, Biddeford, Wells, Ogunquit and Old Orchard Beach before accepting each town's migration. Static exit checks cover packaged records. Live movement, arrival placement, dialogue, combat and save/load require a game session.

## Partial redraws in the enhanced display

The Scale2x base layer now updates the union of changed screen rectangles, expanded by one source pixel for the scaler's neighboring samples. Palette changes, full clears and renderer recreation still refresh the entire layer. The preflight regression checks that incremental output matches a full rescale, including edges and padded rows. For a device comparison, enable `[Maine] ProfileFrames=1` and compare frame intervals while walking and scrolling along the same route past the York General Store.

## York General Store roof and awning

The default RGBA renderer paints the General Store roof as rusted metal with two differently lit slopes, a visible ridge, uneven snow and a darker eave. The awning art has a deeper lower lip and shadow. The effect is scoped to the General Store footprint. Roof collision, cutaway masks and the physical building silhouette use the existing assets. Verify street-level appearance on Android.

## York Village ground transition pass

York Village's ordinary grass and road tiles use a continuous projected snow field rather than repeating high-contrast snow motifs per tile. Asphalt is darker, the store apron keeps warm timber, and neighboring eligible materials blend across their shared edges. The same color samples feed RGBA and indexed fallback. Indoor and special surfaces keep their existing path. No map data, collision or exit changes are included. Desktop York storefront capture verified the replacement.

## York Village General Store block

The General Store now has a full street-facing painted facade across 17 audited wall pieces. Its sign sits above a continuous snow-dusted awning, with olive clapboards and amber shop windows around the existing entrance. A timber apron and paved approach visually connect the entrance to the arrival crossroads. Ground edits use the existing surface renderer and keep the existing collision and exits. The standard and optional closed-house DAT files share the audited wall placements. This is the first block pass. Physical street props and the full Android opening sequence still need live validation.

## Closed-house patch import

Android setup accepts the standard Coastal DAT and the verified Dec. 6 closed-house DAT. The closed-house patch adds 95 non-enterable small houses across 22 maps and associated scenery. Extract the normal tester, put the approved closed-house file in the game data folder under the name `patch001.dat`, and use the existing importer for a fresh test setup. The signed tester still ships the standard DAT. Existing saves can contain previously visited map copies, so use a fresh character to see the house changes consistently. The accepted house patch SHA-256 is `d079eae0d5d6d6149e54539db88834831d8b1dd8a9c4895d47ae3b49140fd75b`.

## York civilian movement

York now places some fresh residents nearer the arrival point. The movement ticker covers the full spawn radius, including residents in existing saves, and tries another civilian when a stationary merchant or blocked walker is selected. Daytime and combat restrictions and native path checks continue to apply.

## 32-bit painted controls

The shared painted buttons now present their normal, pressed and disabled faces in 2x RGBA. The native button manager still drives state, input, and sound, and native label pixels remain visible. This covers dialogue, barter, inventory, settings and other screens using the shared controls. The character preset selector now uses those same controls. Individual legacy icons and screens that use their own buttons still need a separate pass.

## Expanded 32-bit interface panels

Backpack, transfer and use-item windows, inventory quantity dialogs, save/load, save description, preferences, standard confirmations and companion commands now register their painted panel artwork with the default 2x RGBA compositor. Existing item lists, text, save previews and controls keep their native redraw paths. UI rendering remains controlled by the independent `TrueColorUI` setting.

## 32-bit world sprites

Opaque scenery, walls, ground items and character frames now use the default RGBA world compositor at native resolution. Where a compatible higher-resolution art pack supplies the frame, it retains priority. Otherwise the engine expands the existing sprite palette and applies lighting in RGB. This changes render precision, with the original sprite detail and animation frames. Transparent pixels, animated palette entries, translucent effects and player cutaways retain native behavior. Test scenery overlap, character movement, fade transitions and Android performance with `TrueColorWorld=1`.

## 32-bit terrain and roof rendering

The default `[Maine] TrueColorWorld=1` path draws generated ground textures and opaque roof sections through a dense RGBA8 layer at the game's native resolution. Ground blends interpolate in RGB before lighting instead of choosing another game-palette index. Roofs use existing artwork colors unless an optional high-resolution roof asset is loaded. Cutaways and animated palette effects retain native rendering. Opaque objects clear the ground behind them, and the renderer checks the native screen, window ownership, and cursor before presenting the layer.

The tester package enables true-color world rendering, including upgrades with an older configuration that omits the setting. An explicit `TrueColorWorld=0` still selects the indexed fallback. The earlier Android map-entry report has not been verified with this package. This is a rendering migration using existing artwork, with no map-data changes. Check Begin Journey and recent saves on Android with the option off and on, then compare roof cutaways, shadows, panning, and frame rate.

## Southern Coast street life

Existing unscripted civilians in 18 coastal districts now use neighborhood-specific remarks about morning, afternoon, and evening chores. Nearby civilian wandering favors one outdoor activity area by day and another toward evening, using the existing one-hex path check and keeping movement local. Merchants remain stationary. Combat, party members, scripted residents, existing saves and population targets keep their existing behavior.

The map audit checks both activity points for each district against the checked-in DAT. The separate closed-house DAT still needs integration and a combined map audit before an Android test. The remarks and movement run through the existing ambient ticker, so verify them around shops and loading yards during play.

## York environment density standard — 2026-12-06
User requests upgrading York town maps as the reference for all towns. Preserve existing maps, interiors, NPCs, scripts and transitions. Add varied closed small house exteriors, cabins, sheds, tents, fences, continuous walls, vegetation, snowbanks and region-appropriate waterways. Keep larger important buildings enterable. Use realistic original painted isometric artwork; collision must match scenery, with clear walkable routes and reachable entrances and exits. Avoid uniform grids and repeated props. Validate map connectivity and Android runtime before marking complete. This is a design requirement, not an implemented map update.

## Latest inventory checkpoint — 2026-12-06

Source checkpoint: f497a255f03b8d31b5b82b06a6f536ffc63f4213. Normal inventory now targets 640x480 logical fullscreen with 18 visible cells (3x6), separate equipment event IDs, exactly armor and two weapon wells, no character portrait, larger scroll/Done controls, and existing full-color icon support. Preserve weight-based capacity and existing equipment mechanics. User approved portrait-free painted olive drab, weathered metal and wood UI across major screens. No extra equipment or survival systems.

Pending: integrate individual original RGBA artwork (concept sheets are not runtime assets), dedicated item actions, audit all grid indexing, equipment and summary geometry, drag/drop and touch event routing, compile and run preflight, then verify on Android. Fullscreen backdrop is not equivalent to responsive full-screen controls. Do not claim the latest inventory is tested. Continue other major menus after inventory validation; retain floating HUD and compact confirmation dialogs. Last user-confirmed working build was #109; preserve recovery checkpoint.

# Maine Frozen Wasteland — resume here

## Town surface and landmark pass

All 37 audited outdoor districts now have authored ground-surface placement. The pass covers York, Kittery, Portland, Biddeford, Wells, Ogunquit, Old Orchard Beach, Harmony, Waterville, Skowhegan, Lewiston, Auburn, Augusta, Fort Kent and Greenville. Materials are placed near actual building frontages and road approaches, including dock planks, pedestrian paving, gravel yards, pine litter and beach sand. The ground artwork follows the existing terrain palette. Building footprints, connections and population rules use the existing map data.

Nineteen inland districts gain signed 32-bit street-facing facades, bringing the total to 33 landmarks. The map audit verifies the wall positions and identities and checks that every authored surface area lands on eligible outdoor tiles. The remaining York district maps use their existing building artwork. Full York-standard parity still requires distinct building silhouettes, additional scenery and live Android testing.

## Portland facade artwork

The Old Port dock office and Congress Street market expand their exterior treatments to 17 audited street-facing wall faces each. Old Port uses worn red vertical siding and metal cargo shutters. Congress Street uses chipped olive clapboards, amber divided windows, snow-covered rusty awnings and a frosted stone base. These are native-scale painted wall faces inspired by the approved York General Store sample. All 14 coastal landmarks submit their paint in 32-bit RGBA through the world compositor by default. The native palette copy supports cutaways and provides a fallback with [Maine] TrueColorWorld=0. Each landmark now uses street-facing wall pieces after native runtime validation showed the prior locations were covered by roofs. The other coast landmarks use the three-panel composition. The project still uses indexed art for legacy world assets and most terrain. Verify the facade composition, roof cutaways and readability during an actual Android walk through both districts. The sample's full building silhouettes still require original roof and wall assets and map placement work.

Desktop verification: with the original game data and the coastal DAT, the native renderer loaded all 14 landmark maps with roofs on and submitted the RGBA wall artwork to SDL for presentation. Returning to Old Port and disabling the true-color layer also passed. Portable preflight validated all 70 wall placements. Android visuals, touch and performance still need a phone check.

## Portland street surfaces

Old Port and Congress Street originally shared all 10,000 floor squares, 347 walls and 43 scenery placements. Their first map-specific pass draws dock office and warehouse platforms over the Old Port yard, with gravel cargo and service areas. Congress Street uses connected paved frontage, an arrival plaza, and pedestrian approaches to the existing shop buildings. The authored areas target only ground-level grass and asphalt placeholder tiles and blend at the boundary. Existing roofs, wall footprints, exit grids, traversal and gameplay hooks use their existing data. On Android verify which surfaces are visible from each arrival point, the transitions around the shop facades, and both directions of the district connection.

## Southern Coast district pass

All 13 districts outside York now use a named landmark facade on existing ground-level wall tiles. Each borrows York's painted sign treatment and two amber window panels. The map audit checks the 14 landmark locations including York, all storefront wall positions and their artwork IDs against the shipped DAT. These are exterior visual landmarks. Existing trade, quests and doors use their current gameplay hooks.

The road renderer uses York-style snow and wear across the 18 Southern Coast districts, including the existing Kittery grit and Portland dock treatments. Beach districts can pick up snow over exposed boards. Fresh non-York coastal entries prefer two resident bands, near the arrival point and farther into the district, with existing path and spacing checks. Existing local saves keep their serialized residents.

The Old Orchard Beach Boardwalk and Inland maps have registry names but no localized map message entries. The shared name lookup falls back to their registry names so the HUD, local map and save summaries can show their actual location.

Visual validation still needs an in-game walk through each district to check sign readability, building silhouettes and seams, confirm both resident groups and greetings, traverse exits in both directions, and save/reload after travel. Portland now has its first authored street surfaces. Other districts still need distinct street layouts and building silhouettes.

## Shared building kit

Seven wall tile types verified in York use a shared vertical plank finish with warmer wood and frost at the lower edge. The renderer preserves the original silhouettes and map geometry. York General Store still has its own targeted sign and amber window art. This pass does not redraw doorways, roof cutaways, or collision.

## York General Store on the playable map

Three audited wall tiles in York Village now carry the General Store sign and two amber window panels with snowy sills. The store is a scenery landmark only. The existing wall silhouettes, door, collision and render order are preserved. This is an indexed street-scale treatment based on the storefront example. Verify scale and placement on the phone.

## York landmark artwork in the main menu

The Android main menu now uses a split composition with an original York General Store illustration, large painted buttons, and a 32-bit artwork layer with indexed fallback. This introduces the landmark art in the game's live menu. District placement, collision, roof cutaways and the interior still need their own integration.

## Winter building finish

The exterior roof pass uses warm exposed roofing under patchy pale snow, with a darker ridge pattern. Wooden doors use alternating weathered plank tones while retaining cool hardware colors. Both finishes preserve native transparency and special palette indices. Verify roof joins and alternating door frames in York on Android.

## HUD reference artwork pass

The left collapsible rail and vitals now use the packaged icons from the approved HUD reference. Each icon sits with a live text label, and the shortcuts keep their existing touch and keyboard actions. The health, AP and XP icons use the same colors and positions as their live meters. Device checks should cover font fit at 640×480, readability and button press feedback.

## Higher-contrast HUD

The vitals chassis now uses its original 32-bit artwork, overlaid by brighter meter rails, visible fill tips and a distinct armor and level footer. Primary combat buttons use larger lettering, warm highlight rules and a lower pressed text position. Button events, hitboxes and disabled states are preserved. Verify pressed text, low HP readability, and live updates on Android.

## True-color painted panels

Options, Field Journal and Derived Stats now submit their painted panel backdrops in 32-bit RGBA with fixed-width bevels. The indexed copy remains available for compatibility, and later text and controls remain native. This pass changes interface surfaces only. World scenery and character art need separate original replacements.

## Original asset replacement

The goal is an original Maine HUD, menus and visual assets on the existing engine. The Character Record now opens a painted Derived Stats page for the ten live engine stats, character level and unspent points. Full Record still reaches native details and export while those screens are migrated. Remaining graphic replacements include legacy interface dependencies, character animation sets, town scenery and world map artwork.

## Companion travel persistence

Follow stays active across district transitions and saves. Wait stays active when reloading in the same district and clears when you leave. The HUD shows Follow and Wait badges. TRV3 retains travel information from TRV1 and TRV2 and appends companion orders keyed by prototype. Phone checks should cover save and reload with both orders and crossing a district exit with Follow active.

## Companion travel orders

The companion HUD command panel now shows the local travel order and offers Follow Here and Wait Here. Follow uses native path movement outside combat and Wait cancels an active follow move. These orders apply to the current district and session. Map transitions and reloading use the engine's normal party placement and begin with standard travel behavior. Phone tests should verify both orders, path blockers, combat entry, and loading or traveling to another district.

## Level-up from the Character Record

Pending perks can be compared and selected from the Perks tab. That tab shows the eligible count and unspent skill points, and the owned list refreshes after a selection. SPECIAL shows equipped armor contribution to AC. The detailed record retains the native perk picker. An empty perk list and cancellation of Tag or Mutate keep the pending perk available. Test level-up with a pending perk, skill spending, defer and return, and a cancelled sub-picker on Android.

The [level-up Android build](https://github.com/me1983jt/RPG/actions/runs/47569788662) passed preflight, ARM64 compilation, and signature verification. The [tester ZIP](https://github.com/me1983jt/RPG/actions/runs/47569788662/artifacts/15954390131) contains the APK, matching game data, and checksums. On a phone, enter York, verify the collapsed navigation and End Turn, then open Character Record with a pending perk and check defer, compare, choose, and cancel. Verify export and restore using a separate empty save folder. Phone runtime checks are pending.

## Compact HUD and combat controls

Combat actions now sit above equipment on the right. End Turn has a larger painted face, and companion cards sit above this area. The navigation rail starts folded until opened. The minimap keeps date and time visible and gives a pinned destination its own cyan line. Verify the 640×480 layout with four companions and combat active, plus navigation, pin visibility, and touch targets on Android.

## Save backups and HUD readability

The Android launch menu can export save slots to a ZIP and restore into empty default save storage after game-data setup. This preserves slot files and companion prototypes. Restore stages and validates paths and headers before publication. Existing saves are protected. Custom master patch directories are outside the backup scope. Keep the export on shared storage before uninstalling an older build.

The coastal workflow reads a reusable debug keystore from the repository's `MFW_TEST_KEYSTORE_BASE64` Actions secret if configured. The key must use alias `androiddebugkey` and Android's standard debug store and key password. Keep the private key and its backup outside the repository. Without the secret, GitHub uses its normal runner debug key, so signature compatibility varies by build.

The HUD aligns the numbers beside the color-coded health, action and experience meters and groups armor and level along the bottom. The character record shows current SPECIAL with its bonus and brings unspent skill points onto the other tabs. The perk picker has a painted control strip with larger Choose and Back buttons. Verify text and touch on Android as well as the first export and restore through the device file picker.

## Companion commands, portrait frames and tap-to-offer

The companion portrait opens a command panel with Talk, Inventory and two supported combat-distance commands. The panel shows the current combat distance and disables unsupported actions. The separate inventory shortcut remains available. These commands change combat tactics only.

Conversations use a painted portrait surround and companion dispositions use painted controls with native radio state. In trade hand mode, tap a player or merchant item to see its stack count and base value, then confirm to move it to the offer. Stacks still use the quantity picker. Dragging and final barter still use the native transfer and price checks. Device checks should cover a cancelled offer, a split stack, a swipe, and combat distance choices on multiple companions.

## Missing Shipment and pinned leads

Talk to Blair Clarke at Kittery yard, ask Avery Frost at the Portland docks for the damaged tally, and return to Blair. Repair 45 or higher resolves the ledger at the final conversation. Other characters can finish by reporting the diversion. The journal records the outcome. The tally is tracked as quest state.

Pin one lead or the shipment from the Travel Journal. The minimap footer shows the target in the time row, and the Local Map paints direct matching explored exits cyan. Use the world map between towns. The pin and quest stage use previously unused bits in TRV2 and keep existing travel and merchant data intact.

## Inventory drag feedback and shop directions

The source inventory slot gets an amber outline while an item is held. This uses the existing drag index, so the outline clears on redraw after drop or cancel. Kittery and Portland traders explain their different supplies and three-day restock, and Quinn Dyer points travelers toward Casey Frost at the docks. The previous terrain, restock and Android input build passed preflight, ARM64 compilation and signature verification in [run 47533775463](https://github.com/me1983jt/RPG/actions/runs/47533775463).

## Coastal terrain, stock and Android touch

Outdoor pavement at Kittery's yard blends with grit. Portland port hardstand picks up worn timber tones, and Old Orchard Beach boardwalk wood blends with snow. This pass uses existing projected textures. Scenery and buildings retain their existing artwork.

The Kittery yard foreman and Portland dock trader have distinct inventory lists and top up to fixed quantities every three in-game days on conversation. TRV2 stores both stock dates, and reads TRV1 with a three-day wait starting at the first post-upgrade conversation for existing merchants.

Gesture recognition allows more finger jitter and suppresses click events when a swipe exceeds the threshold before release. Android long-press begins at the touched item rather than the old cursor location. Android Back sends Escape to the active engine screen. Verify tapping and deliberate hold-and-drag on hardware, and check Back across nested panels and gameplay.

## Coastal exploration follow-up

The travel journal now has All, Open and Reached filters and four entries per page. Three more leads connect the port to Congress Street, Wells to Ogunquit, and Ogunquit to Old Orchard Beach. Existing lead and merchant save bits retain their meanings. The local map has a button for its legend and uses the map registry filename when a destination has no localized title. Phone checks should include reaching a destination, filtering journal entries and tapping an exit with a missing title.

## Travel and character-record pass

The trail records a nine-by-nine neighborhood around the player's path by map and elevation. Local Map and HUD Minimap shade the explored ground even without a scenery object. Tap an amber exit to identify its destination. An exit to the previous district gets a larger mark during the current session. Travel Journal opens from the local map and tracks four coastal leads when the existing residents mention them.

The York pavement pass blends a second worn asphalt texture and patches of slush while leaving marked native tiles protected. The Kittery yard foreman and Portland dock trader open the existing barter window with a one-time supply stock. The in-game Field Record now opens on SPECIAL and includes a Perks tab with ranks and descriptions. Existing level-up and detailed-record paths remain available.

Travel and trader state append a checksummed section after the existing Maine save extension. Older Maine saves load with an empty trail and journal. Keep a copy before saving in this version if you plan to return to an earlier APK. Verify physical touch on exits and journal buttons, a return trip between districts, barter purchases and closing with items on either offer table, level-up, and save/load from both older and newly written saves.

Verification: portable preflight and native syntax checks passed. A host test of the real travel save code verified map and elevation isolation, lead arrival, older extension loading, round-trip persistence, and rejection of a damaged travel section. [Android build 47522325910](https://github.com/me1983jt/RPG/actions/runs/47522325910) passed preflight, ARM64 compilation and signature verification. The [v10 tester ZIP](https://chatgpt.com/library?file_id=libfile_ea3ded90250c8191b4159a3de3751746&account_id=personal) matches the workflow digest and all packaged checksums. Phone interaction and visual checks remain open.

## Map, road shoulders and coastal dialogue

The local map and HUD minimap mark explored exits in amber. Terrain colors sample ground under seen static objects using the live tile registry. Empty areas without seen map objects can still have gaps. Road shoulders vary between exposed grit and snow cover using the existing weathering field and regional bias. Native road markings are retained. Twelve existing contacts in Kittery, Portland, Biddeford, Wells, Ogunquit and Old Orchard Beach offer local observations or directions through their existing greeting path. This pass adds no new vendors or quest chains.

## Dialogue and companion tactics

The dialogue response area and side controls now use Maine's painted panels and separate Trade, Review, and Party controls. Conversation Log uses a wider transcript, Earlier and Later controls, mouse-wheel scrolling, and clear speaker labels. The stock talking-head viewport remains in use. Dialogue replies use distinct touch event IDs and larger hit areas for visible answers. The original keyboard shortcuts and script callbacks remain wired.

The companion control screen has larger Back, Trade, Best Weapon, and Best Armor controls. Companion Tactics uses two columns with the current values shown next to their controls. Its picker uses full-row buttons, disables settings the companion does not support, and passes the stored AI value through the existing setter. Check the companion's displayed choice, close and reopen the panel, and verify the same selection is shown. The disposition art in the companion control screen still needs an original artwork pass.

Validation: Full portable preflight passed locally and in GitHub Actions. A Linux offscreen smoke test with the original data selected a preset, chose a background and profession, entered York map 181, opened and closed a synthetic reply using the dialogue event handler, and saved and reloaded on map 181. AddressSanitizer and UndefinedBehaviorSanitizer checks covered the pixel bounds of eight painted surfaces. The smoke test used injected input and does not establish touch, audio, or visual behavior on Android.

[Android workflow run 47467641299](https://github.com/me1983jt/RPG/actions/runs/47467641299) built and signature-verified the ARM64 APK for source commit `ac1bc945de029770a0d11aa11a8cfec15fdac6c3`. The [v8 tester ZIP](https://chatgpt.com/library?file_id=libfile_4ed5339c83748191953334784068dcdc&account_id=personal) was checked against the artifact digest and all three packaged checksums. Its patch and configuration match v7. The debug signing certificate changed, so back up saves before replacing v7. On Android, verify a complete conversation, paged reply, response taps, review scroll and Back, companion tactics, then barter and return to the map.

## Merchant and companion trading

The trade panel now uses the Maine painted frame, labeled inventory and offer columns, and larger Trade and Back controls. The original barter and companion exchange handlers compute prices or weights and move the items. Scroll and Take All buttons across the inventory screens now use painted button states, and trade drag targets align with the visible columns. The layout check found no overlap among the 640×190 trade columns, portrait areas, and controls. GitHub Actions run [47459781578](https://github.com/me1983jt/RPG/actions/runs/47459781578) passed full preflight, ARM64 APK build and signature verification for `e3ec75b8a16b1052c64bb4480899f84f0a61a995`. Artifact `15906308465` archive SHA-256 `2e703504e2938abc6dd918bcd267e6ebc76dfaa98e65e913a210b21e21e98e3f` and all three staged checksums matched. Tester package `MFW-Coastal-Android-test-v7.zip` includes the v6 changes. Android trade and inventory interactions still need device verification. The debug certificate differs from both v5 and v6. Back up existing saves before uninstalling either build to install v7.

## Inventory picker and quantity controls

The backpack, companion transfer, and item picker use the same painted frame and headings. The backpack now redraws worn-metal surfaces when dragging and examining items. Two-handed item art is centered over both hand slots. An item context menu now restores the live pixels behind it and clamps to its window edges. The quantity and timer prompts use a painted modal, readable counts and wide touch controls. Existing keyboard shortcuts, integer limits, transfer rules and hold-to-repeat behavior remain wired to the original handlers. Android interaction checks are pending. GitHub Actions run [47459197079](https://github.com/me1983jt/RPG/actions/runs/47459197079) passed full preflight, ARM64 APK build and signature verification for `9907b5dc1b2eb0a60b8f14e4030cff0e7f21ac66`. Artifact `15905592934` and all three package checksums were verified. The v6 tester ZIP has a different debug certificate from v5.

## Floating equipment and combat HUD

The world viewport now extends to the bottom edge. Vitals and the log moved to the lower left, the equipment card and its Swap and Mode touch buttons sit on the lower right, and recruited companion cards sit one row above. Maine panel art replaces the connected interface bar, combat curtains and lamps, and condition connectors. Condition badges appear below the minimap. The equipment card shows the active item sprite, action mode, AP cost, ammunition or item charges from live state. Its primary action uses the existing item path, and both Mode and right-click cycle the existing modes. Combat, End Turn and End Fight use the same game events as their keyboard equivalents. HUD input is separated from map input using visible window hit testing. The saved interface fields retain their existing order and types.

This pass retires the legacy high-resolution interface bar width, side art and reserved viewport options. Device checks should cover both minimum-width and wider layouts, tapping exposed map between cards, combat turn transitions, swapping hands, cycling action modes, changing ammunition and leaving combat. The automated layout check passed at 640×480, 854×480, 960×540, and 1024×768 with four companion cards and five badges. Android device verification is pending.

GitHub Actions run [47456581042](https://github.com/me1983jt/RPG/actions/runs/47456581042) passed full preflight, ARM64 compilation and signature verification for source `5b8a749e95387b3af1c00a9d28afc854db8c58fa`. Artifact `15904753473` has archive SHA-256 `7964ee8156fad480f1ab38c75bdfeaf503b998993d5ce1fd40754fad53020088`. The APK and both package data checksums were independently verified. The v5 and v4 debug APK signing certificates differ, so v5 cannot install as an in-place update over v4. Keep existing saves backed up before replacing the installed debug app. The original game data and the included patch and configuration are the same as v4.

## Dec 5 UI continuation — companion loot window

The shared companion/loot inventory now opens with Maine's painted window frame, inset worn-metal body wells, and two matching item columns. Slot and body-view redraws during transfers/rotation, plus the carried-weight readouts, use the new surfaces so the old interface 114 background is no longer needed in these paths. Existing inventory data, controls, drag/drop behavior and event handling are preserved. This is the first companion inventory skin pass; its layout and live Android touch behavior still need review.

Validation: `git diff --check` passed. Local `python3 tests/preflight.py` passed the C++ test suite, registry/prototype/district audits and 55-artwork manifest check, then stopped at Java importer validation because `javac` is unavailable. GitHub Actions run [47454441364](https://github.com/me1983jt/RPG/actions/runs/47454441364), for code commit `aa881f9097511a73d2d516f30ff0e25ef2531208`, passed the complete preflight, ARM64 debug APK build and signature verification. Artifact `15904615279` contains `MFW-Coastal-debug.apk`, `Game-Data/patch001.dat`, `Game-Data/ddraw.ini` and `SHA256SUMS`; archive SHA-256 `f23f0699833e6cf8ac542cf4491e529677e986b2120862ace6cd79fa27dbbcd8`. All three staged file checksums passed locally; APK SHA-256 `0155963eeb1ec4b1d004955d66e55d8543fe345f7cc73730bad95036299a6af7`. Tester bundle `MFW-Coastal-Android-test-v4.zip` is available. Device launch, visuals, companion inventory touch, and gameplay remain unverified.

## Authoritative checkpoint
Use directory coastal/ on this artwork checkpoint, based on alpha32-york-playable at c1d3d6f. Do not restart, reimport v30 over newer work, or recreate completed systems. v30 was fully imported at 1645011; archive SHA256 b8dfb9abde6b71dc0caa60a0415631a81e0e31463f26aa0c34ee740f3ff49047. Recovery branch archive/pre-cleanup-2026-12-04 must remain intact. Read README.md, READ-FIRST.txt and historical backup notes. Work independently; no Grok. Actual source changes, not repeated plans or mockups.

## UI integration progress

The activity log has now been moved out of the continuous interface bar into a separate 200x60 floating window. It uses the packaged painted log panel and keeps the existing message history, automatic scroll behavior, and tap-to-scroll callbacks. Its text is inset inside the artwork and the window follows the interface bar's existing hide/show lifecycle. Removed the old inset log frame from the shared bar. The local shell lacked `javac` and SDL headers, so validation ran on the configured GitHub Actions toolchain. Android visual/touch verification remains required.

Live HP, AP, XP and armor class are now rendered in a separate 150x74 floating vitals panel to the left of the log. Its values and meters refresh from current character/combat state. The two cards sit beside the existing collapsible navigation cluster above the legacy interaction controls; the rest of the old bottom bar is still present.

Checkpoint `47048cae29c16e47cd17c14227ec12dcd4fc7945`: GitHub Actions run `47448971617` passed full preflight, ARM64 debug APK build, APK signature verification and tester-data staging. Artifact `15902350200` contains `MFW-Coastal-debug.apk` plus matching `patch001.dat`, `ddraw.ini` and `SHA256SUMS`; downloaded artifact digest `b9d4c284e41d0e87b75275361756f3d397add26316af753de6c439bb79801064` and all included file checksums were verified. The current `MFW-Coastal-Android-test-v2.zip` Library file contains this build. Android device launch, UI appearance and touch behavior remain untested.

The latest pass removes the classic AP lamp strip; its legacy FRM loads and rendering path are removed, and AP changes refresh the floating numeric meter. Each recruited companion card now has a separate inventory icon/button routed to the existing party-looting inventory window, while tapping the rest of the card still talks to the companion. This action path compiled, but requires in-game Android testing to verify touch targeting and inventory behavior.

Checkpoint `c0beeeb5bf23466f1e233d59d0d2a48a4137d637`: GitHub Actions run `47450192261` passed the full preflight, ARM64 debug APK build, signature verification and data packaging. Artifact `15902256645` was downloaded; its archive SHA-256 `f96d688515c2d016fddbcb08f9dd5f97ce46318db51833d990494e887bf591cc` and all `SHA256SUMS` entries were verified. The current tester file is `MFW-Coastal-Android-test-v3.zip`. Android visual, touch and gameplay checks remain outstanding.

The first integration pass uses the original painted normal, pressed and disabled faces for the shared menu buttons and HUD shortcuts. Main Menu uses the painted normal and pressed faces. The active item panel uses the same art while preserving the native item and ammo overlay. The HUD shortcuts are now a single collapsible stack on the left. Tapping the live minimap opens the existing local map and follows the same enabled state as the Map button.

The HUD shows live HP, AP, XP and armor class in an independent painted panel, plus the independent scrollable activity-log panel above the game world. The AP lamp strip is removed; the native ammo count and interaction buttons remain in their existing locations.

The painted window and modal frames now cover the tabbed character editor, Character Setup, normal inventory, the options and preferences windows, journal, save/load and common confirmations. Character tabs use the selected face. Dialogue Trade, Review and Party controls use labeled painted faces with their existing callbacks.

The HUD shows up to four recruited companions on the current elevation with their standing sprites and live health. Tapping a card starts the existing conversation for that actor; a separate inventory icon is wired to open that companion's inventory. The minimap shows location, date, and time. The local map uses the painted frame and a labeled detail toggle.

Remaining work includes finishing the companion inventory layout and remaining menus, binding pressed/selected/disabled states throughout the remaining screens, removing other legacy graphics, and Android touch and gameplay verification. Keep this branch as a source checkpoint until the tester package contains the complete UI pass.

## UI artwork checkpoint

Use the [December 4 final-game HUD reference](maine/art/ui/reference-hud.png) as the visual target. The screenshot establishes both the winter-world look and the UI layout. This checkpoint advances the interface artwork. Resume terrain work after the UI pass, per the existing priority.

The [artwork overview](maine/art/ui/artwork-overview.png) shows what is actually packaged. Every asset is stored as an individual 2x RGBA8 file in the Android assets directory. There are 55 verified-size assets covering floating HUD panels, minimap frame, companion frame, three meters and an empty track, window and modal shells, the wood heading, two control shapes in all four states, icons and two full backdrops. See the [asset manifest and screen mapping](maine/art/ui/README.md). Character portraits, equipment sprites, controls' labels, the map and navigation markers draw from gameplay state.

Main Menu and Field Skills load their new painted backgrounds on Android through SDL's bundled-asset support. The backdrop falls back to the existing material renderer when loading fails. Masked native button rectangles and the compositor's native-pixel check keep controls and labels visible. Pressed, selected and disabled textures are included as static assets. They still need event-state binding across the menus.

Validation for this checkpoint: all 17 portable C++ tests, three world/data audits, the 55-artwork manifest, and Java DAT/importer checks passed. The Linux engine compiled and linked. Android launch, touch, final visuals and gameplay still need device verification.

Next integration pass: apply the controls and original window frames to character selection/creation, More Options, character record, inventory, dialogue, trading, journal, companions, local and world maps, settings, save/load and confirmations. Implement the floating HUD and one collapsible left navigation cluster. Keep the top-right minimap interactive using live geometry. Match the screenshot's independent companion cards with live recruited actors, portrait, current health and inventory access. Reuse existing actions and button focus. Verify Begin Journey, save/load, all menus, touch and Back on Android before replacing the classic fallback paths or publishing a tester APK.

## Current priority: finish original UI artwork, then implement all interfaces
User approved a realistic hand-painted isometric winter Maine reference, worn brown oxidized metal, chipped olive paint, restrained wood accents, ivory lettering, depth, soft shadows, irregular weathering. No flat solid surfaces, obvious repeating patterns, square buttons or legacy red indicator buttons. Raised rounded/clipped controls with normal, pressed, selected and disabled states. Original layouts rather than recolored Fallout screens. Preserve all existing gameplay functions and mobile touch usability.
Approved final HUD concept generation reference 3c1f50e2-8993-4f91-83ec-086ad0447074; menu concept collage 64b2d7b9-233c-465d-afbe-f364dd520a53 (reference identifiers only; images not verified in repo; retrieve original chat images, do not treat collage as shipped UI). Existing README links earlier reference images. The collage includes unsupported condition/settings: omit them.
HUD: independent floating bottom panels for HP/AP/XP, log, existing active equipment and contextual controls, no continuous connected bar, no unimplemented quick slots. Bottom-right individual companion portrait panels ONLY for recruited companions, each with health and existing inventory/menu access; no player portrait, empty placeholders or common frame. Compact top-right full-color minimap with location/day/time/temperature (informational only), no duplicate navigation or separate location banner. Collapsible navigation, tap minimap opens local map. Actual geometry/exploration and terrain colors: roads brown/charcoal, buildings gray/brown, forest olive, water slate blue, snow pale gray, unexplored dark, ivory directional marker. Larger local/world maps consistent.
All screens: main menu, character selection/creation, attributes/skills/traits, More Options (age/gender/derived stats/save/load/export/reset), character record, Field Skills, inventory/equipment, dialogue, trading, journal/quests, companion controls, local/world map, settings/preferences, save/load, confirmation popups and HUD. Replace redundant classic creation screen only after feature parity. Preserve event mappings, input focus, back/cancel, text entry, save compatibility and native fallback.
Asset deliverable: individual 32-bit RGBA assets with transparency, exact logical and physical dimensions, states, filenames, manifest and packaging. Separate text from artwork for dynamic labels. Do not claim concept screenshots are final assets. The reusable UI artwork kit is packaged. Use the manifest and mapping below when wiring and testing every screen. Do not expand terrain work until UI complete.

## Recent actual commits (not all tested)
4318c1c true-color UI independent of world enhanced scaling, [Maine] TrueColorUI.
679066e reusable true-color material panel and host test.
fb00255 interface.cc top trim; Actions 47418577480 passed preflight/ARM64 build/tester files.
71ab8b0 Field Skills frame; 926c068 masked panels; 9f5285e Field Skills full background protects title/buttons. Actions 47419891430 passed preflight and APK.
23c4a6e artwork RGBA support; 5aa56b3 tests; 38477fd rawArtwork byte validation; 28b3a26 tests; e995e0d loadArtwork exact byte validation; cb6467c optional Field Skills artwork path. See maine/art/ui/README.md: field-skills.rgba 828x564 physical / 414x282 logical, 1867968 bytes, RGBA8 top-down straight alpha. That commit shipped the loader only. The artwork checkpoint above adds the packaged file.
eceb46d minimap discovered scenery and warm indexed colors; 513392a masked frame; 1648cb2 RGBA interior. Current map is NOT actual full terrain cartography: only seen walls/scenery and marker. Verify artwork signature, buffer pitch, wood material symbol and hash usage compile; verify layer overlap, fallback and performance. hd-ui put erases transparent cells within submitted rectangle; register frame before separate interior.
b3c8b2f material-ui.h multiscale patina and directional shading.
dc79f76 mainmenu.cc masked true-color background, protects navigation/title/footer.
529fe37 menu-button.h embossed text and pressed displacement.
The latest floating-vitals code was compiled and packaged by the CI run recorded above. Earlier integrations still need Android device verification; do not treat an APK build as proof of visual layout or touch behavior.
Core files engine/src/maine/{material-ui.h,true-color-ui.h,hd-ui.h,menu-button.h}, engine/src/{svga.cc,interface.cc,mainmenu.cc,skilldex.cc,character_editor.cc,options.cc}. Existing UI renderer supports 2x RGBA window-local layers, indexed fallback and native-pixel checks; current per-frame texture allocations may need optimization. Existing menus partially converted, not full redesign. Keep source/asset changes and tests together.

## Validation gates
From coastal/ run python3 tests/preflight.py (Python, g++, JDK); workflow .github/workflows/maine-coastal.yml builds ARM64 debug APK and stages matching data. Inspect actual workflow results; do not report success before verified. Fresh Android character: Begin Journey must enter gameplay, not return to main menu; test character creation all fields, touch, all buttons/tabs/back, inventory, dialogue, maps, companion panels, travel, NPC greetings, save/load and return to York. Verify visual appearance on phone, no red legacy buttons, clipping, repeating textures or flat controls. Preserve recovery branch and update handoff after every meaningful checkpoint.

## Earlier checkpoint retained for history
The following historical notes describe v30 BEFORE the complete source import and later UI work. Their statements about missing source/APK are superseded by README and the current checkpoint above. Preserve technical details and unresolved terrain limitations.

# Maine Frozen Wasteland — v30, 2026-12-04
Start from this complete checkpoint, not v116 or earlier coastal builds. Read READ-FIRST.txt for cumulative history. v30 supersedes v29 Audit Fixes. Preserve Game-Data and population files; no map changes in v29.

## Current state
600 original projected flooring textures embedded in engine/src/maine/floor-library-data.h. Rendering integration in engine/src/tile.cc; classification, snow fields, palette conversion in engine/src/maine/floor-library.h. v29 restricts snow blending to grass family, prioritizes explicit natural materials over generic tile/floor names, recognizes forest and soil terms, and protects roofed natural materials. Nine host flooring tests passed, including new tests/floor-audit-regression.cpp. Run each with g++ -std=c++17 -O1 -Iengine/src tests/NAME.cpp -o /tmp/NAME, then execute. Names: floor-audit-regression, floor-classification, floor-continuity, floor-library, original-floor, regional-floor, road-material, terrain-blend, terrain-coherence.

## Do not redo
Coastal patch contains 967 entries, 69 areas, 217 entrance references, 265 NPC prototypes; scenery passes v18/v19 added 252 objects across 11 districts. OOB connections corrected v17. Preserve all work. 18 coastal districts across York, Kittery, Portland, Biddeford, Wells, Ogunquit, Old Orchard Beach; target York quality with distinct local identity. Buildings within district maps, not separate interiors. UI olive drab, rusty gunmetal, wood, Fallout style. Original asset replacement goal: all Maine-themed art, floors first. Paused systems: crafting, random events, advanced weather, HD upgrades, standalone conversion, hunger/thirst, fatigue, temperature, extra York quests. No Grok.

## Next work / blockers
Original master.dat, color.pal, tiles.lst and reference tile masks needed for reliable full replacement. Roof heuristic is provisional; animated/special/nonstandard tiles retain native art; 120 transition textures not explicitly selected; palette performance and visual seams unverified. Do not blindly replace special tiles or change native masks. Full engine/Android compilation and runtime not verified (missing local SDL/SDK dependencies). Test startup, character creation, travel, save/load, floor rendering and NPC placement on Android before calling playable. Do not claim all flooring replaced. No APK produced. Use fresh saves for testing. GitHub handoff note alone is not a full source upload; verify archive availability and checksum before resuming.

## v30 preflight checkpoint
Supersedes v29. Added per-render memoization of fallback palette matching (not benchmarked on Android), and tests/preflight.py to compile and run all 15 portable C++ tests, registry/prototype/district audits and Java importer tests. Run `python tests/preflight.py` from source root; results in tests/preflight-v30.log. No game-data changes. Android build/runtime, actual NPC spawning, visual flooring and UI still unverified. Obtain v30 archive before editing; GitHub older source is not authoritative.

York Village polish follow-up
- The 32-bit terrain renderer darkens the loading apron under the storefront and paints two continuous wheel tracks on the checked road rows in front.
- The storefront paint now shades beneath the awning and keeps that shadow above the shop windows.
- Eligible York Village residents receive shorter idle intervals and can walk a second hex when the route stays open.
- The activity log fits between the vitals and equipment cards and wraps to its available width.

Southern Coast public spaces
- All 18 coastal districts get streetlights, benches, wells, and fence runs. Thirteen residential and working districts also get rows of crops.
- The tester DAT builds on the approved closed-house map update. The placement script checks the reachable area from each arrival before and after adding the new scenery and leaves exit grids and scripts intact.
- Street props use existing Fallout 2 scenery prototypes. The wells, benches and crops are scenery. Streetlights have a static light radius.
- To reproduce the checked-in DAT, pass the approved closed-house DAT as the source to tests/build_coastal_public_spaces.py.

## Maine title screen and 32-bit UI pass

The title screen uses a left-hand York illustration and a vertical action stack led by Begin Journey. The button events and keyboard bindings follow the original action indices. The title actions, pause and options, dialogue surfaces, barter frame, local map, journal insets, character record and setup windows, and HUD activity log, condition strip, companion, vitals, navigation and equipment frames now register their painted surfaces with the 2x RGBA compositor. Text, item art and live interface values still use the engine's existing native draw calls. Check mobile legibility, pressed states, nested popups and redraws during a phone playtest.

## Interface layout replacement

The HUD opens its Field Kit shortcuts in a compact two-column drawer and gives equipment a separate row of full-size slot and mode controls above its card. Combat controls and companion cards sit above that row. Field Journal opens directly to tasks and uses a button grid and plain date and time typography in place of the legacy logo and number art. Rest, local maps, archives, and holiday information remain wired to their existing data. The title screen drops the inherited footer. Trading, save/load, and several smaller dialogs still need independent layout work and a mobile interaction pass.

The save and resume screens now use a two-column grid of ten save cards with their preview and metadata in a separate pane. The local map has its own map sheet and right-side controls. It no longer requires the original Automap interface art. Validate save-slot selection, preview refresh, keyboard navigation, map exit markers and the scanner in a live Android session.

Southern Coast ground detail
- The thirteen planted plots now draw furrowed soil under their existing crop rows. The effect uses the planted footprint recorded in the current map archive and applies only to outdoor ground placeholders.
- Old Port gains a plank surface in its fenced cargo sorting yard. Biddeford gains a paved apron around the mill-office well.

The Trading Post places inventory and offer columns on a dedicated board, gives each column its own scroll controls below the slots, and moves transaction actions into a shared footer. The save-name prompt has a centered, wider layout with its own text field and full-size actions. Verify merchant and companion trade, cancellation and note entry on Android.

Conversation layout
- Speaker replies and response choices have wider, taller panels. Choices have individual separators. Trade, Review, and companion controls occupy the right rail with funds shown above them.
- Existing script choices and event handling remain in place. Check multi-page dialogue, reply scrolling, and the return from trade and companion commands on a phone.

Shared confirmation and message prompts now size themselves around wrapped text, center at the active resolution, and use a wide action footer. The generic prompt no longer locks legacy medium or large dialog artwork. Verify short alerts, YES/NO, and multiline text on Android.
