// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. MindForm (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   spells/MindForm.java (176 lines)
//
// PORTED:
//   * INSTANCE, icon() (:51-54), desc() (:56-59), chargeUse() = 3
//     (:61-64), canCast()'s talent gate (:66-69), effectLevel() (:71-73),
//     itemLevel() (:82-84) and onCast()'s window hook (:75-80);
//   * the nested targetSelector's state: setEffect() (:90-92) and its
//     `effect` field (:88).
//
// REPRESENTATION DECISIONS:
//   * HeroIcon is UI-only; icon() returns the Java id 62 with a comment.
//   * Trinity$WndItemtypeSelect is UI-only: headless there is no scene, and
//     with a real GameScene the window refuses loudly (BodyForm.cpp's rule).
//   * targetSelector extends CellSelector.Listener, which is unported. The
//     class keeps its identity and its effect slot; onSelect()/prompt() -- and
//     the private wand()/thrown() helpers, which need Java's instanceof over
//     Wand/MissileWeapon plus the Trinity charge bookkeeping -- refuse loudly
//     on the documented dependency.
//
// UNPORTED DEPENDENCIES / TODOs (named at the call site):
//   * Trinity$WndItemtypeSelect, CellSelector.Listener, Wand/MissileWeapon
//     instanceof dispatch, WondrousResin, CursedWand and the Trinity armor
//     charge.
#pragma once

#include <cstdint>
#include <optional>

#include "compat/Bundle.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/ClericSpell.h"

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
	// CellSelector.Listener.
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

// Java (:86-174). The selector's real logic is the unported UI/wand flow; the
// port keeps the effect slot and refuses at the documented dependencies.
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
