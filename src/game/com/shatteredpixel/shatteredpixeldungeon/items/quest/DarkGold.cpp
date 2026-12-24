// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.quest.DarkGold
// (SPN v4.0.3), implementation. DarkGold.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/DarkGold.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.DarkGold";

}  // namespace

// Java's instance initializer (:29-34). image is an unported asset id.
DarkGold::DarkGold() {
	image_ = sprites::ItemSpriteSheet::ORE;
	stackable = true;
	unique = true;
}

// Java (:36-39).
bool DarkGold::isUpgradable() {
	return false;
}

// Java (:41-44).
bool DarkGold::isIdentified() {
	return true;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* DarkGold::javaClassName() const {
	return kName;
}

const messages::MessageClass* DarkGold::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kDarkGoldClass{kName, &kItemClass};
	return &kDarkGoldClass;
}

const messages::MessageClass* DarkGold::messageClass() const {
	return staticMessageClass();
}

bool DarkGold::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredDarkGold = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.DarkGold",
	DarkGold);

}  // namespace

}  // namespace quest
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
