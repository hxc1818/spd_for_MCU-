// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.darts.ParalyticDart (SPN v4.0.3), implementation. ParalyticDart.h
// owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/ParalyticDart.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Paralysis.h"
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
	"ParalyticDart";
const char* const kParalysis =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";

// Buff::prolong takes a Ref<Char> because Char is Ref-owned; refuse an
// unmanaged Char first (the BurningTrap.cpp convention).
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
ParalyticDart::ParalyticDart() {
	image_ = sprites::ItemSpriteSheet::PARALYTIC_DART;
}

			"ParalyticDart::proc: %s has no shared owner, so Buff::prolong "
			"cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

// Static-archive linkage anchor (Venomous.cpp's kLinkPoison pattern):
// Paralysis is reached through the registry by name and the Buff::prolong
// template.
spd::Ref<actors::buffs::Paralysis> (*volatile const kLinkParalysis)() = []() {
	return spd::makeRef<actors::buffs::Paralysis>();
};

}  // namespace

// Java (:35-42).
int ParalyticDart::proc(actors::Char* attacker, actors::Char* defender,
                        int damage) {
	if (attacker == nullptr || defender == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ParalyticDart::proc: attacker/defender is null (Java NPE'd at "
			"ParalyticDart.java:38)");
	}

	// when processing charged shot, only stun enemies
	if (!processingChargedShot ||
	    attacker->alignment != defender->alignment) {
		actors::buffs::Buff::prolong<actors::buffs::Paralysis>(
			refOf(*defender), kParalysis, 5.0f);
	}

	// Linker anchor, not a call: see kLinkParalysis.
	(void)kLinkParalysis;

	return TippedDart::proc(attacker, defender, damage);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ParalyticDart::javaClassName() const {
	return kName;
}

const messages::MessageClass* ParalyticDart::staticMessageClass() {
	static const messages::MessageClass kParalyticDartClass{
		kName, TippedDart::staticMessageClass()};
	return &kParalyticDartClass;
}

const messages::MessageClass* ParalyticDart::messageClass() const {
	return staticMessageClass();
}

bool ParalyticDart::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       TippedDart::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
	"ParalyticDart",
	ParalyticDart);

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
