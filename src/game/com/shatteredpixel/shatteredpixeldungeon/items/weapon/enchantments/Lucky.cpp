// SPD-MCU -- port of ...items.weapon.enchantments.Lucky, implementation.
// Lucky.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Lucky.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/EnchantmentProc.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace enchantments {

using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Lucky";
const char* const kLuckProc =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Lucky$LuckProc";

[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s: %s is not ported", method, dependency);
}

}  // namespace

// Java (:37-60).
int Lucky::proc(Weapon& weapon, actors::Char& attacker,
                actors::Char& defender, int damage) {
	const int level = spd::Math::max(0, weapon.buffedLvl());

	// lvl 0 - 10%, lvl 1 ~ 12%, lvl 2 ~ 14% (:42-45).
	const float procChance =
		(level + 4.0f) / (level + 40.0f) * procChanceMultiplier(attacker);
	if (Random::Float() < procChance) {
		const float powerMulti = spd::Math::max(1.0f, procChance);

		// default is -5: 80% common, 20% uncommon, 0% rare; ring level
		// increases by 1 for each 20% above 100% proc rate (:47-51)
		actors::buffs::Buff::affect<LuckProc>(refOf(defender), kLuckProc)
			->ringLevel = -10 + spd::Math::round(5 * powerMulti);
	} else {
		// in rare cases where we attack many times at once (e.g. gladiator
		// fury), make sure that failed luck procs override prior succeeded
		// ones (:52-57)
		const spd::Ref<actors::buffs::Buff> existing =
			defender.buff(kLuckProc);
		if (existing != nullptr) {
			existing->detach();
		}
	}

	return damage;
}

// Java (:42).
float Lucky::procChanceMultiplier(actors::Char& attacker) {
	return enchantProcChanceMultiplier(attacker);
}

// Java (:63-66). LOUD STUB: RingOfWealth is unported.
spd::Ref<Item> Lucky::genLoot() {
	unportedMethod("Lucky::genLoot", "RingOfWealth::genConsumableDrop");
}

const char* Lucky::javaClassName() const {
	return kName;
}

bool Lucky::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Weapon::Enchantment::isInstanceOf(javaClassName);
}

const messages::MessageClass* Lucky::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Weapon::Enchantment::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// LuckProc (:80-90).
// ---------------------------------------------------------------------------

// Java (:85-88).
bool Lucky::LuckProc::act() {
	detach();
	return true;
}

// Java (:87-90). LOUD STUB: RingOfWealth is unported.
spd::Ref<Item> Lucky::LuckProc::genLoot() {
	detach();
	unportedMethod("Lucky$LuckProc::genLoot",
	               "RingOfWealth::genConsumableDrop");
}

const char* Lucky::LuckProc::javaClassName() const {
	return kLuckProc;
}

bool Lucky::LuckProc::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kLuckProc) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Lucky::LuckProc::messageClass() const {
	static const messages::MessageClass kChain{
		kLuckProc, actors::buffs::Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Lucky",
	Lucky);
const bool kRegisteredLuckProc = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Lucky$LuckProc",
	Lucky::LuckProc);

}  // namespace

}  // namespace enchantments
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
