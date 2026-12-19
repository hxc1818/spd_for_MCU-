// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.wands.DamageWand
// (SPN v4.0.3), implementation. DamageWand.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/DamageWand.h"

#include <cstring>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/WandEmpower.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/noosa/audio/Sample.h"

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

// Java (:53): Dungeon.hero.buff(WandEmpower.class).
const char* const kWandEmpowerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.WandEmpower";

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

// Java (:51-63). Hero::heroDamageIntRange and WandEmpower are both ported, so
// this is the real body; the Sample tail plays the named HIT_STRONG asset.
int DamageWand::damageRoll(int32_t lvl) {
	int dmg = actors::hero::Hero::heroDamageIntRange(min(lvl), max(lvl));
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"DamageWand::damageRoll: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.buff, DamageWand.java:53)");
	}
	actors::buffs::WandEmpower* emp = nullptr;
	const spd::Ref<actors::buffs::Buff> buff =
		Dungeon::hero->buff(kWandEmpowerName);
	if (buff != nullptr) {
		emp = static_cast<actors::buffs::WandEmpower*>(buff.get());
	}
	if (emp != nullptr) {
		dmg += emp->dmgBoost;
		emp->left--;
		if (emp->left <= 0) {
			emp->detach();
		}
		watabou::noosa::Sample::instance().play(Assets::Sounds::HIT_STRONG,
		                                        0.75f, 1.2f);
	}
	return dmg;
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
