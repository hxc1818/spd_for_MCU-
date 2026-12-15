// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Dread (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Dread.java (134 lines): a NEGATIVE, announced Buff with a 20-turn
//   DURATION that overrides Terror.
//     * attachTo() detaches any Terror (:46-53); the second instance
//       initializer makes Terror an immunity (:55-57);
//     * act(): a target out of the hero's FOV and at distance >= 6 is
//       destroyed (a Mob also loses half its EXP); otherwise `left` ticks
//       down and the buff expires at 0 (:59-79);
//     * extend()/recover() move `left` by a duration/5 turns (:81-83,
//       :127-132); icon/desc/icon text read it.
//
// PORT NOTES (each site in Dread.cpp repeats its Java lines):
//   * `target instanceof Mob` uses the tree's established asHero() seam:
//     Hero and Mob are the only direct Char subclasses, so a non-Hero Char
//     is a Mob (see GrippingTrap.cpp / WornDartTrap.cpp).
//   * target.sprite.killAndErase() cannot run headless: with the null sprite
//     (the only representable one) it is skipped; a real sprite refuses
//     loudly.
//   * Dungeon.level.mobs.remove(target) is Java's line after destroy();
//     Mob::destroy already removed the mob, so the port repeats it on the
//     Mob path for faithfulness (a no-op) and skips it for a Hero, where
//     Java's HashSet<Mob>.remove(hero) was a no-op too.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Dread : public Buff {
public:
	// Java: public static final float DURATION = 20f; (:37).
	static constexpr float DURATION = 20.0f;

	// Java's two instance initializers (:39-42, :55-57): NEGATIVE +
	// announced, and Terror is an immunity.
	Dread();

	// Java (:46-53).
	bool attachTo(Char& target) override;

	// Java (:59-79).
	bool act() override;

	// Java (:81-83): left += duration.
	void extend(float duration);

	// Java (:88-100). Keys are Java's verbatim: "left" and "object".
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	int32_t icon() override;
	float iconFadePercent() override;
	spd::String iconTextDisplay() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	spd::String desc() override;

	// Java (:127-132).
	void recover();

	// Java: public int object = 0; (:35) -- also exposed through the
	// Buff.h seam below.
	int32_t object = 0;

	int32_t buffObject() const override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

protected:
	// Java: protected int left = (int)DURATION; (:34). Java declares it
	// before DURATION; C++ orders the initializer after the constant it
	// reads, which changes nothing (DURATION is a compile-time constant).
	int32_t left = static_cast<int32_t>(DURATION);
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
