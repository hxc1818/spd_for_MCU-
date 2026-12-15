// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. HolyIntuition (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   spells/HolyIntuition.java (86 lines)
//
// PORTED:
//   * INSTANCE, icon() (:42-45);
//   * usableOnItem() (:47-50): the EquipableItem/Wand test as the -fno-rtti
//     isInstanceOf chain, the unidentified and curse-unknown gates;
//   * chargeUse() = 4 - points (:52-55), canCast()'s talent gate (:57-60);
//   * onItemSelected() (:62-84): mark cursedKnown, then spend/busy and
//     onSpellCast().
//
// REPRESENTATION DECISIONS:
//   * HeroIcon is UI-only; icon() returns the Java id 43 with a comment.
//
// UNPORTED DEPENDENCIES / TODOs (named at the call site):
//   * GLog text, hero.sprite.operate(), the Identification VFX and Sample
//     audio.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/InventoryClericSpell.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace spells {

// Java: public class HolyIntuition extends InventoryClericSpell (:38).
class HolyIntuition : public InventoryClericSpell {
public:
	// Java: public static final HolyIntuition INSTANCE (:40).
	static HolyIntuition& INSTANCE;

	HolyIntuition() = default;
	~HolyIntuition() override = default;

	// Java (:42-45).
	int32_t icon() override;

	// Java (:52-55).
	float chargeUse(Hero& hero) override;

	// Java (:57-60).
	bool canCast(Hero& hero) override;

	const messages::MessageClass* messageClass() const override;

protected:
	// Java (:47-50).
	bool usableOnItem(items::Item& item) override;

	// Java (:62-84).
	void onItemSelected(items::artifacts::HolyTome& tome, Hero& hero,
	                    items::Item* item) override;
};

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
