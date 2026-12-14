// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Invisibility (SPN v4.0.3), implementation. Invisibility.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Invisibility";

const char* const kHero =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";

// Unported classes the ported bodies name (dotted Java names).
const char* const kPreparation =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Preparation";
const char* const kProtectiveShadowsTracker = "com.shatteredpixel."
                                             "shatteredpixeldungeon.actors."
                                             "hero.Talent$ProtectiveShadows"
                                             "Tracker";
const char* const kCloakStealth = "com.shatteredpixel.shatteredpixeldungeon."
                                 "items.artifacts.CloakOfShadows$cloakStealth";
const char* const kTimeFreeze = "com.shatteredpixel.shatteredpixeldungeon."
                               "items.artifacts.TimekeepersHourglass$timeFreeze";
const char* const kTimeBubble = "com.shatteredpixel.shatteredpixeldungeon."
                               "plants.Swiftthistle$TimeBubble";
const char* const kGuardTracker = "com.shatteredpixel.shatteredpixeldungeon."
                                 "items.weapon.melee.RoundShield$GuardTracker";

// Java's `target instanceof Hero`, through the -fno-rtti class-name seam.
bool isHero(const Char& ch) {
	return std::strcmp(ch.javaClassName(), kHero) == 0;
}

}  // namespace

// Java's instance initializer (:40-43).
Invisibility::Invisibility() {
	type = buffType::POSITIVE;
	announced = true;
}

// Java (:45-59): count the invisibility, then the two hero side effects.
bool Invisibility::attachTo(Char& target) {
	if (!FlavourBuff::attachTo(target)) {
		return false;
	}
	target.invisible++;
	if (isHero(target)) {
		hero::Hero& hero = static_cast<hero::Hero&>(target);
		if (hero.subClass == hero::HeroSubClass::ASSASSIN) {
			spd::throwJavaException(
				"UnsupportedOperationException",
				"Invisibility::attachTo(ASSASSIN): %s is not ported (Java: "
				"Buff.affect(target, Preparation.class), Invisibility.java:50)",
				kPreparation);
		}
		if (hero.hasTalent(hero::Talent::PROTECTIVE_SHADOWS)) {
			// Java (:52-54): Buff.affect(target, Talent.ProtectiveShadows
			// Tracker.class). The tracker is ported (Talent.h); the Ref is
			// Java's `target`.
			if (target.weak_from_this().expired()) {
				spd::throwJavaException(
					"IllegalStateException",
					"Invisibility::attachTo(PROTECTIVE_SHADOWS): the target "
					"is not Ref-owned");
			}
			Buff::affect<hero::talent::ProtectiveShadowsTracker>(
				target.shared_from_this(), kProtectiveShadowsTracker);
		}
	}
	return true;
}

// Java (:61-66): release one invisibility count, then the normal detach.
void Invisibility::detach() {
	if (target != nullptr && target->invisible > 0) {
		target->invisible--;
	}
	FlavourBuff::detach();
}

// Java (:68-71).
int32_t Invisibility::icon() {
	return ui::BuffIndicator::INVISIBLE;
}

// Java (:73-76).
float Invisibility::iconFadePercent() {
	return Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

// Java (:78-82): sprite add/remove INVISIBLE. CharSprite is unported; a null
// sprite is a no-op (Java would NPE), a real one refuses loudly.
void Invisibility::fx(bool on) {
	if (target == nullptr || target->sprite == nullptr) {
		return;
	}
	if (on || target->invisible == 0) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"Invisibility::fx(%s): com.shatteredpixel.shatteredpixeldungeon."
			"sprites.CharSprite is not ported (Java: sprite.%s(State."
			"INVISIBLE), Invisibility.java:80-81)",
			on ? "true" : "false", on ? "add" : "remove");
	}
}

// Java (:84-88).
void Invisibility::dispel() {
	if (Dungeon::hero == nullptr) {
		return;
	}
	dispel(*Dungeon::hero);
}

// Java (:90-121). The buffs this build can identify are detached through
// Buff*; the ones whose own methods are needed refuse by name.
void Invisibility::dispel(Char& ch) {
	for (const spd::Ref<Buff>& invis : ch.buffs(kName)) {
		invis->detach();
	}

	if (ch.buff(kCloakStealth) != nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"Invisibility::dispel: %s is not ported (Java: cloakBuff.dispel(), "
			"Invisibility.java:97)",
			kCloakStealth);
	}

	if (ch.buff(kTimeFreeze) != nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"Invisibility::dispel: %s is not ported (Java: timeFreeze.detach(), "
			"Invisibility.java:103)",
			kTimeFreeze);
	}

	if (const spd::Ref<Buff> prep = ch.buff(kPreparation)) {
		prep->detach();
	}

	if (ch.buff(kTimeBubble) != nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"Invisibility::dispel: %s is not ported (Java: bubble.detach(), "
			"Invisibility.java:113)",
			kTimeBubble);
	}

	if (ch.buff(kGuardTracker) != nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"Invisibility::dispel: %s.hasBlocked is not ported (Java, "
			"Invisibility.java:117-118)",
			kGuardTracker);
	}
}

const char* Invisibility::javaClassName() const {
	return kName;
}

bool Invisibility::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Invisibility::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Invisibility",
	Invisibility);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
