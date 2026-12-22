// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.Dagger (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   melee/Dagger.java (144 lines)
//
// PORTED: the tier-1 stats, max(int), damageRoll() including the surprise
// branch (Hero, Mob, heroDamageIntRange, STR), the targeting prompt,
// abilityInfo()/upgradeAbilityStat() over the real Messages data, the Duelist
// sneak ability and its static helper (PathFinder, GameScene, CellEmitter,
// Speck, Sample, Invisibility), and the class identity.
//
// ASSETS: Java's `image = ItemSpriteSheet.DAGGER` and
// `hitSound = Assets.Sounds.HIT_STAB` are unported asset constants. The image
// id stays 0 and the sound id stays empty; hitSoundPitch (1.1f) is real data
// and is kept. This is an asset-layer gap, not a gameplay one.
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

class Dagger : public MeleeWeapon {
public:
	const char* javaClassName() const override;
public:
	// Java (:45-53): the instance initializer.
	Dagger();

	// Java (:55-59). The using-declaration restores MeleeWeapon::max() next
	// to this max(int) (C++ hides base overloads by name).
	using MeleeWeapon::max;
	int max(int32_t lvl) override;

	// Java (:61-80). The surprise branch is ported; the fallback is
	// MeleeWeapon::damageRoll.
	int damageRoll(actors::Char* owner) override;

	// Java (:82-89).
	spd::String targetingPrompt() override;
	bool useTargeting() override;

	// Java (:91-94). LOUD STUB.
	void duelistAbility(actors::hero::Hero* hero, int32_t target) override;

	// Java (:96-103).
	spd::String abilityInfo() override;

	// Java (:105-108): Integer.toString(2+level).
	spd::String upgradeAbilityStat(int32_t level) override;

	// Java (:110-143). Java's `Integer target` is nullable; passing a value
	// here means "target selected".
	static void sneakAbility(actors::hero::Hero* hero, int32_t target,
	                         int32_t maxDist, int32_t invisTurns,
	                         MeleeWeapon& wep);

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
