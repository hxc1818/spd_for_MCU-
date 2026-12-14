// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Invisibility (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Invisibility.java (122 lines): a POSITIVE, announced FlavourBuff
//   with a 20-turn DURATION that increments Char::invisible on attach and
//   decrements it on detach. Shadows extends it.
//
// The two hero branches of attachTo (Assassin -> Preparation, Protective
// Shadows talent -> its tracker) and the static dispel(Char)'s calls into
// CloakOfShadows/TimekeepersHourglass/Swiftthistle/RoundShield are loud
// refusals naming the unported class: no half-attached state is produced.
// Preparation itself is only ever detach()ed through Buff*, which is exact.
//
// NOT PORTED: fx(boolean) -- CharSprite.State.INVISIBLE; refuses loudly.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Invisibility : public FlavourBuff {
public:
	// Java: public static final float DURATION = 20f; (:38).
	static constexpr float DURATION = 20.0f;

	// Java's instance initializer (:40-43): POSITIVE + announced.
	Invisibility();

	bool attachTo(Char& target) override;
	void detach() override;

	int32_t icon() override;
	float iconFadePercent() override;
	void fx(bool on) override;

	// Java (:84-88) and (:90-121): cancel every form of invisibility on the
	// hero / on a char.
	static void dispel();
	static void dispel(Char& ch);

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
