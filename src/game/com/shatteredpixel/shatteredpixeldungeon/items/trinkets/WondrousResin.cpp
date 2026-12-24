// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// WondrousResin (SPN v4.0.3), implementation. WondrousResin.h owns the port's
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/WondrousResin.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.WondrousResin";

}  // namespace

// Java (:53).
bool WondrousResin::forcePositive = false;

WondrousResin::WondrousResin() {
	image_ = sprites::ItemSpriteSheet::WONDROUS_RESIN;
	// Java's initializer only sets the sprite image, which is unported.
}

// Java (:33-37).
int32_t WondrousResin::upgradeEnergyCost() {
	return 10 + 5 * level();
}

// Java (:39-50).
spd::String WondrousResin::statsDesc() {
	if (isIdentified()) {
		return messages::Messages::get(
			messageClass(), "stats_desc",
			messages::Messages::decimalFormat(
				"#.##", 100 * positiveCurseEffectChance(buffedLvl())),
			messages::Messages::decimalFormat(
				"#.##", 100 * extraCurseEffectChance(buffedLvl())));
	}
	return messages::Messages::get(
		messageClass(), "typical_stats_desc",
		messages::Messages::decimalFormat(
			"#.##", 100 * positiveCurseEffectChance(0)),
		messages::Messages::decimalFormat("#.##", 100 * extraCurseEffectChance(0)));
}

// Java (:55-60).
float WondrousResin::positiveCurseEffectChance() {
	if (forcePositive) {
		return 1;
	}
	return positiveCurseEffectChance(trinketLevel(kName));
}

// Java (:62-68).
float WondrousResin::positiveCurseEffectChance(int32_t level) {
	if (level >= 0) {
		return 0.25f + 0.25f * level;
	}
	return 0;
}

// Java (:70-72).
float WondrousResin::extraCurseEffectChance() {
	return extraCurseEffectChance(trinketLevel(kName));
}

// Java (:74-80).
float WondrousResin::extraCurseEffectChance(int32_t level) {
	if (level >= 0) {
		return 0.125f + 0.125f * level;
	}
	return 0;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* WondrousResin::javaClassName() const {
	return kName;
}

const messages::MessageClass* WondrousResin::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Trinket::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* WondrousResin::messageClass() const {
	return staticMessageClass();
}

bool WondrousResin::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trinket::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
	"WondrousResin",
	WondrousResin);

}  // namespace

}  // namespace trinkets
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
