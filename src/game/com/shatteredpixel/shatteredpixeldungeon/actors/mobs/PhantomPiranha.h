// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.PhantomPiranha
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   PhantomPiranha.java (129 lines)
//
// The rare piranha variant: when it takes a hit from range it teleports to a
// water cell (preferring a free neighbour of the attacker, else anywhere out of
// the hero's field of view), and on dry land it tries to teleport away instead
// of dying. Corruption-possessed phantoms do not flee.
//
// PORTED IN FULL (logic identical):
//   * the instance initializer (:43-48): PhantomPiranhaSprite and PhantomMeat
//     loot at 1f (PhantomMeat IS ported, see generated_food.generated.h);
//   * damage()'s halving and relocation (:50-85): a Char source is used
//     directly, Wand/ClericSpell sources resolve to the hero, non-adjacent
//     hits are halved, a free water neighbour of the source is preferred
//     (dropping any PinCushion first), otherwise teleportAway();
//   * defenseProc() (:87-90) -- Java's override is a pure super call;
//   * dieOnLand() (:92-97) -- teleport away, else the inherited death;
//   * teleportAway() (:99-128) -- out-of-FOV water cells first, then in-FOV
//     ones.
//
// SEAMS:
//   * ScrollOfTeleportation is unported. Its only gameplay line is
//     `ch.move(pos, false)` (Char.move calls Level.occupyCell); the rest is
//     sprite/camera/audio. The headless subset is reproduced here and a
//     non-null sprite refuses loudly (the Golem.cpp pattern).
//   * GLog.i(Messages.get(this, "teleport_away")) (:118) is text-only UI and
//     GLog is unported; it is skipped, not faked.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Piranha.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class PhantomPiranha : public Piranha {
public:
	PhantomPiranha();

	const char* javaClassName() const override;

	// Java: @Override public void damage(int dmg, Object src) (:50-85)
	void damage(int32_t dmg, const Char::DamageSource& src) override;

	// Java: @Override public int defenseProc(Char enemy, int damage)
	// (:87-90) -- a pure super call, kept for the same shape.
	int32_t defenseProc(Char* enemy, int32_t damage) override;

	// Java: @Override public void dieOnLand() (:92-97)
	void dieOnLand() override;

private:
	// Java: private boolean teleportAway() (:99-128)
	bool teleportAway();
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
