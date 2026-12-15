// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Shadows (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Shadows.java (128 lines): a POSITIVE, unannounced Invisibility with
//   its own `left` timer and BuffIndicator.SHADOWS.
//     * attachTo() (:57-75) refuses while a non-aligned mob is adjacent, and
//       otherwise calls Invisibility.attachTo, then Dungeon.observe();
//     * detach() (:77-81) always calls Dungeon.observe();
//     * act() (:83-108) spends a tick, counts `left` down, and detaches when
//       it expires, when the target dies, or when a non-aligned mob becomes
//       adjacent;
//     * prolong() (:110-112) resets `left` to 2;
//     * icon/iconFadePercent/desc (:114-127).
//
// AUDIO: Java plays Sample.INSTANCE.play(Assets.Sounds.MELD) in attachTo. The
// Assets sound ids are unported, so the sample is skipped (not faked), the
// same choice MagesStaff.cpp documents.

#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Shadows : public Invisibility {
public:
	// Java's instance initializer (:39-42): unannounced + POSITIVE, on top of
	// Invisibility's own initializer.
	Shadows();

	// Java (:44-55). The key is Java's verbatim "left".
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java (:57-75).
	bool attachTo(Char& target) override;

	// Java (:77-81).
	void detach() override;

	// Java (:83-108).
	bool act() override;

	// Java (:110-112): left = 2.
	void prolong();

	// Java (:114-117).
	int32_t icon() override;
	// Java (:119-122).
	float iconFadePercent() override;
	// Java (:124-127).
	spd::String desc() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

protected:
	// Java: protected float left; (:35) -- no initializer, so 0.
	float left = 0.0f;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
