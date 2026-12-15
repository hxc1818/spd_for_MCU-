// SPD-MCU -- umbrella for the hand-ported melee weapons (SPN v4.0.3).
//
// This file used to be the generated block declaring BattleAxe, Cudgel,
// Gauntlet, Glaive, Gloves, HandAxe, WarHammer and WarScythe. Every melee
// weapon it named is now hand-ported, so the umbrella simply forwards to the
// real headers; the class list and the Java parity notes live with each
// class. It keeps its old path (and its .generated. name) because
// HeroClass.cpp, Talent.cpp and tests include it by that path.
//
// The implementation TU (generated_melee_weapons.generated.cpp) is now empty:
// no class is defined twice. MeleeWeapon.cpp's kLink* anchors keep the
// hand-ported translation units in the static-library link.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/AssassinsBlade.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/BattleAxe.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Crossbow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Cudgel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dirk.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Flail.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Gauntlet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Glaive.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Gloves.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Greataxe.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Greatshield.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Greatsword.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/HandAxe.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Katana.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Longsword.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Mace.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MagesStaff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Quarterstaff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Rapier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/RoundShield.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/RunicBlade.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Sai.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Scimitar.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Shortsword.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Sickle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Spear.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Sword.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/WarHammer.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/WarScythe.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Whip.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/WornShortsword.h"
