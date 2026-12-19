// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. MindForm (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   spells/MindForm.java (176 lines)
//
// PORTED:
//   * INSTANCE, icon() (:51-54, HeroIcon::MIND_FORM), desc() (:56-59),
//     chargeUse() = 3 (:61-64), canCast()'s talent gate (:66-69),
//     effectLevel() (:71-73), itemLevel() (:82-84) and onCast()'s window hook
//     (:75-80);
//   * the nested targetSelector (:86-174): the `effect` slot and
//     setEffect() (:88-92), the wand()/thrown() effect preparation
//     (:94-113) and onSelect()/prompt() (:115-173).
//
// REPRESENTATION DECISIONS:
//   * HeroIcon is ported: icon() returns HeroIcon::MIND_FORM.
//   * onCast() shows windows::WndItemtypeSelect (the former
//     Trinity$WndItemtypeSelect), which owns the option list.
//   * targetSelector extends CellSelector.Listener in Java. The port keeps it
//     standalone: Listener::prompt() returns std::string while the public
//     MindForm contract (WndUseTrinity's adapter) returns spd::String.
//     WndUseTrinity::MindSelectorListener restores Java's
//     GameScene.selectCell(mindEffect) call shape.
//   * `effect instanceof Wand / MissileWeapon`: Bundlable has no isInstanceOf
//     seam (-fno-rtti), so the downcast goes through the item package prefix
//     and Item's own isInstanceOf chain, the Trinity::itemOrNull rule.
//   * Java's wand.fx(shot, callback) is called with a real callback
//     (MindZapCallback) carrying onZap, the WondrousResin roll, the ClassArmor
//     charge spend and wandUsed, exactly Java's onSelect body. Headless, fx
//     runs the callback synchronously; with a hero sprite the MagicMissile
//     bolt runs it on arrival.
//
// UNPORTED DEPENDENCIES / TODOs (named at the call site):
//   * Hero.sprite.zap() is called only when a sprite exists (headless null).
#pragma once

#include <cstdint>
#include <optional>

#include "compat/Bundle.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/ClericSpell.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace spells {

// Java: public class MindForm extends ClericSpell (:47).
class MindForm : public ClericSpell {
public:
	// Java (:86-174): public static class targetSelector extends
	// CellSelector.Listener (see the header note for the port's shape).
	class targetSelector;

	// Java: public static MindForm INSTANCE = new MindForm(); (:49).
	static MindForm& INSTANCE;

	MindForm() = default;
	~MindForm() override = default;

	// Java (:51-54).
	int32_t icon() override;

	// Java (:56-59).
	spd::String desc() override;

	// Java (:61-64).
	float chargeUse(Hero& hero) override;

	// Java (:66-69).
	bool canCast(Hero& hero) override;

	// Java (:71-73).
	static int32_t effectLevel();

	// Java (:75-80).
	void onCast(items::artifacts::HolyTome& tome, Hero& hero) override;

	// Java (:82-84).
	static int32_t itemLevel();

	const messages::MessageClass* messageClass() const override;
};

// Java (:86-174). Standalone rather than a CellSelector::Listener (see the
// header note); WndUseTrinity adapts it back to the Listener call shape.
class MindForm::targetSelector {
public:
	targetSelector() = default;
	~targetSelector() = default;

	// Java (:90-92).
	void setEffect(spd::Ref<spd::Bundlable> effect);

	// Java (:88): private Bundlable effect; -- read accessor for tests.
	spd::Ref<spd::Bundlable> effect() const;

	// Java (:115-164): CellSelector.Listener.onSelect.
	void onSelect(std::optional<int32_t> target);

	// Java (:166-173).
	spd::String prompt();

private:
	// Java (:94-102) / (:104-113): prepare the effect as a wand or a thrown
	// weapon; null when the effect is not that type.
	items::wands::Wand* wand();
	items::weapon::missiles::MissileWeapon* thrown();

	spd::Ref<spd::Bundlable> effect_;
};

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
