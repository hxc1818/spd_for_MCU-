// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mimic (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Mimic.java (361 lines)
//
// A chest that is really a monster: it starts PASSIVE and NEUTRAL, disguised
// as a chest, and wakes to HUNTING/ENEMY when damaged, defended against,
// killed, given a negative buff, or (through interact) opened by the hero.
// It stores the items it swallowed and drops them when it dies. The four
// spawnAt overloads build one and generate an extra prize.
//
// PORTED (logic identical):
//   * the instance initializer (:55-65): MimicSprite dotted name, DEMONIC,
//     EXP 0, NEUTRAL alignment, PASSIVE state;
//   * the level/items/stealthy fields and the exact save keys (:67-96);
//   * add()'s negative-buff wakeup (:98-109);
//   * name()/description() (:111-131) through the port's MessageClass chain
//     seam (see Monk.h; Char::name() itself is not ported, so name() is a
//     fresh virtual here, not a C++ override);
//   * act()'s reveal prelude (:133-145), with the GLog/Speck/Sample tail
//     refused when the mimic is in the hero's FOV;
//   * interact()'s hero branch (:154-173): stopHiding, hero.busy(), the
//     invisible/TimeBubble/timeFreeze check, doAttack or the enemy switch +
//     hero.spendAndNext; Char::interact (the non-hero branch) is unported and
//     refuses;
//   * onAttackComplete()'s neutral tail (:175-183);
//   * defenseProc()/damage()/die() wakeups (:185-210);
//   * stopHiding() (:212-222), with the hero-FOV announcement refused;
//   * stealthy(), damageRoll(), drRoll(), beckon(), attackSkill(), setLevel(),
//     adjustStats(), spawningWeight(), reset() (:224-292);
//   * spawnAt's construction/placement/prize flow (:294-330) and
//     generatePrize() (:332-359), with MimicTooth handled by the headless
//     policy below;
//   * rollToDropLoot()'s stored-item loop (:271-281): the loop calls
//     Dungeon.level.drop(), which is a loud stub in this build, then clears
//     `items` and runs Mob's loot roll.
//
// HEADLESS POLICY for MimicTooth (:325-327, :355-358): with no hero there are
// no belongings, so trinketLevel(MimicTooth) is Java's -1 and
// stealthyMimics() is false; with a hero the trinket is unported and the call
// refuses loudly rather than guessing. Same rule as Mob::lootChance().
//
// REPRESENTATION DECISIONS
//   * Java's `ArrayList<Item> items` starts null and null is meaningful (it
//     gates both the save key and the drop loop), so it is a std::optional;
//     an engaged optional is Java's non-null list. The field is `items_`
//     because a member named `items` would hide the `items` namespace.
//   * Java's `Class mimicType` parameter becomes the dotted Java class name
//     (nullptr = Java's null), exactly like Mob::loot and Wraith::spawnAt.
//     Mimic, GoldenMimic and CrystalMimic are ported; EbonyMimic and any other
//     Mimic subclass remain unported and refuse here.
//   * stopHiding()/setLevel()/generatePrize() stay virtual so the subclasses'
//     Java overrides dispatch, as they do in Java -- spawnAt() constructs a
//     GoldenMimic and calls setLevel()/generatePrize() on the Mimic-typed Ref.
//   * Java's private `level`/`stealthy` are exposed (level, stealthy_) for the
//     unit test, like Wraith::level and Guard::chainsUsed. `stealthy` gets the
//     trailing underscore because Java also has a method stealthy().
//
// GUARDED (unported dependencies; each site in Mimic.cpp names its Java
// lines): CharSprite.idle()/hideMimic(), GLog, CellEmitter/Speck, Sample,
// Char::interact, the hero sprite's operate animation, and Level::drop.
#pragma once

