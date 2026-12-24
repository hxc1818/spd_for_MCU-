// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.darts.RotDart (SPN v4.0.3), implementation. RotDart.h owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/RotDart.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Corrosion.h"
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
	"RotDart";
const char* const kCorrosion =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Corrosion";

// Buff::affect takes a Ref<Char> because Char is Ref-owned; refuse an
// unmanaged Char first (the BurningTrap.cpp convention).
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
RotDart::RotDart() {
	image_ = sprites::ItemSpriteSheet::ROT_DART;
}

			"RotDart::proc: %s has no shared owner, so Buff::affect cannot "
			"take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

// Static-archive linkage anchor (Venomous.cpp's kLinkPoison pattern):
// Corrosion is reached through the registry by name and the Buff::affect
// template.
spd::Ref<actors::buffs::Corrosion> (*volatile const kLinkCorrosion)() = []() {
	return spd::makeRef<actors::buffs::Corrosion>();
};

}  // namespace

// Java (:37-51).
int RotDart::proc(actors::Char* attacker, actors::Char* defender,
                  int damage) {
	if (attacker == nullptr || defender == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"RotDart::proc: attacker/defender is null (Java NPE'd at "
			"RotDart.java:41)");
	}

	// when processing charged shot, only corrode enemies
	if (processingChargedShot &&
	    attacker->alignment == defender->alignment) {
		// do nothing
	} else if (defender->properties().contains(
	               actors::Char::Property::BOSS) ||
	           defender->properties().contains(
	               actors::Char::Property::MINIBOSS)) {
		actors::buffs::Buff::affect<actors::buffs::Corrosion>(
			refOf(*defender), kCorrosion)
			->set(5.0f, Dungeon::scalingDepth() / 3);
	} else {
		actors::buffs::Buff::affect<actors::buffs::Corrosion>(
			refOf(*defender), kCorrosion)
			->set(10.0f, Dungeon::scalingDepth());
	}

	// Linker anchor, not a call: see kLinkCorrosion.
	(void)kLinkCorrosion;

	return TippedDart::proc(attacker, defender, damage);
}

// Java (:53-56): always 5 uses.
float RotDart::durabilityPerUse(int32_t level) {
	(void)level;
	return MAX_DURABILITY / 5.0f;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* RotDart::javaClassName() const {
	return kName;
}

const messages::MessageClass* RotDart::staticMessageClass() {
	static const messages::MessageClass kRotDartClass{
		kName, TippedDart::staticMessageClass()};
	return &kRotDartClass;
}

const messages::MessageClass* RotDart::messageClass() const {
	return staticMessageClass();
}

bool RotDart::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       TippedDart::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
	"RotDart",
	RotDart);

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
