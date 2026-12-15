// SPD-MCU -- umbrella for the hand-ported concrete armour pieces
// (SPN v4.0.3), HEADLESS CORE.
//
// This file used to be the generated block declaring LeatherArmor, MailArmor,
// PlateArmor and ScaleArmor. Every armour piece it named is now hand-ported,
// so the umbrella simply forwards to the real headers; the class list and the
// Java parity notes live with each class. It keeps its old path (and its
// .generated. name) because ArmoredBrute.cpp, ShopRoom.cpp and
// tests/items/test_scroll_of_upgrade.cpp include it by that path.
//
// The implementation TU (generated_armor_pieces.generated.cpp) is now empty:
// no class is defined twice.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClassArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClericArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/DuelistArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/HuntressArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/LeatherArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/MageArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/MailArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/PlateArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/RogueArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ScaleArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/WarriorArmor.h"
