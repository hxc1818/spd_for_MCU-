// SPD-MCU -- port of ...items.stones.StoneOfFear. See StoneOfFear.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfFear.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Terror.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfFear";

// Java: Buff.affect(ch, Terror.class, ...) -- Terror's own dotted name.
const char* const kTerrorName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror";

// Static-archive linkage: Terror is named here only as a string and through
// its compile-time DURATION, so without this never-called thunk Terror.cpp.obj
// (and its SPD_REGISTER_CLASS) could be dropped by the linker. The volatile
// read in activate() stops the optimiser from discarding it.
spd::Ref<actors::buffs::Terror> (*volatile const kLinkTerror)() = []() {
	return spd::makeRef<actors::buffs::Terror>();
};

// Buff::affect takes a Ref<Char> because Char is Ref-owned; a char without a
// shared owner cannot yield one (shared_from_this would terminate), so refuse
// first -- the Acidic/FlockTrap convention.
spd::Ref<actors::Char> refOf(actors::Char* ch) {
	if (ch == nullptr) {
		return spd::Ref<actors::Char>();
	}
	if (ch->weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
StoneOfFear::StoneOfFear() {
	image_ = sprites::ItemSpriteSheet::STONE_FEAR;
}

			"StoneOfFear::activate: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char> (StoneOfFear.java:47)",
			ch->javaClassName());
	}
	return ch->shared_from_this();
}

}  // namespace

// Java (:42-53).
void StoneOfFear::activate(int32_t cell) {
	actors::Char* const ch = actors::Actor::findChar(cell);

	if (ch != nullptr && ch->alignment != actors::Char::Alignment::ALLY) {
		if (curUser == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"StoneOfFear::activate: curUser is null (Java NPE'd at "
				"curUser.id(), StoneOfFear.java:47)");
		}
		// Linker anchor, not a call: see kLinkTerror.
		(void)kLinkTerror;
		actors::buffs::Buff::affect<actors::buffs::Terror>(
			refOf(ch), kTerrorName, actors::buffs::Terror::DURATION)
			->object = curUser->id();
	}

	// Java: new Flare(5, 16).color(0xFF0000, true).show(...) (:50) -- sprite
	// VFX. Sample.INSTANCE.play(Assets.Sounds.READ) (:51) -- audio.
}

// -fno-rtti / Messages seams.

const char* StoneOfFear::javaClassName() const {
	return kName;
}

const messages::MessageClass* StoneOfFear::staticMessageClass() {
	static const messages::MessageClass kStoneOfFearClass{
		kName, Runestone::staticMessageClass()};
	return &kStoneOfFearClass;
}

const messages::MessageClass* StoneOfFear::messageClass() const {
	return staticMessageClass();
}

bool StoneOfFear::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Runestone::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredStoneOfFear = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfFear",
	StoneOfFear);

}  // namespace

}  // namespace stones
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
