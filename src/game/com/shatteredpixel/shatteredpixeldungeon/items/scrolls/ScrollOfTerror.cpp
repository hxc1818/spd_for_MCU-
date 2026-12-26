// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// ScrollOfTerror (SPN v4.0.3), implementation. ScrollOfTerror.h owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTerror.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Terror.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {

namespace buffs = actors::buffs;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfTerror";
const char* const kTerrorName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror";

// Linker anchor: doRead() names Terror through the affect<T>() template only,
// so a static archive could drop Terror.cpp and its registration. The
// never-invoked thunk keeps it; the volatile read in doRead() keeps the thunk.
spd::Ref<buffs::Terror> (*volatile const kLinkTerror)() = []() {
	return spd::makeRef<buffs::Terror>();
};

// Java indexes heroFOV unchecked; report the same exception instead of
// reading out of bounds.
bool heroFovAt(const levels::Level& level, int32_t pos, const char* where) {
	if (pos < 0 || static_cast<size_t>(pos) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: heroFOV[%d] is out of range (size %d)", where, pos,
			static_cast<int>(level.heroFOV.size()));
	}
	return level.heroFOV[static_cast<size_t>(pos)] != 0;
}

}  // namespace

// Java (:43-75).
ScrollOfTerror::ScrollOfTerror() {
	icon = sprites::ItemSpriteSheet::Icons::SCROLL_TERROR;
}

void ScrollOfTerror::doRead() {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfTerror::doRead: curUser is null (Java NPE'd at "
			"curUser.belongings, ScrollOfTerror.java:45)");
	}
	detach(&curUser->belongings.backpack);
	// new Flare(5, 32).color(...).show(curUser.sprite, 2f) -- VFX.
	// Sample READ -- audio.

	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfTerror::doRead: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.mobs, ScrollOfTerror.java:51)");
	}
	levels::Level& level = *Dungeon::level;

	int count = 0;
	spd::Ref<actors::mobs::Mob> affected;

	(void)kLinkTerror;
	// Java: for (Mob mob : Dungeon.level.mobs.toArray(new Mob[0]))
	const spd::ArrayList<spd::Ref<actors::mobs::Mob>> mobArray =
		level.mobs.toArray();
	for (const spd::Ref<actors::mobs::Mob>& mob : mobArray) {
		if (mob->alignment != actors::Char::Alignment::ALLY &&
		    heroFovAt(level, mob->pos, "ScrollOfTerror::doRead")) {
			const spd::Ref<buffs::Terror> terror =
				buffs::Buff::affect<buffs::Terror>(
					mob, kTerrorName, buffs::Terror::DURATION);
			if (terror == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"ScrollOfTerror::doRead: Terror::attachTo returned null "
					"(Java NPE'd at .object, ScrollOfTerror.java:53)");
			}
			terror->object = curUser->id();

			if (mob->buff(kTerrorName) != nullptr) {
				count++;
				affected = mob;
			}
		}
	}

	switch (count) {
	case 0:
		utils::GLog::i(messages::Messages::get(messageClass(), "none"));
		break;
	case 1:
		utils::GLog::i(
			messages::Messages::get(messageClass(), "one", affected->name()));
		break;
	default:
		utils::GLog::i(messages::Messages::get(messageClass(), "many"));
		break;
	}

	// Java's identify() is Item's final no-arg form; Scroll only overrides
	// identify(boolean), which would otherwise hide it here.
	Item::identify();

	readAnimation();
}

// Java (:78-80).
int ScrollOfTerror::value() {
	return isKnown() ? 40 * quantity() : Scroll::value();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ScrollOfTerror::javaClassName() const {
	return kName;
}

// Java chain: ScrollOfTerror -> Scroll -> Item -> java.lang.Object.
const messages::MessageClass* ScrollOfTerror::staticMessageClass() {
	static const messages::MessageClass kScrollOfTerrorClass{
		kName, Scroll::staticMessageClass()};
	return &kScrollOfTerrorClass;
}

const messages::MessageClass* ScrollOfTerror::messageClass() const {
	return staticMessageClass();
}

bool ScrollOfTerror::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Scroll::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredScrollOfTerror = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfTerror",
	ScrollOfTerror);

}  // namespace

}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
