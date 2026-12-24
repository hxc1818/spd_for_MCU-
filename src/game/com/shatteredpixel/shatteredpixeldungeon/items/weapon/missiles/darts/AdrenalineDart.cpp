// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.darts.AdrenalineDart (SPN v4.0.3), implementation. AdrenalineDart.h
// owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/AdrenalineDart.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Adrenaline.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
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
	"AdrenalineDart";
const char* const kHeroName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";
const char* const kAdrenaline =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Adrenaline";
const char* const kCripple =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";

// Java: owner instanceof Hero. Hero has no subclasses in the Java tree, so
// the exact-name compare is the same test (an instanceof stand-in).
bool isHero(const actors::Char* ch) {
	return ch != nullptr &&
	       std::strcmp(ch->javaClassName(), kHeroName) == 0;
}

// Buff::prolong takes a Ref<Char> because Char is Ref-owned; refuse an
// unmanaged Char first (the BurningTrap.cpp convention).
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"AdrenalineDart::proc: %s has no shared owner, so "
			"Buff::prolong cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

// Static-archive linkage anchors (Venomous.cpp's kLinkPoison pattern): both
// buffs are reached through the registry by name and Buff's templates.
spd::Ref<actors::buffs::Adrenaline> (*volatile const kLinkAdrenaline)() = []() {
	return spd::makeRef<actors::buffs::Adrenaline>();
};
spd::Ref<actors::buffs::Cripple> (*volatile const kLinkCripple)() = []() {
	return spd::makeRef<actors::buffs::Cripple>();
};

}  // namespace

AdrenalineDart::AdrenalineDart() {
	image_ = sprites::ItemSpriteSheet::ADRENALINE_DART;
}

// Java (:37-45).
int AdrenalineDart::damageRoll(actors::Char* owner) {
	if (isHero(owner)) {
		actors::hero::Hero* const hero =
			static_cast<actors::hero::Hero*>(owner);
		actors::Char* const target = hero->attackTarget();
		if (target == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"AdrenalineDart::damageRoll: Hero::attackTarget() is null "
				"(Java NPE'd at .alignment, AdrenalineDart.java:40)");
		}
		if (target->alignment == owner->alignment) {
			return 0;  // does not deal damage to allies
		}
	}
	return MissileWeapon::damageRoll(owner);
}

// Java (:47-60).
int AdrenalineDart::proc(actors::Char* attacker, actors::Char* defender,
                         int damage) {
	if (attacker == nullptr || defender == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"AdrenalineDart::proc: attacker/defender is null (Java NPE'd "
			"at AdrenalineDart.java:50)");
	}

	if (processingChargedShot && defender == attacker) {
		// do nothing to the hero when processing charged shot
	} else if (attacker->alignment == defender->alignment) {
		actors::buffs::Buff::prolong<actors::buffs::Adrenaline>(
			refOf(*defender), kAdrenaline,
			actors::buffs::Adrenaline::DURATION);
		// Linker anchors, not calls: see kLinkAdrenaline/kLinkCripple.
		(void)kLinkAdrenaline;
		(void)kLinkCripple;
		return 0;  // also skips on-hit fx like enchants for allies
	} else {
		actors::buffs::Buff::prolong<actors::buffs::Cripple>(
			refOf(*defender), kCripple,
			actors::buffs::Cripple::DURATION / 2.0f);
	}

	// Linker anchors, not calls: see kLinkAdrenaline/kLinkCripple.
	(void)kLinkAdrenaline;
	(void)kLinkCripple;

	return TippedDart::proc(attacker, defender, damage);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* AdrenalineDart::javaClassName() const {
	return kName;
}

const messages::MessageClass* AdrenalineDart::staticMessageClass() {
	static const messages::MessageClass kAdrenalineDartClass{
		kName, TippedDart::staticMessageClass()};
	return &kAdrenalineDartClass;
}

const messages::MessageClass* AdrenalineDart::messageClass() const {
	return staticMessageClass();
}

bool AdrenalineDart::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       TippedDart::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
	"AdrenalineDart",
	AdrenalineDart);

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