#include <cstdint>
#include <initializer_list>
#include <optional>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class Mimic : public Mob {
public:
	Mimic();

	const char* javaClassName() const override;

	// Java: private int level; (:53). Public here because the unit test reads
	// it (compare Wraith::level).
	int32_t level = 0;

	// Java: public ArrayList<Item> items; (:67). std::nullopt is Java's null;
	// an engaged optional is the list (possibly empty). Trailing underscore:
	// a member named `items` would hide the `items` namespace inside the
	// class scope (the port's usual collision rule, compare stealthy_).
	std::optional<spd::ArrayList<spd::Ref<items::Item>>> items_;

	// Java: private boolean stealthy = false; (:69) -- trailing underscore:
	// Java also has a method named stealthy(). Public for the unit test.
	bool stealthy_ = false;

	// Java: @Override public void storeInBundle(Bundle bundle) (:75-81)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle(Bundle bundle) (:83-96).
	// Java's exact order is load-bearing: items/level/stealthy are read BEFORE
	// super.restoreFromBundle(), and the NEUTRAL -> ENEMY fixup runs after it.
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: @Override public boolean add(Buff buff) (:98-109)
	bool add(const spd::Ref<buffs::Buff>& buff) override;

	// Java: @Override public String name() (:111-118). Char::name() is not
	// ported (Char.h's not-ported list), so this is a fresh virtual, not a C++
	// override. The NEUTRAL branch is the chest's name; the other branch is
	// Char's Messages.get(this, "name") through messageClass().
	virtual spd::String name();

	// Java: @Override public String description() (:120-131)
	spd::String description() override;

	// Java: @Override protected boolean act() (:133-145)
	bool act() override;

	// Java: @Override public CharSprite sprite() (:147-152). Mob::sprite() is a
	// loud refusal (the sprite package is unported), so hideMimic() cannot run.
	actors::sprites::CharSprite* sprite() override;

	// Java: @Override public boolean interact(Char c) (:154-173). Char::interact
	// is not ported, so this is a fresh virtual, not a C++ override.
	virtual bool interact(Char* c);

	// Java: @Override public void onAttackComplete() (:175-183)
	void onAttackComplete() override;

	// Java: @Override public int defenseProc(Char enemy, int damage)
	// (:185-192)
	int32_t defenseProc(Char* enemy, int32_t damage) override;

	// Java: @Override public void damage(int dmg, Object src) (:194-201).
	// The port keeps Char's DamageSource token (-fno-rtti).
	void damage(int32_t dmg, const Char::DamageSource& src) override;

	// Java: @Override public void die(Object cause) (:203-210). Char::die()
	// has no cause parameter in the port (Char.h documents the drop).
	void die() override;

	// Java: public void stopHiding() (:212-222). Virtual: GoldenMimic and
	// CrystalMimic override it and Mimic's own wakeups dispatch through it.
	virtual void stopHiding();

	// Java: public boolean stealthy() (:224-227)
	bool stealthy();

	// Java: @Override public int damageRoll() (:229-236)
	int32_t damageRoll() override;

	// Java: @Override public int drRoll() (:238-241)
	int32_t drRoll() override;

	// Java: @Override public void beckon(int cell) (:243-248).
	// C++ SHADOW, NOT AN OVERRIDE: Mob::beckon() is non-virtual (see
	// DemonSpawner). Direct calls on a Mimic dispatch here.
	void beckon(int cell);

	// Java: @Override public int attackSkill(Char target) (:250-257)
	int32_t attackSkill(Char* target) override;

	// Java: public void setLevel(int level) (:259-262). The parameter is
	// renamed lvl so it cannot shadow the `level` field. Virtual: GoldenMimic
	// scales the level by 1.33 and spawnAt() dispatches on a Mimic Ref.
	virtual void setLevel(int32_t lvl);

	// Java: public void adjustStats(int level) (:264-269), same rename.
	void adjustStats(int32_t lvl);

	// Java: @Override public void rollToDropLoot() (:271-281)
	void rollToDropLoot() override;

	// Java: @Override public float spawningWeight() (:283-286)
	float spawningWeight() override;

	// Java: @Override public boolean reset() (:288-292)
	bool reset() override;

	// Java: public static Mimic spawnAt(int pos, Item... items) (:294-296)
	static spd::Ref<Mimic> spawnAt(
		int pos, std::initializer_list<spd::Ref<items::Item>> items);

	// Java: public static Mimic spawnAt(int pos, Class mimicType,
	//         Item... items) (:298-300). mimicType is the dotted class name
	// (nullptr = Java's null); only Mimic itself is ported.
	static spd::Ref<Mimic> spawnAt(
		int pos, const char* mimicType,
		std::initializer_list<spd::Ref<items::Item>> items);

	// Java: public static Mimic spawnAt(int pos, boolean useDecks,
	//         Item... items) (:302-304)
	static spd::Ref<Mimic> spawnAt(
		int pos, bool useDecks,
		std::initializer_list<spd::Ref<items::Item>> items);

protected:
	// Java: protected void generatePrize(boolean useDecks) (:332-359).
	// Virtual: GoldenMimic and CrystalMimic override it.
	virtual void generatePrize(bool useDecks);

private:
	// Java: public static Mimic spawnAt(int pos, Class mimicType,
	//         boolean useDecks, Item... items) (:306-330)
	static spd::Ref<Mimic> spawnAt(
		int pos, const char* mimicType, bool useDecks,
		std::initializer_list<spd::Ref<items::Item>> items);
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
