// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Levitation (SPN v4.0.3), implementation. Levitation.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Levitation.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Roots.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Levitation";

// Java: Roots.class in attachTo (:46).
const char* const kRootsName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Roots";

// Java: Swiftthistle.TimeBubble.class and TimekeepersHourglass.timeFreeze.class
// in detachesWithinDelay (:65-71). Both are ported; Char::buff keys on the
// exact binary name (-fno-rtti).
const char* const kTimeBubble =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle$TimeBubble";
const char* const kTimeFreeze =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TimekeepersHourglass$timeFreeze";

// Roots is named here only as a dotted string (Buff::detach resolves it
// through the registry), so a static library could drop Roots.cpp and its
// SPD_REGISTER_CLASS initializer. This never-called thunk supplies the missing
// reference; the volatile read in attachTo() stops the optimiser from
// discarding it (Web.cpp's kLinkRoots pattern).
spd::Ref<Roots> (*volatile const kLinkRoots)() = []() {
	return spd::makeRef<Roots>();
};

// The Ref the Java flows need (Buff::detach takes Ref<Char>). A Char without
// a shared owner is outside the port's ownership contract; refuse like the
// traps' refOf helpers.
spd::Ref<Char> requireCharRef(Char& ch, const char* where) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner; construct it with spd::makeRef or "
			"the class registry", where, ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java's instance initializer (:36-39).
Levitation::Levitation() {
	type = buffType::POSITIVE;
}

// Java (:42-51):
//   if (super.attachTo(target)) {
//       target.flying = true;
//       Roots.detach( target, Roots.class );
//       return true;
//   } else return false;
bool Levitation::attachTo(Char& target) {
	if (!FlavourBuff::attachTo(target)) {
		return false;
	}
	target.flying = true;
	Buff::detach(requireCharRef(target, "Levitation::attachTo"), kRootsName);
	(void)kLinkRoots;
	return true;
}

// Java (:53-61): clear flying, detach, then press the cell.
void Levitation::detach() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Levitation::detach(): target is null (Java dereferenced "
			"target.flying, Levitation.java:55)");
	}
	target->flying = false;
	FlavourBuff::detach();
	// Java: if (ShatteredPixelDungeon.scene() instanceof GameScene)
	//           Dungeon.level.occupyCell(target);
	// The scene test is UI-layer; the headless port applies the gameplay
	// effect for a living, grounded target (a still-flying target is skipped,
	// and occupyCell itself skips the ground effects of a flying char).
	if (target->isAlive() && !target->flying) {
		if (!Dungeon::level) {
			spd::throwJavaException(
				"NullPointerException",
				"Levitation::detach(): Dungeon.level is null (Java "
				"dereferenced Dungeon.level.occupyCell, Levitation.java:59)");
		}
		Dungeon::level->occupyCell(*target);
	}
}

// Java (:64-74): "used to determine if levitation is about to end".
//   if (target.buff(Swiftthistle.TimeBubble.class) != null) return false;
//   if (target.buff(TimekeepersHourglass.timeFreeze.class) != null) return false;
//   return cooldown() < delay;
bool Levitation::detachesWithinDelay(float delay) {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Levitation::detachesWithinDelay(): target is null (Java "
			"dereferenced target.buff, Levitation.java:65)");
	}
	if (target->buff(kTimeBubble) != nullptr) {
		return false;
	}
	if (target->buff(kTimeFreeze) != nullptr) {
		return false;
	}
	return cooldown() < delay;
}

// Java (:77-79).
int32_t Levitation::icon() {
	return ui::BuffIndicator::LEVITATION;
}

// Java (:82-84): icon.hardlight(1f, 2.1f, 2.5f).
void Levitation::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(1.0f, 2.1f, 2.5f);
}

// Java (:87-89).
float Levitation::iconFadePercent() {
	return Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

// Java (:92-95): sprite.add/remove(CharSprite.State.LEVITATING).
// CharSprite is unported. A null sprite never reaches Java's body (Buff only
// calls fx when sprite != null), so it is a no-op; a real sprite refuses.
void Levitation::fx(bool on) {
	if (target == nullptr || target->sprite == nullptr) {
		return;
	}
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Levitation::fx(%s): com.shatteredpixel.shatteredpixeldungeon.sprites."
		"CharSprite is not ported (Java: sprite.%s(State.LEVITATING), "
		"Levitation.java:93-94)",
		on ? "true" : "false", on ? "add" : "remove");
}

const char* Levitation::javaClassName() const {
	return kName;
}

bool Levitation::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Levitation::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Levitation",
	Levitation);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
