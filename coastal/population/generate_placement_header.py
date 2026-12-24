import json
from pathlib import Path
root=Path(__file__).resolve().parents[1]
rows=json.loads((root/'population/prototype-overlay/registry.json').read_text())
assert len(rows)==265 and len({r['prototype_id'] for r in rows})==265
out=['#pragma once','#include "population-audit.h"','namespace maine::population {','struct ResidentSlot { int map; int pid; };','inline constexpr ResidentSlot slots[] = {']
out += [f'    {{{r["map_id"]}, {r["prototype_id"]}}},' for r in rows]
out += ['};','// Existing residents consume target slots. Never schedule on saved maps.','template<class Emit> int plan(int map, int existing, bool saved, Emit emit) {','    if (saved || existing < 0 || target(map) == 0) return 0;','    int skip = existing, count = 0;','    for (const auto& slot : slots) {','        if (slot.map != map) continue;','        if (skip > 0) { --skip; continue; }','        if (emit(slot.pid)) ++count;','    }','    return count;','}','}']
(root/'engine/src/maine/population-placement.h').write_text('\n'.join(out)+'\n')
