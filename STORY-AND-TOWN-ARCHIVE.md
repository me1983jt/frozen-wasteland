# Maine: Frozen Wasteland — recovered story, quest, and town archive

> **Migrated from the retired `me1983jt/RPG` working location on 2026-12-26.**
>
> **Read the current canon first:** [WORLD-LORE.md](WORLD-LORE.md) and [Maine-Frozen-Wasteland-Development-Note.md](Maine-Frozen-Wasteland-Development-Note.md).
>
> This file preserves earlier recovered planning and brainstorming so useful ideas are not lost. It is a historical supplement, not the authority for the current playable chapter. Where this archive conflicts with the two current documents above, the current documents take precedence. Do not revive retired story concepts or treat assistant brainstorms as approved canon without checking with the user.
>
> **Current chapter:** *Who Holds the State*. The current route and voting structure are described in the development note and world lore. In particular, the current story has Jordan's late cart in York first; the vote then proceeds through Wells, Biddeford, Old Orchard, and Portland, with Portland counting. Harmony Farm is a separate journal line and does not vote. Kittery does not have a vote. See the current documents for the full town list and chapter boundaries.
>
> **Archive status labels below:** “source-documented” refers to the older source checkpoint described in this recovered note; it is not a claim that every detail remains current or has passed Android testing. Recheck the current `main` branch source before changing implementation.

---

# Maine: Frozen Wasteland — Questline & Town Information

**Purpose:** Consolidated reference for story, quests, named NPCs, towns, and world geography recovered from prior planning conversations and the current `alpha32-york-playable` source handoff.

**Status key**
- **Implemented / source-documented:** The current source handoff describes the feature as present. This does not automatically mean it has passed Android playtesting.
- **Planned / designed:** A quest or story concept was written down, but implementation is not confirmed.
- **Partial / needs verification:** Some details exist, but the complete quest, NPC placement, or town implementation is not confirmed.
- **Unknown:** No reliable written decision was recovered.

This document records existing work. It does not authorize new quests, map changes, or gameplay code changes.

---

## 1. Story overview

The project is **Maine: Frozen Wasteland**. The recovered notes establish a post-apocalyptic Maine setting with settlements connected by travel routes, local trade, residents, farms, and coastal communities.

The recovered conversations do **not** establish a complete main plot, opening event, central antagonist, final objective, or full ending. Those should remain open story-design items rather than being invented and treated as approved canon.

A recurring direction is to make the towns feel connected: people, supplies, repairs, discoveries, and trade can matter beyond a single settlement. Cross-town consequences are a recommended direction, not a confirmed implemented system.

## 2. Quest records

### 2.1 The Scatterseed Legacy

**Status: Planned / designed; not confirmed implemented.**

This is the clearest previously written multi-stage quest concept.

- **Story location:** Presque Isle / Aroostook County, with a trip to **Khadighar Farm in Industry, Maine**.
- **Required real-world inspiration:** Will Bonsall’s **Scatterseed Project** farm. The earlier instruction specifically said the potato mission must use this farm.
- **Core problem:** A failing harvest and the loss or threatened loss of heritage potato seed and farming knowledge.
- **Quest progression as previously outlined:**
  1. Begin with a problem involving the harvest in the Presque Isle / Aroostook area.
  2. Travel to Khadighar Farm in Industry.
  3. Recover or verify records and viable heritage seed.
  4. Restore or make use of greenhouse / farming facilities.
  5. Return and reintroduce the recovered seed.
  6. Establish a seed-exchange connection involving Industry, Harmony, and Aroostook.
- **Previously proposed rewards and outcomes:**
  - Cow Horn potatoes / heritage potato varieties.
  - A **Seed Keeper** perk.
  - A restored or functioning Scatterseed farm.
  - A wider seed and trade network.
  - Reduced food prices as a possible regional benefit.

The earlier design was described as designed but not coded. Exact objectives, dialogue, item IDs, NPC names, and implementation status still need verification.

### 2.2 York — Overdue Delivery

**Status: Source-documented implemented quest; Android gameplay verification not established by the handoff excerpt.**

