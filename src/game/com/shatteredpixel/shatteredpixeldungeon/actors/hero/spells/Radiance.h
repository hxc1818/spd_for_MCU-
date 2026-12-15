// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. Radiance (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   spells/Radiance.java (90 lines)
//
// PORTED:
//   * INSTANCE (:41), icon() (:43-46), chargeUse() = 2 (:48-51), canCast()'s
//     Priest gate (:53-56);
//   * onCast() (:58-89): the blind mob sweep over a copy of Dungeon.level.mobs
//     -- Illuminated damage when already lit, otherwise Illuminated +
//     WasIlluminatedTracker -- the Paralysis on still-active mobs, the Light
//     prolongation when the level is dark, and the hero's spend/busy plus
//     onSpellCast().
//
// REPRESENTATION DECISIONS:
//   * HeroIcon is UI-only; icon() returns the Java id 50 with a comment.
//   * The mob array copy Java's toArray(new Mob[0]) makes (so a dying mob may
//     mutate Dungeon.level.mobs during the walk) is reproduced by copying the
//     HashSet into a vector first.
//   * ch.damage(..., GuidingLight.INSTANCE) becomes the DamageSource carrying
//     GuidingLight's dotted class name: the port's token has no ClericSpell
//     instance slot (Char.h). Mob::damage's ClericSpell branch matches it by
//     name.
//
// UNPORTED DEPENDENCIES / TODOs (named at the call site):
//   * GameScene.flash and Sample/Assets audio, hero.sprite.operate().
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/ClericSpell.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace spells {

// Java: public class Radiance extends ClericSpell (:39).
class Radiance : public ClericSpell {
public:
	// Java: public static final Radiance INSTANCE = new Radiance(); (:41).
	static Radiance& INSTANCE;

	Radiance() = default;
	~Radiance() override = default;

	// Java (:43-46).
	int32_t icon() override;

	// Java (:48-51).
	float chargeUse(Hero& hero) override;

	// Java (:53-56).
	bool canCast(Hero& hero) override;

	// Java (:58-89).
	void onCast(items::artifacts::HolyTome& tome, Hero& hero) override;

	const messages::MessageClass* messageClass() const override;
};

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
