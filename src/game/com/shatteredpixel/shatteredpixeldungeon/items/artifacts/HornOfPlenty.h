// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// HornOfPlenty (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   artifacts/HornOfPlenty.java (348 lines)
// on the minimal Artifact base (Artifact.h).
//
// PORTED:
//   * the instance initializer (:57-67): levelCap 10, charge 0, partial 0,
//     chargeCap = 5 + level()/2, SNACK default action;
//   * actions() (:75-87): SNACK/EAT while equipped and charged, STORE while
//     equipped, below the cap and uncursed, all gated on MagicImmune;
//   * execute(EAT/SNACK) (:89-124): the hunger-derived charge count (with the
//     NO_FOOD challenge divisor), the snack minimum and doEatEffect(); STORE
//     opens the real WndBag selector through GameScene::selectItem;
//   * doEatEffect() (:126-166): satisfying Hunger, the charge spend, the
//     artifact/food talent hooks, the meal-time discount, the exp bookkeeping,
//     the hero sprite operate, SpellSprite, the EAT sample and the food badge;
//   * charge() (:173-194): the 0.25x partial-charge rollover and the full reset;
//   * desc() (:196-210), level(int)/upgrade() (:212-224) keeping chargeCap in
//     sync, gainFoodValue() (:226-251) and the Bundle pair (:253-270);
//   * hornRecharge::gainCharge() (:272-311): the per-level-portion charge
//     curve, the recharge-speed multiplier, the rollover and the full reset.
//
// REFUSALS AND REPRESENTABLE REDUCTIONS (each guarded, never silently dropped):
//   * isEquipped(hero) is KindofMisc's, which checks the artifact, misc and
//     ring slots; the unit test places the horn in the misc slot.
//   * item.detach(backpack) in onSelectFood() reaches Item::detachAll() for a
//     single item (fully ported); a stacked food splits for real.
//   * gainFoodValue() tests Pasty/PhantomMeat/MeatPie with the -fno-rtti
//     isInstanceOf(dotted name) idiom. Every one of those classes is ported;
//     the dotted name is how this tree spells `instanceof` (Item.h).
//   * The four artifact image ids are asset work; each is skipped with a
//     comment.
//   * Hero::earnExp still refuses when a hornRecharge is attached
//     (Hero.cpp's stub), so gainCharge() is driven directly by tests until
//     that integration lands.
//
// The WndBag.ItemSelector is the ported window interface: HornOfPlenty.cpp's
// HornItemSelector adapter forwards to the three plain decision members
// (textPrompt/itemSelectable/onSelectFood), so STORE opens the real bag window
// when a GameScene is live and does nothing headless (GameScene::selectItem
// returns null without a scene).
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/Artifact.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

namespace food {
class Food;
}  // namespace food

namespace artifacts {

class HornOfPlenty : public Artifact {
public:
	// Java (:71-73).
	static constexpr const char* AC_SNACK = "SNACK";
	static constexpr const char* AC_EAT = "EAT";
	static constexpr const char* AC_STORE = "STORE";

	HornOfPlenty();
	~HornOfPlenty() override = default;

	// Java (:272-311). Declared first so the Ref below names the nested type.
	class hornRecharge;

	// Java (:75-87).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:89-124).
	void execute(actors::hero::Hero* hero, const spd::String& action) override;

	// Java (:126-166). Public in Java; `chargesToUse` is Java's parameter.
	void doEatEffect(actors::hero::Hero* hero, int32_t chargesToUse);

	// Java (:168-171).
	spd::Ref<ArtifactBuff> passiveBuff() override;

	// Java (:173-194).
	void charge(actors::hero::Hero* target, float amount) override;

	// Java (:196-210).
	spd::String desc() override;

	// Java (:212-224).
	// C++: level(int) would hide Item::level() -- restore the base overload.
	using Item::level;
	Item& level(int32_t value) override;
	Item& upgrade() override;

	// Java (:226-251). The parameter is Java's Food reference.
	void gainFoodValue(food::Food& food);

	// The WndBag.ItemSelector decisions (:313-347), without the unported
	// window. onSelectFood() is Java's onSelect(Item) body.
	spd::String textPrompt();
	bool itemSelectable(const Item& item);
	void onSelectFood(Item* item);

	// Java (:253-270).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

private:
	// Java (:69): private int storedFoodEnergy = 0;
	int32_t storedFoodEnergy = 0;
};

// Java (:272-311), out of line. The Java inner class has an implicit outer
// reference; the port keeps it explicitly (`horn_`), set by
// HornOfPlenty::passiveBuff().
class HornOfPlenty::hornRecharge : public Artifact::ArtifactBuff {
public:
	HornOfPlenty* horn_ = nullptr;

	// Java (:274-309). Called by Hero::earnExp in Java (Hero.cpp still
	// refuses while this buff is attached).
	void gainCharge(float levelPortion);

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace artifacts
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