The current source handoff documents an existing York delivery quest and its relationship to the evening market.

- Jordan is the York market trader.
- Jordan's normal trading hours are **08:00–18:00** after **Overdue Delivery** is complete.
- Repairing the public well's streetlamp extends trading service to **21:00**.
- Delivery dialogue remains available outside shop hours.
- The trader's talk and ambient lines reflect the schedule and explain the lamp repair when the market closes at dusk.
- Stock uses the existing one-time shipment flag.

The handoff describes Linux smoke checks for the schedule, including the delivery-completed state and the repaired / unrepaired lamp states. It explicitly says the barter UI and Android were not exercised in that check.

### 2.3 York — Public well recovery

**Status: Source-documented implemented interaction / small quest loop; Android touch and full save-slot UI not verified in the handoff.**

- The existing public well in York Village is at tile **20702**.
- Examining it provides a repair hint.
- Using it outside combat lets the player reseat the chain and tighten the crank.
- The repair takes **20 in-game minutes**, once.
- Casey and Robin approach the repaired well through normal civilian movement when the player is nearby, face the well, and have additional dialogue beside it.
- The repair state is stored in an unused bit of the Maine travel-save payload; older Maine saves default to an unrepaired well.

### 2.4 York — Streetlamp recovery

**Status: Source-documented implemented interaction / small quest loop; Android touch and full save-slot UI not verified in the handoff.**

- The broken streetlamp beside the York Village well is at tile **20508**.
- Using it repairs it in **15 in-game minutes**, once.
- The repaired lamp lights the lane from **18:00 to 06:00**.
- The repair state is stored in an unused bit of the existing Maine travel-save payload.
- A built-in lamp sprite provides fallback scenery art if the original FRM is missing.

### 2.5 Portland waterfront

**Status: Partial story / NPC notes; no complete quest chain recovered.**

Portland notes identify two named characters and their roles:
- **Casey Frost** — Portland dock office.
- **Robin Frost** — Portland chandlery.

No complete Portland quest sequence, objectives, rewards, or implementation status was recovered. Do not assume the York well characters with the names Casey and Robin are definitively the same named Portland characters until checked in the NPC data and dialogue.

### 2.6 Ogunquit

**Status: Partial town / interaction notes; no complete quest chain recovered.**

- Ogunquit is part of the Southern Coast development.
- The town/map identifier recorded in project notes is **`og1`**, map **239**.
- Shops and skill interactions were discussed.
- No complete written quest sequence or named Ogunquit quest-giver was recovered.

---

## 3. Town directory and known details

The Southern Coast development notes name these six towns:

| Town | Recovered information | Quest / story status |
|---|---|---|
| **York** | York Village maps 181–185; Jordan's market; public well; streetlamp; delivery and repair interactions. | Overdue Delivery and the well / lamp loops are source-documented. |
| **Ogunquit** | `og1`, map 239; Southern Coast work; shops and skill interactions discussed. | Partial; no complete quest chain recovered. |
| **Portland** | Dock office and chandlery; Casey Frost and Robin Frost identified. | Partial; no complete quest chain recovered. |
| **Kittery** | Southern Coast development list; lower-left area of the world map. | No specific quest recovered. |
| **Biddeford** | Southern Coast development list; also noted for a paved apron around the mill-office well. | No specific quest recovered. |
| **Wells** | Southern Coast development list. | No specific quest recovered. |
| **Old Orchard Beach** | Southern Coast development list. | No specific quest recovered. |

**Important count note:** Earlier project notes describe **18 coastal districts** across York, Kittery, Portland, Biddeford, Wells, Ogunquit, and Old Orchard Beach. The six-town list above is a list of named towns recovered in the planning summary; it is not a complete enumeration of all 18 district/map IDs.

### York map notes

- York Village is the first town standard / reference target.
- York maps **181 through 185** are identified as five York districts in the source handoff.
- The York market, well, and streetlamp interactions are documented in the current source handoff.
- Earlier planning called for residents with routines, conversations, trading, and useful town interactions. Actual NPC placement and routine coverage should be audited per map before being called complete.

