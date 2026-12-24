// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.armor.
// WarriorArmor (SPN v4.0.3), implementation. WarriorArmor.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/WarriorArmor.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.WarriorArmor";

}  // namespace

// Java (:28-30): the image initializer is an unported asset id; the implicit
// constructor only calls ClassArmor().
WarriorArmor::WarriorArmor() {
	image_ = sprites::ItemSpriteSheet::ARMOR_WARRIOR;
}

const char* WarriorArmor::javaClassName() const {
	return kName;
}

const messages::MessageClass* WarriorArmor::staticMessageClass() {
	static const messages::MessageClass kWarriorArmorClass{
		kName, ClassArmor::staticMessageClass()};
	return &kWarriorArmorClass;
}

const messages::MessageClass* WarriorArmor::messageClass() const {
	return staticMessageClass();
}

bool WarriorArmor::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       ClassArmor::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.WarriorArmor",
	WarriorArmor);

}  // namespace

}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
