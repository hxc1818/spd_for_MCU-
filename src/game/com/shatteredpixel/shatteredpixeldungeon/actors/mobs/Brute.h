// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Brute (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Brute.java (170 lines)
//
// A prison brute that refuses to die: the first time its HP reaches 0 it
// enrages instead, gaining a BruteRage shield (HT/2 + 4). The shield decays
// while the brute sits at 0 HP; when it runs out the brute dies. BruteRage is
// a nested ShieldBuff and is a Bundlable, so it is registered together with
// Brute (and ArmoredBrute's ArmoredRage together with ArmoredBrute) and the
// generated save registry drops their stubs.
//
// PORTED IN FULL: the instance initializer (:42-53), damageRoll (:57-62),
// attackSkill (:64-67), drRoll (:69-72), isAlive (:86-101), triggerEnrage
// (:103-112) and the has_raged save key (:114-126) -- except for the seams
// below.
//
// SEAMS / LIMITATIONS (all forced by frozen or unported dependencies):
//   * die(): Java's `die(Object cause)` tests `cause == Chasm.class` and sets
//     hasRaged. The cause parameter is gone with Char's (Char.h documents the
//     same drop) and the Chasm feature is unported, so the branch cannot be
//     evaluated; Brute.cpp documents why falling through is exact for every
//     death this build can produce.
//   * isAlive(): Java's method is NOT const, but the frozen Char.h declares
//     `virtual bool isAlive() const`. The enrage side effect Java performs
//     there goes through one documented const_cast in Brute.cpp; omitting the
//     override would silently lose the whole "refuses to die" mechanic,
//     because Char::damage dispatches through the virtual const signature.
//   * triggerEnrage()'s sprite status line and SpellSprite are unported
//     visuals: they are skipped while the headless sprite is null and refused
//     loudly if a sprite ever exists (BruteSprite/ShieldedSprite are
//     unported).
//   * AscensionChallenge.statModifier (read by both rage buffs) is unported:
//     it is exactly 1 with no hero, or with a hero that carries no
//     AscensionChallenge buff -- the only representable state. The
//     AscensionBuffBlocker early return is reproduced verbatim; anything that
//     reaches the modifiers map refuses. See Brute::ascensionStatModifier.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ShieldBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class Brute : public Mob {
public:
	Brute();

	const char* javaClassName() const override;

	// Java: protected boolean hasRaged = false; (:55). Protected in Java;
	// public here because the unit test must read it and ArmoredBrute must
	// set it -- the port exposes Java-protected state when a test needs it
	// (compare Guard::chainsUsed).
	bool hasRaged = false;

	// Java: @Override public boolean isAlive() (:86-101). C++ const because
	// the frozen Char.h declares isAlive() const; see the header note.
	bool isAlive() const override;

	// Java: @Override public int damageRoll() (:57-62)
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill(Char target) (:64-67)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int drRoll() (:69-72)
	int32_t drRoll() override;

	// Java: @Override public void die(Object cause) (:74-81). The cause is
	// not representable; see the header note.
	void die() override;

	// Java: @Override public void storeInBundle(Bundle bundle) (:116-120)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle(Bundle bundle) (:122-126)
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Port seam (not in Java): AscensionChallenge.statModifier(Char) shared by
	// both rage buffs. AscensionChallenge is unported; with no hero, or a hero
	// without the AscensionChallenge buff, Java returns exactly 1 (the only
	// representable state). The AscensionBuffBlocker early return is kept;
	// the modifiers-map lookup refuses loudly.
	static float ascensionStatModifier(Char& ch);

	// Port seam (not in Java): Java's
	// `Math.round(base * AscensionChallenge.statModifier(target))`, used by
	// BruteRage (base 4) and ArmoredRage (base 1).
	static int32_t rageAbsorbAmount(Char& target, int32_t base);

	// Java: public static class BruteRage extends ShieldBuff (:128-169)
	class BruteRage : public buffs::ShieldBuff {
	public:
		// Java's instance initializer (:130-132): POSITIVE.
		BruteRage();

		// Java: @Override public boolean act() (:134-151)
		bool act() override;

		// Java: @Override public void detach() (:153-157)
		void detach() override;

		// Java: @Override public int icon() (:159-162)
		int32_t icon() override;

		// Java: @Override public String desc() (:164-167)
		spd::String desc() override;

		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;
		const messages::MessageClass* messageClass() const override;
	};

protected:
	// Java: protected void triggerEnrage() (:103-112). Virtual: ArmoredBrute
	// overrides it and isAlive()'s call must dispatch there.
	virtual void triggerEnrage();

private:
	// Java: private BruteRage rage; (:84). A cache, not a save field: the buff
	// itself round-trips through Char's bundle and is re-found by isAlive().
	spd::Ref<BruteRage> rage;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
