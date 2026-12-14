// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.KindofMisc
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   KindofMisc.java (200 lines)
// for the shared base of the misc-slot items (Ring today, Artifact later):
//
//   * doEquip()'s slot bookkeeping: the "equip full" re-arrangement decision
//     (:44-66) and the ring slot assignment (:149-152);
//   * isEquipped() (:193-198) against the raw Belongings slots;
//   * doUnequip()'s slot clearing (:172-191).
//
// WHAT IS A LOUD STUB (each names its missing dependencies):
//   * doEquip()'s swap window (:68-133) -- GameScene, WndOptions, the quickslot
//     and the Bag.
//   * doEquip()'s detach(backpack) and everything after it (:154-166) --
//     Bag, Talent.onItemEquipped's item hooks, GLog and equipCursed. The slot
//     assignment before it is real.
//   * the Artifact branches -- Artifact is unported; a run that would touch
//     an artifact slot aborts.
//
// Holy Intuition (:138-144) IS ported: the talent table and points exist; the
// only unported piece is its GLog message, which is skipped with a comment.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/EquipableItem.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

class KindofMisc : public EquipableItem {
public:
	const char* javaClassName() const override;

	KindofMisc();
	~KindofMisc() override = default;

	// Java (:40-170). PARTIAL -- see the header note.
	bool doEquip(actors::hero::Hero* hero) override;

	// Java (:172-191).
	bool doUnequip(actors::hero::Hero* hero, bool collect,
	               bool single) override;

	// Java (:193-198).
	bool isEquipped(actors::hero::Hero* hero) override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
