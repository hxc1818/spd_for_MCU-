// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.armor.
// ClothArmor (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/armor/
//   ClothArmor.java (38 lines): the tier-1 armour, `bones = false`, and the
// class identity. The sprite id (ItemSpriteSheet.ARMOR_CLOTH) is an unported
// asset constant, so image_ stays 0 (see Dagger.h for the same note).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace armor {

class ClothArmor : public Armor {
public:
	const char* javaClassName() const override;
public:
	// Java (:28-36): the instance initializer plus super(1).
	ClothArmor();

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
