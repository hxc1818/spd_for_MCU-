// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GoldenMimic
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   GoldenMimic.java (109 lines)
//
// A Mimic disguised as a locked chest whose prizes are guaranteed uncursed
// and half the time upgraded. It scales its level by 1.33 and announces its
// reveal with a STAR burst.
//
// PORTED (logic identical):
//   * the instance initializer's sprite (:46-48);
//   * name()/description()'s NEUTRAL chest text and the hidden hint
//     (:50-70), through the port's MessageClass chain;
//   * setLevel()'s Math.round(level*1.33f) (:84-87);
//   * generatePrize()'s uncursing/upgrading loop (:89-108): the -fno-rtti
//     instanceof checks use the exact dotted Java names, and the blind
//     casts after them are Java's own (Weapon)/(Armor) casts;
//   * stopHiding()'s state change (:72-82), with the sprite/announcement
//     presentation guarded exactly like Mimic::stopHiding().
//
// GUARDED (unported dependencies, each site in the .cpp names its Java
// lines): MimicTooth.stealthyMimics() (no hero -> Java's false; with a hero
// the trinket is unported and refuses), CharSprite.idle(), GLog, CellEmitter/
// Speck, Sample and the Hero sprite.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mimic.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class GoldenMimic : public Mimic {
public:
	GoldenMimic();

	const char* javaClassName() const override;

	// Java: @Override public String name() (:50-57)
	spd::String name() override;

	// Java: @Override public String description() (:59-70)
	spd::String description() override;

	// Java: public void stopHiding() (:72-82)
	void stopHiding() override;

	// Java: @Override public void setLevel(int level) (:84-87). The
	// parameter is renamed lvl so it cannot shadow the `level` field.
	void setLevel(int32_t lvl) override;

protected:
	// Java: @Override protected void generatePrize(boolean useDecks)
	// (:89-108)
	void generatePrize(bool useDecks) override;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
