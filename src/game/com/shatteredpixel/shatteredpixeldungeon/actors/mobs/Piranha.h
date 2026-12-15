// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Piranha (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Piranha.java (214 lines)
//
// A water-bound mob: it can only live and move on water, dies as soon as it is
// on dry land (or lifted off the water by Levitation), hits hard and evades
// well, and is immune to most harmful blobs plus Burning.
//
// PORTED IN FULL (logic identical):
//   * the instance initializer (:44-60): spriteClass, baseSpeed 2, EXP 0,
//     MysteryMeat loot at 1f, and the private Sleeping/Wandering/Hunting
//     states with state = SLEEPING;
//   * the constructor's depth scaling (:62-67): HP = HT = 10 + depth*5,
//     defenseSkill = 10 + depth*2;
//   * act()'s dry-land / flying death (:69-81) -- the Levitation Speck burst is
//     sprite-side and refuses only when a sprite exists;
//   * damageRoll/attackSkill/drRoll (:83-96);
//   * surprisedBy's field-of-view lazy refresh (:98-108);
//   * dieOnLand/die/spawningWeight/reset (:110-130): the Statistics counter is
//     real; Badges.validatePiranhasKilled is an achievement hook with no game
//     state and Badges is unported, so it is skipped, not faked (the
//     Armor.cpp rule);
//   * getCloser/getFurther over the water-and-passable map (:132-157);
//   * the BlobImmunity initializer (:159-166), minus Electricity and Freezing,
//     plus Burning;
//   * the Sleeping/Wandering/Hunting water-path gates (:168-204);
//   * random() (:206-213) -- RatSkull is unported, and without the trinket
//     equipped Java's exoticChanceMultiplier() is exactly 1f, the only state
//     this port can represent (the Elemental::random precedent).
//
// Loot: Java assigns `loot = MysteryMeat.class`. MysteryMeat is not ported in
// this build, so the Class slot keeps the dotted Java name (the GreatCrab/Eye
// convention) and Mob::createLoot() refuses at the registry's unported stub.
//
// C++ SHADOWS, NOT OVERRIDES: Mob::getCloser(int) and Mob::getFurther(int) are
// non-virtual in the frozen Mob.h, so calls made through a Mob-typed expression
// (the AI states) skip the water-only step where Java's virtual dispatch would
// run it. Direct calls on a Piranha (and tests) dispatch here -- the
// Goo/GreatCrab/RotLasher convention.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class Piranha : public Mob {
public:
	Piranha();

	const char* javaClassName() const override;

	// Java: @Override protected boolean act() (:69-81)
	bool act() override;

	// Java: @Override public int damageRoll() (:83-86)
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill( Char target ) (:88-91)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int drRoll() (:93-96)
	int32_t drRoll() override;

	// Java: @Override public boolean surprisedBy(Char enemy, boolean
	// attacking) (:98-108)
	// Keep Mob's one-argument overload visible: C++ hides base overloads,
	// Java does not.
	using Mob::surprisedBy;
	bool surprisedBy(Char* enemy, bool attacking) override;

	// Java: public void dieOnLand() (:110-112). Virtual in C++ because
	// PhantomPiranha overrides it and Piranha::act() must dispatch there
	// (Java's every-method-is-virtual).
	virtual void dieOnLand();

	// Java: @Override public void die( Object cause ) (:114-120). The cause
	// parameter is gone with Char's (Char.h).
	void die() override;

	// Java: @Override public float spawningWeight() (:122-125)
	float spawningWeight() override;

	// Java: @Override public boolean reset() (:127-130)
	bool reset() override;

	// Java: @Override protected boolean getCloser( int target ) (:132-146)
	// C++ SHADOW of the non-virtual Mob::getCloser (see the header note).
	bool getCloser(int target);

	// Java: @Override protected boolean getFurther( int target ) (:148-157)
	// C++ SHADOW of the non-virtual Mob::getFurther.
	bool getFurther(int target);

	// Java: public static Piranha random() (:206-213)
	static spd::Ref<Piranha> random();

	// Java: private class Sleeping extends Mob.Sleeping (:169-179)
	class Sleeping : public Mob::Sleeping {
	public:
		explicit Sleeping(Piranha& p) : Mob::Sleeping(p), piranha_(p) {}
		bool act(bool enemyInFOV, bool justAlerted) override;

	private:
		Piranha& piranha_;
	};

	// Java: private class Wandering extends Mob.Wandering (:181-191)
	class Wandering : public Mob::Wandering {
	public:
		explicit Wandering(Piranha& p) : Mob::Wandering(p), piranha_(p) {}
		bool act(bool enemyInFOV, bool justAlerted) override;

	private:
		Piranha& piranha_;
	};

	// Java: private class Hunting extends Mob.Hunting (:193-204)
	class Hunting : public Mob::Hunting {
	public:
		explicit Hunting(Piranha& p) : Mob::Hunting(p), piranha_(p) {}
		bool act(bool enemyInFOV, bool justAlerted) override;

	private:
		Piranha& piranha_;
	};
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
