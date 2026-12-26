// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// ScrollOfRecharging (SPN v4.0.3), implementation. ScrollOfRecharging.h owns
// the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRecharging.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Recharging.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRecharging";
const char* const kRechargingName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Recharging";

// Linker anchor: doRead() names Recharging through the affect<T>() template
// only, so a static archive could drop Recharging.cpp and its registration.
// The never-invoked thunk keeps it; the volatile read in doRead() keeps the
// thunk.
spd::Ref<buffs::Recharging> (*volatile const kLinkRecharging)() = []() {
	return spd::makeRef<buffs::Recharging>();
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

}  // namespace

// Java (:43-57).
ScrollOfRecharging::ScrollOfRecharging() {
	icon = sprites::ItemSpriteSheet::Icons::SCROLL_RECHARGE;
}

void ScrollOfRecharging::doRead() {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfRecharging::doRead: curUser is null (Java NPE'd at "
			"curUser.belongings, ScrollOfRecharging.java:45)");
	}
	detach(&curUser->belongings.backpack);
	(void)kLinkRecharging;
	buffs::Buff::affect<buffs::Recharging>(
		requireCharRef(*curUser, "ScrollOfRecharging::doRead"), kRechargingName,
		buffs::Recharging::DURATION);
	charge(*curUser);

	// Sample READ/CHARGEUP -- audio.
	utils::GLog::i(messages::Messages::get(messageClass(), "surge"));
	// SpellSprite.show(curUser, SpellSprite.CHARGE) -- VFX.

	// Java's identify() is Item's final no-arg form; Scroll only overrides
	// identify(boolean), which would otherwise hide it here.
	Item::identify();

	readAnimation();
}

// Java (:59-64). Pure sprite/particle work:
//   if (user.sprite != null) {
//       Emitter e = user.sprite.centerEmitter();
//       if (e != null) e.burst(EnergyParticle.FACTORY, 15);
//   }
void ScrollOfRecharging::charge(actors::Char& user) {
	(void)user;
	// Emitter and EnergyParticle belong to the unported rendering layer.
}

// Java (:67-69).
int ScrollOfRecharging::value() {
	return isKnown() ? 30 * quantity() : Scroll::value();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ScrollOfRecharging::javaClassName() const {
	return kName;
}

// Java chain: ScrollOfRecharging -> Scroll -> Item -> java.lang.Object.
const messages::MessageClass* ScrollOfRecharging::staticMessageClass() {
	static const messages::MessageClass kScrollOfRechargingClass{
		kName, Scroll::staticMessageClass()};
	return &kScrollOfRechargingClass;
}

const messages::MessageClass* ScrollOfRecharging::messageClass() const {
	return staticMessageClass();
}

bool ScrollOfRecharging::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Scroll::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredScrollOfRecharging = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRecharging",
	ScrollOfRecharging);

}  // namespace

}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
