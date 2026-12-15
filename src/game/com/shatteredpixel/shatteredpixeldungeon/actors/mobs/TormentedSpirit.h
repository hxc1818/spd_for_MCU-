// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.TormentedSpirit
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   TormentedSpirit.java (86 lines)
//
// The rare wraith variant summoned by Wraith.spawnAt's 1/100 exotic roll: 50%
// more damage and accuracy scaling, plus cleanse(), the reward it leaves when
// a scroll of remove curse is read beside it.
//
// PORTED:
//   * the sprite name (:40-42);
//   * damageRoll() (:45-48) and attackSkill() (:51-54), Math.round included
//     (java_math.h's round is Java's floor(x + 0.5), not C's round);
//   * cleanse()'s structure (:56-84): the prize is generated exactly like
//     Java, uncursed and identified, half the time upgraded, then dropped.
//
// GUARDED / SKIPPED:
//   * Sample.INSTANCE.play and yell() (:57-58) are audio and game-log
//     presentation with no headless sink; they are commented out exactly like
//     Goo.cpp's yell lines.
//   * Weapon::enchant()/Armor::inscribe() (the prize's random enchant) are
//     unported content and refuse loudly.
//   * Dungeon.level.drop(prize, pos).sprite.drop() (:76): Level::drop is a
//     loud stub in this build.
//   * the sprite tail after destroy() (:79-82) is rendering only: skipped
//     while the headless sprite is null, refused if one ever exists.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Wraith.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class TormentedSpirit : public Wraith {
public:
	TormentedSpirit();

	const char* javaClassName() const override;

	// 50% more damage scaling than regular wraiths.
	// Java: @Override public int damageRoll() (:45-48)
	int32_t damageRoll() override;

	// 50% more accuracy (and by extension evasion) scaling than regular
	// wraiths. Java: @Override public int attackSkill( Char target ) (:51-54)
	int32_t attackSkill(Char* target) override;

	// Java: public void cleanse() (:56-84)
	void cleanse();
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
