// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfMight
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/rings/
//   RingOfMight.java (142 lines):
//
//   * the instance initializer (:33-36): buffClass = Might.class;
//   * STR_FACTOR and both strengthBonus() overloads (:39-48);
//   * HT_FACTOR and both HTMultiplier() overloads (:51-59);
//   * buff() (:61-64) and the nested Might RingBuff (:66);
//   * statsInfo() (:68-86), upgradeStat1() (:88-92) and upgradeStat2()
//     (:94-98), on the real Messages text layer and its DecimalFormat subset;
//   * the max-HP bookkeeping (:100-140): doEquip()/doUnequip() call
//     Hero::updateHT after the slot change, upgrade()/level() refresh the
//     attached buff's target;
//   * the class identity seams and SPD_REGISTER_CLASS for both classes.
//
// ASSETS: icon = ItemSpriteSheet.Icons.RING_MIGHT (:34) is an unported asset
// id; icon keeps Item's default (the Dagger policy, Item.h).
//
// The nested Might is an empty RingBuff in Java. It is registered so the save
// registry resolves its '$' binary name, exactly the spelling a save stores.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace rings {

class RingOfMight : public Ring {
public:
	const char* javaClassName() const override;

	// Java (:39) / (:51).
	static constexpr float STR_FACTOR = 1.0f;
	static constexpr float HT_FACTOR = 1.05f;

	// Java (:33-36): the instance initializer.
	RingOfMight();
	~RingOfMight() override = default;

	// Java (:41-43) / (:46-48): +1 STR per bonus. The Char overload uses
	// getBonus (NOT getBuffedBonus): strength ignores temporary levels.
	static int32_t strengthBonus(int32_t bonus);
	static int32_t strengthBonus(actors::Char& target);

	// Java (:53-55) / (:57-59): 5% more max HP per buffed level.
	static float HTMultiplier(int32_t bonus);
	static float HTMultiplier(actors::Char& target);

	// Java (:61-64).
	spd::Ref<Ring::RingBuff> buff() override;

	// Java (:68-86).
	spd::String statsInfo() override;

	// Java (:88-92) / (:94-98).
	spd::String upgradeStat1(int32_t level) override;
	spd::String upgradeStat2(int32_t level) override;

	// Java (:102-110) / (:112-120).
	bool doEquip(actors::hero::Hero* hero) override;
	bool doUnequip(actors::hero::Hero* hero, bool collect,
	               bool single) override;

	// Java (:122-127) / (:129-134).
	Item& upgrade() override;
	Item& level(int32_t value) override;
	// C++ hides the base overload of the same name; Java keeps both.
	using Ring::level;

	// Java (:66): an empty RingBuff subclass.
	class Might : public Ring::RingBuff {
	public:
		const char* javaClassName() const override;
		static const messages::MessageClass* staticMessageClass();
		const messages::MessageClass* messageClass() const override;
		bool isInstanceOf(const char* javaClassName) const override;
	};

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

private:
	// Java (:136-140): if the attached buff's target is a Hero, refresh HT.
	void updateTargetHT();
};

}  // namespace rings
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
