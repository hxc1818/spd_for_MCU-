// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.darts.HealingDart (SPN v4.0.3), implementation. HealingDart.h owns
// the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/HealingDart.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Healing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHealing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace missiles {
namespace darts {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
	"HealingDart";
const char* const kHeroName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";
const char* const kHealing =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Healing";

// Java: owner instanceof Hero. Hero has no subclasses in the Java tree, so
// the exact-name compare is the same test (an instanceof stand-in).
bool isHero(const actors::Char* ch) {
	return ch != nullptr &&
	       std::strcmp(ch->javaClassName(), kHeroName) == 0;
}

// Buff::affect takes a Ref<Char> because Char is Ref-owned; refuse an
// unmanaged Char first (the BurningTrap.cpp convention).
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"HealingDart::proc: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

// Static-archive linkage anchor (Venomous.cpp's kLinkPoison pattern):
// Healing is reached through the registry by name and Buff's template.
spd::Ref<actors::buffs::Healing> (*volatile const kLinkHealing)() = []() {
	return spd::makeRef<actors::buffs::Healing>();
};

}  // namespace

// Java (:33-36). image is an unported asset id (see the header).
HealingDart::HealingDart() {
	image_ = sprites::ItemSpriteSheet::HEALING_DART;
	usesTargeting = false;  // you never want to throw this at an enemy
}

// Java (:38-46).
int HealingDart::damageRoll(actors::Char* owner) {
	if (isHero(owner)) {
		actors::hero::Hero* const hero =
			static_cast<actors::hero::Hero*>(owner);
		actors::Char* const target = hero->attackTarget();
		if (target == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"HealingDart::damageRoll: Hero::attackTarget() is null "
				"(Java NPE'd at .alignment, HealingDart.java:41)");
		}
		if (target->alignment == owner->alignment) {
			return 0;  // does not deal damage to allies
		}
	}
	return MissileWeapon::damageRoll(owner);
}

// Java (:48-66).
int HealingDart::proc(actors::Char* attacker, actors::Char* defender,
                      int damage) {
	if (attacker == nullptr || defender == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"HealingDart::proc: attacker/defender is null (Java NPE'd at "
			"HealingDart.java:52)");
	}

	// do nothing to the hero or enemies when processing charged shot
	if (processingChargedShot &&
	    (defender == attacker ||
	     attacker->alignment != defender->alignment)) {
		return TippedDart::proc(attacker, defender, damage);
	}

	// heals 30 hp at base, scaling with enemy HT
	potions::PotionOfHealing::cure(*defender);
	actors::buffs::Buff::affect<actors::buffs::Healing>(
		refOf(*defender), kHealing)
		->setHeal(static_cast<int>(0.5f * static_cast<float>(defender->HT) +
		                           30.0f),
		          0.25f, 0);

	// Linker anchor, not a call: see kLinkHealing.
	(void)kLinkHealing;

	// also skips on-hit fx like enchants for allies
	if (attacker->alignment == defender->alignment) {
		return 0;
	}

	return TippedDart::proc(attacker, defender, damage);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* HealingDart::javaClassName() const {
	return kName;
}

const messages::MessageClass* HealingDart::staticMessageClass() {
	static const messages::MessageClass kHealingDartClass{
		kName, TippedDart::staticMessageClass()};
	return &kHealingDartClass;
}

const messages::MessageClass* HealingDart::messageClass() const {
	return staticMessageClass();
}

bool HealingDart::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       TippedDart::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
	"HealingDart",
	HealingDart);

}  // namespace

}  // namespace darts
}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
