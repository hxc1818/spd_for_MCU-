// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// SaltCube (SPN v4.0.3), implementation. SaltCube.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/SaltCube.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.SaltCube";

}  // namespace

SaltCube::SaltCube() {
	image_ = sprites::ItemSpriteSheet::SALT_CUBE;
	// Java's initializer only sets the sprite image, which is unported.
}

// Java (:33-37).
int32_t SaltCube::upgradeEnergyCost() {
	return 6 + 2 * level();
}

// Java (:39-52).
spd::String SaltCube::statsDesc() {
	if (isIdentified()) {
		return messages::Messages::get(
			messageClass(), "stats_desc",
			messages::Messages::decimalFormat(
				"#.##", 100 * ((1.0f / hungerGainMultiplier(buffedLvl())) - 1.0f)),
			messages::Messages::decimalFormat(
				"#.##", 100 * (1.0f - healthRegenMultiplier(buffedLvl()))));
	}
	return messages::Messages::get(
		messageClass(), "typical_stats_desc",
		messages::Messages::decimalFormat(
			"#.##", 100 * ((1.0f / hungerGainMultiplier(0)) - 1.0f)),
		messages::Messages::decimalFormat(
			"#.##", 100 * (1.0f - healthRegenMultiplier(0))));
}

// Java (:54-56).
float SaltCube::hungerGainMultiplier() {
	return hungerGainMultiplier(trinketLevel(kName));
}

// Java (:58-64).
float SaltCube::hungerGainMultiplier(int32_t level) {
	if (level == -1) {
		return 1;
	}
	return 1.0f / (1.0f + 0.25f * (level + 1));
}

// Java (:66-68).
float SaltCube::healthRegenMultiplier() {
	return healthRegenMultiplier(trinketLevel(kName));
}

// Java (:70-83).
float SaltCube::healthRegenMultiplier(int32_t level) {
	switch (level) {
	case -1:
	default:
		return 1;
	case 0:
		return 0.84f;
	case 1:
		return 0.73f;
	case 2:
		return 0.66f;
	case 3:
		return 0.6f;
	}
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* SaltCube::javaClassName() const {
	return kName;
}

const messages::MessageClass* SaltCube::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Trinket::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* SaltCube::messageClass() const {
	return staticMessageClass();
}

bool SaltCube::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trinket::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.SaltCube",
	SaltCube);

}  // namespace

}  // namespace trinkets
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
