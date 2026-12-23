// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// SummoningTrap (SPN v4.0.3), implementation. SummoningTrap.h owns the scope
// and the guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/SummoningTrap.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Bestiary.h"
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

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.SummoningTrap";

// Java dereferences Dungeon.level directly (passable/avoid): a null level is
// its NullPointerException.
Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes the boolean[] passable/avoid unchecked; out of range is
// ArrayIndexOutOfBoundsException, never undefined behaviour.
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

}  // namespace

// Java's instance initializer (:40-43).
SummoningTrap::SummoningTrap() {
	color = TEAL;
	shape = WAVES;
}

// Java: @Override public void activate() (:45-106)
void SummoningTrap::activate() {
	Level& level = requireLevel("SummoningTrap::activate");

	// Java: int nMobs = 1;
	//       if (Random.Int( 2 ) == 0) { nMobs++; if (Random.Int( 2 ) == 0)
	//           nMobs++; } (:48-54)
	int nMobs = 1;
	if (spd::game::com::watabou::utils::Random::Int(2) == 0) {
		++nMobs;
		if (spd::game::com::watabou::utils::Random::Int(2) == 0) {
			++nMobs;
		}
	}

	// Java: ArrayList<Integer> candidates = new ArrayList<>();
	//       for (int i = 0; i < PathFinder.NEIGHBOURS8.length; i++) {
	//           int p = pos + PathFinder.NEIGHBOURS8[i];
	//           if (Actor.findChar( p ) == null
	//               && (Dungeon.level.passable[p] || Dungeon.level.avoid[p]))
	//               candidates.add( p );
	//       } (:56-63)
	spd::ArrayList<int32_t> candidates;
	for (const int32_t offset :
	     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS8) {
		const int cell = pos + offset;
		if (actors::Actor::findChar(cell) == nullptr &&
		    (flagAt(level.passable, cell, "SummoningTrap::activate") ||
		     flagAt(level.avoid, cell, "SummoningTrap::activate"))) {
			candidates.add(cell);
		}
	}

	// Java: ArrayList<Integer> respawnPoints = new ArrayList<>();
	//       while (nMobs > 0 && candidates.size() > 0) {
	//           int index = Random.index( candidates );
	//           respawnPoints.add( candidates.remove( index ) );
	//           nMobs--;
	//       } (:65-72)
	spd::ArrayList<int32_t> respawnPoints;
	while (nMobs > 0 && candidates.size() > 0) {
		const int index = spd::game::com::watabou::utils::Random::index(
			static_cast<size_t>(candidates.size()));
		respawnPoints.add(candidates.remove(index));
		--nMobs;
	}

	// Java: ArrayList<Mob> mobs = new ArrayList<>();
	//       for (Integer point : respawnPoints) {
	//           Mob mob = Dungeon.level.createMob();
	//           while (Char.hasProp(mob, Char.Property.LARGE)
	//                  && !Dungeon.level.openSpace[point]) mob = createMob();
	//           if (mob != null) { if (mob.state != mob.PASSIVE)
	//               mob.state = mob.WANDERING;
	//               mob.pos = point;
	//               GameScene.add( mob, DELAY );
	//               mobs.add( mob ); } } (:74-89)
	spd::ArrayList<spd::Ref<actors::mobs::Mob>> mobs;
	for (const int32_t point : respawnPoints) {
		spd::Ref<actors::mobs::Mob> mob = level.createMob();
		while (actors::Char::hasProp(mob.get(),
		                             actors::Char::Property::LARGE) &&
		       !flagAt(level.openSpace, point, "SummoningTrap::activate")) {
			mob = level.createMob();
		}
		if (mob != nullptr) {
			if (mob->state != mob->PASSIVE) {
				mob->state = mob->WANDERING;
			}
			mob->pos = point;
			// GameScene.add(Mob, float) is not in the M1 GameScene port; its
			// body is reproduced here (GameScene.java:1176-1185) exactly as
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
				// scene.addMobSprite(mob) -- rendering only; the scheduler
				// half below is what game logic needs.
				actors::Actor::addDelayed(mob, actualDelay);
				mob->spendToWhole();
			}
			mobs.add(mob);
		}
	}

	// Java's post-spawn loop (:91-104) re-triggers the trap under each new mob
	// (disarm/reveal/Bestiary/activate), then calls
	// ScrollOfTeleportation.appear(mob, mob.pos) and Dungeon.level.occupyCell.
	for (const spd::Ref<actors::mobs::Mob>& mob : mobs) {
		const spd::Ref<Trap> t = level.traps.get(mob->pos);
		if (t != nullptr && t->active) {
			if (t->disarmedByActivation) {
				t->disarm();
			}
			t->reveal();
			// Java: Bestiary.setSeen(t.getClass());
			//       Bestiary.countEncounter(t.getClass());
			const spd::Class* const trapClass = spd::findClass(t->javaClassName());
			journal::Bestiary::setSeen(trapClass);
			journal::Bestiary::countEncounter(trapClass);
			t->activate();
		}
		items::scrolls::ScrollOfTeleportation::appear(*mob, mob->pos);
		level.occupyCell(*mob);
	}
}

const char* SummoningTrap::javaClassName() const {
	return kName;
}

bool SummoningTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trap::isInstanceOf(javaClassName);
}

const messages::MessageClass* SummoningTrap::messageClass() const {
	static const messages::MessageClass kChain{kName, Trap::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.SummoningTrap",
	SummoningTrap);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