### Ogunquit map notes

- Map key: **`og1`**.
- Map number: **239**.
- Earlier art handoff notes say Phase 1 and Phase 2 were completed in a local test copy. This is an art/map-development note, not proof of completed quests or NPC schedules.

---

## 4. NPC and resident notes

| Name | Known role / location | Confidence |
|---|---|---|
| **Jordan** | York market trader; trades after Overdue Delivery and follows the market schedule. | Source-documented. |
| **Casey Frost** | Portland dock office. | Previously recorded town/NPC note; confirm against current NPC data. |
| **Robin Frost** | Portland chandlery. | Previously recorded town/NPC note; confirm against current NPC data. |
| **Casey** | Approaches the repaired York Village public well with Robin and has well-side dialogue. | Source-documented behavior; identity link to Casey Frost is not confirmed. |
| **Robin** | Approaches the repaired York Village public well with Casey and has well-side dialogue. | Source-documented behavior; identity link to Robin Frost is not confirmed. |

The source handoff also records **265 NPC prototypes** in the Coastal patch. That is a prototype count, not a count of unique named characters or proof that all prototypes are placed and active in towns.

Earlier design direction for towns:
- Residents should have routines.
- NPCs should support conversation and trading.
- NPCs can introduce quests and provide local information.
- Towns should mix occupied, boarded-up, and abandoned buildings.
- Buildings should have usable interiors where intended.

These are design requirements / direction; town-by-town completion has not been established here.

---

## 5. World geography and travel

Previously recorded world-map direction:

- **Kittery** is toward the lower-left of the Maine world map.
- **Aroostook County** is toward the upper-right.
- Glaciers extend into northern and western Maine and into Canada.
- **Route 95** and **Route 2** are important travel routes.
- The Scatterseed quest concept connects the Aroostook / Presque Isle area with Khadighar Farm in Industry, and proposes a seed-exchange network involving Industry, Harmony, and Aroostook.

These are recovered geographic / planning notes. This document does not claim every route or regional connection is already implemented in the game.

---

## 6. Regional and town-building direction relevant to quests

The earlier town-development direction was to make settlements feel inhabited and distinct rather than being empty map shells.

Recorded town features and environmental details include:
- Streetlights, benches, wells, and fence runs across the 18 coastal districts.
- Rows of crops in 13 residential and working districts.
- Furrowed soil beneath planted crop rows.
- Special public-space details such as Old Port's plank cargo-sorting yard and Biddeford's paved apron around the mill-office well.
- Distinct local identity and regional visual character across towns.

These details can support future quest hooks (repairs, supplies, farming, trade, local services), but no additional quest is implied by the environmental placement alone.

---

---

## 9. Recovered settlement history, faction planning, and town-control notes

**Recovery note (2026-12-26):** This section adds material recovered from earlier planning conversations, especially discussions from November 26–29 and December 6–12. The prior conversation search did not recover a complete town-government/backstory bible. Where no ruler or history was actually named, the entry says so rather than filling the gap with invented lore.

### 9.1 The Northern Brotherhood

**Status: User-established faction concept; detailed canon still incomplete.**

- The user explicitly established the **Northern Brotherhood** as their own Maine replacement for the Brotherhood of Steel, rather than simply importing the Fallout faction unchanged.
- The user said its backstory had already been started and wanted to elaborate it.
- Power armor is part of the concept. Earlier notes also associate it with advanced technology and weapons, fortified bases, and a distinct history and leadership, but the recovered record does not provide the final leader, chain of command, founding event, exact base locations, or settled political goals.
- The Fort Kent conversation places a **secret Northern Brotherhood presence** in Fort Kent. Agents blend in with ordinary residents and traders rather than openly presenting as Brotherhood members.
- The Fort Kent notes specify combat armor for the disguised agents, not power armor. This describes their covert town presence; it does not mean the faction has no power armor.
- The detailed Fort Kent storyline, identities of the agents, their objective, and how the local presence connects to the Brotherhood's leadership remain unconfirmed.

