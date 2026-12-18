// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Viscosity
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/armor/
//   glyphs/Viscosity.java (177 lines): the damage-deferral glyph.
//
//   * proc() (:45-55): attaches ViscosityTracker to the defender and copies
//     the armor's buffed level into it; returns damage unchanged (the
//     tracker defers the damage later, in Char.attack).
//   * ViscosityTracker (:59-104): a one-shot buff at Actor.VFX_PRIO whose
//     deferDamage(dmg) stores part of an incoming hit in DeferedDamage and
//     returns the rest. `level` is a Java-private field the enclosing glyph
//     writes and the tracker reads -- public here (C++ gives the enclosing
//     class no access to a nested class's privates; Java does). The
//     Talent.WarriorFoodImmunity early-out is unported and refuses when that
//     buff is attached; the generic proc multiplier is the ported
//     Armor::Glyph::genericProcChanceMultiplier.
//   * DeferedDamage (:106-176): the DOT buff. extend() adds to the pool and
//     schedules the first tick, act() deals max(1, 10% of the pool) per turn
//     and detaches at zero, the "damage" save key is Java's. `damage` is
//     Java-protected; public here for the same nesting reason plus the tests.
//
// NOT PORTED: the PURPLE ItemSprite.GLowing (the C++ Glyph surface has no
// glowing()), the CharSprite.showStatus warning text, and the hero-death tail
// (Badges, Dungeon.fail, GLog) -- it refuses loudly when it would run.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace armor {
namespace glyphs {

class Viscosity : public Armor::Glyph {
public:
	// Java (:45-55).
	int proc(Armor& armor, actors::Char& attacker, actors::Char& defender,
	         int damage) override;

	// Java: public static class ViscosityTracker extends Buff (:59-104).
	class ViscosityTracker : public actors::buffs::Buff {
	public:
		// Java's instance initializer: actPriority = Actor.VFX_PRIO.
		ViscosityTracker();

		// Java: private int level = 0; (:65). Public: see the header note.
		int level = 0;

		// Java (:67-96).
		int deferDamage(int dmg);

		// Java (:98-103): detach and finish.
		bool act() override;

		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;
		const messages::MessageClass* messageClass() const override;
	};

	// Java: public static class DeferedDamage extends Buff implements
	// Buff.DOTbuff (:106-176). The Java spelling of the class name
	// ("Defered") is kept: saves and message keys use it.
	class DeferedDamage : public actors::buffs::Buff,
	                      public actors::buffs::Buff::DOTbuff {
	public:
		// Java's instance initializer (:108-110): type = NEGATIVE.
		DeferedDamage();

		// Java: protected int damage = 0; (:112). Public: see the header note.
		int damage = 0;

		// Java (:114-131).
		void storeInBundle(spd::Bundle& bundle) const override;
		void restoreFromBundle(spd::Bundle& bundle) override;

		// Java (:133-141).
		void extend(float amount);

		// Java (:143-146).
		int32_t icon() override;
		// Java (:148-151).
		spd::String iconTextDisplay() override;

		// Java (:153-175).
		bool act() override;
		void detach() override;

		// Java (:177-180).
		spd::String desc() override;

		// Java (:182-185).
		int32_t totalIncomingDMG() override;
		actors::buffs::Buff::DOTbuff* asDOTbuff() override { return this; }

		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;
		const messages::MessageClass* messageClass() const override;
	};

	const char* javaClassName() const override;
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace glyphs
}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
