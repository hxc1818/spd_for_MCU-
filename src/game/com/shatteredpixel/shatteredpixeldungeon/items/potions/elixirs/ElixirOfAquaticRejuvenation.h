// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// elixirs.ElixirOfAquaticRejuvenation (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   elixirs/ElixirOfAquaticRejuvenation.java (171 lines)
//
// PORTED:
//   * apply() (:50-57): the NO_HEALING challenge branch
//     (PotionOfHealing::pharmacophobiaProc) and the AquaHealing pool
//     Math.round(hero.HT * 1.5f);
//   * AquaHealing (:59-150): the POSITIVE + announced initializer,
//     set()/extend(), act()'s water healing (GameMath.gate(1, HT/50f, left),
//     the Random.Float() fractional rounding, the HP restore, the hero
//     `resting` reset and the detach at zero), icon()/tintIcon()/
//     iconFadePercent()/iconTextDisplay()/desc(), and the "left" save key.
//
// REFUSALS AND REPRESENTABLE REDUCTIONS:
//   * the image initializer (:47) -- an unported asset id;
//   * act()'s CharSprite.showStatusWithIcon (:89) -- no sprite exists headless,
//     so it is skipped there and refused loudly if one ever does;
//   * the nested Recipe (:152-169) -- items.Recipe is unported (alchemy UI).
//
// BUNDLE: AquaHealing writes Actor's "time"/"id" then "left".
#pragma once

#include "compat/Bundle.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/elixirs/Elixir.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {
namespace elixirs {

class ElixirOfAquaticRejuvenation : public Elixir {
public:
	ElixirOfAquaticRejuvenation();
	~ElixirOfAquaticRejuvenation() override = default;

	// Java (:50-57).
	void apply(actors::hero::Hero* hero) override;

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

	// Java (:59-150): public static class AquaHealing extends Buff.
	class AquaHealing;
};

// Out of line after the enclosing class (the C++ nested-class rule).
class ElixirOfAquaticRejuvenation::AquaHealing
	: public actors::buffs::Buff {
public:
	// Java's instance initializer (:61-64): POSITIVE + announced.
	AquaHealing();
	~AquaHealing() override = default;

	// Java (:68-70): only ever raises the pool.
	void set(int32_t amount);

	// Java (:72-74): int += float, so the sum narrows back to int.
	void extend(float duration);

	// Java (:76-108).
	bool act() override;

	// Java (:110-113).
	int32_t icon() override;
	// Java (:115-118): icon.hardlight(0, 0.75f, 0.75f).
	void tintIcon(watabou::noosa::Image& icon) override;
	// Java (:120-124).
	float iconFadePercent() override;
	// Java (:126-129).
	spd::String iconTextDisplay() override;

	// Java (:131-134).
	spd::String desc() override;

	// Java (:138-149): the "left" key.
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	// Buff has only the instance Messages seam (no static form), so the
	// nested class declares messageClass() alone.
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

private:
	// Java: private int left; (:66)
	int32_t left = 0;
};

}  // namespace elixirs
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
