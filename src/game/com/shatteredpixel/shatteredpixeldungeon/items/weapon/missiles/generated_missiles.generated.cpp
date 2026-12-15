// SPD-MCU -- thin umbrella translation unit for the missile weapons.
//
// This file used to be converter output (tools/gen_items.py) defining the
// constructors, identity seams and SPD_REGISTER_CLASS registrations for seven
// missiles. Every one of them is now hand-ported in its own .cpp (see
// generated_missiles.generated.h), so the duplicated stubs are gone and no
// class is defined twice. The TU is kept as the umbrella's anchor so anything
// that includes the generated header keeps compiling unchanged.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/generated_missiles.generated.h"
