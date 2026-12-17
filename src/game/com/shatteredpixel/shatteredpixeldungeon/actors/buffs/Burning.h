// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Burning (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Burning.java (269 lines): a NEGATIVE, announced DOT buff and
//   Hero.Doom implementor.
//     * attachTo() removes Chill first (:89-94);
//     * act() is washed away by water, otherwise damages for a pre-rolled
//       1 .. 3 + scalingDepth/4 hit, removes Chill again, burns the hero's
//       scrolls/food (or a Thief's stolen item), seeds a Fire blob on a
//       flammable cell, then ticks the 8-turn duration down (:96-186);
//     * reignite()/extend() manage the remaining duration and invalidate
//       Char's incoming-DOT cache (:194-224);
//     * totalIncomingDMG() is the pre-rolled next hit plus the average of the
//       remaining turns (:261-268).
//
// Hero.Doom is ported (Hero.h): onDeath() is an override and its body is
// Java's (Badges, Dungeon.fail, GLog).
//
// GUARDED, LOUD (each site in Burning.cpp names its Java lines):
//   * fx(): CharSprite.State.BURNING is unported (CharSprite has no port);
//   * the hero's burnable-item burn: Item::detachAll, GLog, the meat
//     replacement's collect()/Dungeon.level.drop() and Heap.burnFX;
//   * the Thief's stolen-item burn: the ElmoParticle burst and CharSprite;
//   * the vault-level exception: VaultLevel is unported, so no level can be
//     an instance of it today (the check is still written by class name);
//   * reignite()'s Brimstone shield branch: Armor.Glyph's
//     genericProcChanceMultiplier is a loud stub (no concrete glyph is
//     ported), Barrier itself is ported.
//
// The Fire blob seeding itself IS ported: Blob::seed and Actor::add exist,
// and GameScene::addBlobSprite is guarded only when a GameScene is present
// (the headless build has none).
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

class Burning : public Buff, public Buff::DOTbuff, public hero::Hero::Doom {
public:
	// Java: private static final float DURATION = 8f; (:54). Public here like
	// Level's private constants: a compile-time value tests pin, no state.
	static constexpr float DURATION = 8.0f;

	// Java's instance initializer (:66-69): NEGATIVE + announced.
	Burning();

	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	bool attachTo(Char& target) override;

	bool act() override;
	void detach() override;

	// Java: public void reignite(Char) (:194-196) /
	// public void reignite(Char, float) (:198-219).
	void reignite(Char& ch);
	void reignite(Char& ch, float duration);

	// Java: public void extend(float) (:221-224).
	void extend(float duration);

	int32_t icon() override;
	float iconFadePercent() override;
	spd::String iconTextDisplay() override;
	void fx(bool on) override;
	spd::String desc() override;

	// Java: @Override public void onDeath() (:252-259).
	void onDeath() override;

	int32_t totalIncomingDMG() override;
	Buff::DOTbuff* asDOTbuff() override { return this; }

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java (:56-59): private float left; private boolean acted = false;
	// private int burnIncrement = 0; private int nextHit = 0;
	float left = 0.0f;
	bool acted = false;
	int32_t burnIncrement = 0;
	int32_t nextHit = 0;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
