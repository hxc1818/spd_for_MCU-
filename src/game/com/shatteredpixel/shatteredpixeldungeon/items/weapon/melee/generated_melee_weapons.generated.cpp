// SPD-MCU -- umbrella TU for the hand-ported melee weapons (SPN v4.0.3).
//
// Empty on purpose: every melee weapon is defined in its own .cpp, and
// generated_melee_weapons.generated.h forwards to their headers. The eight
// SPD_REGISTER_CLASS initializers this file used to own now live in each
// class's own .cpp, and MeleeWeapon.cpp's kLink* anchors keep those
// translation units in the static-library link. Nothing may be defined here
// twice.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/generated_melee_weapons.generated.h"
