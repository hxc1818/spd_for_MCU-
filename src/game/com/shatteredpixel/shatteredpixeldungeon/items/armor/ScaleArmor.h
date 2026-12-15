// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.armor.
// ScaleArmor (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/armor/
//   ScaleArmor.java (36 lines): the tier-4 armour and the class identity.
// The sprite id (ItemSpriteSheet.ARMOR_SCALE) is an unported asset constant,
// so image_ stays 0 (see Dagger.h for the same note).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace armor {

class ScaleArmor : public Armor {
public:
	const char* javaClassName() const override;
public:
	// Java (:28-34): the image initializer plus super(4).
	ScaleArmor();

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
