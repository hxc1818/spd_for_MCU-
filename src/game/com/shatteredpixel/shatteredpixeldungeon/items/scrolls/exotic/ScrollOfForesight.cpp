// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// exotic.ScrollOfForesight (SPN v4.0.3), implementation.
// ScrollOfForesight.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfForesight.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Foresight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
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
	"ScrollOfForesight";
const char* const kForesight =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Foresight";

// Linker anchor: doRead() names Foresight through affect<T>() only, so a
// static archive could drop Foresight.cpp and its registration. The
// never-invoked thunk keeps it; the volatile read below keeps the thunk.
spd::Ref<actors::buffs::Foresight> (*volatile const kLinkForesight)() =
	[]() { return spd::makeRef<actors::buffs::Foresight>(); };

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

}  // namespace

// Java's implicit constructor (:32-34 sets only the icon).
ScrollOfForesight::ScrollOfForesight() {
	icon = sprites::ItemSpriteSheet::Icons::SCROLL_FORESIGHT;
	// icon = ItemSpriteSheet.Icons.SCROLL_FORESIGHT -- unported asset id.
}

// Java (:37-47).
void ScrollOfForesight::doRead() {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfForesight::doRead: curUser is null (Java NPE'd at "
			"curUser.belongings, ScrollOfForesight.java:39)");
	}
	detach(&curUser->belongings.backpack);
	// Sample.INSTANCE.play(Assets.Sounds.READ) -- audio.

	(void)kLinkForesight;
	actors::buffs::Buff::affect<actors::buffs::Foresight>(
		requireCharRef(*curUser, "ScrollOfForesight::doRead"), kForesight,
		actors::buffs::Foresight::DURATION);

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

const char* ScrollOfForesight::javaClassName() const {
	return kName;
}

const messages::MessageClass* ScrollOfForesight::staticMessageClass() {
	static const messages::MessageClass kScrollOfForesightClass{
		kName, ExoticScroll::staticMessageClass()};
	return &kScrollOfForesightClass;
}

const messages::MessageClass* ScrollOfForesight::messageClass() const {
	return staticMessageClass();
}

bool ScrollOfForesight::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       ExoticScroll::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredScrollOfForesight = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfForesight",
	ScrollOfForesight);

}  // namespace

}  // namespace exotic
}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
