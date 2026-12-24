// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// ThirteenLeafClover (SPN v4.0.3), implementation. ThirteenLeafClover.h owns
// the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/ThirteenLeafClover.h"

#include <cmath>
#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace trinkets {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
	"ThirteenLeafClover";

}  // namespace

// Java (:61).
float ThirteenLeafClover::MAX_CHANCE = 0.6f;

ThirteenLeafClover::ThirteenLeafClover() {
	image_ = sprites::ItemSpriteSheet::CLOVER;
	// Java's initializer only sets the sprite image, which is unported.
}

// Java (:34-38).
int32_t ThirteenLeafClover::upgradeEnergyCost() {
	return 6 + 2 * level();
}

// Java (:40-47). Math.round(float) returns int in Java.
spd::String ThirteenLeafClover::statsDesc() {
	if (isIdentified()) {
		return messages::Messages::get(
			messageClass(), "stats_desc",
			static_cast<int32_t>(std::round(
				MAX_CHANCE * 100 * alterHeroDamageChance(buffedLvl()))),
			static_cast<int32_t>(std::round(
				(1.0f - MAX_CHANCE) * 100 *
				alterHeroDamageChance(buffedLvl()))));
	}
	return messages::Messages::get(
		messageClass(), "typical_stats_desc",
		static_cast<int32_t>(
			std::round(MAX_CHANCE * 100 * alterHeroDamageChance(0))),
		static_cast<int32_t>(std::round(
			(1.0f - MAX_CHANCE) * 100 * alterHeroDamageChance(0))));
}

// Java (:49-51).
float ThirteenLeafClover::alterHeroDamageChance() {
	return alterHeroDamageChance(trinketLevel(kName));
}

// Java (:53-59).
float ThirteenLeafClover::alterHeroDamageChance(int32_t level) {
	if (level <= -1) {
		return 0;
	}
	return 0.25f + 0.25f * level;
}

// Java (:63-69).
int32_t ThirteenLeafClover::alterDamageRoll(int32_t min, int32_t max) {
	if (watabou::utils::Random::Float() < MAX_CHANCE) {
		return max;
	}
	return min;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ThirteenLeafClover::javaClassName() const {
	return kName;
}

const messages::MessageClass* ThirteenLeafClover::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Trinket::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* ThirteenLeafClover::messageClass() const {
	return staticMessageClass();
}

bool ThirteenLeafClover::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trinket::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
	"ThirteenLeafClover",
	ThirteenLeafClover);

}  // namespace

}  // namespace trinkets
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
