// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// FireImbue (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/FireImbue.java (130 lines): a 50-turn POSITIVE weapon imbue. Each
//   turn it burns GRASS under its holder to EMBERS and counts down; proc()
//   has a 1-in-2 chance to reignite the enemy with Burning. The holder is
//   immune to Burning and attachTo() strips an existing Burning.
//
// UNPORTED: proc()'s FlameParticle burst needs a CharSprite -- with the
// headless null sprite it is skipped, and a real sprite refuses loudly
// (Burning::fx's rule).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class FireImbue : public Buff {
public:
	// Java's instance initializer (:37-40): POSITIVE + announced.
	FireImbue();

	// Java: public static final float DURATION = 50f; (:42).
	static constexpr float DURATION = 50.0f;

	// Java (:48-67): the "left" save key and its two mutators.
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;
	void set(float duration);
	void extend(float duration);

	// Java: @Override public boolean act() (:69-83).
	bool act() override;

	// Java: public void proc(Char enemy) (:85-90).
	void proc(Char& enemy);

	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;
	spd::String iconTextDisplay() override;
	spd::String desc() override;

	// Java (:121-129): the immunity-clearing attach.
	bool attachTo(Char& target) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

protected:
	// Java: protected float left; (:44)
	float left = 0.0f;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
