// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.darts.PoisonDart (SPN v4.0.3), implementation. PoisonDart.h owns
// the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/PoisonDart.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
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
	"PoisonDart";
const char* const kPoison =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";

// Buff::affect takes a Ref<Char> because Char is Ref-owned; refuse an
// unmanaged Char first (the BurningTrap.cpp convention).
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"PoisonDart::proc: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

// Static-archive linkage anchor (Venomous.cpp's kLinkPoison pattern): Poison
// is reached through the registry by name and the Buff::affect template.
spd::Ref<actors::buffs::Poison> (*volatile const kLinkPoison)() = []() {
	return spd::makeRef<actors::buffs::Poison>();
};

}  // namespace

PoisonDart::PoisonDart() {
	image_ = sprites::ItemSpriteSheet::POISON_DART;
}

// Java (:36-45).
int PoisonDart::proc(actors::Char* attacker, actors::Char* defender,
                     int damage) {
	if (attacker == nullptr || defender == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"PoisonDart::proc: attacker/defender is null (Java NPE'd at "
			"PoisonDart.java:40)");
	}

	// when processing charged shot, only poison enemies
	if (!processingChargedShot ||
	    attacker->alignment != defender->alignment) {
		actors::buffs::Buff::affect<actors::buffs::Poison>(
			refOf(*defender), kPoison)
			->set(static_cast<float>(4 + Dungeon::scalingDepth() / 2));
	}

	// Linker anchor, not a call: see kLinkPoison.
	(void)kLinkPoison;

	return TippedDart::proc(attacker, defender, damage);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* PoisonDart::javaClassName() const {
	return kName;
}

const messages::MessageClass* PoisonDart::staticMessageClass() {
	static const messages::MessageClass kPoisonDartClass{
		kName, TippedDart::staticMessageClass()};
	return &kPoisonDartClass;
}

const messages::MessageClass* PoisonDart::messageClass() const {
	return staticMessageClass();
}

bool PoisonDart::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       TippedDart::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
	"PoisonDart",
	PoisonDart);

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
