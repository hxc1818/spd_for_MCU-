// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfSharpshooting
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/rings/
//   RingOfSharpshooting.java (96 lines):
//
//   * the instance initializer (:31-34): buffClass = Aim.class;
//   * LVL_FACTOR and both levelDamageBonus() overloads (:37-45);
//   * DUR_FACTOR and both durabilityMultiplier() overloads (:48-56);
//   * buff() (:58-61) and the nested Aim RingBuff (:63);
//   * statsInfo() (:65-83), upgradeStat1() (:85-89) and upgradeStat2()
//     (:91-95), on the real Messages text layer and its DecimalFormat subset;
//   * the class identity seams and SPD_REGISTER_CLASS for both classes.
//
// CROSS-RING READ: statsInfo()'s combined branch asks for the MIGHT buff's
// bonus (RingOfMight.Might.class). The port spells that binary name as a local
// constant instead of RTTI; RingOfMight is hand-ported in this same family.
//
// ASSETS: icon = ItemSpriteSheet.Icons.RING_SHARPSHOOT (:32) is an unported
// asset id; icon keeps Item's default (the Dagger policy, Item.h).
//
// The nested Aim is an empty RingBuff in Java. It is registered so the save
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

class RingOfSharpshooting : public Ring {
public:
	const char* javaClassName() const override;

	// Java (:37).
	static constexpr float LVL_FACTOR = 1.0f;
	// Java (:48).
	static constexpr float DUR_FACTOR = 1.25f;

	// Java (:31-34): the instance initializer.
	RingOfSharpshooting();
	~RingOfSharpshooting() override = default;

	// Java (:39-41) / (:43-45): +1 effective thrown-weapon level per bonus.
	static int32_t levelDamageBonus(int32_t bonus);
	static int32_t levelDamageBonus(actors::Char& target);

	// Java (:50-52) / (:54-56): 25% more durability per bonus.
	static float durabilityMultiplier(int32_t bonus);
	static float durabilityMultiplier(actors::Char& target);

	// Java (:58-61).
	spd::Ref<Ring::RingBuff> buff() override;

	// Java (:65-83).
	spd::String statsInfo() override;

	// Java (:85-89) / (:91-95).
	spd::String upgradeStat1(int32_t level) override;
	spd::String upgradeStat2(int32_t level) override;

	// Java (:63): an empty RingBuff subclass.
	class Aim : public Ring::RingBuff {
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
