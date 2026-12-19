// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.KindofMisc
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   KindofMisc.java (200 lines)
// for the shared base of the misc-slot items (Ring and Artifact):
//
//   * doEquip()'s slot bookkeeping: the "equip full" re-arrangement decision
//     (:44-66), the three-slot swap window (:68-133, see SwapWindow below),
//     the artifact and ring slot assignment (:146-152) and the equipping tail
//     (:154-166: detach(backpack), Talent.onItemEquipped, activate,
//     cursedKnown/equipCursed/GLog, spendAndNext);
//   * Holy Intuition (:138-144), including its GLog message;
//   * isEquipped() (:193-198) through Belongings' lost-inventory filtered
//     accessors;
//   * doUnequip()'s slot clearing (:172-191), artifact slot included.
//
// NOTE: Java's Artifact overrides doEquip() (:66-96) with a cannot-wear-two
// check, a VaultLevel gate and an identify() after super.doEquip. That override
// is now ported too (Artifact.h/Artifact.cpp), so artifact equipping runs it
// before reaching this body.
//
// THE SWAP WINDOW (:68-133): Java builds an anonymous WndOptions subclass whose
// onSelect() unequips the chosen misc item, re-arranges the misc slot when a
// ring/artifact is involved, re-equips the incoming item and repairs the
// quickslot. C++ cannot instantiate an anonymous class, and the headless tests
// have no UI event loop to click its buttons, so it is the named nested
// SwapWindow below; onSelect()/enabled() are public so a test can drive them
// exactly as the buttons would.
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/EquipableItem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"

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

	// Java (:40-170).
	bool doEquip(actors::hero::Hero* hero) override;

	// Java (:172-191).
	bool doUnequip(actors::hero::Hero* hero, bool collect,
	               bool single) override;

	// Java (:193-198).
	bool isEquipped(actors::hero::Hero* hero) override;

	// Java (:68-133): the anonymous three-slot swap window, named.
	class SwapWindow;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

// Java (:68-133). Options 0/1/2 are the artifact, misc and ring slots.
// `item` is Java's enclosing KindofMisc instance (the item being equipped);
// `miscs` is the captured three-slot array; `hero` is the captured Hero.
// PORT NOTE: Java computes the enabled[] array in doEquip() (:75-85) before
// constructing the anonymous window; the port computes it in the constructor
// (same values, same forced-swap rules) so a headless test can reach it.
// The base WndOptions constructor lays the body out before this class is
// complete, so the constructor re-runs layoutBody() afterwards (WndOptions.h's
// PORT-ONLY LIFECYCLE note).
class KindofMisc::SwapWindow : public windows::WndOptions {
public:
	SwapWindow(const spd::Ref<KindofMisc>& item,
	           actors::hero::Hero* hero,
	           const std::array<spd::Ref<KindofMisc>, 3>& miscs);

	// Java's anonymous-class overrides. Public here only so the headless test
	// can invoke them; Java kept them protected.
	void onSelect(int index) override;
	bool enabled(int index) override;

private:
	spd::Ref<KindofMisc> item_;
	actors::hero::Hero* hero_;
	std::array<spd::Ref<KindofMisc>, 3> miscs_;
	std::array<bool, 3> enabled_;
	std::string message_;
	std::vector<std::string> options_;
};

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
