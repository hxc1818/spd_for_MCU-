// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// CrackedSpyglass (SPN v4.0.3), implementation. CrackedSpyglass.h owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/CrackedSpyglass.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.CrackedSpyglass";

}  // namespace

CrackedSpyglass::CrackedSpyglass() {
	image_ = sprites::ItemSpriteSheet::SPYGLASS;
	// Java's initializer only sets the sprite image, which is unported.
}

// Java (:33-37).
int32_t CrackedSpyglass::upgradeEnergyCost() {
	return 6 + 2 * level();
}

// Java (:39-51).
spd::String CrackedSpyglass::statsDesc() {
	if (isIdentified()) {
		if (buffedLvl() >= 2) {
			return messages::Messages::get(
				messageClass(), "stats_desc_upgraded",
				messages::Messages::decimalFormat(
					"#.##", 100 * (extraLootChance(buffedLvl()) - 1.0f)));
		}
		return messages::Messages::get(
			messageClass(), "stats_desc",
			messages::Messages::decimalFormat(
				"#.##", 100 * extraLootChance(buffedLvl())));
	}
	return messages::Messages::get(
		messageClass(), "typical_stats_desc",
		messages::Messages::decimalFormat("#.##", 100 * extraLootChance(0)));
}

// Java (:53-55).
float CrackedSpyglass::extraLootChance() {
	return extraLootChance(trinketLevel(kName));
}

// Java (:57-63).
float CrackedSpyglass::extraLootChance(int32_t level) {
	if (level <= -1) {
		return 0;
	}
	return 0.375f * (level + 1);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* CrackedSpyglass::javaClassName() const {
	return kName;
}

const messages::MessageClass* CrackedSpyglass::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Trinket::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* CrackedSpyglass::messageClass() const {
	return staticMessageClass();
}

bool CrackedSpyglass::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trinket::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
	"CrackedSpyglass",
	CrackedSpyglass);

}  // namespace

}  // namespace trinkets
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
