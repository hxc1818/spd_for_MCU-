// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.armor.
// PlateArmor (SPN v4.0.3), implementation. PlateArmor.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/PlateArmor.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.PlateArmor";

}  // namespace

// Java (:28-34): `{ image = ...; }` and `super(5)`. The image id is an
// unported asset constant.
PlateArmor::PlateArmor() : Armor(5) {
	image_ = sprites::ItemSpriteSheet::ARMOR_PLATE;
}

const char* PlateArmor::javaClassName() const {
	return kName;
}

const messages::MessageClass* PlateArmor::staticMessageClass() {
	static const messages::MessageClass kPlateArmorClass{
		kName, Armor::staticMessageClass()};
	return &kPlateArmorClass;
}

const messages::MessageClass* PlateArmor::messageClass() const {
	return staticMessageClass();
}

bool PlateArmor::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Armor::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.PlateArmor",
	PlateArmor);

}  // namespace

}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