Do not substitute the original Fallout Brotherhood's history or leadership for the user's Maine faction.

### 9.2 Fort Kent

**Status: Secret faction presence established in planning; town construction partially documented; town government and full story unknown.**

Recovered November 26–29 discussion:
- Fort Kent has a hidden Northern Brotherhood presence.
- Agents pass as ordinary residents / traders.
- Their covert presence uses combat armor rather than openly displayed power armor.
- The earlier development checkpoint recorded eight provisional building outlines and 240 serialized Fallout 2 wall objects, with entrance gaps. Those are construction notes, not proof of a finished playable town.
- At that checkpoint, doors, roofs, scenery, regional artwork, map transitions, NPC placement, and in-game testing were still unfinished or unverified.
- No confirmed town ruler, mayor, council, local governing faction, named Fort Kent NPC, or complete Fort Kent quest was recovered.

The secret Brotherhood presence is a useful established story hook. Any specific mission, agent identity, or explanation for why Fort Kent was selected must remain a proposal until approved.

### 9.3 York

**Status: Inhabited settlement; specific market and repair interactions source-documented.**

- On November 29, the user explicitly rejected the framing that every town besides York was a ghost town. York is inhabited.
- Jordan is the named York market trader in the source handoff.
- The Overdue Delivery quest, market schedule, public well, and streetlamp interactions are documented in Sections 2 and 3.
- The recovered material does not identify a mayor, town council, permanent ruler, or governing faction for York.
- York is the first town intended to establish the visual and gameplay standard; that production priority does not itself establish its political leadership.

### 9.4 Southern Coast settlements

The recovered Southern Coast town list includes **Ogunquit, Portland, Kittery, Biddeford, Wells, and Old Orchard Beach**, with York treated separately. No reliable prior record recovered a named ruler or governing faction for these towns.

- **Ogunquit:** og1, map 239; shop and skill interactions were discussed, and Phase 1/2 art work was recorded in a local test copy. No ruler, local government, faction, or full town backstory recovered.
- **Portland:** Casey Frost (dock office) and Robin Frost (chandlery) are named in prior notes. No confirmed ruler, governing faction, or complete Portland questline recovered.
- **Kittery:** Identified as the lower-left / southern end of the world-map geography. No ruler or town backstory recovered.
- **Biddeford:** A mill-office well and paved apron were noted as environmental details. No ruler or town backstory recovered.
- **Wells:** Named as a Southern Coast settlement. No ruler or town backstory recovered.
- **Old Orchard Beach:** Named as a Southern Coast settlement. A November 29 assistant response proposed an inhabited, crime-ridden boardwalk entertainment district; this was an assistant suggestion, not a confirmed user-approved government or backstory. Separate December 7 notes proposed residents watching for ice and checking boardwalk lanterns. No confirmed ruler or faction recovered.

### 9.5 Aroostook, Presque Isle, Industry, and Harmony

**Status: Cross-region story concept planned; town leadership unknown.**

- **Presque Isle / Aroostook County:** The Scatterseed Legacy concept begins with a failing harvest and threatened loss of heritage potato seed and farming knowledge.
- **Industry:** Khadighar Farm / the Scatterseed Project is the destination for recovering or verifying records and heritage seed, and for restoring or using greenhouse and farming facilities.
- **Harmony:** Included in the proposed seed-exchange network with Industry and Aroostook.
- The proposed regional outcome is a functioning seed and trade network, with possible heritage potato varieties, a Seed Keeper perk, restored farm facilities, and reduced food prices.
- The quest was described as designed but not coded. No ruler, governing faction, mayor, or town-level political history for Presque Isle, Aroostook, Industry, or Harmony was recovered.

### 9.6 Other faction names from the brainstorming conversation

**Status: Assistant-proposed possibilities only; not approved canon unless the user separately confirms them.**

A November 26 brainstorming response listed:
- Maine State Rangers
- Northern Brotherhood
- Coastal Confederation
- Iron Union
- Frost Raiders
- Aroostook Coalition
- Free Traders
- Old Guard
- Children of the Thaw
- Independent settlements

