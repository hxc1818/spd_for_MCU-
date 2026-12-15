// SPD-MCU -- umbrella for the hand-ported standard rooms that used to be
// generated (SPN v4.0.3).
//
// This file used to be the generated block declaring CircleWallRoom, EmptyRoom
// and SkullsRoom. All three are hand-ported now (their headers are next to
// this file), so the umbrella simply forwards to them; the room list and the
// Java parity notes live with each class. It keeps its old path (and its
// .generated. name) because Dungeon.cpp, StandardRoom.cpp and tests include it
// by that path.
//
// The implementation TU (generated_standard_rooms.generated.cpp) is now empty:
// no room is defined twice. StandardRoom.cpp's kLink* anchors keep the three
// hand-ported translation units in the static-library link.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StandardRoom.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/CircleWallRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/EmptyRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/SkullsRoom.h"
