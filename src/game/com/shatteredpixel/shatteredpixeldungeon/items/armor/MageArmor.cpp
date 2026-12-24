// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.armor.
// MageArmor (SPN v4.0.3), implementation. MageArmor.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/MageArmor.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.MageArmor";

}  // namespace

// Java (:28-30): the image initializer is an unported asset id; the implicit
// constructor only calls ClassArmor().
MageArmor::MageArmor() {
	image_ = sprites::ItemSpriteSheet::ARMOR_MAGE;
}

const char* MageArmor::javaClassName() const {
	return kName;
}

const messages::MessageClass* MageArmor::staticMessageClass() {
	static const messages::MessageClass kMageArmorClass{
		kName, ClassArmor::staticMessageClass()};
	return &kMageArmorClass;
}

const messages::MessageClass* MageArmor::messageClass() const {
	return staticMessageClass();
}

bool MageArmor::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       ClassArmor::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.MageArmor",
	MageArmor);

}  // namespace

}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
