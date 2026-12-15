// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// ExplosiveTrap (SPN v4.0.3), implementation. ExplosiveTrap.h owns the scope
// and the guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/ExplosiveTrap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace traps {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.ExplosiveTrap";
// Java: the damage source of `new Bomb().explode(pos)` is the Bomb instance.
const char* const kBomb =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Bomb";
const char* const kHazardAssistTracker =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";

// Loud refusal for a dependency that has no port yet (the Trap.cpp policy).
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Java dereferences Dungeon.level directly.
Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java: `ch instanceof Mob` (Hero has no subclasses in the Java tree).
bool isMob(actors::Char& ch) {
	return ch.asHero() == nullptr;
}

// Java: `ch == Dungeon.hero`.
bool isDungeonHero(actors::Char& ch) {
	actors::hero::Hero* const hero = ch.asHero();
	return hero != nullptr && Dungeon::hero.get() == hero;
}

// Buff::prolong takes a Ref<Char>; refuse a Char without a shared owner first.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"ExplosiveTrap::activate: %s has no shared owner, so "
			"Buff::prolong cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

// The destructive body of Bomb.explode(int cell) for a plain Bomb
// (explodesDestructively() == true, explosionRange() == 1). See the header's
// BOMB note for what is ported and what is skipped.
void explodeAt(Level& level, int cell) {
	// Java: Sample.INSTANCE.play(Assets.Sounds.BLAST); -- audio only.

	std::vector<int32_t> affectedCells;
	std::vector<actors::Char*> affectedChars;

	// Java: if (Dungeon.level.heroFOV[cell])
	//           CellEmitter.center(cell).burst(BlastParticle.FACTORY, 30);
	// -- VFX only.

	// Java: boolean[] explodable = new boolean[Dungeon.level.length()];
	//       BArray.not(Dungeon.level.solid, explodable);
	//       BArray.or(Dungeon.level.flamable, explodable, explodable);
	//       PathFinder.buildDistanceMap(cell, explodable, explosionRange());
	spd::game::com::watabou::utils::BoolArray explodable =
		spd::game::com::watabou::utils::BArray::not_(level.solid);
	spd::game::com::watabou::utils::BArray::or_(level.flamable, explodable,
	                                           explodable);
	spd::game::com::watabou::utils::PathFinder::buildDistanceMap(
		cell, explodable, 1);

	// Java: for (int i = 0; i < PathFinder.distance.length; i++)
	//           if (PathFinder.distance[i] != Integer.MAX_VALUE) {
	//               affectedCells.add(i);
	//               Char ch = Actor.findChar(i);
	//               if (ch != null) affectedChars.add(ch); }
	const std::vector<int32_t>& distance =
		spd::game::com::watabou::utils::PathFinder::distance;
	for (int i = 0; i < static_cast<int>(distance.size()); i++) {
		if (distance[static_cast<size_t>(i)] != spd::Integer::MAX_VALUE) {
			affectedCells.push_back(i);
			actors::Char* const ch = actors::Actor::findChar(i);
			if (ch != nullptr) {
				affectedChars.push_back(ch);
			}
		}
	}

	bool terrainAffected = false;
	for (const int32_t i : affectedCells) {
		// Java: if (Dungeon.level.heroFOV[i])
		//           CellEmitter.get(i).burst(SmokeParticle.FACTORY, 4);
		// -- VFX only.

		// Java: if (Dungeon.level.flamable[i]) {
		//           Dungeon.level.destroy(i);
		//           GameScene.updateMap(i);
		//           terrainAffected = true; }
		if (level.flamable[static_cast<size_t>(i)] != 0) {
			level.destroy(i);
			scenes::GameScene::updateMap(i);
			terrainAffected = true;
		}

		// Java: Heap heap = Dungeon.level.heaps.get(i);
		//       if (heap != null) heap.explode();
		const spd::Ref<items::Heap> heap = level.heaps.get(i);
		if (heap != nullptr) {
			heap->explode();
		}
	}

	for (actors::Char* const ch : affectedChars) {
		// Java: if (!ch.isAlive()) continue;
		if (!ch->isAlive()) {
			continue;
		}

		// Java: int dmg = Random.NormalIntRange(4 + Dungeon.scalingDepth(),
		//                                       12 + 3*Dungeon.scalingDepth());
		//       dmg -= ch.drRoll();
		//       if (dmg > 0) ch.damage(dmg, this);
		int32_t dmg =
			spd::game::com::watabou::utils::Random::NormalIntRange(
				4 + Dungeon::scalingDepth(), 12 + 3 * Dungeon::scalingDepth());
		dmg -= ch->drRoll();
		if (dmg > 0) {
			ch->damage(dmg, actors::Char::DamageSource(kBomb));
		}

		// Java: if (ch == Dungeon.hero && !ch.isAlive()) {
		//           if (this instanceof ConjuredBomb)
		//               Badges.validateDeathFromFriendlyMagic();
		//           GLog.n(Messages.get(this, "ondeath"));
		//           Dungeon.fail(this); }
		if (isDungeonHero(*ch) && !ch->isAlive()) {
			unportedMethod("Bomb::explode(hero death)",
			               "Badges, GLog and Dungeon::fail");
		}
	}

	// Java: if (terrainAffected) Dungeon.observe();
	if (terrainAffected) {
		Dungeon::observe();
	}
}

}  // namespace

// Java's instance initializer (:34-37).
ExplosiveTrap::ExplosiveTrap() {
	color = ORANGE;
	shape = DIAMOND;
}

// Java: @Override public void activate() (:39-52)
void ExplosiveTrap::activate() {
	Level& level = requireLevel("ExplosiveTrap::activate");

	// Java: for (int i : PathFinder.NEIGHBOURS9)
	//           if (Actor.findChar(pos+i) instanceof Mob)
	//               Buff.prolong(Actor.findChar(pos+i),
	//                            HazardAssistTracker.class, DURATION);
	// (:42-46)
	for (const int32_t offset :
	     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS9) {
		actors::Char* const ch = actors::Actor::findChar(pos + offset);
		if (ch != nullptr && isMob(*ch)) {
			actors::buffs::Buff::prolong<Trap::HazardAssistTracker>(
				refOf(*ch), kHazardAssistTracker,
				Trap::HazardAssistTracker::DURATION);
		}
	}

	// Java: new Bomb().explode(pos); (:48)
	explodeAt(level, pos);

	// Java: if (reclaimed && !Dungeon.hero.isAlive())
	//           Badges.validateDeathFromFriendlyMagic(); (:49-51)
	if (reclaimed) {
		if (Dungeon::hero == nullptr) {
			// Java's short-circuit dereferences Dungeon.hero here: its NPE.
			spd::throwJavaException(
				"NullPointerException",
				"ExplosiveTrap::activate: Dungeon.hero is null "
				"(ExplosiveTrap.java:49)");
		}
		if (!Dungeon::hero->isAlive()) {
			unportedMethod("ExplosiveTrap::activate(reclaimed hero death)",
			               "Badges");
		}
	}
}

const char* ExplosiveTrap::javaClassName() const {
	return kName;
}

bool ExplosiveTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trap::isInstanceOf(javaClassName);
}

const messages::MessageClass* ExplosiveTrap::messageClass() const {
	static const messages::MessageClass kChain{kName, Trap::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.ExplosiveTrap",
	ExplosiveTrap);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
