// SPD-MCU -- port of ...items.weapon.enchantments.Shocking, implementation.
// Shocking.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Shocking.h"

#include <cstddef>
#include <cstring>
#include <limits>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/EnchantmentProc.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/BArray.h"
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

using spd::game::com::watabou::utils::BArray;
using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Shocking";

}  // namespace

// Java (:43-73).
int Shocking::proc(Weapon& weapon, actors::Char& attacker,
                   actors::Char& defender, int damage) {
	const int level = spd::Math::max(0, weapon.buffedLvl());
	(void)level;  // flat chance: the level only scales the damage dealt

	// flat 33% proc chance, effect scales with level via damage dealt
	// (:46-49)
	const float procChance = (1 / 3.0f) * procChanceMultiplier(attacker);
	if (Random::Float() < procChance) {
		const float powerMulti = spd::Math::max(1.0f, procChance);

		affected_.clear();

		arc(attacker, defender, 2, affected_);

		// defender isn't hurt by lightning (:59)
		affected_.remove(&defender);
		for (actors::Char* const ch : affected_) {
			if (ch->alignment != attacker.alignment) {
				ch->damage(
					spd::Math::round(damage * 0.5f * powerMulti),
					actors::Char::DamageSource(javaClassName()));
			}
		}

		// Java (:68-69): the Lightning effect and Sample sound are
		// visual/audio only and unported, so they are dropped.
	}

	return damage;
}

// Java (:45).
float Shocking::procChanceMultiplier(actors::Char& attacker) {
	return enchantProcChanceMultiplier(attacker);
}

// Java (:81-95).
void Shocking::arc(actors::Char& attacker, actors::Char& defender, int dist,
                   spd::ArrayList<actors::Char*>& affected) {
	// Java (:83-84): the SparkParticle burst and sprite flash are visual
	// only and unported.

	spd::ArrayList<actors::Char*> hitThisArc;

	// Java: PathFinder.buildDistanceMap(defender.pos,
	//     BArray.not(Dungeon.level.solid, null), dist); (:86-87)
	PathFinder::buildDistanceMap(defender.pos,
	                             BArray::not_(Dungeon::level->solid, nullptr),
	                             dist);
	for (size_t i = 0; i < PathFinder::distance.size(); i++) {
		if (PathFinder::distance[i] < std::numeric_limits<int>::max()) {
			actors::Char* const n =
				actors::Actor::findChar(static_cast<int>(i));
			if (n != nullptr && n != &attacker &&
			    !affected.contains(n)) {
				hitThisArc.add(n);
			}
		}
	}

	affected.addAll(hitThisArc);
	for (actors::Char* const hit : hitThisArc) {
		// Java: arcs.add(new Lightning.Arc(...)) -- visual only, dropped.
		const bool wet = Dungeon::level->water[static_cast<size_t>(hit->pos)] != 0;
		arc(attacker, *hit, (wet && !hit->flying) ? 2 : 1, affected);
	}
}

const char* Shocking::javaClassName() const {
	return kName;
}

bool Shocking::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Weapon::Enchantment::isInstanceOf(javaClassName);
}

const messages::MessageClass* Shocking::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Weapon::Enchantment::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Shocking",
	Shocking);

}  // namespace

}  // namespace enchantments
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
