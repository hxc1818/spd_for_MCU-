// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// curses.Pressurized (SPN v4.0.3), implementation. Pressurized.h owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Pressurized.h"

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/GeyserTrap.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Pressurized";
const char* const kMeleeWeaponName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MeleeWeapon";

}  // namespace

// Java (:46-66).
int Pressurized::proc(Weapon& weapon, actors::Char& attacker,
                      actors::Char& defender, int damage) {
	const float procChance = 1 / 8.0f * procChanceMultiplier(attacker);

	if (spd::game::com::watabou::utils::Random::Float() < procChance) {
		// Java: GeyserTrap geyser = new GeyserTrap();
		//       geyser.pos = defender.pos;
		levels::traps::GeyserTrap geyser;
		geyser.pos = defender.pos;

		// Java: if (weapon instanceof MeleeWeapon) {
		//           Ballistica aim = new Ballistica(attacker.pos,
		//               defender.pos, Ballistica.STOP_TARGET);
		//           if (aim.path.size() > aim.dist+1)
		//               geyser.centerKnockBackDirection =
		//                   aim.path.get(aim.dist + 1); }
		if (weapon.isInstanceOf(kMeleeWeaponName)) {
			const mechanics::Ballistica aim(
				attacker.pos, defender.pos,
				mechanics::Ballistica::STOP_TARGET);
			if (aim.path.size() > aim.dist + 1) {
				geyser.centerKnockBackDirection =
					aim.path.get(static_cast<int>(aim.dist) + 1);
			}
		}

		// Java: geyser.source = this;
		//       geyser.activate();
		geyser.source = this;
		geyser.activate();
	}

	return damage;
}

// Java (:69-71).
bool Pressurized::curse() {
	return true;
}

const char* Pressurized::javaClassName() const {
	return kName;
}

const messages::MessageClass* Pressurized::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Weapon::Enchantment::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Pressurized",
	Pressurized);

}  // namespace

}  // namespace curses
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
