// SPD-MCU -- port of ...actors.mobs.PhantomPiranha. See PhantomPiranha.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/PhantomPiranha.h"

#include <cstddef>
#include <cstdint>
#include <vector>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Corruption.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/PinCushion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.PhantomPiranha";

// -fno-rtti class references, as exact dotted names.
const char* const kPhantomMeat =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.PhantomMeat";
const char* const kWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kClericSpell =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.ClericSpell";
const char* const kCorruption =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Corruption";
const char* const kPinCushion =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.PinCushion";

// Linker anchors, not calls (see Piranha.cpp). PinCushion and Corruption are
// delivered/ported Buffs referenced here only by dotted name.
spd::Ref<buffs::Corruption> (*volatile const kLinkCorruption)() = []() {
	return spd::makeRef<buffs::Corruption>();
};
spd::Ref<buffs::PinCushion> (*volatile const kLinkPinCushion)() = []() {
	return spd::makeRef<buffs::PinCushion>();
};

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.PhantomPiranha",
	PhantomPiranha);

// Loud refusal for a dependency that has no port yet. Same policy as the
// registry's unportedClass(): a silent skip would drop gameplay state.
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Dungeon.level for the direct dereferences. Java throws
// NullPointerException; the port has no null Ref dereference.
levels::Level& levelOrThrow(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes boolean[] unchecked and throws when the cell is outside the
// level; the port's BoolArray is a std::vector, so reproduce Java's throw.
void requireLevelCell(const levels::Level& level, int32_t cell,
                      const char* where) {
	if (cell < 0 ||
	    static_cast<std::size_t>(cell) >=
	        static_cast<std::size_t>(level.length())) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: cell %d outside the %d-cell level", where, cell,
			level.length());
	}
}

// The headless-observable subset of
//   ScrollOfTeleportation.appear( Char ch, int pos )
//     (ScrollOfTeleportation.java:292-323)
// ScrollOfTeleportation is unported. Its only gameplay line is
// `ch.move( pos, false )` (Char.move itself calls Level.occupyCell); the rest
// is sprite motion/placement, an AlphaTweener, Speck emitters, camera follow
// and a teleport sound. With the headless null sprite those branches are
// unreachable, so the move is reproduced and a non-null sprite (which would
// reach them) refuses instead of silently dropping the VFX (the Golem.cpp
// pattern).
void appear(Char& ch, int dest) {
	// Java: ch.sprite.interruptMotion(); (:294)
	if (ch.sprite != nullptr) {
		unportedMethod("ScrollOfTeleportation::appear",
		               "CharSprite::interruptMotion (ScrollOfTeleportation.java:"
		               "294)");
	}

	// Java: the heroFOV sound/emitter checks (:296-302) are audio/visual only.
	ch.move(dest, false);

	// Java: if (ch.pos == pos) { ch.sprite.interruptMotion();
	//                            ch.sprite.place(pos); } (:305-308)
	// Java: if (ch.invisible == 0) { ch.sprite.alpha(0); ...
	//         new AlphaTweener(...); } (:310-313)
	// Java: ch.sprite.emitter().start(...) or Camera.main.panFollow(...)
	// (:315-322). All of them are sprite-side; the null sprite skips them.
	if (ch.sprite != nullptr) {
		unportedMethod("ScrollOfTeleportation::appear",
		               "CharSprite::place/alpha/emitter and Camera "
		               "(ScrollOfTeleportation.java:305-322)");
	}
}

}  // namespace

// Java's instance initializer (:43-48).
PhantomPiranha::PhantomPiranha() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites."
		"PhantomPiranhaSprite";

	// Java: loot = PhantomMeat.class; lootChance = 1f;
	loot = kPhantomMeat;
	lootChance_ = 1.0f;
}

const char* PhantomPiranha::javaClassName() const {
	return kName;
}

