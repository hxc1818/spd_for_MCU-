// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// curses.Wondrous (SPN v4.0.3), implementation. Wondrous.h owns the port's
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Wondrous.h"

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Wondrous";
const char* const kCursedWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.CursedWand";
const char* const kWondrousResin =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.WondrousResin";

// Java has no such helper; each ported file spells the refusal itself (the
// Trap.cpp convention).
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

}  // namespace

// Java (:43-58).
int Wondrous::proc(Weapon& weapon, actors::Char& attacker,
                   actors::Char& defender, int damage) {
	const float procChance = 1 / 8.0f * procChanceMultiplier(attacker);

	if (spd::game::com::watabou::utils::Random::Float() < procChance) {
		// Java: boolean positiveOnly =
		//     Random.Float() < WondrousResin.positiveCurseEffectChance();
		//       Ballistica aim = new Ballistica(attacker.pos, defender.pos,
		//                                       Ballistica.STOP_TARGET);
		//       defender.sprite.emitter().burst(RainbowParticle.BURST, 25);
		//       CursedWand.randomValidEffect(weapon, attacker, aim,
		//                                    positiveOnly)
		//           .effect(weapon, attacker, aim, positiveOnly);
		const spd::Class* const cursedWand = spd::findClass(kCursedWand);
		const spd::Class* const wondrousResin = spd::findClass(kWondrousResin);
		(void)weapon;
		(void)defender;
		if (cursedWand == nullptr || wondrousResin == nullptr) {
			unportedMethod("Wondrous::proc", "CursedWand and WondrousResin");
		}
		// Both classes are registered, but their effect APIs are not ported.
		unportedMethod(
			"Wondrous::proc",
			"CursedWand.randomValidEffect and "
			"WondrousResin.positiveCurseEffectChance");
	}

	return damage;
}

// Java (:61-63).
bool Wondrous::curse() {
	return true;
}

const char* Wondrous::javaClassName() const {
	return kName;
}

const messages::MessageClass* Wondrous::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Weapon::Enchantment::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Wondrous",
	Wondrous);

}  // namespace

}  // namespace curses
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