The recovered conversation explicitly treated the other names on this list as suggestions. Do not write them as active factions, assign them territory, or make them the rulers of towns without user approval. The Northern Brotherhood is different: that faction concept was explicitly established by the user.

### 9.7 Settlement population and abandoned-map clarification

- The user rejected the blanket idea that every settlement other than York should be a ghost town.
- A prior development note reported 68 ghost-town maps preserved without NPCs. This is a map-content / implementation note; it does not establish that every named town is abandoned or uninhabited.
- Earlier project context also recorded 37 outdoor districts overall, 18 Southern Coast districts, and a closed-house pass covering 22 maps. These counts describe project map work, not a complete list of populated towns or their governments.
- A prior assistant proposed a mix of inhabited settlements, abandoned ghost-town areas, and other inhabited towns with residents, merchants, factions, and quests. Treat the detailed town classifications from that response as proposals unless separately confirmed.

### 9.8 Town-control and backstory index — current recovered state

| Settlement / region | Recovered control or backstory | Status |
|---|---|---|
| York | Inhabited; Jordan's market and local repair / delivery activity documented. No ruler or governing faction identified. | Inhabited is user-confirmed; local interactions source-documented. |
| Fort Kent | Secret Northern Brotherhood agents posing as residents / traders; combat armor in covert presence. No public ruler identified. | Faction presence established; details incomplete. |
| Ogunquit | Southern Coast town; shop / skill interactions and map-art work. | Partial; leadership unknown. |
| Portland | Dock office and chandlery; Casey Frost and Robin Frost. | Partial; leadership unknown. |
| Kittery | Southern end / lower-left of world map. | Geographic note; leadership and history unknown. |
| Biddeford | Mill-office well / paved apron. | Environmental note; leadership and history unknown. |
| Wells | Named Southern Coast settlement. | Town named; leadership and history unknown. |
| Old Orchard Beach | Boardwalk / lantern resident activity; crime-ridden entertainment-district idea was proposed by assistant. | Partial setting idea; leadership unknown. |
| Presque Isle / Aroostook | Failing harvest and heritage-seed storyline. | Planned regional story; leadership unknown. |
| Industry | Khadighar Farm / Scatterseed Project as seed and farming knowledge location. | Planned quest location; leadership unknown. |
| Harmony | Proposed participant in the seed-exchange network. | Planned connection; leadership unknown. |

### 9.9 Missing archive items — do not assume they were never discussed

The conversation retrieval available for this update did not recover:
- A complete list of every northern, central, and inland town.
- The detailed Northern Brotherhood origin story, named commander, ranks, base, and internal politics.
- A definitive list of which faction runs each town.
- The names and histories of town mayors, councils, sheriffs, chiefs, or settlement leaders.
- The full backstories of Fort Kent, Presque Isle, Harmony, Industry, and other northern settlements.
- The complete main storyline and how each town's local story feeds into it.

These items remain **not recovered in this pass**, rather than being declared never discussed. Add details only when found in prior notes/source material or confirmed by the user.


---

## 10. Working idea bank — brainstorms worth keeping

**Purpose:** Preserve ideas we explored even when they were not finalized. These are design possibilities to revisit, not automatically approved canon or implemented content. Keep them here so they are not lost while the confirmed town facts remain separate above.

### 10.1 Regional story ideas

**Scatterseed / Aroostook food-security storyline**
- A failing harvest in the Presque Isle / Aroostook area gives the player a reason to investigate the region's food supply.
- The player follows the trail to Will Bonsall's Scatterseed Project at Khadighar Farm in Industry.
- Recovering seed records, viable heritage potatoes, and farming knowledge could help restore greenhouse / seed-storage capacity.
- A seed-exchange network could connect Industry, Harmony, and Aroostook rather than solving the problem in only one town.
- Possible outcomes discussed: heritage potato varieties such as Cow Horn, a Seed Keeper perk, a restored farm, improved regional food security, and lower food prices.
- **Status:** Previously brainstormed quest concept; not coded. The real-world farm inspiration was specifically requested by the user.

