// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// exotic.ScrollOfAntiMagic (SPN v4.0.3), implementation.
// ScrollOfAntiMagic.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfAntiMagic.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MagicImmune.h"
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
	"ScrollOfAntiMagic";
const char* const kMagicImmune =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";

// Linker anchor: doRead() names MagicImmune through the affect<T>() template
// only, so a static archive could drop MagicImmune.cpp and its registration.
// The never-invoked thunk keeps it; the volatile read in doRead() keeps the
// thunk (Acidic.cpp's kLinkOoze rule).
spd::Ref<actors::buffs::MagicImmune> (*volatile const kLinkMagicImmune)() =
	[]() { return spd::makeRef<actors::buffs::MagicImmune>(); };

// Java's `this` for a Char is a GC reference; the port passes the shared
// reference (ScrollOfRecharging.cpp's requireCharRef, same shape).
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

// Java's implicit constructor (:31-33 sets only the icon).
ScrollOfAntiMagic::ScrollOfAntiMagic() {
	icon = sprites::ItemSpriteSheet::Icons::SCROLL_ANTIMAGIC;
	// icon = ItemSpriteSheet.Icons.SCROLL_ANTIMAGIC -- unported asset id.
}

// Java (:36-45).
void ScrollOfAntiMagic::doRead() {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfAntiMagic::doRead: curUser is null (Java NPE'd at "
			"curUser.belongings, ScrollOfAntiMagic.java:38)");
	}
	detach(&curUser->belongings.backpack);

	(void)kLinkMagicImmune;
	actors::buffs::Buff::affect<actors::buffs::MagicImmune>(
		requireCharRef(*curUser, "ScrollOfAntiMagic::doRead"), kMagicImmune,
		actors::buffs::MagicImmune::DURATION);

	// new Flare(5, 32).color(0x00FF00, true).show(curUser.sprite, 2f) -- VFX.

	// Java's identify() is Item's final no-arg form; Scroll only overrides
	// identify(boolean), which would otherwise hide it here.
	Item::identify();

	// readAnimation() -- Scroll's loud stub; guarded like the sibling scrolls.
	if (curUser->sprite != nullptr) {
		readAnimation();
	}
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ScrollOfAntiMagic::javaClassName() const {
	return kName;
}

// Java chain: ScrollOfAntiMagic -> ExoticScroll -> Scroll -> Item -> Object.
const messages::MessageClass* ScrollOfAntiMagic::staticMessageClass() {
	static const messages::MessageClass kScrollOfAntiMagicClass{
		kName, ExoticScroll::staticMessageClass()};
	return &kScrollOfAntiMagicClass;
}

const messages::MessageClass* ScrollOfAntiMagic::messageClass() const {
	return staticMessageClass();
}

bool ScrollOfAntiMagic::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       ExoticScroll::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredScrollOfAntiMagic = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfAntiMagic",
	ScrollOfAntiMagic);

}  // namespace

}  // namespace exotic
}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
