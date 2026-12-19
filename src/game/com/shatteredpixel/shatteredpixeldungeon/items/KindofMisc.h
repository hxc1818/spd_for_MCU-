// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.KindofMisc
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   KindofMisc.java (200 lines)
// for the shared base of the misc-slot items (Ring today, Artifact later):
//
//   * doEquip()'s slot bookkeeping: the "equip full" re-arrangement decision
//     (:44-66), the artifact and ring slot assignment (:146-152) and the
//     equipping tail (:154-166: detach(backpack), Talent.onItemEquipped,
//     activate, cursedKnown/equipCursed/GLog, spendAndNext);
//   * Holy Intuition (:138-144), including its GLog message;
//   * isEquipped() (:193-198) through Belongings' lost-inventory filtered
//     accessors;
//   * doUnequip()'s slot clearing (:172-191), artifact slot included.
//
// WHAT IS A LOUD STUB (each names its missing dependencies):
//   * doEquip()'s swap window (:68-133) -- the WndOptions three-slot window
//     with its ItemSprite icon and quickslot bookkeeping.
//
// NOTE: Java's Artifact overrides doEquip() (:66-96) with a cannot-wear-two
// check, a VaultLevel gate and an identify() after super.doEquip. The port's
// Artifact does not override it yet (Artifact.h documents this), so artifact
// equipping goes through this KindofMisc body.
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
