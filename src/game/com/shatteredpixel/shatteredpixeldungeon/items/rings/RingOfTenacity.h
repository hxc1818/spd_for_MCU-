// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfTenacity
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/rings/
//   RingOfTenacity.java (86 lines):
//
//   * the instance initializer (:31-34): buffClass = Tenacity.class;
//   * MAX_DMG_FACTOR and all four damage-multiplier overloads (:37-54);
//   * buff() (:56-59) and the nested Tenacity RingBuff (:61);
//   * statsInfo() (:63-78) and upgradeStat1() (:80-84), on the real Messages
//     text layer and its DecimalFormat subset;
//   * the class identity seams and SPD_REGISTER_CLASS for both classes.
//
// ASSETS: icon = ItemSpriteSheet.Icons.RING_TENACITY (:32) is an unported
// asset id; icon keeps Item's default (the Dagger policy, Item.h).
//
// The nested Tenacity is an empty RingBuff in Java. It is registered so the
// save registry resolves its '$' binary name, exactly the spelling a save
// stores.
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

class RingOfTenacity : public Ring {
public:
	const char* javaClassName() const override;

	// Java (:37).
	static constexpr float MAX_DMG_FACTOR = 0.85f;

	// Java (:31-34): the instance initializer.
	RingOfTenacity();
	~RingOfTenacity() override = default;

	// Java (:39-41) / (:43-45): the second overload is Java's Char form.
	static float maxDamageMultiplier(int32_t bonus);
	static float maxDamageMultiplier(actors::Char& target);

	// Java (:47-49) / (:51-54): the more injured the target, the stronger
	// the reduction (HPPercent is the MISSING HP fraction).
	static float effectiveDamageMultiplier(int32_t bonus, float HPPercent);
	static float effectiveDamageMultiplier(actors::Char& target);

	// Java (:56-59).
	spd::Ref<Ring::RingBuff> buff() override;

	// Java (:63-78).
	spd::String statsInfo() override;

	// Java (:80-84).
	spd::String upgradeStat1(int32_t level) override;

	// Java (:61): an empty RingBuff subclass.
	class Tenacity : public Ring::RingBuff {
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
};

}  // namespace rings
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
