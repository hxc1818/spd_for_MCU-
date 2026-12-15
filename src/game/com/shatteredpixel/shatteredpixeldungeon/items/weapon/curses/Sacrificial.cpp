// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// curses.Sacrificial (SPN v4.0.3), implementation. Sacrificial.h owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Sacrificial.h"

#include "compat/Bundle.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bleeding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace curses {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Sacrificial";
const char* const kBleeding =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";

// Buff::affect takes a Ref<Char>; refuse a Char without a shared owner first
// (the Guard.cpp convention).
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Sacrificial::proc: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java (:47-59).
int Sacrificial::proc(Weapon& weapon, actors::Char& attacker,
                      actors::Char& defender, int damage) {
	(void)weapon;
	(void)defender;

	const float procChance = 1 / 10.0f * procChanceMultiplier(attacker);
	if (spd::game::com::watabou::utils::Random::Float() < procChance) {
		// Java: float missingPercent = attacker.HP/(float)attacker.HT;
		//       float bleedAmt =
		//           (float)(Math.pow(missingPercent, 2) * attacker.HT)/8f;
		const float missingPercent =
			static_cast<float>(attacker.HP) /
			static_cast<float>(attacker.HT);
		const float bleedAmt = static_cast<float>(
			spd::Math::pow(static_cast<double>(missingPercent), 2.0) *
			static_cast<double>(attacker.HT)) / 8.0f;

		// Java: if (Random.Float() < bleedAmt)
		//           Buff.affect(attacker, Bleeding.class)
		//               .set(Math.max(1, bleedAmt), getClass());
		if (spd::game::com::watabou::utils::Random::Float() < bleedAmt) {
			const spd::Class* const sourceClass = spd::findClass(kName);
			actors::buffs::Buff::affect<actors::buffs::Bleeding>(
				refOf(attacker), kBleeding)
				->set(spd::Math::max(1.0f, bleedAmt), sourceClass);
		}
	}

	return damage;
}

// Java (:62-64).
bool Sacrificial::curse() {
	return true;
}

const char* Sacrificial::javaClassName() const {
	return kName;
}

const messages::MessageClass* Sacrificial::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Weapon::Enchantment::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Sacrificial",
	Sacrificial);

}  // namespace

}  // namespace curses
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
