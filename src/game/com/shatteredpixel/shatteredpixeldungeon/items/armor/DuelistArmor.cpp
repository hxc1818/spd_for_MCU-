// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.armor.
// DuelistArmor (SPN v4.0.3), implementation. DuelistArmor.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/DuelistArmor.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace armor {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.DuelistArmor";

}  // namespace

// Java (:28-30): the image initializer is an unported asset id; the implicit
// constructor only calls ClassArmor().
DuelistArmor::DuelistArmor() {
	image_ = sprites::ItemSpriteSheet::ARMOR_DUELIST;
}

const char* DuelistArmor::javaClassName() const {
	return kName;
}

const messages::MessageClass* DuelistArmor::staticMessageClass() {
	static const messages::MessageClass kDuelistArmorClass{
		kName, ClassArmor::staticMessageClass()};
	return &kDuelistArmorClass;
}

const messages::MessageClass* DuelistArmor::messageClass() const {
	return staticMessageClass();
}

bool DuelistArmor::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       ClassArmor::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.DuelistArmor",
	DuelistArmor);

}  // namespace

}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
