// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// exotic.ScrollOfDread (SPN v4.0.3), implementation. ScrollOfDread.h owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfDread.h"

#include <cstddef>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Dread.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Terror.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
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
namespace scrolls {
namespace exotic {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfDread";
const char* const kDread =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Dread";
const char* const kTerror =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror";

// Linker anchors: doRead() names both buffs through affect<T>() only, so a
// static archive could drop their TUs and registrations. The never-invoked
// thunks keep them; the volatile reads in doRead() keep the thunks.
spd::Ref<actors::buffs::Dread> (*volatile const kLinkDread)() =
	[]() { return spd::makeRef<actors::buffs::Dread>(); };
spd::Ref<actors::buffs::Terror> (*volatile const kLinkTerror)() =
	[]() { return spd::makeRef<actors::buffs::Terror>(); };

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

// Java's implicit constructor (:37-39 sets only the icon).
ScrollOfDread::ScrollOfDread() {
	icon = sprites::ItemSpriteSheet::Icons::SCROLL_DREAD;
	// icon = ItemSpriteSheet.Icons.SCROLL_DREAD -- unported asset id.
}

// Java (:42-61).
void ScrollOfDread::doRead() {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfDread::doRead: curUser is null (Java NPE'd at "
			"curUser.belongings, ScrollOfDread.java:44)");
	}
	detach(&curUser->belongings.backpack);
	// new Flare(5, 32).color(0xFF0000, true).show(curUser.sprite, 2f) -- VFX.
	// Sample.INSTANCE.play(Assets.Sounds.READ) -- audio.

	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfDread::doRead: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.mobs, ScrollOfDread.java:48)");
	}
	levels::Level& level = *Dungeon::level;

	const int32_t readerId = curUser->id();

	(void)kLinkDread;
	(void)kLinkTerror;
	const spd::ArrayList<spd::Ref<actors::mobs::Mob>> mobArray =
		level.mobs.toArray();
	for (const spd::Ref<actors::mobs::Mob>& mob : mobArray) {
		if (mob->alignment != actors::Char::Alignment::ALLY &&
		    heroFovAt(level, mob->pos, "ScrollOfDread::doRead")) {
			const spd::Ref<actors::Char> mobRef =
				requireCharRef(*mob, "ScrollOfDread::doRead");
			// Java's isImmune(Class) is exact class membership; the port's
			// class token keeps that exactness.
			if (!mob->isImmune(actors::Char::DamageSource(kDread))) {
				actors::buffs::Buff::affect<actors::buffs::Dread>(mobRef,
				                                                 kDread)
					->object = readerId;
			} else {
				actors::buffs::Buff::affect<actors::buffs::Terror>(
					mobRef, kTerror, actors::buffs::Terror::DURATION)
					->object = readerId;
			}
		}
	}

	// Java's identify() is Item's final no-arg form; Scroll only overrides
	// identify(boolean), which would otherwise hide it here.
	Item::identify();

	if (curUser->sprite != nullptr) {
		readAnimation();
	}
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ScrollOfDread::javaClassName() const {
	return kName;
}

const messages::MessageClass* ScrollOfDread::staticMessageClass() {
	static const messages::MessageClass kScrollOfDreadClass{
		kName, ExoticScroll::staticMessageClass()};
	return &kScrollOfDreadClass;
}

const messages::MessageClass* ScrollOfDread::messageClass() const {
	return staticMessageClass();
}

bool ScrollOfDread::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       ExoticScroll::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredScrollOfDread = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfDread",
	ScrollOfDread);

}  // namespace

}  // namespace exotic
}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
