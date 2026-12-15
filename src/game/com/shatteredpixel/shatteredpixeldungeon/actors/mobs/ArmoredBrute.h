// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.ArmoredBrute
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   ArmoredBrute.java (101 lines)
//
// A Brute in plate: all of Brute's behaviour (HP/HT 40, the enrage-on-death
// mechanic, has_raged save key) plus its own rage buff, an armored loot drop
// and one extra point of armor. ArmoredRage is a nested Brute.BruteRage
// subclass and is a Bundlable, so it is registered together with
// ArmoredBrute and the generated save registry drops its stub.
//
// PORTED IN FULL: the instance initializer (:39-45), damageRoll (:47-52),
// drRoll (:54-57), triggerEnrage (:59-68) and createLoot (:70-76) -- except
// for the sprite-only status line and the unported Armor::random inside
// createLoot (see ArmoredBrute.cpp).
//
// SEAMS / LIMITATIONS:
//   * triggerEnrage()'s sprite status lines are unported visuals: skipped
//     while the headless sprite is null, refused loudly if a sprite exists
//     (ShieldedSprite is unported).
//   * createLoot() constructs the armor and calls Armor::random(), which is
//     itself a loud stub in this build (it needs ParchmentScrap and Glyph).
//     The Random.Int(4) draw happens first, in Java's order.
//   * isAlive() is inherited from Brute; see Brute.h for its const note.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Brute.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class ArmoredBrute : public Brute {
public:
	ArmoredBrute();

	const char* javaClassName() const override;

	// Java: @Override public int damageRoll() (:47-52)
	int32_t damageRoll() override;

	// Java: @Override public int drRoll() (:54-57)
	int32_t drRoll() override;

	// Java: @Override public Item createLoot() (:70-76)
	spd::Ref<items::Item> createLoot() override;

	// Java: public static class ArmoredRage extends Brute.BruteRage (:79-100)
	class ArmoredRage : public Brute::BruteRage {
	public:
		// Java: @Override public boolean act() (:81-98)
		bool act() override;

		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;
		const messages::MessageClass* messageClass() const override;
	};

protected:
	// Java: @Override protected void triggerEnrage () (:59-68)
	void triggerEnrage() override;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