// Java: @Override public void damage(int dmg, Object src) (:50-85)
//   Char dmgSource = null;
//   if (src instanceof Char) dmgSource = (Char)src;
//   if (src instanceof Wand || src instanceof ClericSpell)
//       dmgSource = Dungeon.hero;
//
//   if (dmgSource == null || !Dungeon.level.adjacent(pos, dmgSource.pos)){
//       dmg = Math.round(dmg/2f); //halve damage taken if we are going to teleport
//   }
//   super.damage(dmg, src);
//
//   if (isAlive() && !(src instanceof Corruption)) {
//       if (dmgSource != null) {
//           if (!Dungeon.level.adjacent(pos, dmgSource.pos)) {
//               ArrayList<Integer> candidates = new ArrayList<>();
//               for (int i : PathFinder.NEIGHBOURS8) {
//                   if (Dungeon.level.water[dmgSource.pos + i]
//                           && Actor.findChar(dmgSource.pos + i) == null) {
//                       candidates.add(dmgSource.pos + i);
//                   }
//               }
//               if (!candidates.isEmpty()) {
//                   PinCushion pin = buff(PinCushion.class);
//                   if (pin != null) pin.detach();
//                   ScrollOfTeleportation.appear(this,
//                           Random.element(candidates));
//                   aggro(dmgSource);
//               } else {
//                   teleportAway();
//               }
//           }
//       } else {
//           teleportAway();
//       }
//   }
void PhantomPiranha::damage(int32_t dmg, const Char::DamageSource& src) {
	// `src instanceof Char` is the DamageSource token's character slot.
	Char* dmgSource = src.character;
	if (src.isInstanceOf(kWand) || src.isInstanceOf(kClericSpell)) {
		dmgSource = Dungeon::heroChar();
	}

	levels::Level& level = levelOrThrow("PhantomPiranha::damage()");
	requireLevelCell(level, pos, "PhantomPiranha::damage()");

	if (dmgSource == nullptr || !level.adjacent(pos, dmgSource->pos)) {
		dmg = spd::Math::round(static_cast<float>(dmg) / 2.0f);
	}

	Mob::damage(dmg, src);

	if (isAlive() && !src.isInstanceOf(kCorruption)) {
		if (dmgSource != nullptr) {
			if (!level.adjacent(pos, dmgSource->pos)) {
				std::vector<int32_t> candidates;
				for (const int i : PathFinder::NEIGHBOURS8) {
					const int cell = dmgSource->pos + i;
					requireLevelCell(level, cell,
					                 "PhantomPiranha::damage()");
					if (level.water[static_cast<std::size_t>(cell)] &&
					    Actor::findChar(cell) == nullptr) {
						candidates.push_back(cell);
					}
				}
				if (!candidates.empty()) {
					const spd::Ref<buffs::Buff> pin = buff(kPinCushion);
					if (pin != nullptr) {
						pin->detach();
					}
					appear(*this, *Random::element(candidates));
					aggro(dmgSource);
				} else {
					teleportAway();
				}
			}
		} else {
			teleportAway();
		}
	}

	(void)kLinkCorruption;
	(void)kLinkPinCushion;
}

// Java: @Override public int defenseProc(Char enemy, int damage) (:87-90)
//   return super.defenseProc(enemy, damage);
int32_t PhantomPiranha::defenseProc(Char* enemy, int32_t damage) {
	return Piranha::defenseProc(enemy, damage);
}

// Java: @Override public void dieOnLand() (:92-97)
//   if (!teleportAway()) super.dieOnLand();
void PhantomPiranha::dieOnLand() {
	if (!teleportAway()) {
		Piranha::dieOnLand();
	}
}

// Java: private boolean teleportAway() (:99-128)
//   if (flying) return false;
//   for each cell: if water and no char:
//       heroFOV ? inFOVCandidates : outFOVCandidates
//   if (!outFOVCandidates.isEmpty()) {
//       if (Dungeon.level.heroFOV[pos]) GLog.i(...);
//       ScrollOfTeleportation.appear(this, Random.element(outFOVCandidates));
//       return true;
//   } else if (!inFOVCandidates.isEmpty()) {
//       ScrollOfTeleportation.appear(this, Random.element(inFOVCandidates));
//       return true;
//   }
//   return false;
bool PhantomPiranha::teleportAway() {
	if (flying) {
		return false;
	}

	levels::Level& level = levelOrThrow("PhantomPiranha::teleportAway()");
	requireLevelCell(level, pos, "PhantomPiranha::teleportAway()");

	std::vector<int32_t> inFOVCandidates;
	std::vector<int32_t> outFOVCandidates;
	for (int i = 0; i < level.length(); ++i) {
		if (level.water[static_cast<std::size_t>(i)] &&
		    Actor::findChar(i) == nullptr) {
			if (level.heroFOV[static_cast<std::size_t>(i)]) {
				inFOVCandidates.push_back(i);
			} else {
				outFOVCandidates.push_back(i);
			}
		}
	}

	if (!outFOVCandidates.empty()) {
		// Java: if (Dungeon.level.heroFOV[pos])
		//           GLog.i(Messages.get(this, "teleport_away")); (:118)
		// Text-only UI; GLog is unported, skipped not faked.
		appear(*this, *Random::element(outFOVCandidates));
		return true;
	} else if (!inFOVCandidates.empty()) {
		appear(*this, *Random::element(inFOVCandidates));
		return true;
	}

	return false;
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
