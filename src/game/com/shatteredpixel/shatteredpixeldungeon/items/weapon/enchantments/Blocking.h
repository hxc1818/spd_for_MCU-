// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// enchantments.Blocking (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   enchantments/Blocking.java (146 lines):
//
//   * proc() (:43-67): the level-scaled proc chance
//     (level+4)/(level+40) * procChanceMultiplier, then the BlockBuff it
//     attaches to the attacker with a shield of
//     round(max(1, chance) * (2 + weapon.buffedLvl()));
//   * BlockBuff (:71-145): the ShieldBuff with the 5-turn decay timer
//     (`left`), HoldFast-scaled decay, shieldUsePriority 2, the ARMOR icon,
//     the fade/icon-text display and the "left" save key.
//
// NOT PORTED (visual-only, headless):
//   * glowing() (:69-71) -- ItemSprite.Glowing is unported;
//   * the sprite status line and Speck burst in proc() (:60-62);
//   * BlockBuff::fx's CharSprite state (:101-108) and tintIcon (:124-126),
//     which refuse loudly when a sprite/Image actually exists.
//
// procChanceMultiplier() is overridden with the headless subset of Java's
// generic multiplier; see EnchantmentProc.h.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ShieldBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace enchantments {

class Blocking : public Weapon::Enchantment {
public:
	// Java's implicit no-arg constructor (the registry factory needs it).
	Blocking() = default;
	~Blocking() override = default;

	// Java (:43-67).
	int proc(Weapon& weapon, actors::Char& attacker, actors::Char& defender,
	         int damage) override;

	// Java (:48), through the headless generic multiplier.
	float procChanceMultiplier(actors::Char& attacker) override;

	// Java (:71-145): public static class BlockBuff extends ShieldBuff.
	class BlockBuff;

	// -fno-rtti seams (see Item.h / Weapon.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Out of line after Blocking's closing brace (the C++ nested-class rule).
class Blocking::BlockBuff
	: public actors::buffs::ShieldBuff {
public:
	BlockBuff();
	~BlockBuff() override = default;

	// Java: private float left = 5f; (:77). Private in Java; public here as
	// the test seam (the WandOfLightning "protected for tests" precedent).
	float left = 5.0f;

	// Java (:79-88).
	bool act() override;

	// Java (:90-94): raises the shield and resets the timer.
	void setShield(int shield) override;

	// Java (:96-109). Sprite-only; refuses loudly if a sprite exists.
	void fx(bool on) override;

	// Java (:111-114).
	int32_t icon() override;

	// Java (:116-119) -- Image is unported.
	void tintIcon(watabou::noosa::Image& icon) override;

	// Java (:121-124).
	float iconFadePercent() override;

	// Java (:126-129).
	spd::String iconTextDisplay() override;

	// Java (:131-134).
	spd::String desc() override;

	// Java: public static String LEFT = "left"; (:136).
	static constexpr const char* LEFT = "left";

	// Java (:138-147).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace enchantments
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
