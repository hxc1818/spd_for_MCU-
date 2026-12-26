// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// ScrollOfLullaby (SPN v4.0.3), implementation. ScrollOfLullaby.h owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfLullaby.h"

#include <cstddef>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Drowsy.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfLullaby";
const char* const kDrowsyName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Drowsy";

// Linker anchor: doRead() names Drowsy through the affect<T>() template only,
// so a static archive could drop Drowsy.cpp and its registration. The
// never-invoked thunk keeps it; the volatile read in doRead() keeps the thunk.
spd::Ref<buffs::Drowsy> (*volatile const kLinkDrowsy)() = []() {
	return spd::makeRef<buffs::Drowsy>();
};

// Java's `this` for a Char is a GC reference; the port passes the shared
// reference (Drowsy.cpp's requireCharRef, same shape).
spd::Ref<actors::Char> requireCharRef(actors::Char& ch, const char* where) {
	spd::Ref<actors::Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: unmanaged Char (%s); Buff::affect needs the shared reference "
			"Java's GC always had",
			where, ch.javaClassName());
	}
	return ref;
}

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

// Java (:42-61).
ScrollOfLullaby::ScrollOfLullaby() {
	icon = sprites::ItemSpriteSheet::Icons::SCROLL_LULLABY;
}

void ScrollOfLullaby::doRead() {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfLullaby::doRead: curUser is null (Java NPE'd at "
			"curUser.belongings, ScrollOfLullaby.java:44)");
	}
	detach(&curUser->belongings.backpack);
	// curUser.sprite.centerEmitter() and Sample LULLABY -- sprite/audio layer.

	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfLullaby::doRead: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.mobs, ScrollOfLullaby.java:48)");
	}
	levels::Level& level = *Dungeon::level;

	(void)kLinkDrowsy;
	// Java: for (Mob mob : Dungeon.level.mobs.toArray(new Mob[0])) -- the
	// snapshot is Java's toArray, so attaching a buff may mutate the set.
	const spd::ArrayList<spd::Ref<actors::mobs::Mob>> mobArray =
		level.mobs.toArray();
	for (const spd::Ref<actors::mobs::Mob>& mob : mobArray) {
		if (heroFovAt(level, mob->pos, "ScrollOfLullaby::doRead")) {
			buffs::Buff::affect<buffs::Drowsy>(
				mob, kDrowsyName, buffs::Drowsy::DURATION);
			// mob.sprite.centerEmitter() -- sprite layer.
		}
	}

	buffs::Buff::affect<buffs::Drowsy>(
		requireCharRef(*curUser, "ScrollOfLullaby::doRead"), kDrowsyName,
		buffs::Drowsy::DURATION);

	utils::GLog::i(messages::Messages::get(messageClass(), "sooth"));

	// Java's identify() is Item's final no-arg form; Scroll only overrides
	// identify(boolean), which would otherwise hide it here.
	Item::identify();

	readAnimation();
}

// Java (:64-66).
int ScrollOfLullaby::value() {
	return isKnown() ? 40 * quantity() : Scroll::value();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ScrollOfLullaby::javaClassName() const {
	return kName;
}

// Java chain: ScrollOfLullaby -> Scroll -> Item -> java.lang.Object.
const messages::MessageClass* ScrollOfLullaby::staticMessageClass() {
	static const messages::MessageClass kScrollOfLullabyClass{
		kName, Scroll::staticMessageClass()};
	return &kScrollOfLullabyClass;
}

const messages::MessageClass* ScrollOfLullaby::messageClass() const {
	return staticMessageClass();
}

bool ScrollOfLullaby::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Scroll::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredScrollOfLullaby = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfLullaby",
	ScrollOfLullaby);

}  // namespace

}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
