// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// FlashingTrap (SPN v4.0.3), implementation. FlashingTrap.h owns the scope
// and the guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/FlashingTrap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bleeding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace traps {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.FlashingTrap";

// The buffs the Java body names: Buff::affect/prolong take the dotted class
// name in the registry-based port.
const char* const kBleeding =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";
const char* const kBlindness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kCripple =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";
const char* const kHazardAssistTracker =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";

// See the header's LINK ANCHOR note. The volatile reads in activate() stop
// the optimiser from discarding them (a plain `(void)` is dropped at -O2).
spd::Ref<actors::buffs::Blindness> (*volatile const kLinkBlindness)() = []() {
	return spd::makeRef<actors::buffs::Blindness>();
};
spd::Ref<actors::buffs::Cripple> (*volatile const kLinkCripple)() = []() {
	return spd::makeRef<actors::buffs::Cripple>();
};

// Java dereferences Dungeon.level directly (heroFOV and randomDestination):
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

// Java: `c instanceof Mob`. Hero and Mob are the only direct Char
// subclasses in the Java tree and Hero has none, so on a non-null Char this
// is exactly "not a Hero" -- Char::asHero() is the port's hierarchy seam.
bool isMob(actors::Char& ch) {
	return ch.asHero() == nullptr;
}

// The `(Mob)c` cast that follows `c instanceof Mob`. Sound for the same
// hierarchy reason: a non-Hero Char is a Mob (Rat, Gnoll, ... all extend it).
actors::mobs::Mob& asMob(actors::Char& ch) {
	return static_cast<actors::mobs::Mob&>(ch);
}

// Buff::affect/prolong take a Ref<Char> because Char is Ref-owned. A Char
// without a shared owner cannot yield one (shared_from_this would hit
// bad_weak_ptr and terminate), so refuse first -- the Guard.cpp convention.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"FlashingTrap::activate: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java's instance initializer (:38-44).
FlashingTrap::FlashingTrap() {
	color = GREY;
	shape = STARS;

	disarmedByActivation = false;
	avoidsClosedSpaces = true;
}

// Java: @Override public void activate() (:46-69)
void FlashingTrap::activate() {
	// Java: Char c = Actor.findChar( pos ); (:49)
	actors::Char* const c = actors::Actor::findChar(pos);

	if (c != nullptr) {
		const spd::Ref<actors::Char> target = refOf(*c);

		// Java: int damage = Math.max( 0, (4 + scalingDepth()/2)
		//                                  - c.drRoll()/2 ); (:52)
		// Integer division on both sides, exactly like Java.
		const int32_t damage = spd::Math::max(
			0, (4 + scalingDepth() / 2) - c->drRoll() / 2);

		// Java: Buff.affect( c, Bleeding.class ).set( damage ); (:53)
		actors::buffs::Buff::affect<actors::buffs::Bleeding>(target, kBleeding)
			->set(static_cast<float>(damage));

		// Java: Buff.prolong( c, Blindness.class, Blindness.DURATION );
		// (:54)
		actors::buffs::Buff::prolong<actors::buffs::Blindness>(
			target, kBlindness, actors::buffs::Blindness::DURATION);

		// Java: Buff.prolong( c, Cripple.class, Cripple.DURATION*2f );
		// (:55)
		actors::buffs::Buff::prolong<actors::buffs::Cripple>(
			target, kCripple, actors::buffs::Cripple::DURATION * 2.0f);

		// Linker anchors, not calls: see kLinkBlindness/kLinkCripple.
		(void)kLinkBlindness;
		(void)kLinkCripple;

		// Java: if (c instanceof Mob) { ... } (:57-61)
		if (isMob(*c)) {
			actors::mobs::Mob& mob = asMob(*c);

			// Java: Buff.prolong(c, Trap.HazardAssistTracker.class,
			//                    HazardAssistTracker.DURATION); (:58)
			actors::buffs::Buff::prolong<Trap::HazardAssistTracker>(
				target, kHazardAssistTracker,
				Trap::HazardAssistTracker::DURATION);

			// Java: if (((Mob)c).state == ((Mob)c).HUNTING)
			//           ((Mob)c).state = ((Mob)c).WANDERING; (:59)
			if (mob.state == mob.HUNTING) {
				mob.state = mob.WANDERING;
			}

			// Java: ((Mob)c).beckon( Dungeon.level.randomDestination( c ) );
			// (:60). The argument is evaluated first, so a null level is the
			// NPE here -- after the state reset, exactly like Java.
			Level& level = requireLevel("FlashingTrap::activate(beckon)");
			mob.beckon(level.randomDestination(c));
		}
	}

	// Java: if (Dungeon.level.heroFOV[pos]) { ... } (:64-67)
	Level& level = requireLevel("FlashingTrap::activate(heroFOV)");
	if (heroFovAt(level, pos, "FlashingTrap::activate")) {
		// Java: GameScene.flash(0x80FFFFFF); -- ported M1 visual seam. The
		// hex literal is an unsigned 32-bit constant here; Java's int is the
		// same bit pattern, so cast exactly like Window.cpp does.
		scenes::GameScene::flash(static_cast<int>(0x80FFFFFFu));

		// Java: Sample.INSTANCE.play( Assets.Sounds.BLAST ); -- audio only.
	}
}

const char* FlashingTrap::javaClassName() const {
	return kName;
}

bool FlashingTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trap::isInstanceOf(javaClassName);
}

const messages::MessageClass* FlashingTrap::messageClass() const {
	static const messages::MessageClass kChain{kName, Trap::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.FlashingTrap",
	FlashingTrap);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
