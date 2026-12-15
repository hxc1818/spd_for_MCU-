// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalWisp
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   CrystalWisp.java (163 lines)
//
// A flying, inorganic crystal wisp: it can walk over MINE_CRYSTAL tiles
// (modifyPassable), and when its enemy is in a straight magic-bolt line it
// zaps instead of meleeing (a magic attack that ignores adjacency).
//
// PORTED:
//   * the instance initializer (:39-51): HP 30, defenseSkill 16, EXP 7,
//     maxLvl -2, flying, INORGANIC;
//   * the constructor's Random.Int(3) sprite-variant selection (:53-66), as
//     the dotted sprite names;
//   * modifyPassable (:68-74), damageRoll (:76-79), attackSkill (:81-84),
//     drRoll (:86-89), canAttack (:91-95), die() (:116-120), zap()
//     (:125-143) and onZapComplete() (:145-148);
//   * the "sprite" save key (:150-162).
//
// SEAMS / LIMITATIONS:
//   * doAttack(Char) is a C++ SHADOW, not an override: frozen Mob.h declares
//     doAttack() non-virtual, so a Mob-typed call binds Mob::doAttack. Direct
//     calls on a CrystalWisp dispatch here (same divergence as Mob::fixTime).
//   * CharSprite (visible/zap/showStatus) is unported: with the headless null
//     sprite Java takes the non-visual branch, which is ported; a non-null
//     sprite refuses loudly.
//   * Badges.validateDeathFromEnemyMagic(), Dungeon.fail() and GLog in zap()'s
//     hero-kill tail are unported and refuse where Java touches them.
//   * The "sprite" key is written as Java's Class toString ("class
//     <name>") but restoring it is a no-op here: a sprite class only selects
//     a visual, and the sprite package is unported. The key is still stored
//     faithfully so a Java save round-trips.
//   * LightBeam is Java's empty static marker class for magic-damage
//     resistances; it is ported as an empty nested class (not a Bundlable, so
//     it has no registry entry).
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class CrystalWisp : public Mob {
public:
	CrystalWisp();

	const char* javaClassName() const override;

	// Java: @Override public boolean[] modifyPassable(boolean[] passable)
	// (:68-74)
	spd::game::com::watabou::utils::BoolArray& modifyPassable(
		spd::game::com::watabou::utils::BoolArray& passable) override;

	// Java: @Override public int damageRoll() (:76-79)
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill( Char target ) (:81-84)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int drRoll() (:86-89)
	int32_t drRoll() override;

	// Java: @Override protected boolean canAttack( Char enemy ) (:91-95)
	bool canAttack(Char* enemy) override;

	// Java: protected boolean doAttack(Char enemy) (:97-114). C++ SHADOW of
	// the non-virtual Mob::doAttack; see the header note. Public here because
	// the unit test drives it (Java's is protected).
	bool doAttack(Char* enemy);

	// Java: @Override public void die(Object cause) (:116-120). The cause is
	// gone with Char's parameterless die() (Char.h).
	void die() override;

	// Java: public void onZapComplete() (:145-148)
	void onZapComplete();

	// Java: @Override public void storeInBundle(Bundle bundle) (:152-156)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle(Bundle bundle)
	// (:158-162)
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: public static class LightBeam {} (:122-123). The -fno-rtti stand-in
	// for the class literal is the JVM name
	// "...CrystalWisp$LightBeam"; it is not a Bundlable.
	class LightBeam {};

private:
	// Java: private void zap() (:125-143)
	void zap();
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
