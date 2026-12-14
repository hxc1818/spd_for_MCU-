// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Roots (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Roots.java (62 lines): a NEGATIVE, announced FlavourBuff with a
//   5-turn DURATION that sets Char::rooted for its lifetime. A flying target
//   cannot be rooted (:37-44); detaching always clears the flag (:47-50) --
//   Java's unconditional write, kept verbatim even when another Roots
//   instance is still attached.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Roots : public FlavourBuff {
public:
	// Java: public static final float DURATION = 5f; (:29).
	static constexpr float DURATION = 5.0f;

	// Java's instance initializer (:31-34): NEGATIVE + announced.
	Roots();

	bool attachTo(Char& target) override;
	void detach() override;

	int32_t icon() override;
	float iconFadePercent() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
