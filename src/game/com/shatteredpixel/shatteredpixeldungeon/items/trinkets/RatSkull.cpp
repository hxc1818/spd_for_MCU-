// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// RatSkull (SPN v4.0.3), implementation. RatSkull.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/RatSkull.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.RatSkull";

}  // namespace

RatSkull::RatSkull() {
	image_ = sprites::ItemSpriteSheet::RAT_SKULL;
	// Java's initializer only sets the sprite image, which is unported.
}

// Java (:33-37).
int32_t RatSkull::upgradeEnergyCost() {
	return 6 + 2 * level();
}

// Java (:39-46).
spd::String RatSkull::statsDesc() {
	if (isIdentified()) {
		return messages::Messages::get(
			messageClass(), "stats_desc",
			static_cast<int32_t>(exoticChanceMultiplier(buffedLvl())));
	}
	return messages::Messages::get(
		messageClass(), "typical_stats_desc",
		static_cast<int32_t>(exoticChanceMultiplier(0)));
}

// Java (:48-50).
float RatSkull::exoticChanceMultiplier() {
	return exoticChanceMultiplier(trinketLevel(kName));
}

// Java (:52-58).
float RatSkull::exoticChanceMultiplier(int32_t level) {
	if (level == -1) {
		return 1.0f;
	}
	return 2.0f + 1.0f * level;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* RatSkull::javaClassName() const {
	return kName;
}

const messages::MessageClass* RatSkull::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Trinket::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* RatSkull::messageClass() const {
	return staticMessageClass();
}

bool RatSkull::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trinket::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.RatSkull",
	RatSkull);

}  // namespace

}  // namespace trinkets
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
