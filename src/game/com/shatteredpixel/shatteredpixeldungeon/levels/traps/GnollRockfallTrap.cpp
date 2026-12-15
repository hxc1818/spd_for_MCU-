// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// GnollRockfallTrap (SPN v4.0.3), implementation. GnollRockfallTrap.h owns
// the scope and the guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/GnollRockfallTrap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Paralysis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.GnollRockfallTrap";
const char* const kParalysis =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";
const char* const kHazardAssistTracker =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";

// -fno-rtti stand-ins for the three unported instanceof checks (see the
// header). Exact dotted names, no headers.
const char* const kMiningLevel =
	"com.shatteredpixel.shatteredpixeldungeon.levels.MiningLevel";
const char* const kGnollGeomancer =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGeomancer";
const char* const kGnollGuard =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGuard";

// See the header's LINK ANCHOR note. The volatile read in activate() stops
// the optimiser from discarding it (a plain `(void)` is dropped at -O2).
spd::Ref<actors::buffs::Paralysis> (*volatile const kLinkParalysis)() = []() {
	return spd::makeRef<actors::buffs::Paralysis>();
};

// Loud refusal for a dependency that has no port yet (Trap.cpp's policy).
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Java dereferences Dungeon.level directly (solid, map, traps, plants,
// heroFOV): a null level is its NullPointerException.
Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes the boolean[] heroFOV unchecked; out of range is
// ArrayIndexOutOfBoundsException, never undefined behaviour.
bool heroFovAt(Level& level, int cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: heroFOV[%d], length %d", where, cell,
			static_cast<int>(level.heroFOV.size()));
	}
	return level.heroFOV[static_cast<size_t>(cell)] != 0;
}

