// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.wands.DamageWand
// (SPN v4.0.3), implementation. DamageWand.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/DamageWand.h"

#include <cstring>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace wands {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.DamageWand";

}  // namespace

DamageWand::DamageWand() = default;

// Java (:35-37).
int DamageWand::min() {
	return min(buffedLvl());
}

// Java (:41-43).
int DamageWand::max() {
	return max(buffedLvl());
}

// Java (:47-49).
int DamageWand::damageRoll() {
	return damageRoll(buffedLvl());
}

// Java (:51-63). LOUD STUB -- see DamageWand.h.
int DamageWand::damageRoll(int32_t lvl) {
	(void)lvl;
	unportedMethod("DamageWand::damageRoll",
	               "Hero::heroDamageIntRange, WandEmpower and Sample");
}

// Java (:65-71).
spd::String DamageWand::statsDesc() {
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "stats_desc", min(),
		                               max());
	}
	return messages::Messages::get(messageClass(), "stats_desc", min(0),
	                               max(0));
}

// Java (:73-76): min(level) + "-" + max(level).
spd::String DamageWand::upgradeStat1(int32_t level) {
	return spd::String(std::to_string(min(level))) + "-" +
	       spd::String(std::to_string(max(level)));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* DamageWand::javaClassName() const {
	return kName;
}

const messages::MessageClass* DamageWand::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kWandClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand",
		&kItemClass};
	static const messages::MessageClass kDamageWandClass{kName, &kWandClass};
	return &kDamageWandClass;
}

const messages::MessageClass* DamageWand::messageClass() const {
	return staticMessageClass();
}

bool DamageWand::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Wand::isInstanceOf(javaClassName);
}

}  // namespace wands
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
