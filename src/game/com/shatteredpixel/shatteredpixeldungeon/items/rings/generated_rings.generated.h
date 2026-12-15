// SPD-MCU -- the ring family umbrella header.
//
// This file used to be converter output (tools/gen_items.py). The twelve
// concrete rings are now hand-ported, one header + one .cpp each, and this
// umbrella keeps the exact path every external file includes
// (Artifact.cpp, test_scroll_of_upgrade.cpp, the ring tests) working:
//
//   #include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/
//            generated_rings.generated.h"
//
// It declares NO classes. Each include below brings in one hand-ported ring:
//
//   RingOfAccuracy      RingOfFuror
//   RingOfArcana        RingOfHaste
//   RingOfElements      RingOfMight
//   RingOfEnergy        RingOfSharpshooting
//   RingOfEvasion       RingOfTenacity
//   RingOfForce         RingOfWealth
//
// The matching generated_rings.generated.cpp is now an empty translation
// unit: every stub it held was replaced by the hand port, and keeping a
// definition here would be a duplicate symbol at link time.
//
// FAMILY-WIDE NOTE: the rings are hand-ported on top of Ring's base, but their
// statsInfo()/upgradeStat*() bodies read soloBuffedBonus() -> buffedLvl(), and
// Item::buffedLvl() still refuses when a Hero exists (Hero/Belongings/Degrade
// unported; see Item.h). Hero's own updateHT()/STR()/attackSkill()/speed()
// still refuse on an equipped ring (Hero.cpp), so a real run hits those
// documented stubs until the Hero family wires the rings in. Ring.h documents
// the identification seam.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfAccuracy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfArcana.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfElements.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfEnergy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfEvasion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfForce.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfFuror.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfHaste.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfMight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfSharpshooting.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfTenacity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfWealth.h"
