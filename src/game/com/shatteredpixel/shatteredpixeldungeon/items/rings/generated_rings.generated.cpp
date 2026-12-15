// SPD-MCU -- the ring family umbrella translation unit.
//
// This file used to be converter output (tools/gen_items.py) holding the
// generated ring stubs. Every one of the twelve concrete rings is now
// hand-ported in its own .cpp (see generated_rings.generated.h), so keeping
// any definition here would be a duplicate symbol at link time. The file is
// intentionally empty apart from the umbrella include; it stays so the
// globbed source set and the path history remain stable.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/generated_rings.generated.h"
