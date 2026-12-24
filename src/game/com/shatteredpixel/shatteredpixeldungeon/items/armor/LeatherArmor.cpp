// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.armor.
// LeatherArmor (SPN v4.0.3), implementation. LeatherArmor.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/LeatherArmor.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.LeatherArmor";

}  // namespace

// Java (:28-34): `{ image = ...; }` and `super(2)`. The image id is an
// unported asset constant.
LeatherArmor::LeatherArmor() : Armor(2) {
	image_ = sprites::ItemSpriteSheet::ARMOR_LEATHER;
}

const char* LeatherArmor::javaClassName() const {
	return kName;
}

const messages::MessageClass* LeatherArmor::staticMessageClass() {
	static const messages::MessageClass kLeatherArmorClass{
		kName, Armor::staticMessageClass()};
	return &kLeatherArmorClass;
}

const messages::MessageClass* LeatherArmor::messageClass() const {
	return staticMessageClass();
}

bool LeatherArmor::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Armor::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.LeatherArmor",
	LeatherArmor);

}  // namespace

}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
