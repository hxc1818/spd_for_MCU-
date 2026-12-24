// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// MimicTooth (SPN v4.0.3), implementation. MimicTooth.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/MimicTooth.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.MimicTooth";

}  // namespace

MimicTooth::MimicTooth() {
	image_ = sprites::ItemSpriteSheet::MIMIC_TOOTH;
	// Java's initializer only sets the sprite image, which is unported.
}

// Java (:33-37).
int32_t MimicTooth::upgradeEnergyCost() {
	return 6 + 2 * level();
}

// Java (:39-50).
spd::String MimicTooth::statsDesc() {
	if (isIdentified()) {
		return messages::Messages::get(
			messageClass(), "stats_desc",
			messages::Messages::decimalFormat(
				"#.##", mimicChanceMultiplier(buffedLvl())),
			messages::Messages::decimalFormat(
				"#.##", 100 * ebonyMimicChance(buffedLvl())));
	}
	return messages::Messages::get(
		messageClass(), "typical_stats_desc",
		messages::Messages::decimalFormat("#.##", mimicChanceMultiplier(0)),
		messages::Messages::decimalFormat("#.##", 100 * ebonyMimicChance(0)));
}

// Java (:52-54).
float MimicTooth::mimicChanceMultiplier() {
	return mimicChanceMultiplier(trinketLevel(kName));
}

// Java (:56-62).
float MimicTooth::mimicChanceMultiplier(int32_t level) {
	if (level == -1) {
		return 1.0f;
	}
	return 1.5f + 0.5f * level;
}

// Java (:64-66).
bool MimicTooth::stealthyMimics() {
	return trinketLevel(kName) >= 0;
}

// Java (:68-70).
float MimicTooth::ebonyMimicChance() {
	return ebonyMimicChance(trinketLevel(kName));
}

// Java (:72-78).
float MimicTooth::ebonyMimicChance(int32_t level) {
	if (level >= 0) {
		return 0.125f + 0.125f * level;
	}
	return 0;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* MimicTooth::javaClassName() const {
	return kName;
}

const messages::MessageClass* MimicTooth::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Trinket::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* MimicTooth::messageClass() const {
	return staticMessageClass();
}

bool MimicTooth::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trinket::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.MimicTooth",
	MimicTooth);

}  // namespace

}  // namespace trinkets
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
