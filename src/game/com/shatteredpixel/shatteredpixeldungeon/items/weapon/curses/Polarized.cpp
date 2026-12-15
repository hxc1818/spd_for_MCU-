// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// curses.Polarized (SPN v4.0.3), implementation. Polarized.h owns the port's
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Polarized.h"

#include "compat/java_math.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Polarized";

}  // namespace

// Java (:38-47).
int Polarized::proc(Weapon& weapon, actors::Char& attacker,
                    actors::Char& defender, int damage) {
	(void)weapon;
	(void)defender;

	const float procChance = 1 / 2.0f * procChanceMultiplier(attacker);
	if (spd::game::com::watabou::utils::Random::Float() < procChance) {
		// Java: Math.round(1.5f*damage)
		return spd::Math::round(1.5f * static_cast<float>(damage));
	}
	return 0;
}

// Java (:50-52).
bool Polarized::curse() {
	return true;
}

const char* Polarized::javaClassName() const {
	return kName;
}

const messages::MessageClass* Polarized::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Weapon::Enchantment::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Polarized",
	Polarized);

}  // namespace

}  // namespace curses
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
