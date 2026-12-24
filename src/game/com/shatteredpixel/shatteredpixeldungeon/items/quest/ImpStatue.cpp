// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.quest.ImpStatue
// (SPN v4.0.3), implementation. ImpStatue.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/ImpStatue.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.ImpStatue";

}  // namespace

// Java's instance initializer (:29-34). image is an unported asset id.
ImpStatue::ImpStatue() {
	image_ = sprites::ItemSpriteSheet::STATUE;
	stackable = true;
	unique = true;
}

// Java (:36-39).
bool ImpStatue::isUpgradable() {
	return false;
}

// Java (:41-44).
bool ImpStatue::isIdentified() {
	return true;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ImpStatue::javaClassName() const {
	return kName;
}

const messages::MessageClass* ImpStatue::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kImpStatueClass{kName, &kItemClass};
	return &kImpStatueClass;
}

const messages::MessageClass* ImpStatue::messageClass() const {
	return staticMessageClass();
}

bool ImpStatue::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredImpStatue = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.ImpStatue",
	ImpStatue);

}  // namespace

}  // namespace quest
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
