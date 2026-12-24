// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.armor.
// HuntressArmor (SPN v4.0.3), implementation. HuntressArmor.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/HuntressArmor.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.HuntressArmor";

}  // namespace

// Java (:28-30): the image initializer is an unported asset id; the implicit
// constructor only calls ClassArmor().
HuntressArmor::HuntressArmor() {
	image_ = sprites::ItemSpriteSheet::ARMOR_HUNTRESS;
}

const char* HuntressArmor::javaClassName() const {
	return kName;
}

const messages::MessageClass* HuntressArmor::staticMessageClass() {
	static const messages::MessageClass kHuntressArmorClass{
		kName, ClassArmor::staticMessageClass()};
	return &kHuntressArmorClass;
}

const messages::MessageClass* HuntressArmor::messageClass() const {
	return staticMessageClass();
}

bool HuntressArmor::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       ClassArmor::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.HuntressArmor",
	HuntressArmor);

}  // namespace

}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
