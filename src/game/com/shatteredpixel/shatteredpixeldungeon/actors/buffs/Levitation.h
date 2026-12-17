// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Levitation (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Levitation.java (96 lines): a POSITIVE FlavourBuff with a 20-turn
//   DURATION that sets Char::flying for its lifetime.
//
// attachTo (:42-51) sets flying and detaches every Roots; detach (:53-61)
// clears flying, detaches, and then presses the target's cell through
// Dungeon::level->occupyCell(). Java gates the press on the current scene
// being a GameScene (a UI-layer check); the headless port applies it whenever
// the target is alive and grounded, the gameplay condition this port pins.
//
// IMMUNITIES: v4.0.3's Levitation.java overrides neither immunities() nor
// resistances() (checked against the reference source and its git history), so
// the port keeps Buff's inherited (empty) sets -- nothing is added or removed.
//
// SAVE: Levitation has no fields of its own, so storeInBundle/
// restoreFromBundle stay Buff's (Actor's time/id plus the mnemonic flag); the
// port adds no keys.
//
// NOT PORTED:
//   * fx(boolean) (:92-95) -- CharSprite is unported. A null sprite is a
//     no-op (Java only reaches fx with a sprite), a real one refuses loudly.
//   * tintIcon(Image) (:82-84) IS ported: noosa::Image exists.
//
// detachesWithinDelay(float) (:64-74) is ported: the TimeBubble/timeFreeze
// buffs are queried by their exact binary names (-fno-rtti) on the target.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Levitation : public FlavourBuff {
public:
	// Java: public static final float DURATION = 20f; (:40).
	static constexpr float DURATION = 20.0f;

	// Java's instance initializer (:36-39): POSITIVE only.
	Levitation();

	bool attachTo(Char& target) override;
	void detach() override;

	// Java (:64-74): true when this levitation runs out within `delay` turns
	// of game time (a TimeBubble or timeFreeze on the target suspends it).
	bool detachesWithinDelay(float delay);

	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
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
