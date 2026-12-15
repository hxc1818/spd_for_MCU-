// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.
// PotionOfDivineInspiration (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   exotic/PotionOfDivineInspiration.java (159 lines)
//
// PORTED:
//   * the instance initializer's data (:50-53): talentFactor = 2f (the icon is
//     an unported asset id);
//   * drink(Hero) (:58-146) up to the window: identify() when unknown,
//     detach(backpack), identifiedByUse, and the tracker check -- with every
//     boosted tier the potion returns early exactly like Java;
//   * the nested DivineInspirationTracker buff (:148-157): POSITIVE,
//     revivePersists, the "boosted_tiers" save key, setBoosted()/isBoosted();
//   * the window's onSelect body boostTier(Hero, int) (:166-208): affect the
//     tracker, detach when needed, busy/spendAndNext, then Catalog/Talent
//     (Catalog is unported and skipped; Talent.onPotionUsed is real).
//
// NOT PORTED -- refused or skipped, never faked (see the .cpp):
//   * GameScene.show(new WndOptions(...)) (:121-146) -- the window classes,
//     ItemSprite and TalentsPane are unported, so drink() refuses there;
//   * GLog, StatusPane/WndHero, GameScene.showlevelUpStars, Sample and Flare
//     (:114, :186-204) -- UI/audio/VFX only.
//
// BUNDLE: the potion adds no save keys (Item's format is the whole item); the
// tracker adds "boosted_tiers" on top of Buff's keys.
#pragma once

#include <cstdint>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/ExoticPotion.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {
namespace exotic {

class PotionOfDivineInspiration : public ExoticPotion {
public:
	const char* javaClassName() const override;

	// Java (:50-53): talentFactor = 2f.
	PotionOfDivineInspiration();
	~PotionOfDivineInspiration() override = default;

	// Java (:166-208): the WndOptions.onSelect body, minus the UI tails.
	// Exposed because GameScene.show() cannot run headless.
	void boostTier(actors::hero::Hero& hero, int32_t tier);

	// Java: public static class DivineInspirationTracker extends Buff
	// (:148-157).
	class DivineInspirationTracker : public actors::buffs::Buff {
	public:
		// Java's instance initializer (:150-153).
		DivineInspirationTracker();

		void storeInBundle(spd::Bundle& bundle) const override;
		void restoreFromBundle(spd::Bundle& bundle) override;

		// Java (:173-179).
		void setBoosted(int32_t tier);
		bool isBoosted(int32_t tier) const;

		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;
		const messages::MessageClass* messageClass() const override;

	private:
		// Java: private boolean[] boostedTiers = new boolean[5]; (:155).
		std::vector<bool> boostedTiers;
	};

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:58-146). Refuses at the unported window.
	//
	// SHADOW, not override: Potion::drink is non-virtual in the frozen base
	// (the same C++/Java difference ExoticPotion documents for isKnown()).
	// Calls written on PotionOfDivineInspiration dispatch here; a call through
	// Potion* binds Potion::drink.
	void drink(actors::hero::Hero* hero);

	// Java: protected static boolean identifiedByUse = false; (:55).
	static bool identifiedByUse;
};

}  // namespace exotic
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
