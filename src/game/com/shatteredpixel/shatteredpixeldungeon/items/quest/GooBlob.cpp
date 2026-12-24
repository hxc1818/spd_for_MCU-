// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.quest.
// GooBlob (SPN v4.0.3), implementation. GooBlob.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/GooBlob.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace quest {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.GooBlob";

}  // namespace

// Java's instance initializer (:29-32). image is an unported asset id.
GooBlob::GooBlob() {
	image_ = sprites::ItemSpriteSheet::BLOB;
	stackable = true;
}

// Java (:34-37).
bool GooBlob::isUpgradable() {
	return false;
}

// Java (:39-42).
bool GooBlob::isIdentified() {
	return true;
}

// Java (:44-47).
int GooBlob::value() {
	return quantity() * 30;
}

// Java (:49-52).
int GooBlob::energyVal() {
	return quantity() * 3;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* GooBlob::javaClassName() const {
	return kName;
}

const messages::MessageClass* GooBlob::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kGooBlobClass{kName, &kItemClass};
	return &kGooBlobClass;
}

const messages::MessageClass* GooBlob::messageClass() const {
	return staticMessageClass();
}

bool GooBlob::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredGooBlob = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.GooBlob", GooBlob);

}  // namespace

}  // namespace quest
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
