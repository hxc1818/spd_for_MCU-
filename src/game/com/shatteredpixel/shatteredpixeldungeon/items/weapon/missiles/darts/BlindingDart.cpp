// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.darts.BlindingDart (SPN v4.0.3), implementation. BlindingDart.h
// owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/BlindingDart.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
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
	"BlindingDart";
const char* const kBlindness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";

// Buff::affect takes a Ref<Char> because Char is Ref-owned. A Char without a
// shared owner cannot yield one (shared_from_this would hit bad_weak_ptr and
// terminate), so refuse first -- the BurningTrap.cpp convention.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"BlindingDart::proc: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

// Static-archive linkage anchor (Venomous.cpp's kLinkPoison pattern):
// Blindness is reached through the registry by name and the Buff::affect
// template, neither of which references its constructor symbol.
spd::Ref<actors::buffs::Blindness> (*volatile const kLinkBlindness)() = []() {
	return spd::makeRef<actors::buffs::Blindness>();
};

}  // namespace

BlindingDart::BlindingDart() {
	image_ = sprites::ItemSpriteSheet::BLINDING_DART;
}

// Java (:36-45).
int BlindingDart::proc(actors::Char* attacker, actors::Char* defender,
                       int damage) {
	if (attacker == nullptr || defender == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"BlindingDart::proc: attacker/defender is null (Java NPE'd at "
			"BlindingDart.java:40)");
	}

	// when processing charged shot, only blind enemies
	if (!processingChargedShot ||
	    attacker->alignment != defender->alignment) {
		actors::buffs::Buff::affect<actors::buffs::Blindness>(
			refOf(*defender), kBlindness,
			actors::buffs::Blindness::DURATION);
	}

	// Linker anchor, not a call: see kLinkBlindness.
	(void)kLinkBlindness;

	return TippedDart::proc(attacker, defender, damage);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* BlindingDart::javaClassName() const {
	return kName;
}

const messages::MessageClass* BlindingDart::staticMessageClass() {
	static const messages::MessageClass kBlindingDartClass{
		kName, TippedDart::staticMessageClass()};
	return &kBlindingDartClass;
}

const messages::MessageClass* BlindingDart::messageClass() const {
	return staticMessageClass();
}

bool BlindingDart::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       TippedDart::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
	"BlindingDart",
	BlindingDart);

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
