// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// ScrollOfIdentify (SPN v4.0.3), implementation. ScrollOfIdentify.h owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfIdentify.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfIdentify";
// The Java-only abstract base (see the header): kept for the Messages chain
// and for isInstanceOf, exactly as Java's Class object would be.
const char* const kInventoryScrollName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.InventoryScroll";
const char* const kScrollName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";

}  // namespace

// Java (:36-42).
ScrollOfIdentify::ScrollOfIdentify() {
	// icon = ItemSpriteSheet.Icons.SCROLL_IDENTIFY -- unported asset id.
	bones = true;
}

// Java (:44-47).
bool ScrollOfIdentify::usableOnItem(Item& item) const {
	return !item.isIdentified();
}

// Java (:49-55).
void ScrollOfIdentify::onItemSelected(Item& item) {
	// Java: curUser.sprite.parent.add(new Identification(...)) -- the sprite
	// and particle layers are unported; rendering only, so it is skipped.
	IDItem(item);
}

// Java (:57-81).
void ScrollOfIdentify::IDItem(Item& item) {
	// Java's ShardOfOblivion.passiveIDDisabled() branch (Weapon/Armor/Ring/
	// Wand setIDReady + GLog) is unreachable here: the trinket is unported and
	// with none equipped the call is false (the rule Wand.cpp and Ring.cpp
	// document for the same check).
	item.identify();
	// GLog.i(Messages.get(ScrollOfIdentify.class, "it_is", item.title())) --
	// the message log is unported.
	// Badges.validateItemLevelAquired(item) -- Badges is unported; it only
	// records an achievement.
}

// Java InventoryScroll (:38-50).
void ScrollOfIdentify::doRead() {
	if (!isKnown()) {
		// Java's identify() is Item's final no-arg form; Scroll only overrides
		// identify(boolean), which would otherwise hide it here.
		Item::identify();
		if (curUser == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"ScrollOfIdentify::doRead: curUser is null (Java NPE'd at "
				"curUser.belongings, InventoryScroll.java:43)");
		}
		// curItem = detach(curUser.belongings.backpack) -- Bag is unported.
	}
	// The identifiedByUse bookkeeping and GameScene.selectItem(itemSelector)
	// belong to the unported WndBag flow.
	unportedMethod("ScrollOfIdentify::doRead",
	               "Bag (backpack detach), GameScene.selectItem and WndBag");
}

// Java (:83-86).
int ScrollOfIdentify::value() {
	return isKnown() ? 30 * quantity() : Scroll::value();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ScrollOfIdentify::javaClassName() const {
	return kName;
}

const messages::MessageClass* ScrollOfIdentify::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kScrollClass{kScrollName,
	                                                 &kItemClass};
	static const messages::MessageClass kInventoryScrollClass{
		kInventoryScrollName, &kScrollClass};
	static const messages::MessageClass kScrollOfIdentifyClass{
		kName, &kInventoryScrollClass};
	return &kScrollOfIdentifyClass;
}

const messages::MessageClass* ScrollOfIdentify::messageClass() const {
	return staticMessageClass();
}

bool ScrollOfIdentify::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       std::strcmp(javaClassName, kInventoryScrollName) == 0 ||
	       Scroll::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredScrollOfIdentify = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfIdentify",
	ScrollOfIdentify);

}  // namespace

}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
