// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. TargetedClericSpell (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   spells/TargetedClericSpell.java (59 lines)
//
// PORTED:
//   * onCast() (:33-46) -> the cell-selector seam;
//   * targetingFlags() = Ballistica.MAGIC_BOLT (:48-51);
//   * targetingPrompt() (:53-55);
//   * the abstract onTargetSelected() (:57), whose Java Integer target is
//     std::optional<int32_t> (an empty optional is Java's null).
//
// THE SELECTOR: GameScene.selectCell(CellSelector.Listener) is the
// cell-selector UI, which this tree does not port. setSelectCellHookForTest()
// installs a hook that receives the spell, the tome and the hero instead, so a
// test can call onCellSelected() with a target cell; without a hook onCast()
// refuses loudly. onCellSelected() is the listener's real onSelect() body.
//
// NOT PORTED: CellSelector/GameScene's selector widget (UI-only).
#pragma once

#include <cstdint>
#include <optional>

#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/ClericSpell.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace items {
namespace artifacts {
class HolyTome;
}  // namespace artifacts
}  // namespace items

namespace actors {
namespace hero {
namespace spells {

// Java: public abstract class TargetedClericSpell extends ClericSpell
// (:31). Abstract in Java and here (onTargetSelected is pure virtual).
class TargetedClericSpell : public ClericSpell {
public:
	TargetedClericSpell() = default;
	~TargetedClericSpell() override = default;

	// Java (:33-46).
	void onCast(items::artifacts::HolyTome& tome, Hero& hero) override;

	// Java (:48-51).
	int32_t targetingFlags() override;

	// Java CellSelector.Listener.onSelect(Integer target): the target cell, or
	// std::nullopt for Java's null.
	void onCellSelected(items::artifacts::HolyTome& tome, Hero& hero,
	                    std::optional<int32_t> target);

	// Test seam: replaces GameScene.selectCell(listener).
	typedef void (*SelectCellHook)(TargetedClericSpell&,
	                               items::artifacts::HolyTome&, Hero&);
	static void setSelectCellHookForTest(SelectCellHook hook);

	// The Messages chain keeps Java's superclass walk: Flash ->
	// TargetedClericSpell -> ClericSpell -> Object.
	const messages::MessageClass* messageClass() const override;

protected:
	// Java (:53-55): Messages.get(this, "prompt").
	virtual spd::String targetingPrompt();

	// Java (:57): protected abstract void onTargetSelected(HolyTome tome,
	// Hero hero, Integer target).
	virtual void onTargetSelected(items::artifacts::HolyTome& tome, Hero& hero,
	                              std::optional<int32_t> target) = 0;

private:
	// Java: GameScene.selectCell(targeter). The hook replaces the UI.
	static SelectCellHook selectCellHook;
};

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
