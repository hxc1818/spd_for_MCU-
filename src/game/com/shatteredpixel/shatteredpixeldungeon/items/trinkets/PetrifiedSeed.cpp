// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// PetrifiedSeed (SPN v4.0.3), implementation. PetrifiedSeed.h owns the port's
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/PetrifiedSeed.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.PetrifiedSeed";

}  // namespace

PetrifiedSeed::PetrifiedSeed() {
	image_ = sprites::ItemSpriteSheet::PETRIFIED_SEED;
	// Java's initializer only sets the sprite image, which is unported.
}

// Java (:33-37).
int32_t PetrifiedSeed::upgradeEnergyCost() {
	return 6 + 2 * level();
}

// Java (:39-50).
spd::String PetrifiedSeed::statsDesc() {
	if (isIdentified()) {
		return messages::Messages::get(
			messageClass(), "stats_desc",
			messages::Messages::decimalFormat(
				"#.##", 100 * stoneInsteadOfSeedChance(buffedLvl())),
			messages::Messages::decimalFormat(
				"#.##", 100 * (grassLootMultiplier(buffedLvl()) - 1.0f)));
	}
	return messages::Messages::get(
		messageClass(), "typical_stats_desc",
		messages::Messages::decimalFormat(
			"#.##", 100 * stoneInsteadOfSeedChance(0)),
		messages::Messages::decimalFormat(
			"#.##", 100 * (grassLootMultiplier(0) - 1.0f)));
}

// Java (:52-54).
float PetrifiedSeed::grassLootMultiplier() {
	return grassLootMultiplier(trinketLevel(kName));
}

// Java (:56-62).
float PetrifiedSeed::grassLootMultiplier(int32_t level) {
	if (level <= 0) {
		return 1.0f;
	}
	return 1.0f + 0.25f * level / 3.0f;
}

// Java (:64-66).
float PetrifiedSeed::stoneInsteadOfSeedChance() {
	return stoneInsteadOfSeedChance(trinketLevel(kName));
}

// Java (:71-84). When accounting for boosts this is effectively
// stones 25/50/75/100% and seeds 75/58/38/25%.
float PetrifiedSeed::stoneInsteadOfSeedChance(int32_t level) {
	switch (level) {
	default:
		return 0;
	case 0:
		return 0.25f;
	case 1:
		return 0.46f;
	case 2:
		return 0.65f;
	case 3:
		return 0.8f;
	}
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* PetrifiedSeed::javaClassName() const {
	return kName;
}

const messages::MessageClass* PetrifiedSeed::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Trinket::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* PetrifiedSeed::messageClass() const {
	return staticMessageClass();
}

bool PetrifiedSeed::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trinket::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
	"PetrifiedSeed",
	PetrifiedSeed);

}  // namespace

}  // namespace trinkets
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
