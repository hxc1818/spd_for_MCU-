// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// ArtifactRecharge (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/ArtifactRecharge.java (135 lines): a 30-turn POSITIVE buff that
//   charges every non-cursed ArtifactBuff on the hero by up to one charge per
//   turn (`left` counts down; it expires after 0, matching the wand-recharge
//   display). ignoreHornOfPlenty skips HornOfPlenty's recharge buff.
//
// UNPORTED: Artifact::ArtifactBuff::isCursed()/charge(Hero,float) are not in
// the ported Artifact.h, so the charge loop and chargeArtifacts() refuse
// loudly when an ArtifactBuff is actually attached; with none attached both
// are Java's exact no-op. The countdown and save format are complete.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {

namespace hero {
class Hero;
}  // namespace hero

namespace buffs {

class ArtifactRecharge : public Buff {
public:
	// Java's instance initializer (:36-38): POSITIVE only.
	ArtifactRecharge();

	// Java: public static final float DURATION = 30f; (:34).
	static constexpr float DURATION = 30.0f;

	// Java: public boolean ignoreHornOfPlenty; (:41)
	bool ignoreHornOfPlenty = false;

	// Java: @Override public boolean act() (:43-70).
	bool act() override;

	// Java: public ArtifactRecharge set(float amount) (:72-75) /
	// public ArtifactRecharge extend(float amount) (:77-80).
	ArtifactRecharge& set(float amount);
	ArtifactRecharge& extend(float amount);

	// Java: public float left() (:82-84).
	float left() const;

	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;
	spd::String iconTextDisplay() override;
	spd::String desc() override;

	// Java (:111-126): the "left"/"ignore_horn" save keys.
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: public static void chargeArtifacts(Hero hero, float turns)
	// (:128-134).
	static void chargeArtifacts(hero::Hero& hero, float turns);

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java: private float left; (:40)
	float left_ = 0.0f;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
