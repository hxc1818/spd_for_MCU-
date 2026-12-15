// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// DistortionTrap (SPN v4.0.3), implementation. DistortionTrap.h owns the
// scope and the guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/DistortionTrap.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mimic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/MobSpawner.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Piranha.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Statue.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Wraith.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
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

using spd::game::com::watabou::utils::Random;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.DistortionTrap";

// Loud refusal for a dependency that has no port yet (Trap.cpp's policy).
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Java dereferences Dungeon.level directly (passable, avoid, openSpace,
// traps, mobs): a null level is its NullPointerException.
Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes the boolean[] passable/avoid/openSpace unchecked; out of range
// is ArrayIndexOutOfBoundsException, never undefined behaviour.
bool flagAt(const spd::game::com::watabou::utils::BoolArray& flags, int cell,
            const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= flags.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: flag[%d], length %d", where, cell,
			static_cast<int>(flags.size()));
	}
	return flags[static_cast<size_t>(cell)] != 0;
}

// Java: Reflection.newInstance(Class<? extends Mob>). The registry entry
// constructs a Bundlable; the rotation only ever holds Mob subclasses, so the
// downcast is the port's established blind registry cast (MobSpawner's
// classNamed callers). A missing entry is a dropped registration, never game
// state, so it is loud.
spd::Ref<actors::mobs::Mob> spawnFromClass(const spd::Class* cls,
                                         const char* where) {
	if (cls == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: the mob rotation returned a null class", where);
	}
	spd::Bundlable* const raw = cls->factory();
	if (raw == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: the factory for %s returned null", where, cls->name);
	}
	return spd::Ref<actors::mobs::Mob>(
		static_cast<actors::mobs::Mob*>(raw));
}

}  // namespace

// Java's instance initializer (:57-60).
DistortionTrap::DistortionTrap() {
	color = TEAL;
	shape = LARGE_DOT;
}

