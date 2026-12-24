// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// ParchmentScrap (SPN v4.0.3), implementation. ParchmentScrap.h owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/ParchmentScrap.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.ParchmentScrap";

}  // namespace

ParchmentScrap::ParchmentScrap() {
	image_ = sprites::ItemSpriteSheet::PARCHMENT_SCRAP;
	// Java's initializer only sets the sprite image, which is unported.
}

// Java (:33-37).
int32_t ParchmentScrap::upgradeEnergyCost() {
	return 10 + 5 * level();
}

// Java (:39-46).
spd::String ParchmentScrap::statsDesc() {
	if (isIdentified()) {
		return messages::Messages::get(
			messageClass(), "stats_desc",
			static_cast<int32_t>(enchantChanceMultiplier(buffedLvl())),
			messages::Messages::decimalFormat(
				"#.##", curseChanceMultiplier(buffedLvl())));
	}
	return messages::Messages::get(
		messageClass(), "typical_stats_desc",
		static_cast<int32_t>(enchantChanceMultiplier(0)),
		messages::Messages::decimalFormat("#.##", curseChanceMultiplier(0)));
}

// Java (:48-50).
float ParchmentScrap::enchantChanceMultiplier() {
	return enchantChanceMultiplier(trinketLevel(kName));
}

// Java (:52-65). Java's switch with `default` first.
float ParchmentScrap::enchantChanceMultiplier(int32_t level) {
	switch (level) {
	default:
		return 1;
	case 0:
		return 2;
	case 1:
		return 4;
	case 2:
		return 7;
	case 3:
		return 10;
	}
}

// Java (:67-69).
float ParchmentScrap::curseChanceMultiplier() {
	return curseChanceMultiplier(trinketLevel(kName));
}

// Java (:71-84).
float ParchmentScrap::curseChanceMultiplier(int32_t level) {
	switch (level) {
	default:
		return 1;
	case 0:
		return 1.5f;
	case 1:
		return 2.0f;
	case 2:
		return 1.0f;
	case 3:
		return 0.0f;
	}
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ParchmentScrap::javaClassName() const {
	return kName;
}

const messages::MessageClass* ParchmentScrap::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Trinket::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* ParchmentScrap::messageClass() const {
	return staticMessageClass();
}

bool ParchmentScrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trinket::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
	"ParchmentScrap",
	ParchmentScrap);

}  // namespace

}  // namespace trinkets
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