### 10.2 Town identity ideas

**Old Orchard Beach — boardwalk settlement**
- One brainstorm direction was an inhabited, rougher boardwalk / entertainment district with a crime problem, rather than treating the whole place as an empty ruin.
- A separate idea involved residents watching for ice conditions and checking boardwalk lanterns.
- These could support a town with everyday resident activity and a local problem to investigate, but no leader, controlling faction, or quest chain was settled.
- **Status:** Exploratory setting ideas; the crime-ridden entertainment angle was an assistant suggestion and is not confirmed user-approved canon.

**York — functioning community, not a ghost town**
- York was explicitly treated as inhabited. Its market, delivery, well, and streetlamp work can make it feel like a working settlement with services and ordinary residents.
- The market schedule and repair interactions provide a model for small town-level stories that change daily life.
- **Status:** Inhabited status is user-confirmed; the specific interactions are source-documented.

**Fort Kent — covert Northern Brotherhood angle**
- The secret Northern Brotherhood presence offers a contrast between a normal-looking settlement and a hidden faction operation.
- Agents blending in as residents / traders, using combat armor rather than openly wearing power armor, is the established hook.
- Possible future directions include discovering who the agents are, what they are quietly watching or seeking, and whether local residents know anything about them.
- **Status:** Covert presence established; the investigation / mission directions are new possibilities, not finalized quests.

### 10.3 Faction brainstorming list

The November 26 brainstorming included the following possible faction names:
- Maine State Rangers
- Coastal Confederation
- Iron Union
- Frost Raiders
- Aroostook Coalition
- Free Traders
- Old Guard
- Children of the Thaw
- Independent settlements

The Northern Brotherhood is also part of the wider faction discussion, but unlike the names above it was explicitly established by the user as a Maine faction concept. The other names are a brainstorm list only: no final membership, leader, territory, town ownership, relationships, or faction questlines were settled in the recovered notes.

### 10.4 Cross-town design ideas

- Make towns feel connected through people, supplies, trade, repairs, information, and consequences that can travel between settlements.
- Give each town a distinct local identity rather than making every settlement the same layout or political situation.
- Populate settlements with residents who have routines, conversations, and useful services; do not assume every non-York town is abandoned.
- Use small local problems (a repair, missing shipment, supply shortage, harvest issue, or unusual visitor) as ways to introduce larger regional stories.
- Let regional outcomes matter: the Scatterseed concept is an example where a quest in one place could improve food supply and trade in several places.
- Keep some abandoned / ghost-town maps as separate locations; the recorded count of ghost-town maps is not a declaration that every named settlement is empty.

**Status:** These are recurring design directions and brainstormed approaches. They are not proof that the systems, quests, or town populations are implemented.

### 10.5 World-map and production ideas kept for reference

- The illustrated Maine map was accepted as the one official world map; an earlier alternative map was rejected.
- A reusable town-map workflow was proposed: retain the established camera / projection, scale, collision, doorways, exits, and testing conventions while giving each town its own painted terrain, roads, palette, landmarks, clutter, snow, and degree of abandonment.
- That workflow was explicitly described as a proposal, not a verified or implemented map system.
- Southern Coast town art work was assigned separately from York: Ogunquit, Portland, Kittery, Biddeford, Wells, and Old Orchard Beach were grouped together, while York's branch remained separately owned.

These production notes are included because they affect how the town identities could be built, but they do not establish town backstory or political control.

## 7. Open items — not yet established by recovered notes

Do not treat the following as decided or implemented:

- Complete main storyline, opening event, central conflict, antagonist, and ending.
- Full main-quest order and chapter structure.
- Complete side-quest lists for every town.
- Faction names, leadership, goals, alliances, and rivalries.
- Complete named NPC roster and exact town placements.
- Confirmed NPC routines for every town.
- Full quest prerequisites, branching choices, consequences, and rewards.
- Whether Casey Frost / Robin Frost are the same Casey / Robin used in the York well interaction.
- Complete quest status and interior / resident status for all northern towns.
- Exact list and map IDs for all 18 coastal districts.

