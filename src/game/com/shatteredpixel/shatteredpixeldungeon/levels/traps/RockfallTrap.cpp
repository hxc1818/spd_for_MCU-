// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// RockfallTrap (SPN v4.0.3), implementation. RockfallTrap.h owns the scope
// and the guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/RockfallTrap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Paralysis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/RegularLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/Room.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.RockfallTrap";
const char* const kParalysis =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";
const char* const kHazardAssistTracker =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";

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

// Java dereferences Dungeon.level directly (traps, solid, heroFOV, width):
// a null level is its NullPointerException.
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

// Java indexes the boolean[] solid unchecked (room points and the flood).
bool solidAt(Level& level, int cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.solid.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: solid[%d], length %d", where, cell,
			static_cast<int>(level.solid.size()));
	}
	return level.solid[static_cast<size_t>(cell)] != 0;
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
			"RockfallTrap::activate: %s has no shared owner, so Buff and "
			"damage cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java's instance initializer (:49-55).
RockfallTrap::RockfallTrap() {
	color = GREY;
	shape = DIAMOND;

	canBeHidden = false;
	avoidsClosedSpaces = true;
}

// Java: @Override public void activate() (:57-121)
void RockfallTrap::activate() {
	Level& level = requireLevel("RockfallTrap::activate");

	// Java: ArrayList<Integer> rockCells = new ArrayList<>(); (:60)
	spd::ArrayList<int32_t> rockCells;

	// Java: boolean onGround = Dungeon.level.traps.get(pos) == this; (:63)
	const bool onGround = level.traps.get(pos).get() == this;

	// Java: Room r = null;
	//       if (Dungeon.level instanceof RegularLevel)
	//           r = ((RegularLevel) Dungeon.level).room(pos); (:64-67)
	RegularLevel::RoomRef r;
	RegularLevel* const regular = level.asRegularLevel();
	if (regular != nullptr) {
		r = regular->room(pos);
	}

	if (onGround && r != nullptr) {
		// Java: for (Point p : r.getPoints())
		//           if (!Dungeon.level.solid[cell]) rockCells.add(cell);
		// (:70-77)
		for (const spd::game::com::watabou::utils::Point& p : r->getPoints()) {
			const int cell = level.pointToCell(p);
			if (!solidAt(level, cell, "RockfallTrap::activate(room)")) {
				rockCells.add(cell);
			}
		}
	} else {
		// Java: PathFinder.buildDistanceMap(
		//           pos, BArray.not( Dungeon.level.solid, null ), 2 );
		//       for (int i = 0; i < PathFinder.distance.length; i++)
		//           if (PathFinder.distance[i] < Integer.MAX_VALUE)
		//               rockCells.add(i); (:80-85)
		using spd::game::com::watabou::utils::BArray;
		using spd::game::com::watabou::utils::BoolArray;
		using spd::game::com::watabou::utils::PathFinder;
		const BoolArray passable = BArray::not_(level.solid, nullptr);
		PathFinder::buildDistanceMap(pos, passable, 2);
		for (size_t i = 0; i < PathFinder::distance.size(); ++i) {
			if (PathFinder::distance[i] < spd::Integer::MAX_VALUE) {
				rockCells.add(static_cast<int32_t>(i));
			}
		}
	}

	bool seen = false;
	for (const int32_t cell : rockCells) {
		// Java: if (Dungeon.level.heroFOV[cell]) {
		//           CellEmitter...start(Speck.factory(Speck.ROCK), ...);
		//           seen = true; } (:91-94) -- the emitter is VFX; the
		// unchecked heroFOV read stays.
		if (heroFovAt(level, cell, "RockfallTrap::activate")) {
			seen = true;
		}

		// Java: Char ch = Actor.findChar( cell ); (:96)
		actors::Char* const ch = actors::Actor::findChar(cell);
		if (ch == nullptr || !ch->isAlive()) {
			continue;
		}
		const spd::Ref<actors::Char> chRef = refOf(*ch);

		// Java: if (ch instanceof Mob)
		//           Buff.prolong(ch, Trap.HazardAssistTracker.class,
		//                        HazardAssistTracker.DURATION); (:99-101)
		if (isMob(*chRef)) {
			actors::buffs::Buff::prolong<Trap::HazardAssistTracker>(
				chRef, kHazardAssistTracker,
				Trap::HazardAssistTracker::DURATION);
		}

		// Java: int damage = Random.NormalIntRange(
		//           5+scalingDepth(), 10+scalingDepth()*2);
		//       damage -= ch.drRoll();
		//       ch.damage( Math.max(damage, 0), this ); (:102-104)
		int32_t damage = spd::game::com::watabou::utils::Random::NormalIntRange(
			5 + scalingDepth(), 10 + scalingDepth() * 2);
		damage -= chRef->drRoll();
		chRef->damage(spd::Math::max(damage, static_cast<int32_t>(0)),
		              actors::Char::DamageSource(kName));

		if (chRef->isActive()) {
			// Java: Buff.prolong(ch, Paralysis.class, Paralysis.DURATION);
			// (:107)
			actors::buffs::Buff::prolong<actors::buffs::Paralysis>(
				chRef, kParalysis, actors::buffs::Paralysis::DURATION);
			// Linker anchor, not a call: see kLinkParalysis.
			(void)kLinkParalysis;
		} else if (!chRef->isAlive() && isDungeonHero(*chRef)) {
			// Java: Dungeon.fail(this);
			//       GLog.n(Messages.get(this, "ondeath"));
			//       if (reclaimed) Badges.validateDeathFromFriendlyMagic();
			// (:108-112)
			unportedMethod("RockfallTrap::activate(hero death)",
			               "Dungeon::fail, GLog and Badges");
		}
	}

	// Java: if (seen) { PixelScene.shake(3, 0.7f); Sample...; } (:116-119) --
	// screen shake and audio only; `seen` has no headless effect.
	(void)seen;
}

const char* RockfallTrap::javaClassName() const {
	return kName;
}

bool RockfallTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trap::isInstanceOf(javaClassName);
}

const messages::MessageClass* RockfallTrap::messageClass() const {
	static const messages::MessageClass kChain{kName, Trap::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.RockfallTrap",
	RockfallTrap);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
