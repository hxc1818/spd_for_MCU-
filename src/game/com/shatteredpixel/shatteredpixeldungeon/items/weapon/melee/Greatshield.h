// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Greatshield (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   melee/Greatshield.java (83 lines)
//
// PORTED: the tier-5 instance data, max(int), defenseFactor()/DRMax()/
// DRMax(int), statsInfo() over the real Messages data, abilityInfo()/
// upgradeAbilityStat(), and the class identity.
//
// LOUD STUB: duelistAbility() -- RoundShield::guardAbility and the nested
// RoundShield.GuardTracker are not ported (RoundShield itself is not in this
// tree).
//
// ASSETS: Java never assigns hitSound or hitSoundPitch for Greatshield;
// `image = ItemSpriteSheet.GREATSHIELD` is an unported asset constant, so the
// image id stays 0.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace melee {

class Greatshield : public MeleeWeapon {
public:
	const char* javaClassName() const override;
public:
	// Java (:31-35): the instance initializer.
	Greatshield();

	// Java (:37-41). The using-declaration restores MeleeWeapon::max() next
	// to this max(int) (C++ hides base overloads by name).
	using MeleeWeapon::max;
	int max(int32_t lvl) override;

	// Java (:43-46): the extra damage reduction.
	int defenseFactor(actors::Char* owner) override;

	// Java (:48-50).
	int DRMax();

	// Java (:52-55): 6 extra defence, plus 2 per level.
	int DRMax(int32_t lvl);

	// Java (:57-63).
	spd::String statsInfo() override;

	// Java (:65-68). LOUD STUB.
	void duelistAbility(actors::hero::Hero* hero, int32_t target) override;

	// Java (:70-77).
	spd::String abilityInfo() override;

	// Java (:79-82).
	spd::String upgradeAbilityStat(int32_t level) override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
