// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// curses.Wondrous (SPN v4.0.3), implementation. Wondrous.h owns the port's
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Wondrous.h"

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/WondrousResin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/CursedWand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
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

}  // namespace

// Java (:43-58).
int Wondrous::proc(Weapon& weapon, actors::Char& attacker,
                   actors::Char& defender, int damage) {
	const float procChance = 1 / 8.0f * procChanceMultiplier(attacker);

	if (spd::game::com::watabou::utils::Random::Float() < procChance) {
		// Java's argument order: the Float draw, then the trinket level.
		const bool positiveOnly =
			spd::game::com::watabou::utils::Random::Float() <
			trinkets::WondrousResin::positiveCurseEffectChance();

		const mechanics::Ballistica aim(
			attacker.pos, defender.pos, mechanics::Ballistica::STOP_TARGET);
		// Java: defender.sprite.emitter().burst(RainbowParticle.BURST, 25);
		// -- VFX only.
		wands::CursedWand::randomValidEffect(&weapon, &attacker, aim,
		                                    positiveOnly)
			.effect(&weapon, &attacker, aim, positiveOnly);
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
