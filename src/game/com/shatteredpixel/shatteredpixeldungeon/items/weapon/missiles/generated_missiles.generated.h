// SPD-MCU -- umbrella header for the hand-ported missile weapons
// (com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles).
//
// This file used to be converter output (tools/gen_items.py) declaring
// identity-only stubs for seven missiles. Those classes are now hand-ported,
// each in its own header next to this one, so this umbrella just forwards to
// them: every external include of generated_missiles.generated.h keeps
// resolving, and no class is declared twice.
//
// The hand-ported set is MissileWeapon plus the 12 concrete missiles below.
// ThrowingKnife, ThrowingSpike and ThrowingStone were already hand-ported and
// are reachable through their own headers.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/Bolas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/FishingSpear.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ForceCube.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/HeavyBoomerang.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/Javelin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/Kunai.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/Shuriken.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ThrowingClub.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ThrowingHammer.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ThrowingSpear.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/Tomahawk.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/Trident.h"
