// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// curses.Displacing (SPN v4.0.3), implementation. Displacing.h owns the port's
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Displacing.h"

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Displacing";

// Java dereferences Dungeon.level directly (heroFOV).
levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes boolean[] unchecked; out of range is
// ArrayIndexOutOfBoundsException, never undefined behaviour.
bool boolAt(const spd::game::com::watabou::utils::BoolArray& array, int cell,
            const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= array.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: cell %d, length %d", where,
			cell, static_cast<int>(array.size()));
	}
	return array[static_cast<size_t>(cell)] != 0;
}

}  // namespace

// Java (:48-68).
int Displacing::proc(Weapon& weapon, actors::Char& attacker,
                     actors::Char& defender, int damage) {
	(void)weapon;

	const float procChance = 1 / 12.0f * procChanceMultiplier(attacker);
	if (spd::game::com::watabou::utils::Random::Float() < procChance &&
	    !defender.properties().contains(actors::Char::Property::IMMOVABLE)) {
		const int32_t oldpos = defender.pos;

		if (items::scrolls::ScrollOfTeleportation::teleportChar(defender)) {
			// Java: if (Dungeon.level.heroFOV[oldpos])
			//           CellEmitter.get(oldpos).start(Speck..., 0.2f, 3);
			levels::Level& level = requireLevel("Displacing::proc");
			if (boolAt(level.heroFOV, oldpos, "Displacing::proc")) {
				// Particle VFX only: no headless state.
			}

			// Java: if (defender instanceof Mob &&
			//           ((Mob) defender).state == ((Mob) defender).HUNTING)
			//           ((Mob) defender).state = ((Mob) defender).WANDERING;
			if (defender.asHero() == nullptr) {
				actors::mobs::Mob& mob =
					static_cast<actors::mobs::Mob&>(defender);
				if (mob.state == mob.HUNTING) {
					mob.state = mob.WANDERING;
				}
			}
		}
	}

	return damage;
}

// Java (:71-73).
bool Displacing::curse() {
	return true;
}

const char* Displacing::javaClassName() const {
	return kName;
}

const messages::MessageClass* Displacing::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Weapon::Enchantment::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Displacing",
	Displacing);

}  // namespace

}  // namespace curses
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
