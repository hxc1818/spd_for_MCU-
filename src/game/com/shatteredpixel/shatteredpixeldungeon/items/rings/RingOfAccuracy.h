// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfAccuracy
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/rings/
//   RingOfAccuracy.java (76 lines):
//
//   * the instance initializer (:31-34): buffClass = Accuracy.class;
//   * ACC_FACTOR and both accuracyMultiplier() overloads (:37-45);
//   * buff() (:47-50) and the nested Accuracy RingBuff (:52);
//   * statsInfo() (:54-69) and upgradeStat1() (:71-75), on the real Messages
//     text layer and its DecimalFormat subset;
//   * the class identity seams and SPD_REGISTER_CLASS for both classes.
//
// ASSETS: icon = ItemSpriteSheet.Icons.RING_ACCURACY (:32) is an unported asset id;
// icon keeps Item's default (the Dagger policy, Item.h).
//
// The nested Accuracy is an empty RingBuff in Java. It is registered so the save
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

class RingOfAccuracy : public Ring {
public:
	const char* javaClassName() const override;

	// Java (:37).
	static constexpr float ACC_FACTOR = 1.3f;

	// Java (:31-34): the instance initializer.
	RingOfAccuracy();
	~RingOfAccuracy() override = default;

	// Java (:39-41) / (:43-45). The second overload is Java's Char form.
	static float accuracyMultiplier(int32_t bonus);
	static float accuracyMultiplier(actors::Char& target);

	// Java (:47-50).
	spd::Ref<Ring::RingBuff> buff() override;

	// Java (:54-69).
	spd::String statsInfo() override;

	// Java (:71-75).
	spd::String upgradeStat1(int32_t level) override;

	// Java (:52): an empty RingBuff subclass.
	class Accuracy : public Ring::RingBuff {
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
