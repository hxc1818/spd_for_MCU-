// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// GeyserTrap (SPN v4.0.3), implementation. GeyserTrap.h owns the scope and the
// guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/GeyserTrap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.GeyserTrap";
const char* const kFire =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kHazardAssistTracker =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";

// Static-archive link anchors (the BurningTrap.h note): Fire and Burning are
// named here only as registry/text strings, so a static library could drop
// their .obj files and never run their SPD_REGISTER_CLASS initializers. The
// never-invoked thunks supply the missing references.
spd::Ref<actors::blobs::Fire> (*volatile const kLinkFire)() = []() {
	return spd::makeRef<actors::blobs::Fire>();
};
spd::Ref<actors::buffs::Burning> (*volatile const kLinkBurning)() = []() {
	return spd::makeRef<actors::buffs::Burning>();
};

// Loud refusal for a dependency that has no port yet (the Trap.cpp policy).
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Java dereferences Dungeon.level directly (solid, avoid, blobs).
Level& requireLevel(const char* where) {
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

// Java: `ch instanceof Mob` (Hero has no subclasses in the Java tree).
bool isMob(actors::Char& ch) {
	return ch.asHero() == nullptr;
}

// Java: `ch == Dungeon.hero`.
bool isDungeonHero(actors::Char& ch) {
	actors::hero::Hero* const hero = ch.asHero();
	return hero != nullptr && Dungeon::hero.get() == hero;
}

// Buff::prolong takes a Ref<Char>; refuse a Char without a shared owner first
// (the Guard.cpp convention).
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"GeyserTrap::activate: %s has no shared owner, so Buff::prolong "
			"cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java's instance initializer (:46-49) and field initializers (:51-52).
GeyserTrap::GeyserTrap() {
	color = TEAL;
	shape = DIAMOND;

	centerKnockBackDirection = -1;
	source = this;
}

// Java: `source == this` (:79, :109).
bool GeyserTrap::sourceIsThis() const {
	return source == static_cast<const void*>(this);
}

// Java: @Override public void activate() (:54-150)
void GeyserTrap::activate() {
	Level& level = requireLevel("GeyserTrap::activate");

	// Keep Fire.cpp.obj / Burning.cpp.obj (and their registrations) in the link.
	(void)kLinkFire;
	(void)kLinkBurning;

	// Java: Splash.at(...); Sample.INSTANCE.play(Assets.Sounds.GAS) (:56-57) --
	// VFX/audio only.

	// Java: Fire fire = (Fire) Dungeon.level.blobs.get(Fire.class); (:59)
	spd::Ref<actors::blobs::Blob> fire;
	const spd::Class* const fireClass = spd::findClass(kFire);
	if (fireClass != nullptr) {
		fire = level.blobs.get(fireClass);
	}

	// Java: PathFinder.buildDistanceMap(pos, BArray.not(Dungeon.level.solid,
	//       null), 2); (:60)
	spd::game::com::watabou::utils::PathFinder::buildDistanceMap(
		pos, spd::game::com::watabou::utils::BArray::not_(level.solid), 2);

	// Java: for (int i = 0; i < PathFinder.distance.length; i++) (:61)
	const std::vector<int32_t>& distance =
		spd::game::com::watabou::utils::PathFinder::distance;
	for (int i = 0; i < static_cast<int>(distance.size()); i++) {
		if (distance[static_cast<size_t>(i)] == 2 &&
		    spd::game::com::watabou::utils::Random::Int(3) > 0) {
			// Java: Dungeon.level.setCellToWater(true, i);
			//       if (fire != null) fire.clear(i); (:62-66)
			level.setCellToWater(true, i);
			if (fire != nullptr) {
				fire->clear(i);
			}
		} else if (distance[static_cast<size_t>(i)] < 2) {
			// Java: Dungeon.level.setCellToWater(true, i);
			//       if (fire != null) fire.clear(i); (:67-72)
			level.setCellToWater(true, i);
			if (fire != nullptr) {
				fire->clear(i);
			}
		}
	}

	// Java: for (int i : PathFinder.NEIGHBOURS8) { Char ch = ...; ... }
	// (:75-105)
	for (const int32_t offset :
	     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS8) {
		actors::Char* const ch = actors::Actor::findChar(pos + offset);
		if (ch == nullptr) {
			continue;
		}

		// Java: if (source == this && ch instanceof Mob)
		//           Buff.prolong(ch, HazardAssistTracker.class, DURATION);
		// (:79-81)
		if (sourceIsThis() && isMob(*ch)) {
			actors::buffs::Buff::prolong<Trap::HazardAssistTracker>(
				refOf(*ch), kHazardAssistTracker,
				Trap::HazardAssistTracker::DURATION);
		}

		// Java: if (Char.hasProp(ch, Char.Property.FIERY)) {
		//           int dmg = Random.NormalIntRange(5 + scalingDepth(),
		//                                           10 + scalingDepth()*2);
		//           dmg *= 0.67f;
		//           if (!ch.isImmune(GeyserTrap.class)) ch.damage(dmg, this); }
		// (:84-90)
		if (actors::Char::hasProp(ch, actors::Char::Property::FIERY)) {
			int32_t dmg =
				spd::game::com::watabou::utils::Random::NormalIntRange(
					5 + scalingDepth(), 10 + scalingDepth() * 2);
			// Java's compound assignment truncates back to int.
			dmg = static_cast<int32_t>(static_cast<float>(dmg) * 0.67f);
			if (!ch->isImmune(actors::Char::DamageSource(kName))) {
				ch->damage(dmg, actors::Char::DamageSource(kName));
			}
		}

		if (ch->isAlive()) {
			// Java: if (ch.buff(Burning.class) != null)
			//           ch.buff(Burning.class).detach(); (:93-95)
			const spd::Ref<actors::buffs::Buff> burning = ch->buff(kBurning);
			if (burning != nullptr) {
				burning->detach();
			}

			// Java: Ballistica trajectory = new Ballistica(pos, ch.pos,
			//                                               STOP_TARGET);
			//       trajectory = new Ballistica(trajectory.collisionPos,
			//           trajectory.path.get(trajectory.path.size() - 1),
			//           PROJECTILE);
			//       WandOfBlastWave.throwChar(ch, trajectory, 2, true, true,
			//                                 source); (:98-102)
			const mechanics::Ballistica trajectory(
				pos, ch->pos, mechanics::Ballistica::STOP_TARGET);
			if (!trajectory.collisionPos.has_value()) {
				// Java unboxes the Integer collisionPos: null is its NPE.
				spd::throwJavaException(
					"NullPointerException",
					"GeyserTrap::activate: Ballistica.collisionPos is null");
			}
			const mechanics::Ballistica past(
				*trajectory.collisionPos,
				trajectory.path.get(trajectory.path.size() - 1),
				mechanics::Ballistica::PROJECTILE);
			(void)past;
			unportedMethod("GeyserTrap::activate(knockback)",
			               "WandOfBlastWave::throwChar");
		}
	}

	// Java: Char ch = Actor.findChar(pos); (:107)
	actors::Char* const center = actors::Actor::findChar(pos);
	if (center != nullptr) {
		// Java: if (source == this && ch instanceof Mob)
		//           Buff.prolong(ch, HazardAssistTracker.class, DURATION);
		// (:109-111)
		if (sourceIsThis() && isMob(*center)) {
			actors::buffs::Buff::prolong<Trap::HazardAssistTracker>(
				refOf(*center), kHazardAssistTracker,
				Trap::HazardAssistTracker::DURATION);
		}

		// Java: int targetpos = -1; (:112)
		int targetpos = -1;
		if (centerKnockBackDirection != -1) {
			// Java: targetpos = centerKnockBackDirection; (:114)
			targetpos = centerKnockBackDirection;
		} else if (isDungeonHero(*center)) {
			// Java: ArrayList<Integer> candidates = new ArrayList<>();
			//       for (int i : NEIGHBOURS8)
			//           if (!Dungeon.level.avoid[pos+i]
			//               && !Dungeon.level.avoid[pos+i+i])
			//               candidates.add(pos+i);
			//       if (!candidates.isEmpty())
			//           targetpos = Random.element(candidates); (:116-126)
			std::vector<int32_t> candidates;
			for (const int32_t offset :
			     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS8) {
				if (!boolAt(level.avoid, pos + offset,
				            "GeyserTrap::activate") &&
				    !boolAt(level.avoid, pos + offset + offset,
				            "GeyserTrap::activate")) {
					candidates.push_back(pos + offset);
				}
			}
			if (!candidates.empty()) {
				targetpos =
					*spd::game::com::watabou::utils::Random::element(candidates);
			}
		} else {
			// Java: targetpos = pos + NEIGHBOURS8[Random.Int(8)]; (:129)
			targetpos =
				pos + spd::game::com::watabou::utils::PathFinder::NEIGHBOURS8
				          [static_cast<size_t>(
							  spd::game::com::watabou::utils::Random::Int(8))];
		}

		// Java: if (Char.hasProp(ch, FIERY)) {
		//           int dmg = Random.NormalIntRange(5 + scalingDepth(),
		//                                           10 + scalingDepth()*2);
		//           if (!ch.isImmune(GeyserTrap.class)) ch.damage(dmg, this); }
		// (:133-138)
		if (actors::Char::hasProp(center, actors::Char::Property::FIERY)) {
			const int32_t dmg =
				spd::game::com::watabou::utils::Random::NormalIntRange(
					5 + scalingDepth(), 10 + scalingDepth() * 2);
			if (!center->isImmune(actors::Char::DamageSource(kName))) {
				center->damage(dmg, actors::Char::DamageSource(kName));
			}
		}

		if (center->isAlive() && targetpos != -1) {
			// Java: if (ch.buff(Burning.class) != null)
			//           ch.buff(Burning.class).detach(); (:141-143)
			const spd::Ref<actors::buffs::Buff> burning =
				center->buff(kBurning);
			if (burning != nullptr) {
				burning->detach();
			}

			// Java: Ballistica trajectory = new Ballistica(pos, targetpos,
			//                                               MAGIC_BOLT);
			//       WandOfBlastWave.throwChar(ch, trajectory, 2, true, true,
			//                                 source); (:145-147)
			const mechanics::Ballistica trajectory(
				pos, targetpos, mechanics::Ballistica::MAGIC_BOLT);
			(void)trajectory;
			unportedMethod("GeyserTrap::activate(centre knockback)",
			               "WandOfBlastWave::throwChar");
		}
	}
}

const char* GeyserTrap::javaClassName() const {
	return kName;
}

bool GeyserTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trap::isInstanceOf(javaClassName);
}

const messages::MessageClass* GeyserTrap::messageClass() const {
	static const messages::MessageClass kChain{kName, Trap::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.GeyserTrap",
	GeyserTrap);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
