// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.armor.
// ClothArmor (SPN v4.0.3), implementation. ClothArmor.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.ClothArmor";

}  // namespace

// Java (:28-36): `{ image = ...; bones = false; }` and `super(1)`.
// The image id is an unported asset constant.
ClothArmor::ClothArmor() : Armor(1) {
	image_ = sprites::ItemSpriteSheet::ARMOR_CLOTH;
	bones = false;
}

const char* ClothArmor::javaClassName() const {
	return kName;
}

const messages::MessageClass* ClothArmor::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kEquipableClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem",
		&kItemClass};
	static const messages::MessageClass kArmorClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor",
		&kEquipableClass};
	static const messages::MessageClass kClothArmorClass{kName, &kArmorClass};
	return &kClothArmorClass;
}

const messages::MessageClass* ClothArmor::messageClass() const {
	return staticMessageClass();
}

bool ClothArmor::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Armor::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.ClothArmor",
	ClothArmor);

}  // namespace

}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
