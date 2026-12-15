// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// MagicImmune (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/MagicImmune.java (85 lines): a POSITIVE, announced FlavourBuff
//   that shrugs off magic for DURATION = 20f turns.
//     * the initializers (:34-37 POSITIVE + announced, :39-42 the
//       AntiMagic.RESISTS immunity set);
//     * attachTo() (:44-62) detaches every buff whose class is in that set,
//       then refreshes a Hero's HT;
//     * detach() (:64-69) refreshes a Hero's HT again;
//     * icon is BuffIndicator.COMBO, tinted green (:72-84).
//
// AntiMagic is unported; as in BlobImmunity, only the RESISTS members that
// have a C++ class in this tree are listed, and MagicImmune.cpp documents
// the rest.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class MagicImmune : public FlavourBuff {
public:
	// Java: public static final float DURATION = 20f; (:32).
	static constexpr float DURATION = 20.0f;

	// Java's instance initializers (:34-42).
	MagicImmune();

	// Java (:44-62).
	bool attachTo(Char& target) override;

	// Java (:64-69).
	void detach() override;

	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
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
