// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// EyeOfNewt (SPN v4.0.3), implementation. EyeOfNewt.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/EyeOfNewt.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.EyeOfNewt";

}  // namespace

EyeOfNewt::EyeOfNewt() {
	image_ = sprites::ItemSpriteSheet::EYE_OF_NEWT;
	// Java's initializer only sets the sprite image, which is unported.
}

// Java (:33-37).
int32_t EyeOfNewt::upgradeEnergyCost() {
	return 6 + 2 * level();
}

// Java (:39-50).
spd::String EyeOfNewt::statsDesc() {
	if (isIdentified()) {
		return messages::Messages::get(
			messageClass(), "stats_desc",
			messages::Messages::decimalFormat(
				"#.##", 100 * (1.0f - visionRangeMultiplier(buffedLvl()))),
			mindVisionRange(buffedLvl()));
	}
	return messages::Messages::get(
		messageClass(), "typical_stats_desc",
		messages::Messages::decimalFormat(
			"#.##", 100 * (1.0f - visionRangeMultiplier(0))),
		mindVisionRange(0));
}

// Java (:52-54).
float EyeOfNewt::visionRangeMultiplier() {
	return visionRangeMultiplier(trinketLevel(kName));
}

// Java (:56-62).
float EyeOfNewt::visionRangeMultiplier(int32_t level) {
	if (level < 0) {
		return 1;
	}
	return 0.875f - 0.125f * level;
}

// Java (:64-66).
int32_t EyeOfNewt::mindVisionRange() {
	return mindVisionRange(trinketLevel(kName));
}

// Java (:68-74).
int32_t EyeOfNewt::mindVisionRange(int32_t level) {
	if (level < 0) {
		return 0;
	}
	return 2 + level;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* EyeOfNewt::javaClassName() const {
	return kName;
}

const messages::MessageClass* EyeOfNewt::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Trinket::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* EyeOfNewt::messageClass() const {
	return staticMessageClass();
}

bool EyeOfNewt::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trinket::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.EyeOfNewt",
	EyeOfNewt);

}  // namespace

}  // namespace trinkets
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
