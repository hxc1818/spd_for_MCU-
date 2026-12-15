// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.spells.
// TargetedSpell (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/spells/
//   TargetedSpell.java (115 lines) for the headless item core:
//
//   * collisionProperties (:33);
//   * onCast() (:36-38) -> the cell-targeting seam;
//   * affectTarget() (:40) abstract;
//   * fx()'s default (:42-49) -- MagicMissile + Sample, pure VFX/audio, so the
//     port's body does nothing and the effect runs right after it;
//   * onSpellused() (:51-60) -- Invisibility.dispel(), the quickslot refresh,
//     the hero's turn and the talent hook are real; detach() and Catalog are
//     the documented unported pieces;
//   * timeToCast() (:62-64);
//   * the targeter listener (:66-113): its onSelect() logic is
//     onCellSelected() and its prompt() is prompt().
//
// THE TARGETER: Java's GameScene.selectCell(targeter) is the cell-selector UI.
// setSelectCellHookForTest() installs a hook that receives the spell and the
// hero instead, so a test can feed a target cell through onCellSelected();
// without a hook selectCell() refuses loudly. onCellSelected() is the real
// listener body: it builds the Ballistica, refuses at the sprite layer if a
// sprite exists, spends the hero's turn and calls fx() + affectTarget().
// QuickSlotButton.target() is UI-only and skipped with a comment.
//
// WHAT IS A LOUD STUB / NOT PORTED:
//   * curUser.sprite.zap(cell) -- the sprite layer; a real sprite refuses.
//   * detach(curUser.belongings.backpack) in onSpellused() -- Item::detach ends
//     in the loud detachAll() stub at quantity 1 (the sibling scrolls document
//     the same limitation), so the spell is not consumed.
//   * Catalog.countUse(getClass()) -- Catalog is unported.
//   * MagicMissile and Sample -- VFX/audio.
//
// BUNDLE: TargetedSpell adds no save keys (Item's format is the whole item).
#pragma once

#include <cstdint>
#include <optional>

#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/Spell.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace spells {

class TargetedSpell : public Spell {
public:
	TargetedSpell();
	~TargetedSpell() override = default;

	// Java CellSelector.Listener.onSelect(Integer target) (:70-108).
	// std::nullopt is Java's null target.
	void onCellSelected(std::optional<int32_t> target);

	// Java CellSelector.Listener.prompt() (:110-112).
	virtual spd::String prompt();

	// Java (:40): protected abstract void affectTarget(Ballistica, Hero).
	virtual void affectTarget(mechanics::Ballistica& bolt,
	                          actors::hero::Hero& hero) = 0;

	// Java (:42-49). VFX/audio only; the callback that applies the effect is
	// run by onCellSelected() right after this returns.
	virtual void fx(mechanics::Ballistica& bolt);

	// Java (:51-60).
	void onSpellused();

	// Test seam: replaces GameScene.selectCell(targeter).
	typedef void (*SelectCellHook)(TargetedSpell&, actors::hero::Hero&);
	static void setSelectCellHookForTest(SelectCellHook hook);

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:36-38).
	void onCast(actors::hero::Hero& hero) override;

	// Java (:62-64).
	virtual float timeToCast();

	// Java (:33): protected int collisionProperties =
	// Ballistica.PROJECTILE.
	int32_t collisionProperties = mechanics::Ballistica::PROJECTILE;

private:
	// Java: GameScene.selectCell(targeter). The hook replaces the UI.
	void selectCell(actors::hero::Hero& hero);
};

}  // namespace spells
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
