// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.darts.HolyDart (SPN v4.0.3), implementation. HolyDart.h owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/HolyDart.h"

#include <cstring>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bless.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/utils/Random.h"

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
	"HolyDart";
const char* const kHeroName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";
const char* const kBless =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bless";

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
HolyDart::HolyDart() {
	image_ = sprites::ItemSpriteSheet::HOLY_DART;
}

			"HolyDart::proc: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

// Static-archive linkage anchor (Venomous.cpp's kLinkPoison pattern): Bless
// is reached through the registry by name and Buff's template.
spd::Ref<actors::buffs::Bless> (*volatile const kLinkBless)() = []() {
	return spd::makeRef<actors::buffs::Bless>();
};

}  // namespace

// Java (:41-49).
int HolyDart::damageRoll(actors::Char* owner) {
	if (isHero(owner)) {
		actors::hero::Hero* const hero =
			static_cast<actors::hero::Hero*>(owner);
		actors::Char* const target = hero->attackTarget();
		if (target == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"HolyDart::damageRoll: Hero::attackTarget() is null (Java "
				"NPE'd at .alignment, HolyDart.java:44)");
		}
		if (target->alignment == owner->alignment) {
			return 0;  // does not deal damage to allies
		}
	}
	return MissileWeapon::damageRoll(owner);
}

// Java (:51-74).
int HolyDart::proc(actors::Char* attacker, actors::Char* defender,
                   int damage) {
	if (attacker == nullptr || defender == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"HolyDart::proc: attacker/defender is null (Java NPE'd at "
			"HolyDart.java:55)");
	}

	// do nothing to the hero when processing charged shot
	if (processingChargedShot && defender == attacker) {
		return TippedDart::proc(attacker, defender, damage);
	}

	if (attacker->alignment == defender->alignment) {
		actors::buffs::Buff::affect<actors::buffs::Bless>(
			refOf(*defender), kBless,
			static_cast<float>(
				spd::Math::round(actors::buffs::Bless::DURATION)));
		// Linker anchor, not a call: see kLinkBless.
		(void)kLinkBless;
		return 0;  // also skips on-hit fx like enchants for allies
	}

	if (actors::Char::hasProp(defender, actors::Char::Property::UNDEAD) ||
	    actors::Char::hasProp(defender, actors::Char::Property::DEMONIC)) {
		// Java: defender.sprite.emitter().start(ShadowParticle.UP, 0.05f,
		//     10+buffedLvl()); Sample.INSTANCE.play(BURNING);
		// Pure VFX/audio; the headless sprite is null, which is Java's
		// `sprite` object existing but the effects layer being unported.
		if (defender->sprite != nullptr) {
			spd::throwJavaException(
				"UnsupportedOperationException",
				"HolyDart::proc: the shadow-particle burst and the BURNING "
				"sound need CharSprite, ShadowParticle and Sample, which "
				"are not ported");
		}
		// Java passes `this` as the damage source; Char::DamageSource only
		// carries a class name for non-Char, non-Buff sources.
		defender->damage(
			watabou::utils::Random::NormalIntRange(
				10 + Dungeon::scalingDepth() / 3,
				20 + Dungeon::scalingDepth() / 3),
			actors::Char::DamageSource(javaClassName()));
		// also do not bless enemies if processing charged shot
	} else if (!processingChargedShot) {
		actors::buffs::Buff::affect<actors::buffs::Bless>(
			refOf(*defender), kBless,
			static_cast<float>(
				spd::Math::round(actors::buffs::Bless::DURATION)));
	}

	// Linker anchor, not a call: see kLinkBless.
	(void)kLinkBless;

	return TippedDart::proc(attacker, defender, damage);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* HolyDart::javaClassName() const {
	return kName;
}

const messages::MessageClass* HolyDart::staticMessageClass() {
	static const messages::MessageClass kHolyDartClass{
		kName, TippedDart::staticMessageClass()};
	return &kHolyDartClass;
}

const messages::MessageClass* HolyDart::messageClass() const {
	return staticMessageClass();
}

bool HolyDart::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       TippedDart::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
	"HolyDart",
	HolyDart);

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
