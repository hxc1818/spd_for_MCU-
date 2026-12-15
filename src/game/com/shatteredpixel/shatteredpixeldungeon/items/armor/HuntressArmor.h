// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.armor.
// HuntressArmor (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/armor/
//   HuntressArmor.java (32 lines): the Huntress's class armour. Java declares
// no constructor, so the implicit one calls ClassArmor() -- Armor(5) plus the
// class-armour initializer (see ClassArmor.h). The sprite id
// (ItemSpriteSheet.ARMOR_HUNTRESS) is an unported asset constant, so image_
// stays 0 (see Dagger.h for the same note).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClassArmor.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace armor {

class HuntressArmor : public ClassArmor {
public:
	const char* javaClassName() const override;
public:
	// Java (:28-30): only the image initializer; the implicit constructor is
	// ClassArmor().
	HuntressArmor();

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
