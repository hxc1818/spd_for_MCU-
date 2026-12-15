// SPD-MCU -- port of ...items.weapon.enchantments.Blooming, implementation.
// Blooming.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Blooming.h"

#include <cmath>
#include <cstring>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Regeneration.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/EnchantmentProc.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace enchantments {

using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Blooming";

// Java dereferences Dungeon.level directly: a null level is its NPE.
levels::Level& levelOrThrow(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

}  // namespace

// Java (:41-89).
int Blooming::proc(Weapon& weapon, actors::Char& attacker,
                   actors::Char& defender, int damage) {
	const int level = spd::Math::max(0, weapon.buffedLvl());

	// lvl 0 - 33%, lvl 1 - 50%, lvl 2 - 60% (:48-51).
	const float procChance =
		(level + 1.0f) / (level + 3.0f) * procChanceMultiplier(attacker);
	if (Random::Float() < procChance) {
		const float powerMulti = spd::Math::max(1.0f, procChance);

		float plants = (1.5f + 0.1f * level) * powerMulti;
		// Java: plants % 1 (float remainder).
		if (Random::Float() < std::fmod(plants, 1.0f)) {
			plants = spd::Math::ceil(plants);
		} else {
			plants = spd::Math::floor(plants);
		}

		if (plantGrass(defender.pos)) {
			plants -= 1.0f;
			if (plants <= 0.0f) {
				return damage;
			}
		}

		std::vector<int32_t> positions;
		for (const int32_t i : PathFinder::NEIGHBOURS8) {
			if (defender.pos + i != attacker.pos) {
				positions.push_back(defender.pos + i);
			}
		}
		// Java: Collections.shuffle(list, generators.peek()).
		Random::shuffle(positions);

		// The attacker's position is always lowest priority.
		if (levelOrThrow("Blooming::proc")
		        .adjacent(attacker.pos, defender.pos)) {
			positions.push_back(attacker.pos);
		}

		for (const int32_t i : positions) {
			if (plantGrass(i)) {
				plants -= 1.0f;
				if (plants <= 0.0f) {
					return damage;
				}
			}
		}
	}

	return damage;
}

// Java (:46).
float Blooming::procChanceMultiplier(actors::Char& attacker) {
	return enchantProcChanceMultiplier(attacker);
}

// Java (:91-105).
bool Blooming::plantGrass(int cell) {
	levels::Level& level = levelOrThrow("Blooming::plantGrass");
	if (cell < 0 || cell >= level.length()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Blooming::plantGrass: cell %d is outside the level", cell);
	}

	const int t = level.map[static_cast<size_t>(cell)];
	if ((t == levels::Terrain::EMPTY || t == levels::Terrain::EMPTY_DECO ||
	     t == levels::Terrain::EMBERS || t == levels::Terrain::GRASS ||
	     t == levels::Terrain::FURROWED_GRASS) &&
	    level.plants.get(cell) == nullptr) {
		if (!actors::buffs::Regeneration::regenOn()) {
			levels::Level::set(cell, levels::Terrain::FURROWED_GRASS);
		} else {
			levels::Level::set(cell, levels::Terrain::HIGH_GRASS);
		}
		// Java: GameScene.updateMap(cell) and the LeafParticle burst (:102-103)
		// are rendering-only; Level.set already updated the cell flags.
		return true;
	}
	return false;
}

const char* Blooming::javaClassName() const {
	return kName;
}

bool Blooming::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Weapon::Enchantment::isInstanceOf(javaClassName);
}

const messages::MessageClass* Blooming::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Weapon::Enchantment::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Blooming",
	Blooming);

}  // namespace

}  // namespace enchantments
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
