# December 21 inventory art and legacy-data cleanup

The updated Coastal APK automatically imports patch002.dat and maine-env.pack
from the selected game-data folder. The inventory renderer reads the 30 new
full-color icons from maine-env.pack. Blueberry Pie is connected to its new
icon. The other icons are available for item assignments. The numbered patch
registers all 654 art files without editing town layouts.

## Keep the existing game-data layout

Put patch002.dat and maine-env.pack from the inventory ZIP beside patch001.dat
and retain patch000.dat. On the previous APK, use the loose maine-hd-ui folder
included in the ZIP for full-color inventory and copy patch002.dat manually
into the active game-data folder. Back up an existing overlay before replacing it.

## Prepare a fresh installation without patch000.dat

Use a copy of your own game data and run the companion script:

```sh
python3 merge_patch000.py path/to/game-data path/to/art/patch002.dat path/to/fresh-folder/patch002.dat
```

The fresh folder should also contain your master.dat, critter.dat,
Entrance Fit patch001.dat, ddraw.ini and the art ZIP's maine-env.pack.
Select this folder using the updated APK. The script checks the exact inputs
for this release and copies the 440 unshadowed legacy entries into the new
overlay with the same lookup results. Keep your original game-data folder as
a backup. The updated importer accepts the legacy layout as well.

The source and art package contain no copied legacy patch payloads. The
consolidation is performed locally from your own copy of the game.
