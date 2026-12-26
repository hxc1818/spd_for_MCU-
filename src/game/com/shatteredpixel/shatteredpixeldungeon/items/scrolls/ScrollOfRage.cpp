// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// ScrollOfRage (SPN v4.0.3), implementation. ScrollOfRage.h owns the port's
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRage.h"

#include <cstddef>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Amok.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRage";
const char* const kAmokName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Amok";

// Linker anchor: doRead() names Amok through the prolong<T>() template only,
// so a static archive could drop Amok.cpp and its registration. The
// never-invoked thunk keeps it; the volatile read in doRead() keeps the thunk.
spd::Ref<buffs::Amok> (*volatile const kLinkAmok)() = []() {
	return spd::makeRef<buffs::Amok>();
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

// Java (:43-60).
ScrollOfRage::ScrollOfRage() {
	icon = sprites::ItemSpriteSheet::Icons::SCROLL_RAGE;
}

void ScrollOfRage::doRead() {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfRage::doRead: curUser is null (Java NPE'd at "
			"curUser.belongings, ScrollOfRage.java:45)");
	}
	detach(&curUser->belongings.backpack);
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfRage::doRead: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.mobs, ScrollOfRage.java:46)");
	}
	levels::Level& level = *Dungeon::level;

	(void)kLinkAmok;
	// Java: for (Mob mob : Dungeon.level.mobs.toArray(new Mob[0]))
	const spd::ArrayList<spd::Ref<actors::mobs::Mob>> mobArray =
		level.mobs.toArray();
	for (const spd::Ref<actors::mobs::Mob>& mob : mobArray) {
		mob->beckon(curUser->pos);
		if (mob->alignment != actors::Char::Alignment::ALLY &&
		    heroFovAt(level, mob->pos, "ScrollOfRage::doRead")) {
			buffs::Buff::prolong<buffs::Amok>(mob, kAmokName, 5.0f);
		}
	}

	utils::GLog::w(messages::Messages::get(messageClass(), "roar"));

	// Java's identify() is Item's final no-arg form; Scroll only overrides
	// identify(boolean), which would otherwise hide it here.
	Item::identify();

	// curUser.sprite.centerEmitter() and Sample CHALLENGE -- sprite/audio.
	readAnimation();
}

// Java (:63-65).
int ScrollOfRage::value() {
	return isKnown() ? 40 * quantity() : Scroll::value();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ScrollOfRage::javaClassName() const {
	return kName;
}

// Java chain: ScrollOfRage -> Scroll -> Item -> java.lang.Object.
const messages::MessageClass* ScrollOfRage::staticMessageClass() {
	static const messages::MessageClass kScrollOfRageClass{
		kName, Scroll::staticMessageClass()};
	return &kScrollOfRageClass;
}

const messages::MessageClass* ScrollOfRage::messageClass() const {
	return staticMessageClass();
}

bool ScrollOfRage::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Scroll::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredScrollOfRage = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRage",
	ScrollOfRage);

}  // namespace

}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
