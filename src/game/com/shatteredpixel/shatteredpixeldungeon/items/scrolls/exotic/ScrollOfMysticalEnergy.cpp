// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// exotic.ScrollOfMysticalEnergy (SPN v4.0.3), implementation.
// ScrollOfMysticalEnergy.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfMysticalEnergy.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ArtifactRecharge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRecharging.h"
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
	"ScrollOfMysticalEnergy";
const char* const kArtifactRecharge =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ArtifactRecharge";

// Linker anchor: doRead() names ArtifactRecharge through affect<T>() only, so
// a static archive could drop ArtifactRecharge.cpp and its registration. The
// never-invoked thunk keeps it; the volatile read below keeps the thunk.
// ScrollOfRecharging is called directly (charge), so it needs no anchor.
spd::Ref<actors::buffs::ArtifactRecharge> (*volatile const kLinkArtifactRecharge)() =
	[]() { return spd::makeRef<actors::buffs::ArtifactRecharge>(); };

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

// Java's implicit constructor (:34-36 sets only the icon).
ScrollOfMysticalEnergy::ScrollOfMysticalEnergy() {
	icon = sprites::ItemSpriteSheet::Icons::SCROLL_MYSTENRG;
	// icon = ItemSpriteSheet.Icons.SCROLL_MYSTENRG -- unported asset id.
}

// Java (:39-53).
void ScrollOfMysticalEnergy::doRead() {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfMysticalEnergy::doRead: curUser is null (Java NPE'd at "
			"curUser.belongings, ScrollOfMysticalEnergy.java:41)");
	}
	detach(&curUser->belongings.backpack);

	(void)kLinkArtifactRecharge;
	actors::buffs::Buff::affect<actors::buffs::ArtifactRecharge>(
		requireCharRef(*curUser, "ScrollOfMysticalEnergy::doRead"),
		kArtifactRecharge)
		->set(30.0f)
		.ignoreHornOfPlenty = false;

	// Sample READ / CHARGEUP -- audio.
	// SpellSprite.show(curUser, SpellSprite.CHARGE, 0, 1, 1) -- VFX.

	// Java's identify() is Item's final no-arg form; Scroll only overrides
	// identify(boolean), which would otherwise hide it here.
	Item::identify();

	ScrollOfRecharging::charge(*curUser);

	if (curUser->sprite != nullptr) {
		readAnimation();
	}
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ScrollOfMysticalEnergy::javaClassName() const {
	return kName;
}

const messages::MessageClass*
ScrollOfMysticalEnergy::staticMessageClass() {
	static const messages::MessageClass kScrollOfMysticalEnergyClass{
		kName, ExoticScroll::staticMessageClass()};
	return &kScrollOfMysticalEnergyClass;
}

const messages::MessageClass* ScrollOfMysticalEnergy::messageClass() const {
	return staticMessageClass();
}

bool ScrollOfMysticalEnergy::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       ExoticScroll::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredScrollOfMysticalEnergy = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfMysticalEnergy",
	ScrollOfMysticalEnergy);

}  // namespace

}  // namespace exotic
}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
