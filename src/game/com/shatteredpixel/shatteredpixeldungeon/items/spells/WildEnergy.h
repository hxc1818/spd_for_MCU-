// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.spells.
// WildEnergy (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/spells/
//   WildEnergy.java (91 lines):
//
//   * the instance initializer (:33-39): targeting and talentChance;
//   * fx() (:42-45): CursedWand.cursedZap -- CursedWand is unported, so this
//     is a loud refusal (the wand effect is not a visual-only tail);
//   * affectTarget() (:48-62): the reader's Recharging and ArtifactRecharge
//     buffs are real. The belongings charge is guarded: Belongings::charge is
//     unported, but it only calls gainCharge() on attached Wand.Charger buffs,
//     so with none attached it is Java's no-op; one attached refuses.
//   * value()/energyVal() (:64-72).
//
// NOT PORTED (no headless state): Sample audio and SpellSprite VFX, plus the
// nested Recipe (Recipe is unported).
//
// BUNDLE: WildEnergy adds no save keys (Item's format is the whole item).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/TargetedSpell.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace spells {

class WildEnergy : public TargetedSpell {
public:
	// Java's instance initializer (:33-39).
	WildEnergy();
	~WildEnergy() override = default;

	// Java (:42-45). LOUD REFUSAL: CursedWand is unported.
	void fx(mechanics::Ballistica& bolt) override;

	// Java (:48-62).
	void affectTarget(mechanics::Ballistica& bolt,
	                  actors::hero::Hero& hero) override;

	// Java (:64-68) / (:70-72).
	int value() override;
	int energyVal() override;

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace spells
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