// Java: Dungeon.level.map[i+j] == Terrain.BARRICADE (:64). int[] reads are
// unchecked in Java, so an out-of-range index is an exception, not UB.
int32_t mapAt(Level& level, int cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: map[%d], length %d", where, cell,
			static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

// Java: `Dungeon.level instanceof MiningLevel` (:61, :102). MiningLevel is not
// ported; the dotted name is the -fno-rtti answer (Level has no asX() seam
// for it, and Level.h is owned elsewhere).
bool isMiningLevel(Level& level) {
	return std::strcmp(level.javaClassName(), kMiningLevel) == 0;
}

// Java: `ch instanceof Mob`. Hero and Mob are the only direct Char
// subclasses in the Java tree and Hero has none, so on a non-null Char this
// is exactly "not a Hero" -- Char::asHero() is the port's hierarchy seam.
bool isMob(actors::Char& ch) {
	return ch.asHero() == nullptr;
}

// Java: `ch == Dungeon.hero`. asHero() is the -fno-rtti identity question;
// a null Dungeon.hero is Java's null reference and never equal.
bool isDungeonHero(actors::Char& ch) {
	actors::hero::Hero* const hero = ch.asHero();
	return hero != nullptr && Dungeon::hero.get() == hero;
}

// Buff::prolong takes a Ref<Char> because Char is Ref-owned. A Char without a
// shared owner cannot yield one (shared_from_this would hit bad_weak_ptr and
// terminate), so refuse first -- the Guard.cpp convention. The returned Ref
// also pins the target across damage, like Java's local variable.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"GnollRockfallTrap::activate: %s has no shared owner, so Buff and "
			"damage cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java: @Override public void activate() (:52-116)
void GnollRockfallTrap::activate() {
	Level& level = requireLevel("GnollRockfallTrap::activate");

	spd::ArrayList<int32_t> rockCells;

	// Java: PathFinder.buildDistanceMap(
	//           pos, BArray.not( Dungeon.level.solid, null ), 2 );
	//       for (int i = 0; i < PathFinder.distance.length; i++) {
	//           if (PathFinder.distance[i] < Integer.MAX_VALUE) { ... } }
	// (:57-72)
	using spd::game::com::watabou::utils::BArray;
	using spd::game::com::watabou::utils::PathFinder;
	const spd::game::com::watabou::utils::BoolArray passable =
		BArray::not_(level.solid);
	PathFinder::buildDistanceMap(pos, passable, 2);
	for (size_t i = 0; i < PathFinder::distance.size(); ++i) {
		if (PathFinder::distance[i] >= spd::Integer::MAX_VALUE) {
			continue;
		}
		const int cell = static_cast<int>(i);
		if (isMiningLevel(level)) {
			// Java: boolean barricade = false;
			//       for (int j : PathFinder.NEIGHBOURS9)
			//           if (Dungeon.level.map[i+j] == Terrain.BARRICADE)
			//               barricade = true;
			//       if (barricade) continue;
			bool barricade = false;
			for (const int32_t offset : PathFinder::NEIGHBOURS9) {
				if (mapAt(level, cell + offset,
				          "GnollRockfallTrap::activate") ==
				    Terrain::BARRICADE) {
					barricade = true;
				}
			}
			if (barricade) {
				continue;
			}
		}
		rockCells.add(cell);
	}

	bool seen = false;
	for (const int32_t cell : rockCells) {
		// Java: if (Dungeon.level.heroFOV[cell]) {
		//           CellEmitter...start(Speck.factory(Speck.ROCK), ...);
		//           seen = true; } (:77-80) -- the emitter is VFX; the
		// unchecked heroFOV read stays.
		if (heroFovAt(level, cell, "GnollRockfallTrap::activate")) {
			seen = true;
		}

		// Java: Char ch = Actor.findChar( cell ); (:82)
		actors::Char* const ch = actors::Actor::findChar(cell);

		// Java: if (ch != null && ch.isAlive()
		//           && !(ch instanceof GnollGeomancer)) { ... }
		if (ch != nullptr && ch->isAlive() &&
		    std::strcmp(ch->javaClassName(), kGnollGeomancer) != 0) {
			const spd::Ref<actors::Char> chRef = refOf(*ch);

			// Java: if (ch instanceof Mob)
			//           Buff.prolong(ch, Trap.HazardAssistTracker.class,
			//                        HazardAssistTracker.DURATION); (:85-87)
			if (isMob(*chRef)) {
				actors::buffs::Buff::prolong<Trap::HazardAssistTracker>(
					chRef, kHazardAssistTracker,
					Trap::HazardAssistTracker::DURATION);
			}

			// Java: int damage = Random.NormalIntRange(6, 12);
			//       ch.damage( Math.max(damage, 0) , this); (:90-91)
			const int32_t damage =
				spd::game::com::watabou::utils::Random::NormalIntRange(6, 12);
			chRef->damage(spd::Math::max(damage, static_cast<int32_t>(0)),
			              actors::Char::DamageSource(kName));

			// Java: Buff.prolong(ch, Paralysis.class,
			//                    ch instanceof GnollGuard ? 10 : 3); (:94)
			const float paralysisDuration =
				std::strcmp(chRef->javaClassName(), kGnollGuard) == 0
					? 10.0f
					: 3.0f;
			actors::buffs::Buff::prolong<actors::buffs::Paralysis>(
				chRef, kParalysis, paralysisDuration);
			// Linker anchor, not a call: see kLinkParalysis.
			(void)kLinkParalysis;

			// Java: if (!ch.isAlive() && ch == Dungeon.hero) {
			//           Dungeon.fail( this );
			//           GLog.n( Messages.get(this, "ondeath") );
			//           if (reclaimed) Badges.validateDeathFromFriendlyMagic();
			//       } (:96-100)
			if (!chRef->isAlive() && isDungeonHero(*chRef)) {
				unportedMethod("GnollRockfallTrap::activate(hero death)",
				               "Dungeon::fail, GLog and Badges");
			}
		} else if (ch == nullptr && isMiningLevel(level) &&
		           // Java: Dungeon.level.traps.get(cell) == null
		           //       && Dungeon.level.plants.get(cell) == null
		           //       && Random.Int(2) == 0 (:101-105)
		           level.traps.get(cell) == nullptr &&
		           level.plants.get(cell) == nullptr &&
		           spd::game::com::watabou::utils::Random::Int(2) == 0) {
			// Java: Level.set( cell, Terrain.MINE_BOULDER );
			//       GameScene.updateMap(cell); (:106-107)
			Level::set(cell, Terrain::MINE_BOULDER);
			scenes::GameScene::updateMap(cell);
		}
	}

	// Java: if (seen) { PixelScene.shake(3, 0.7f); Sample...; } (:111-114) --
	// screen shake and audio only; `seen` has no headless effect.
	(void)seen;
}

const char* GnollRockfallTrap::javaClassName() const {
	return kName;
}

bool GnollRockfallTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       RockfallTrap::isInstanceOf(javaClassName);
}

const messages::MessageClass* GnollRockfallTrap::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                           RockfallTrap::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.GnollRockfallTrap",
	GnollRockfallTrap);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
