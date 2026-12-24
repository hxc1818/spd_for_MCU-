// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// ExoticCrystals (SPN v4.0.3), implementation. ExoticCrystals.h owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/ExoticCrystals.h"

#include <cstring>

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
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.ExoticCrystals";

}  // namespace

ExoticCrystals::ExoticCrystals() {
	image_ = sprites::ItemSpriteSheet::EXOTIC_CRYSTALS;
	// Java's initializer only sets the sprite image, which is unported.
}

// Java (:33-37).
int32_t ExoticCrystals::upgradeEnergyCost() {
	return 6 + 2 * level();
}

// Java (:39-50).
spd::String ExoticCrystals::statsDesc() {
	if (isIdentified()) {
		return messages::Messages::get(
			messageClass(), "stats_desc",
			messages::Messages::decimalFormat(
				"#.##", 100 * consumableExoticChance(buffedLvl())),
			messages::Messages::decimalFormat(
				"#.##", 100 * extraConsumableChance(buffedLvl())));
	}
	return messages::Messages::get(
		messageClass(), "typical_stats_desc",
		messages::Messages::decimalFormat(
			"#.##", 100 * consumableExoticChance(0)),
		messages::Messages::decimalFormat(
			"#.##", 100 * extraConsumableChance(0)));
}

// Java (:52-54).
float ExoticCrystals::consumableExoticChance() {
	return consumableExoticChance(trinketLevel(kName));
}

// Java (:56-62).
float ExoticCrystals::consumableExoticChance(int32_t level) {
	if (level == -1) {
		return 0.0f;
	}
	return 0.2f + 0.2f * level;
}

// Java (:64-66).
float ExoticCrystals::extraConsumableChance() {
	return extraConsumableChance(trinketLevel(kName));
}

// Java (:68-74): 0/33/67/100%.
float ExoticCrystals::extraConsumableChance(int32_t level) {
	if (level == -1) {
		return 0.0f;
	}
	return level / 3.0f;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ExoticCrystals::javaClassName() const {
	return kName;
}

const messages::MessageClass* ExoticCrystals::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Trinket::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* ExoticCrystals::messageClass() const {
	return staticMessageClass();
}

bool ExoticCrystals::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trinket::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
	"ExoticCrystals",
	ExoticCrystals);

}  // namespace

}  // namespace trinkets
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
