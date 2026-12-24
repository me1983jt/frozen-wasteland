#pragma once

namespace fallout::maine {
struct SceneryMessage {
    int id;
    const char* name;
    const char* description;
};

// Message IDs follow the existing York prototypes.
inline constexpr SceneryMessage yorkSceneryMessages[]{
    {19000, "Bunk", "A narrow bed with a worn mattress."},
    {21000, "Bed", "A low bed with a sagging frame."},
    {22900, "Chair", "The finish has worn off the seat."},
    {23800, "Desk", "The corners are scarred from years of use."},
    {23900, "Work desk", "The desktop is marked with old cuts and stains."},
    {24800, "Streetlamp", "A weathered lamp on a tall metal pole."},
    {25700, "Mailbox", "The hinge is stiff with rust."},
    {28100, "Rubble", "Loose fragments of broken masonry."},
    {30200, "Table", "A sturdy table with a scratched top."},
    {31600, "Tree", "Rough bark covers the trunk."},
    {32000, "Tree", "The branches rise above the street."},
    {36600, "Cabinet", "An old cabinet with scuffed doors."},
    {36900, "Corn stalk", "Dry leaves curl around the stalk."},
    {37000, "Corn stalk", "A weathered stalk left standing in the field."},
    {37100, "Corn stalk", "The leaves have dried and split."},
    {38300, "Well", "A well with a worn rim."},
    {39600, "Barrel", "Rust has settled around the seams."},
    {40100, "Crate", "A wooden crate with battered corners."},
    {40200, "Crate", "Its boards show old nail holes."},
    {40600, "Wooden door", "The wood is worn around the latch."},
    {45000, "Well", "The ground around the well is packed hard."},
    {49900, "Shelves", "The shelves are worn along the edges."},
    {57300, "Shrub", "Tangled stems grow close to the ground."},
    {96300, "Corn stalk", "A dry stalk with ragged leaves."},
    {160300, "Street fixture", "The fixture shows years of weathering."},
};
} // namespace fallout::maine
