// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bags.ScrollHolder
// (SPN v4.0.3), implementation. ScrollHolder.h owns the port's scope and the
// unported-item note; the bodies cite the Java lines that could drift.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/ScrollHolder.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace bags {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.ScrollHolder";
const char* const kScrollName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";

}  // namespace

// Java's instance initializer only sets `image` (see ScrollHolder.h); Bag's
// constructor already supplies AC_OPEN and unique = true.
ScrollHolder::ScrollHolder() {
	image_ = sprites::ItemSpriteSheet::HOLDER;
}

// Java (:49-51).
int32_t ScrollHolder::capacity() {
	return 19;
}

// Java (:39-47): only scrolls (and, in Java, Spell/ArcaneResin/Stylus) fit;
// everything else is refused without consulting the base class.
bool ScrollHolder::canHold(Item* item) {
	// Java's `instanceof` is false for null, so a null item is refused here --
	// unlike Bag::canHold, which NPEs on it.
	if (item != nullptr && item->isInstanceOf(kScrollName)) {
		return Bag::canHold(item);
	}
	return false;
}

// Java (:64-67).
int ScrollHolder::value() {
	return 40;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ScrollHolder::javaClassName() const {
	return kName;
}

const messages::MessageClass* ScrollHolder::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kBagClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.bags.Bag", &kItemClass};
	static const messages::MessageClass kScrollHolderClass{kName, &kBagClass};
	return &kScrollHolderClass;
}

const messages::MessageClass* ScrollHolder::messageClass() const {
	return staticMessageClass();
}

bool ScrollHolder::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Bag::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.ScrollHolder",
	ScrollHolder);

}  // namespace

}  // namespace bags
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