// Java: @Override public void activate() (:62-162)
void DistortionTrap::activate() {
	Level& level = requireLevel("DistortionTrap::activate");

	// Java: int nMobs = 3;
	//       if (Random.Int( 2 ) == 0) { nMobs++; if (Random.Int( 2 ) == 0)
	//           nMobs++; } (:65-71)
	int nMobs = 3;
	if (Random::Int(2) == 0) {
		++nMobs;
		if (Random::Int(2) == 0) {
			++nMobs;
		}
	}

	// Java: ArrayList<Integer> candidates = new ArrayList<>();
	//       for (int i = 0; i < PathFinder.NEIGHBOURS8.length; i++) {
	//           int p = pos + PathFinder.NEIGHBOURS8[i];
	//           if (Actor.findChar( p ) == null
	//               && (Dungeon.level.passable[p] || Dungeon.level.avoid[p]))
	//               candidates.add( p );
	//       } (:73-80)
	spd::ArrayList<int32_t> candidates;
	for (const int32_t offset :
	     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS8) {
		const int cell = pos + offset;
		if (actors::Actor::findChar(cell) == nullptr &&
		    (flagAt(level.passable, cell, "DistortionTrap::activate") ||
		     flagAt(level.avoid, cell, "DistortionTrap::activate"))) {
			candidates.add(cell);
		}
	}

	// Java: ArrayList<Integer> respawnPoints = new ArrayList<>();
	//       while (nMobs > 0 && candidates.size() > 0) {
	//           int index = Random.index( candidates );
	//           respawnPoints.add( candidates.remove( index ) );
	//           nMobs--;
	//       } (:82-89)
	spd::ArrayList<int32_t> respawnPoints;
	while (nMobs > 0 && candidates.size() > 0) {
		const int index = Random::index(
			static_cast<size_t>(candidates.size()));
		respawnPoints.add(candidates.remove(index));
		--nMobs;
	}

	// Java: ArrayList<Mob> mobs = new ArrayList<>();
	spd::ArrayList<spd::Ref<actors::mobs::Mob>> mobs;

	int summoned = 0;
	for (const int32_t point : respawnPoints) {
		++summoned;
		spd::Ref<actors::mobs::Mob> mob;

		// Java's switch (:97-132). The textual case order is kept in the
		// comments; case 1 falls through to the rotation branch.
		if (summoned == 1) {
			// Java: case 1: if (Dungeon.depth != 5 && Random.Int(100) == 0){
			//           mob = new RatKing(); break; }
			// RatKing is not ported; refuse exactly where Java would build it.
			if (Dungeon::depth != 5 && Random::Int(100) == 0) {
				unportedMethod("DistortionTrap::activate(RatKing)",
				               "RatKing");
			}
			// Falls through to case 3/5/default.
			int floor;
			do {
				floor = Random::Int(25);
			} while (Dungeon::bossLevel(floor));
			mob = spawnFromClass(
				actors::mobs::MobSpawner::getMobRotation(floor).get(0),
				"DistortionTrap::activate");
		} else if (summoned == 2) {
			// Java: case 2: switch (Random.Int(4)) { ... } (:110-128)
			const int roll = Random::Int(4);
			if (roll == 1) {
				// yes it's intended that these are likely to die right away
				mob = actors::mobs::Piranha::random();
			} else if (roll == 2) {
				const spd::Ref<actors::mobs::Mimic> mimic =
					actors::mobs::Mimic::spawnAt(point, false, {});
				mimic->stopHiding();
				mob = mimic;
				mob->alignment = actors::Char::Alignment::ENEMY;
			} else if (roll == 3) {
				mob = actors::mobs::Statue::random(false);
			} else {
				// case 0: default: wraiths spawn themselves.
				const spd::Ref<actors::mobs::Wraith> wraith =
					actors::mobs::Wraith::spawnAt(point);
				(void)wraith;
				continue;
			}
		} else if (summoned == 4) {
			// Java: case 4: mob = Reflection.newInstance(
			//           Random.element(MobSpawner.RARE_ALTS.values()));
			// A rare alt that is not ported yet (GnollExile, HermitCrab, ...)
			// is a generated registry stub, so spawnFromClass's factory call
			// is the loud guard for it.
			const spd::ArrayList<const spd::Class*> alts =
				actors::mobs::MobSpawner::rareAlts().values();
			mob = spawnFromClass(*Random::element(alts.vec()),
			                     "DistortionTrap::activate");
		} else {
			// Java: case 3: case 5: default: the normal rotation (:103-109).
			int floor;
			do {
				floor = Random::Int(25);
			} while (Dungeon::bossLevel(floor));
			mob = spawnFromClass(
				actors::mobs::MobSpawner::getMobRotation(floor).get(0),
				"DistortionTrap::activate");
		}

		// Java: if (Char.hasProp(mob, Char.Property.LARGE)
		//           && !Dungeon.level.openSpace[point]) continue; (:134-136)
		if (actors::Char::hasProp(mob.get(), actors::Char::Property::LARGE) &&
		    !flagAt(level.openSpace, point, "DistortionTrap::activate")) {
			continue;
		}

		// Java: mob.maxLvl = Hero.MAX_LEVEL-1;
		//       if (mob.state != mob.PASSIVE) mob.state = mob.WANDERING;
		//       mob.pos = point;
		//       GameScene.add(mob, DELAY);
		//       mobs.add(mob); (:138-144)
		mob->maxLvl = actors::hero::Hero::MAX_LEVEL - 1;
		if (mob->state != mob->PASSIVE) {
			mob->state = mob->WANDERING;
		}
		mob->pos = point;

		// GameScene.add(Mob, float) is not in the M1 GameScene port; its body
		// is reproduced here (GameScene.java:1176-1185) exactly as
		// FlockTrap.cpp does:
		//   Dungeon.level.mobs.add(mob);
		//   delay = (float)Math.ceil(Actor.now() + delay) - Actor.now();
		//   if (scene != null) { scene.addMobSprite(mob);
		//                       Actor.addDelayed(mob, delay);
		//                       mob.spendToWhole(); }
		level.mobs.add(mob);
		const float actualDelay =
			static_cast<float>(std::ceil(
				static_cast<double>(actors::Actor::now()) +
				static_cast<double>(DELAY))) -
			actors::Actor::now();
		if (scenes::GameScene::scene != nullptr) {
			// scene.addMobSprite(mob) -- rendering only; the scheduler half
			// below is what game logic needs.
			actors::Actor::addDelayed(mob, actualDelay);
			mob->spendToWhole();
		}

		mobs.add(mob);
	}

	// Java: Trap t;
	//       for (Mob mob : mobs){
	//           if ((t = Dungeon.level.traps.get(mob.pos)) != null && t.active) {
	//               if (t.disarmedByActivation) t.disarm();
	//               t.reveal();
	//               Bestiary.setSeen(t.getClass());
	//               Bestiary.countEncounter(t.getClass());
	//               t.activate();
	//           }
	//           ScrollOfTeleportation.appear(mob, mob.pos);
	//           Dungeon.level.occupyCell(mob);
	//       } (:147-160)
	for (const spd::Ref<actors::mobs::Mob>& mob : mobs) {
		const spd::Ref<Trap> t = level.traps.get(mob->pos);
		if (t != nullptr && t->active) {
			if (t->disarmedByActivation) {
				t->disarm();
			}
			t->reveal();
			// Java: Bestiary.setSeen(t.getClass());
			//       Bestiary.countEncounter(t.getClass());
			// The journal is unported: nothing to update without a hero,
			// loud with one (Trap::trigger's policy).
			if (Dungeon::hero != nullptr) {
				unportedMethod("DistortionTrap::activate", "Bestiary");
			}
			t->activate();
		}
		items::scrolls::ScrollOfTeleportation::appear(*mob, mob->pos);
		level.occupyCell(*mob);
	}
}

const char* DistortionTrap::javaClassName() const {
	return kName;
}

bool DistortionTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trap::isInstanceOf(javaClassName);
}

const messages::MessageClass* DistortionTrap::messageClass() const {
	static const messages::MessageClass kChain{kName, Trap::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.DistortionTrap",
	DistortionTrap);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