## 8. Source and maintenance notes

This document consolidates:
1. Prior Maine: Frozen Wasteland planning conversations, including the Scatterseed Legacy proposal, Southern Coast town list, Portland NPC notes, Ogunquit map notes, and world geography.
2. The current `alpha32-york-playable` branch handoff at `coastal/HANDOFF-LATEST.md`, which documents York's Overdue Delivery, market hours, public-well recovery, and streetlamp recovery.

When updating this file:
- Preserve the distinction between planned, source-documented, and Android-verified.
- Add exact NPC names, map IDs, quest flags, dialogue references, and rewards only after checking the current source or an approved design decision.
- Do not infer that a town is quest-complete merely because its map, art, or NPC prototypes exist.
- Keep this document as the central questline and town-information index; link detailed implementation notes rather than duplicating technical handoff logs.


---

## 11. Additional town-by-town identity notes recovered from earlier discussions

**Recovery update: 2026-12-26.** These details were missing from the first migration pass. They were recovered from earlier town-design conversations, including the November 30 town/NPC planning and the December 6 town-identity discussion.

**Important provenance distinction:** The user's confirmed direction is that every town should have its own identity through architecture, geography, economy, population, environmental details, landmarks, businesses/interiors, roads, snow/vegetation/deterioration, and history. The specific town-style descriptions below were assistant-generated design proposals discussed in that conversation. They are preserved because they may be the town concepts the user remembers, but they must not silently be promoted to approved historical canon. Keep them as the discussed design baseline until the user confirms or corrects individual details.

### 11.1 Town identities discussed

| Town / region | Specific identity or backstory direction discussed | Provenance / status |
|---|---|---|
| **York** | Colonial / historic character. It is the first town standard and has five existing districts. Its market and public-space interactions are separately documented above. | Colonial/historic was an assistant-proposed identity direction; York as the first standard and inhabited settlement are established project direction. |
| **Kittery** | Naval-industrial character, fitting its southern position and harbor/yard identity. Three existing districts. | Assistant-proposed identity direction; three-district layout is recorded production information. |
| **Portland** | Brick, multistory city character, with docks and fish markets. Four existing districts. Casey Frost works at the dock office; Robin Frost at the chandlery. | Assistant-proposed city identity; named NPC roles are prior project notes. |
| **Biddeford** | Textile mills and worker housing; two existing districts. The mill-office well and paved apron are recorded environmental details. | Assistant-proposed identity; two-district layout and well/apron notes are project records. |
| **Wells** | Farms and marshland as the defining local landscape and settlement character. | Assistant-proposed identity direction. Wells also participates in the current *Who Holds the State* vote with Ogunquit. |
| **Ogunquit** | Cottages, inns, and galleries as its coastal identity. The settlement was described as compact. Map key `og1`, map 239. | Assistant-proposed identity; compact settlement/map reference and prior shop/skill interaction work are project notes. |
| **Old Orchard Beach** | Boardwalk, amusements, and hotels as the defining built environment. Separate earlier brainstorming considered an inhabited boardwalk community, local crime, residents watching ice conditions, and checking lanterns. | Boardwalk/amusement/hotel identity was an assistant-proposed design direction. Crime was explicitly an assistant suggestion, not approved canon; lantern/ice resident activity is an older brainstorm. |
| **Harmony** | Rural / logging character. Harmony Farm is also a distinct inland story location; the current world lore identifies Justin's farm and its separate journal line. | Rural/logging was an assistant-proposed town identity; the farm and current side-story are documented in current canon. |
| **Bangor** | Commercial, rail, and lumber character, with the Penobscot River as an important geographic feature. | Assistant-proposed identity direction. Bangor is named in world geography as a Downeast / river-access town, but this identity is not yet confirmed canon. |
| **Northern Maine / Aroostook** | Logging camps, potato farms, and agricultural warehouses as regional identity elements. The Presque Isle/Aroostook harvest and heritage-seed storyline is a separate planned quest concept. | Assistant-proposed regional identity direction; the harvest/seed quest is a previously discussed planned concept. |
| **Industry** | The Khadighar Farm / Scatterseed Project connection is the strongest recovered local identity: heritage seeds, farming knowledge, greenhouses, and a possible seed-exchange link to Harmony and Aroostook. | Planned story location and quest concept; do not claim the quest is implemented. |
| **Fort Kent** | The established story hook is the covert Northern Brotherhood presence: agents blending in as residents/traders, wearing combat armor rather than openly displaying power armor. | User-established faction hook from prior discussion; full town history and agent identities remain unrecovered. |
| **Ellsworth, Machias, Eastport** | These were included in an earlier coastal-location discussion. Bangor was mentioned for Penobscot River access. No more detailed individual town histories were recovered in that conversation search. | Town/location mentions are recovered; do not invent individual backstories. |
| **Kennebunk, Brunswick/Bath, Bar Harbor, Pittsfield, Rockland** | The current world-lore file names these as towns on the game map / travel map. No town-specific historical backstory was recovered in this pass. | Current world map/town-list canon; local histories remain open. |
| **Lewiston, Auburn, Augusta, Waterville, Skowhegan** | Identified in current world lore as inland river towns that support the inland authority's claim. No individual town backstories were recovered in this pass. | Current world lore establishes their regional/political grouping; individual histories remain open. |
| **Rumford, Rangeley, Jackman, Greenville, Millinocket** | Identified in current world lore as towns/locations in the woods between the river and the north. No individual town histories were recovered in this pass. | Current world lore establishes their regional grouping; individual histories remain open. |
| **Presque Isle** | Part of the northern/Aroostook region; the failing harvest and heritage-seed storyline begins in this area and leads to Industry. | Planned quest setting, not a fully recovered town history. |

