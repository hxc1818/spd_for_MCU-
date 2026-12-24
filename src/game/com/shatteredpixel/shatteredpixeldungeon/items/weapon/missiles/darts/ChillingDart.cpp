// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.darts.ChillingDart (SPN v4.0.3), implementation. ChillingDart.h
// owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/ChillingDart.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Chill.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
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
	"ChillingDart";
const char* const kChill =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Chill";

// Buff::prolong takes a Ref<Char> because Char is Ref-owned; refuse an
// unmanaged Char first (the BurningTrap.cpp convention).
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
ChillingDart::ChillingDart() {
	image_ = sprites::ItemSpriteSheet::CHILLING_DART;
}

			"ChillingDart::proc: %s has no shared owner, so Buff::prolong "
			"cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

// Static-archive linkage anchor (Venomous.cpp's kLinkPoison pattern): Chill
// is reached through the registry by name and the Buff::prolong template.
spd::Ref<actors::buffs::Chill> (*volatile const kLinkChill)() = []() {
	return spd::makeRef<actors::buffs::Chill>();
};

}  // namespace

// Java (:36-49).
int ChillingDart::proc(actors::Char* attacker, actors::Char* defender,
                       int damage) {
	if (attacker == nullptr || defender == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ChillingDart::proc: attacker/defender is null (Java NPE'd at "
			"ChillingDart.java:40)");
	}

	// when processing charged shot, only chill enemies
	if (!processingChargedShot ||
	    attacker->alignment != defender->alignment) {
		if (Dungeon::level == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"ChillingDart::proc: Dungeon.level is null (Java NPE'd at "
				"Dungeon.level.water, ChillingDart.java:41)");
		}
		if (Dungeon::level->water[defender->pos]) {
			actors::buffs::Buff::prolong<actors::buffs::Chill>(
				refOf(*defender), kChill, actors::buffs::Chill::DURATION);
		} else {
			actors::buffs::Buff::prolong<actors::buffs::Chill>(
				refOf(*defender), kChill, 6.0f);
		}
	}

	// Linker anchor, not a call: see kLinkChill.
	(void)kLinkChill;

	return TippedDart::proc(attacker, defender, damage);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ChillingDart::javaClassName() const {
	return kName;
}

const messages::MessageClass* ChillingDart::staticMessageClass() {
	static const messages::MessageClass kChillingDartClass{
		kName, TippedDart::staticMessageClass()};
	return &kChillingDartClass;
}

const messages::MessageClass* ChillingDart::messageClass() const {
	return staticMessageClass();
}

bool ChillingDart::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       TippedDart::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
	"ChillingDart",
	ChillingDart);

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
