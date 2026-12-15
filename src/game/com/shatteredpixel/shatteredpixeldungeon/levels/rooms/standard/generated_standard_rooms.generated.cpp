// SPD-MCU -- umbrella TU for the hand-ported standard rooms that used to be
// generated (SPN v4.0.3).
//
// Empty on purpose: CircleWallRoom, EmptyRoom and SkullsRoom are defined in
// their own .cpp files, and generated_standard_rooms.generated.h forwards to
// their headers. The SPD_REGISTER_CLASS initializers this file used to own
// live in those .cpp files, and StandardRoom.cpp's kLink* anchors keep their
// translation units in the static-library link. Nothing may be defined here
// twice.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/generated_standard_rooms.generated.h"
