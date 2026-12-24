// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.armor.
// MailArmor (SPN v4.0.3), implementation. MailArmor.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/MailArmor.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.MailArmor";

}  // namespace

// Java (:28-34): `{ image = ...; }` and `super(3)`. The image id is an
// unported asset constant.
MailArmor::MailArmor() : Armor(3) {
	image_ = sprites::ItemSpriteSheet::ARMOR_MAIL;
}

const char* MailArmor::javaClassName() const {
	return kName;
}

const messages::MessageClass* MailArmor::staticMessageClass() {
	static const messages::MessageClass kMailArmorClass{
		kName, Armor::staticMessageClass()};
	return &kMailArmorClass;
}

const messages::MessageClass* MailArmor::messageClass() const {
	return staticMessageClass();
}

bool MailArmor::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Armor::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.MailArmor",
	MailArmor);

}  // namespace

}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
