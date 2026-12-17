// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Poison (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Poison.java (130 lines): a NEGATIVE, announced DOT buff.
//     * act() damages for (left-1)/3 + 1 and burns one turn of duration
//       (:88-107);
//     * set/extend/delay manage the remaining duration (:56-75);
//     * attachTo keeps Java's quirk: with a null sprite it returns false even
//       though the buff has already attached (the particle burst is the only
//       thing in the true branch);
//     * detach() and every act() invalidate Char's incoming-DOT cache;
//     * totalIncomingDMG() sums the per-turn damage over the remaining turns
//       (:116-123).
//
// The Hero.Doom hook is ported (Hero.h): onDeath() is an override with
// Java's body. tintIcon(Image&) is ported (noosa Image/Visual exist); fx()
// is Java's no-op default here.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Poison : public Buff, public Buff::DOTbuff, public hero::Hero::Doom {
public:
	Poison();

	void set(float duration);
	void extend(float duration);
	void delay(float turns);

	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	spd::String iconTextDisplay() override;
	spd::String desc() override;

	bool attachTo(Char& target) override;
	void detach() override;
	bool act() override;

	int32_t totalIncomingDMG() override;
	Buff::DOTbuff* asDOTbuff() override { return this; }

	// Java: @Override public void onDeath() (:125-130).
	void onDeath() override;

	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

protected:
	// Java: protected float left; (:38)
	float left = 0.0f;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
