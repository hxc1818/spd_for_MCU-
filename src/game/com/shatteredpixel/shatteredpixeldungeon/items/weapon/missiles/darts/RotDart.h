// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.darts.RotDart (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   missiles/darts/RotDart.java (57 lines).
//
// PORTED:
//   * proc() (:37-51): a charged shot against a same-side defender does
//     nothing; BOSS/MINIBOSS defenders get Corrosion.set(5f, depth/3), every
//     other defender Corrosion.set(10f, depth); then the normal super chain.
//   * durabilityPerUse(int) (:53-56): always 5 uses (MAX_DURABILITY/5).
//
// NOTE: Dungeon::scalingDepth() is a loud stub while a hero exists (the
// AscensionChallenge branch is unported) -- a property of the Dungeon port.
// The super chain ends in MissileWeapon::proc(), a loud stub in this tree.
//
// ASSETS: `image = ItemSpriteSheet.ROT_DART` is an unported asset id; image_
// keeps Item's default.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/TippedDart.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace missiles {
namespace darts {

class RotDart : public TippedDart {
public:
	RotDart();
	~RotDart() override = default;

	// Java (:37-51).
	int proc(actors::Char* attacker, actors::Char* defender,
	         int damage) override;

	// Java (:53-56).
	float durabilityPerUse(int32_t level) override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace darts
}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
