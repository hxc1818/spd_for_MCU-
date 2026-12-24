// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bags.VelvetPouch
// (SPN v4.0.3), implementation. VelvetPouch.h owns the port's scope and the
// unported-item note; the bodies cite the Java lines that could drift.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/VelvetPouch.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.VelvetPouch";
// Nested classes use Java's binary name ('$'), like every registry key.
const char* const kSeedName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Plant$Seed";

}  // namespace

// Java's instance initializer only sets `image` (see VelvetPouch.h); Bag's
// constructor already supplies AC_OPEN and unique = true.
VelvetPouch::VelvetPouch() {
	image_ = sprites::ItemSpriteSheet::POUCH;
}

// Java (:47-49).
int32_t VelvetPouch::capacity() {
	return 19;
}

// Java (:37-45): only seeds (and, in Java, Runestone/GooBlob/MetalShard) fit;
// everything else is refused without consulting the base class.
bool VelvetPouch::canHold(Item* item) {
	// Java's `instanceof` is false for null, so a null item is refused here --
	// unlike Bag::canHold, which NPEs on it.
	if (item != nullptr && item->isInstanceOf(kSeedName)) {
		return Bag::canHold(item);
	}
	return false;
}

// Java (:51-54).
int VelvetPouch::value() {
	return 30;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* VelvetPouch::javaClassName() const {
	return kName;
}

const messages::MessageClass* VelvetPouch::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kBagClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.bags.Bag", &kItemClass};
	static const messages::MessageClass kVelvetPouchClass{kName, &kBagClass};
	return &kVelvetPouchClass;
}

const messages::MessageClass* VelvetPouch::messageClass() const {
	return staticMessageClass();
}

bool VelvetPouch::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Bag::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.VelvetPouch",
	VelvetPouch);

}  // namespace

}  // namespace bags
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
