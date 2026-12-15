// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Light (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Light.java (77 lines): a POSITIVE FlavourBuff with a 250-turn
//   DURATION and a minimum view DISTANCE of 6.
//
// attachTo (:38-49) raises target.viewDistance to
// max(Dungeon.level.viewDistance, DISTANCE) and re-runs Dungeon.observe();
// detach (:51-56) restores the level's view distance first, observes, and only
// then detaches -- Java's exact order. Dungeon::observe() is a loud stub in
// this build, so tests install Dungeon's ObserveHook seam to exercise the
// view-distance writes (Dungeon.h).
//
// SAVE: Light has no fields of its own, so storeInBundle/restoreFromBundle
//   stay Buff's (Actor's time/id plus the mnemonic flag); the port adds no
//   keys.
//
// NOT PORTED: fx(boolean) (:72-76) -- CharSprite is unported. A null sprite
//   is a no-op (Java only reaches fx with a sprite), a real one refuses
//   loudly, the same policy as Invisibility.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Light : public FlavourBuff {
public:
	// Java: public static final float DURATION = 250f; (:35)
	//       public static final int DISTANCE = 6; (:36).
	static constexpr float DURATION = 250.0f;
	static constexpr int32_t DISTANCE = 6;

	// Java's instance initializer (:31-34): POSITIVE only.
	Light();

	bool attachTo(Char& target) override;
	void detach() override;

	// Java: public void weaken( int amount ) (:58-60) -- spend(-amount).
	void weaken(int32_t amount);

	int32_t icon() override;
	float iconFadePercent() override;
	void fx(bool on) override;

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
