// SPD-MCU -- port of ...items.stones.StoneOfDeepSleep. See
// StoneOfDeepSleep.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfDeepSleep.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MagicalSleep.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace stones {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfDeepSleep";

const char* const kMagicalSleepName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicalSleep";

// Static-archive linkage: MagicalSleep is named here only as a string, so
// without this never-called thunk MagicalSleep.cpp.obj (and its
// SPD_REGISTER_CLASS) could be dropped. The volatile read in activate() stops
// the optimiser from discarding it.
spd::Ref<actors::buffs::MagicalSleep> (*volatile const kLinkMagicalSleep)() =
	[]() { return spd::makeRef<actors::buffs::MagicalSleep>(); };

// Java: `c instanceof Mob`. Hero and Mob are the only direct Char subclasses
// in the Java tree and Hero has none, so on a non-null Char this is exactly
// "not a Hero" -- Char::asHero() is the port's hierarchy seam (the FlockTrap
// convention).
bool isMob(actors::Char& ch) {
	return ch.asHero() == nullptr;
}

// Buff::affect takes a Ref<Char> because Char is Ref-owned; a char without a
// shared owner cannot yield one (shared_from_this would terminate), so refuse
// first -- the Acidic/FlockTrap convention.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
StoneOfDeepSleep::StoneOfDeepSleep() {
	image_ = sprites::ItemSpriteSheet::STONE_SLEEP;
}

			"StoneOfDeepSleep::activate: %s has no shared owner, so "
			"Buff::affect cannot take a Ref<Char> (StoneOfDeepSleep.java:49)",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java (:41-58).
void StoneOfDeepSleep::activate(int32_t cell) {
	actors::Char* const ch = actors::Actor::findChar(cell);
	if (ch != nullptr) {
		if (isMob(*ch)) {
			// Linker anchor, not a call: see kLinkMagicalSleep.
			(void)kLinkMagicalSleep;
			actors::buffs::Buff::affect<actors::buffs::MagicalSleep>(
				refOf(*ch), kMagicalSleepName);
			// Java: c.sprite.centerEmitter().start(Speck.factory(Speck.NOTE),
			// 0.3f, 5) (:50) -- sprite VFX.
		}
	}

	// Java: Sample.INSTANCE.play(Assets.Sounds.LULLABY) (:56) -- audio.
}

// -fno-rtti / Messages seams.

const char* StoneOfDeepSleep::javaClassName() const {
	return kName;
}

const messages::MessageClass* StoneOfDeepSleep::staticMessageClass() {
	static const messages::MessageClass kStoneOfDeepSleepClass{
		kName, Runestone::staticMessageClass()};
	return &kStoneOfDeepSleepClass;
}

const messages::MessageClass* StoneOfDeepSleep::messageClass() const {
	return staticMessageClass();
}

bool StoneOfDeepSleep::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Runestone::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredStoneOfDeepSleep = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfDeepSleep",
	StoneOfDeepSleep);

}  // namespace

}  // namespace stones
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
