# Side Notes — Parked Ideas
Ideas discussed but not yet implemented. Pick these up when ready.

## Day-Night Cycle with Working Lamps (parked Dec 26, 2026)
Lamps are currently scenery only. Make them story: each town's lamp oil comes from one source, and when the collector's tax hits, the lamps go out first. A town with dark streets is a town the raiders already marked. Gives the player a visible reason to care about trade routes beyond scrap — you're keeping the light on, literally.

**Implementation estimate:** ~40 minutes total.
- Flag logic wiring lamp state to ripple flags: ~10 min
- Visual: lamps actually go dark on map tiles instead of tracking a bool: ~15-20 min (touches render path)
- Dialogue lines for the lamp-keeper in each core town: ~5 min
- Commit: ~5 min

**Depends on:** ripple flags (seedFailed, sawFailed, deliveryFailed) already in save format at version 10.
