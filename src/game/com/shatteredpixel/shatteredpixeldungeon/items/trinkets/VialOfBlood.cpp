// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// VialOfBlood (SPN v4.0.3), implementation. VialOfBlood.h owns the port's
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/VialOfBlood.h"

#include <cmath>
#include <cstring>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace trinkets {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.VialOfBlood";

}  // namespace

VialOfBlood::VialOfBlood() {
	image_ = sprites::ItemSpriteSheet::BLOOD_VIAL;
	// Java's initializer only sets the sprite image, which is unported.
}

// Java (:34-38).
int32_t VialOfBlood::upgradeEnergyCost() {
	return 6 + 2 * level();
}

// Java (:40-53).
spd::String VialOfBlood::statsDesc() {
	if (isIdentified()) {
		return messages::Messages::get(
			messageClass(), "stats_desc",
			messages::Messages::decimalFormat(
				"#.##", 100 * (totalHealMultiplier(buffedLvl()) - 1.0f)),
			spd::String(std::to_string(maxHealPerTurn(buffedLvl()))));
	}
	return messages::Messages::get(
		messageClass(), "typical_stats_desc",
		messages::Messages::decimalFormat(
			"#.##", 100 * (totalHealMultiplier(0) - 1.0f)),
		spd::String(std::to_string(maxHealPerTurn(0))));
}

// Java (:55-57).
bool VialOfBlood::delayBurstHealing() {
	return trinketLevel(kName) != -1;
}

// Java (:59-61).
int32_t VialOfBlood::bloodVialLevel() {
	return trinketLevel(kName);
}

// Java (:63-65).
float VialOfBlood::totalHealMultiplier() {
	return totalHealMultiplier(trinketLevel(kName));
}

// Java (:67-73).
float VialOfBlood::totalHealMultiplier(int32_t level) {
	if (level == -1) {
		return 1;
	}
	return 1.0f + 0.125f * (level + 1);
}

// Java (:75-77).
int32_t VialOfBlood::maxHealPerTurn() {
	return maxHealPerTurn(trinketLevel(kName));
}

// Java (:79-95). Math.round(float) returns int in Java; std::round is the
// same half-up rule for these non-negative values.
int32_t VialOfBlood::maxHealPerTurn(int32_t level) {
	const int32_t maxHP = Dungeon::hero == nullptr ? 20 : Dungeon::hero->HT;
	if (level == -1) {
		return maxHP;
	}
	switch (level) {
	case 0:
	default:
		return 4 + static_cast<int32_t>(std::round(0.15f * maxHP));
	case 1:
		return 3 + static_cast<int32_t>(std::round(0.10f * maxHP));
	case 2:
		return 2 + static_cast<int32_t>(std::round(0.07f * maxHP));
	case 3:
		return 1 + static_cast<int32_t>(std::round(0.05f * maxHP));
	}
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* VialOfBlood::javaClassName() const {
	return kName;
}

const messages::MessageClass* VialOfBlood::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Trinket::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* VialOfBlood::messageClass() const {
	return staticMessageClass();
}

bool VialOfBlood::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trinket::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.VialOfBlood",
	VialOfBlood);

}  // namespace

}  // namespace trinkets
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
