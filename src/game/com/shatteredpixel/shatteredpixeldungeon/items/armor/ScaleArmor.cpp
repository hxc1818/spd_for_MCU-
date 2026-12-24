// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.armor.
// ScaleArmor (SPN v4.0.3), implementation. ScaleArmor.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ScaleArmor.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.ScaleArmor";

}  // namespace

// Java (:28-34): `{ image = ...; }` and `super(4)`. The image id is an
// unported asset constant.
ScaleArmor::ScaleArmor() : Armor(4) {
	image_ = sprites::ItemSpriteSheet::ARMOR_SCALE;
}

const char* ScaleArmor::javaClassName() const {
	return kName;
}

const messages::MessageClass* ScaleArmor::staticMessageClass() {
	static const messages::MessageClass kScaleArmorClass{
		kName, Armor::staticMessageClass()};
	return &kScaleArmorClass;
}

const messages::MessageClass* ScaleArmor::messageClass() const {
	return staticMessageClass();
}

bool ScaleArmor::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Armor::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.ScaleArmor",
	ScaleArmor);

}  // namespace

}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
