// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.darts.IncendiaryDart (SPN v4.0.3), implementation. IncendiaryDart.h
// owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/IncendiaryDart.h"

#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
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
	"IncendiaryDart";
const char* const kFire =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";

// See the header's LINK ANCHOR note. The volatile read stops the optimiser
// from discarding it (a plain `(void)` is dropped at -O2).
spd::Ref<actors::blobs::Fire> (*volatile const kLinkFire)() = []() {
	return spd::makeRef<actors::blobs::Fire>();
};

// Buff::affect takes a Ref<Char> because Char is Ref-owned; refuse an
// unmanaged Char first (the BurningTrap.cpp convention).
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"IncendiaryDart::proc: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

// Static-archive linkage anchor for the Burning buff, reached only through
// the registry and the Buff::affect template (Venomous.cpp's pattern).
spd::Ref<actors::buffs::Burning> (*volatile const kLinkBurning)() = []() {
	return spd::makeRef<actors::buffs::Burning>();
};

}  // namespace

IncendiaryDart::IncendiaryDart() {
	image_ = sprites::ItemSpriteSheet::INCENDIARY_DART;
}

// Java (:40-54).
void IncendiaryDart::onThrow(int32_t cell) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"IncendiaryDart::onThrow: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.flamable, IncendiaryDart.java:43)");
	}
	actors::Char* const enemy = actors::Actor::findChar(cell);
	if ((enemy == nullptr || enemy == curUser) &&
	    Dungeon::level->flamable[cell]) {
		// Java: GameScene.add(Blob.seed(cell, 4, Fire.class));
		const spd::Class* const fire = spd::findClass(kFire);
		if (fire == nullptr) {
			spd::throwJavaException(
				"ClassNotFoundException",
				"IncendiaryDart::onThrow: no C++ class is registered under "
				"\"%s\"", kFire);
		}
		// See the LINK ANCHOR note: keep Fire.cpp.obj (and its
		// registration) in the link.
		(void)kLinkFire;

		const spd::Ref<actors::blobs::Blob> gas =
			actors::blobs::Blob::seed(cell, 4, fire);
		if (!gas) {
			// Java's GameScene.add(null) NPE'd at Actor.add(actor.id()).
			spd::throwJavaException(
				"NullPointerException",
				"IncendiaryDart::onThrow: Blob.seed returned null");
		}
		// GameScene.add(gas) -> Actor.add(gas) plus a blob sprite; the
		// sprite is VFX and skipped, scheduling the blob is real state.
		actors::Actor::add(gas);

		decrementDurability();
		if (durability > 0 || spawnedForEffect) {
			Dart::onThrow(cell);
		} else {
			// Java: Dungeon.level.drop(new Dart().quantity(1),
			//     cell).sprite.drop();
			const spd::Ref<Dart> d = spd::makeRef<Dart>();
			d->quantity(1);
			// Level::drop is a loud stub; the heap sprite drop is VFX.
			Dungeon::level->drop(d, cell);
		}
	} else {
		Dart::onThrow(cell);
	}
}

// Java (:56-63).
int IncendiaryDart::proc(actors::Char* attacker, actors::Char* defender,
                         int damage) {
	if (attacker == nullptr || defender == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"IncendiaryDart::proc: attacker/defender is null (Java NPE'd at "
			"IncendiaryDart.java:59)");
	}

	// when processing charged shot, only burn enemies
	if (!processingChargedShot ||
	    attacker->alignment != defender->alignment) {
		actors::buffs::Buff::affect<actors::buffs::Burning>(
			refOf(*defender), kBurning)
			->reignite(*defender);
	}

	// Linker anchor, not a call: see kLinkBurning.
	(void)kLinkBurning;

	return TippedDart::proc(attacker, defender, damage);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* IncendiaryDart::javaClassName() const {
	return kName;
}

const messages::MessageClass* IncendiaryDart::staticMessageClass() {
	static const messages::MessageClass kIncendiaryDartClass{
		kName, TippedDart::staticMessageClass()};
	return &kIncendiaryDartClass;
}

const messages::MessageClass* IncendiaryDart::messageClass() const {
	return staticMessageClass();
}

bool IncendiaryDart::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       TippedDart::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
	"IncendiaryDart",
	IncendiaryDart);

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
