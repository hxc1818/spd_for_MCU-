// SPD-MCU -- port of ...levels.traps.FlockTrap (SPN v4.0.3), implementation.
// FlockTrap.h owns the scope and the seam notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/FlockTrap.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Sheep.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace traps {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.FlockTrap";

const char* const kHazardAssistTracker =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";

// See the header's LINK ANCHOR note. The volatile read in activate() stops the
// optimiser from discarding it (a plain `(void)` is dropped at -O2).
spd::Ref<actors::mobs::npcs::Sheep> (*volatile const kLinkSheep)() = []() {
	return spd::makeRef<actors::mobs::npcs::Sheep>();
};

// Loud refusal for a dependency that has no port yet (the Mob.cpp policy).
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Dungeon.level for Java's direct dereference (a null level is its NPE).
Level& levelOrThrow(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java: `c instanceof Mob`. Hero and Mob are the only direct Char subclasses
// in the Java tree and Hero has none, so on a non-null Char this is exactly
// "not a Hero" -- Char::asHero() is the port's hierarchy seam.
bool isMob(actors::Char& ch) {
	return ch.asHero() == nullptr;
}

// Buff::prolong takes a Ref<Char> because Char is Ref-owned. A Char without a
// shared owner cannot yield one (shared_from_this would terminate), so refuse
// first -- the FlashingTrap.cpp convention.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"FlockTrap::activate: %s has no shared owner, so Buff::prolong "
			"cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java's instance initializer (:42-45).
FlockTrap::FlockTrap() {
	color = WHITE;
	shape = WAVES;
}

// Java: @Override public void activate() (:49-83)
void FlockTrap::activate() {
	// Linker anchor, not a call: see kLinkSheep.
	(void)kLinkSheep;

	Level& level = levelOrThrow("FlockTrap::activate()");

	using spd::game::com::watabou::utils::BArray;
	using spd::game::com::watabou::utils::PathFinder;

	// Java: PathFinder.buildDistanceMap( pos, BArray.not( Dungeon.level.solid,
	//         null ), 2 ); (:50)
	PathFinder::buildDistanceMap(pos, BArray::not_(level.solid), 2);

	// Java: ArrayList<Integer> spawnPoints = new ArrayList<>(); for (...) if
	//         (PathFinder.distance[i] < Integer.MAX_VALUE) spawnPoints.add(i);
	// (:51-56)
	spd::ArrayList<int32_t> spawnPoints;
	for (int i = 0; i < static_cast<int>(PathFinder::distance.size()); i++) {
		if (PathFinder::distance[static_cast<size_t>(i)] < INT32_MAX) {
			spawnPoints.add(i);
		}
	}

	for (const int32_t i : spawnPoints) {
		// Java: if (Dungeon.level.insideMap(i)
		//             && Actor.findChar(i) == null
		//             && !(Dungeon.level.pit[i])) { (:60-62)
		if (level.insideMap(i) && actors::Actor::findChar(i) == nullptr &&
		    level.pit[static_cast<size_t>(i)] == 0) {
			// Java: Sheep sheep = new Sheep(); sheep.initialize(6);
			//         sheep.pos = i; (:63-65)
			const spd::Ref<actors::mobs::npcs::Sheep> sheep =
				spd::makeRef<actors::mobs::npcs::Sheep>();
			sheep->initialize(6.0f);
			sheep->pos = i;

			// Java: GameScene.add(sheep); (:66). GameScene::add(Mob) is not in
			// the M1 GameScene port, so its body is reproduced here
			// (GameScene.java:1176-1185), exactly as Ghoul.cpp does:
			//   Dungeon.level.mobs.add(mob);
			//   delay = (float)Math.ceil(Actor.now() + delay) - Actor.now();
			//   if (scene != null) {
			//       scene.addMobSprite(mob);
			//       Actor.addDelayed(mob, delay);
			//       mob.spendToWhole();
			//   }
			level.mobs.add(sheep);
			const float delay =
				static_cast<float>(std::ceil(
					static_cast<double>(actors::Actor::now()))) -
				actors::Actor::now();
			if (scenes::GameScene::scene != nullptr) {
				// scene.addMobSprite(sheep) -- rendering only; the scheduler
				// half below is what game logic needs.
				actors::Actor::addDelayed(sheep, delay);
				sheep->spendToWhole();
			}

			// Java: CellEmitter.get(i).burst(Speck.factory(Speck.WOOL), 4);
			// (:67) -- pure VFX, no headless state.

			// Java: Trap t; if ((t = Dungeon.level.traps.get(i)) != null
			//         && t.active) { ... } (:59, :69-75)
			const spd::Ref<Trap> t = level.traps.get(i);
			if (t != nullptr && t->active) {
				if (t->disarmedByActivation) {
					t->disarm();
				}
				t->reveal();
				// Java: Bestiary.setSeen(t.getClass());
				//         Bestiary.countEncounter(t.getClass());
				// Unported journal state: skipped without a hero, refused
				// with one (Trap::trigger's policy).
				if (Dungeon::hero != nullptr) {
					unportedMethod("FlockTrap::activate()", "Bestiary");
				}
				t->activate();
			}

			// Java: Dungeon.level.occupyCell(sheep); (:76)
			level.occupyCell(*sheep);

		} else {
			// Java: } else if (Actor.findChar(i) instanceof Mob) {
			//             Buff.prolong(Actor.findChar(i),
			//                 Trap.HazardAssistTracker.class,
			//                 HazardAssistTracker.DURATION); (:77-79)
			actors::Char* const ch = actors::Actor::findChar(i);
			if (ch != nullptr && isMob(*ch)) {
				actors::buffs::Buff::prolong<Trap::HazardAssistTracker>(
					refOf(*ch), kHazardAssistTracker,
					Trap::HazardAssistTracker::DURATION);
			}
		}
	}

	// Java: Sample.INSTANCE.play(Assets.Sounds.PUFF); Sample...SHEEP; (:81-82)
	// Audio only, no headless state.
}

const char* FlockTrap::javaClassName() const {
	return kName;
}

bool FlockTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trap::isInstanceOf(javaClassName);
}

const messages::MessageClass* FlockTrap::messageClass() const {
	static const messages::MessageClass kChain{kName, Trap::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.FlockTrap",
	FlockTrap);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
