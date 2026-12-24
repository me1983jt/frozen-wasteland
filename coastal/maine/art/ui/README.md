# Maine Frozen Wasteland UI artwork

[Final HUD target](reference-hud.png) · [Individual asset preview](artwork-overview.png) · [Asset manifest](../../../engine/os/android/app/src/main/assets/maine/art/ui/manifest.json)

The reference sets the visual target for the whole game. The artwork here covers the UI surfaces and controls. Use separate floating panels over the live world, weathered metal frames, worn olive control plates, small wood accents, and ivory dynamic labels.

All 55 files in the manifest are tightly packed, top-down straight-alpha RGBA8 at twice logical resolution. Android includes them under `maine/art/ui/`. The manifest records dimensions, byte counts, checksums and logical slice insets where applicable. Slice insets are in left, top, right, bottom order. Preserve corners when resizing the framed components. Titles, numbers, action labels, map markers and NPC portraits belong in live UI layers.

## Where the pieces go

| Surface | Artwork |
| --- | --- |
| Main menu | `main-menu.rgba`, wide controls, native titles and actions |
| Character selection, creation, More Options and record | Window frame, inset wells, wood heading, wide and icon controls |
| Field Skills | `field-skills.rgba`, wide controls |
| Inventory, equipment, trading and companions | Window frame, inset wells, wide and icon controls |
| Dialogue and journal | Window or modal frame, inset wells, wood heading, wide controls |
| Local and world maps | Window frame, inset, map and directional icons. Render map from live map data |
| Settings, save/load, confirmations and quantity prompts | Window or modal frame, inset well, wide and icon controls |
| HUD | Floating vitals, activity log, equipment, context action, conditions, minimap and companion panels |
| HUD navigation and meters | Compact face in each control state, transparent icons and separate meter fills |

Use only one navigation cluster, with a collapse control at the left. Keep the top-right map live and pair it with compact location, day, time and informational temperature fields. Stack independent recruited companion cards at the right of the bottom edge when needed. Use live actor art, current health and the existing inventory action. Show the active item and its live count in the equipment card. Use existing combat and contextual events. Menu labels and touched regions stay independent of the artwork dimensions.

The current code loads the Field Skills and main-menu backdrops through SDL on Android, with a native procedural fallback. The remaining pieces are packaged and available for the next integration pass. The original reference and artwork preview live outside the APK asset directory.
