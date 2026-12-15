// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Charm (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Charm.java (86 lines): a NEGATIVE, announced FlavourBuff with a
//   10-turn DURATION and BuffIndicator.HEART.
//     * object (:31) -- the id of the char the charm points at; modelled
//       through Buff::buffObject() as well (the -fno-rtti seam) and saved
//       under "object";
//     * ignoreHeroAllies (:32) -- also saved, under "ignore_allies";
//     * ignoreNextHit (:68, not saved) + recover(src) (:70-85): pain is
//       ignored once, then shortens the charm by 5 turns; while
//       ignoreHeroAllies is set, an allied source that is not the hero is
//       ignored entirely.
//
// SEAM: recover's Java `Object src` is the port's Char::DamageSource token
// (the only Java caller is Char.damage, Char.java:896). The three Java
// questions map one-to-one: `src instanceof Char` is src.character != null,
// `(Char) src` is *src.character, and `src != Dungeon.hero` is the pointer
// comparison against Dungeon::heroChar().
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Charm : public FlavourBuff {
public:
	// Java: public int object = 0; (:31).
	int32_t object = 0;
	// Java: public boolean ignoreHeroAllies = false; (:32) -- saved.
	bool ignoreHeroAllies = false;
	// Java: public boolean ignoreNextHit = false; (:68) -- NOT saved.
	bool ignoreNextHit = false;

	// Java: public static final float DURATION = 10f; (:34).
	static constexpr float DURATION = 10.0f;

	// Java's instance initializer (:36-39): NEGATIVE + announced.
	Charm();

	// Java (:44-56): both fields are written and read unconditionally.
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	int32_t icon() override;
	float iconFadePercent() override;

	// Java (:70-85).
	void recover(const Char::DamageSource& src);

	// Java's public `object` field through the type-erased seam.
	int32_t buffObject() const override;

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