### 11.2 Existing town layouts and NPC planning recovered

A November 30 planning checkpoint recorded that the towns/maps were already built and the instruction was to **populate the existing maps rather than rebuild their layouts**.

The same checkpoint recorded these existing town layout groupings:
- York: five districts.
- Kittery: three districts.
- Ogunquit: compact settlement.
- Biddeford: two districts.
- Portland: four districts.

A planned NPC population pass listed the following target counts:

| Town | Planned NPC count |
|---|---:|
| York | 13 |
| Kittery | 15 |
| Ogunquit | 15 |
| Wells | 11 |
| Biddeford | 11 |
| Old Orchard Beach | 7 |
| Portland | 21 |
| **Total** | **93** |

**Implementation warning:** The checkpoint explicitly said none of these planned NPCs were spawning in-game. A later audit recorded 46 matched map assignments and zero spawn-ready placements. These are planning counts, not proof of populated, functioning towns. The work required NPC prototypes, spawn points, scripts, entrances/exits/interiors/transitions, dialogue, merchants, and faction integration, followed by build/package testing.

### 11.3 User's town-identity requirement

The user's December 6 direction was that **all towns** should have their own:
- Architecture and building character.
- Geography and local environment.
- Economy and population.
- Environmental details and landmarks.
- Businesses and enterable interiors.
- Roads and local layout.
- Snow, vegetation, and deterioration appropriate to the area.
- History and settlement identity.

The user also wanted shared ordinary structures where sensible, but unique landmarks and industries so towns do not feel like palette swaps of one another.

This is a user-established design requirement. The specific identity suggestions in Section 11.1 are starting references to refine, not a replacement for the user's original town-history discussions.

### 11.4 Recovery gaps

This search recovered a set of town identity descriptions and implementation-planning details, but it did **not** recover a full prose history for every town, nor definitive leaders or governing factions for each. In particular, do not invent:
- Founding dates, pre-war or post-collapse events, named mayors, chiefs, councils, or rulers.
- Which faction controls each town unless the current canon says so.
- Town-specific wars, disasters, betrayals, settlements, or named historical figures.
- Additional towns beyond those on the established game map.

The user has indicated that more town backstory was discussed previously. These notes are an expanded recovery, not a claim that every past discussion has been found. Continue looking for the original town-by-town descriptions before replacing gaps with fresh brainstorming.
