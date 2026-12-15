// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Monk (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Monk.java (160 lines)
//
// A dwarven monk that becomes Focused while hunting: Focus makes its
// defenseSkill infinite until a hit is parried, which detaches the buff and
// starts a 6-7 turn cooldown. Moving while travelling shortens the cooldown,
// on top of the ordinary per-turn spend.
//
// PORTED: the instance initializer (:39-52), damageRoll/attackSkill/
// attackDelay/drRoll (:54-72), act()'s Focus grant (:83-90), move() (:98-104),
// defenseSkill() (:106-112), defenseVerb()'s Focus branch (:114-127), the
// focus_cooldown save key (:129-141) and the Focus nested buff (:143-159).
//
// SEAMS / LIMITATIONS (forced by frozen or unported dependencies):
//   * spend(float) is a C++ SHADOW, not an override: frozen Actor.h declares
//     spend() non-virtual (Char.h documents the same divergence). A call on a
//     Monk-typed expression reaches this body; the Mob AI's own spend() calls
//     are Mob-typed and bind Char::spend, so the per-turn cooldown tick Java
//     got from virtual dispatch does not happen here. Tests drive spend()
//     directly; retiring this needs `virtual` on Actor.h's time-math members.
//   * defenseVerb()'s `sprite != null && sprite.visible` audio branch
//     (:121-123) needs Sample/Assets and CharSprite. The headless sprite is
//     null, so it is skipped; a non-null sprite refuses loudly.
//   * rollToDropLoot()'s `Imp.Quest.oldProcess(this)` (:76): the npcs package
//     is unported and this build has no Imp quest state, so Java's guard
//     (spawned && oldQuest && given && !completed && Dungeon.depth != 20)
//     can never be true. Documented no-op, like Rat::act's Ratmogrify branch.
//   * spriteClass is the dotted Java name (sprites are unported).
//
// Focus is registered with SPD_REGISTER_CLASS under its JVM binary name
// "...Monk$Focus" ('$', not '.'), exactly what a save file stores.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class Monk : public Mob {
public:
	Monk();

	const char* javaClassName() const override;

	// Java: protected float focusCooldown = 0; (:81). Protected in Java;
	// public here because Senior::move reads it and the unit test drives it
	// -- the port exposes Java-protected state when a test needs it
	// (compare Guard::chainsUsed).
	float focusCooldown = 0.0f;

	// Java: @Override protected boolean act() (:83-90)
	bool act() override;

	// Java: @Override protected void spend( float time ) (:92-96).
	// C++ SHADOW, NOT AN OVERRIDE -- see the header note. Public here so the
	// unit test can call it directly.
	void spend(float time);

	// Java: @Override public void move( int step, boolean travelling )
	// (:98-104)
	void move(int step, bool travelling) override;

	// Java: @Override public int damageRoll() (:54-57)
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill( Char target ) (:59-62)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public float attackDelay() (:64-67)
	float attackDelay() override;

	// Java: @Override public int drRoll() (:69-72)
	int32_t drRoll() override;

	// Java: @Override public void rollToDropLoot() (:74-79). The Imp quest
	// call is a documented no-op; see the header note.
	void rollToDropLoot() override;

	// Java: @Override public int defenseSkill( Char enemy ) (:106-112)
	int32_t defenseSkill(Char* enemy) override;

	// Java: @Override public String defenseVerb() (:114-127)
	spd::String defenseVerb() override;

	// Java: @Override public void storeInBundle( Bundle bundle ) (:131-135)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle( Bundle bundle )
	// (:137-141). Java reads the float key with getInt, so the restored value
	// is truncated; the port keeps that exactly.
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Port seam (not in Java): Messages.get(this, ...) resolves from the
	// RUNTIME class in Java. -fno-rtti has no class object, so each mob class
	// answers with its MessageClass chain; Senior overrides this and links
	// onto Monk's. Used by defenseVerb()'s "parried".
	virtual const messages::MessageClass* messageClass() const;

	// Java: public static class Focus extends Buff (:143-159)
	class Focus : public buffs::Buff {
	public:
		// Java's instance initializer (:145-148): POSITIVE, announced.
		Focus();

		// Java: @Override public int icon() (:150-153)
		int32_t icon() override;

		// Java: @Override public void tintIcon(Image icon) (:155-158).
		// Image is unported, so the body refuses loudly.
		void tintIcon(watabou::noosa::Image& icon) override;

		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;
		const messages::MessageClass* messageClass() const override;
	};
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
