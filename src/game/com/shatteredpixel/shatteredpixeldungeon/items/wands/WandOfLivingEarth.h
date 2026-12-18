// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.wands.
// WandOfLivingEarth (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/wands/
//   WandOfLivingEarth.java (484 lines):
//
//   * the class identity on DamageWand and min()/max() (:56-70);
//   * onZap(Ballistica) (:72-198): the guardian scan, the armor-gain decision
//     (only when shooting an enemy, a hiding Mimic or the guardian itself),
//     the three post-hit branches (shoot the guardian, spawn the guardian at a
//     location, shoot an enemy/location with no guardian being shot), the
//     nearest-free-cell placement, GameScene.add, occupyCell and aggro;
//   * upgradeStat2()/upgradeStat3() (:200-212), including the NO_ARMOR
//     challenge;
//   * onHit(MagesStaff) (:224-243): armor = round(damage*0.33*procMulti); add
//     it to an existing guardian or to the attacker's RockArmor;
//   * the nested RockArmor buff (:261-363): armor accumulation with the
//     2*armorToGuardian() cap, absorb(), the icon surface, the description and
//     the "wand_level"/"armor"/"power_turns" save keys;
//   * the nested EarthGuardian NPC (:365-483): ALLY/HUNTING/intelligent,
//     INORGANIC, actPriority MOB_PRIO+1, setInfo(), attackSkill/attackProc/
//     damageRoll/drRoll, description(), the AllyBuff immunity, the
//     "defense"/"wand_level" save keys and its own Wandering state that feeds
//     the hero's RockArmor and destroys itself when no enemy is in FOV.
//
// LOUD STUBS (abort naming the missing dependency, never a silent no-op):
//   * onZap()/fx() with no argument -- the base seam dropped the
//     Ballistica/Callback parameters (Wand.h); fx() is MagicMissile/Sample.
//     staffFx(StaffParticle&) IS ported (:245-259).
//   * every wandProc() call in onZap -- Wand::wandProc is itself a base stub.
//   * DamageWand::damageRoll(int) -- Hero::heroDamageIntRange and WandEmpower.
//
// PORT DECISIONS (each documented at its site in the .cpp):
//   * The reusable pieces of onZap() are extracted so the tests can drive
//     them without the wandProc stub: findGuardian(), applyArmorGain() and
//     placeGuardian() (the WandOfTransfusion::zapTarget precedent).
//   * Stasis (getStasisAlly) and PowerOfMany are unported; their branches
//     refuse only when a state that needs them is representable (the
//     powerOfManyTurns field is only ever set by the unported PowerBuff).
//   * sprites/emitters/Sample/GLog are unported visuals/audio: skipped when
//     the headless sprite is null, refused when a real sprite exists.
//   * BuffIndicator.refreshHero() in RockArmor.act() is UI only and skipped.
//   * GameScene.add(Mob, int) is reproduced locally (the
//     WandOfRegrowth::addLotus convention), because the M1 scene port has no
//     addMob().
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/NPC.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/DamageWand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {
namespace hero {
class Hero;
}  // namespace hero
}  // namespace actors

namespace items {
namespace wands {

// Java: public class WandOfLivingEarth extends DamageWand (:56).
class WandOfLivingEarth : public DamageWand {
public:
	WandOfLivingEarth();
	~WandOfLivingEarth() override = default;

	// Java (:62-70). The using-declarations restore DamageWand's no-arg
	// overloads next to these (C++ hides base overloads by name).
	using DamageWand::min;
	int min(int32_t lvl) override;
	using DamageWand::max;
	int max(int32_t lvl) override;

	// Java (:72-198). The base seam dropped the Ballistica parameter.
	void onZap() override;
	void onZap(const mechanics::Ballistica& bolt);

	// Java (:224-243). The MagesStaff parameter is reduced away by the seam.
	void onHit(actors::Char* attacker, actors::Char* defender,
	           int32_t damage) override;

	// Java (:200-212).
	spd::String upgradeStat2(int32_t level) override;
	spd::String upgradeStat3(int32_t level) override;

	// Java (:214-222) / (:245-259).
	void fx() override;
	// Java (:245-259). Earth-coloured motes drifting down-left.
	void staffFx(weapon::melee::MagesStaff::StaffParticle& particle) override;

	// Java (:261-363): public static class RockArmor extends Buff.
	class RockArmor;
	// Java (:365-483): public static class EarthGuardian extends NPC.
	class EarthGuardian;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:79-84): the first EarthGuardian on the level, or null.
	EarthGuardian* findGuardian();

	// Java (:90-103): the armor-gain decision. Returns armorToAdd and may
	// attach/reuse RockArmor on curUser. `buff` is Java's local RockArmor
	// reference, in/out.
	int32_t applyArmorGain(actors::Char* ch, spd::Ref<RockArmor>& buff,
	                       EarthGuardian* guardian, int32_t damage);

	// Java (:123-162): guardian placement after a spawn (nearest free cell
	// when the target cell is occupied), aggro included. Returns false in
	// Java's `closest == -1` case, where the caller returns without detaching
	// the RockArmor.
	bool placeGuardian(const mechanics::Ballistica& bolt, actors::Char* ch,
	                   const spd::Ref<EarthGuardian>& guardian);

	// Java: GameScene.add(guardian, 1); Dungeon.level.occupyCell(guardian).
	void addGuardian(const spd::Ref<EarthGuardian>& guardian);
};

// Java (:261-363). Out of line: nested classes are defined after the
// enclosing class (the Wand::PlaceHolder rule), and Buff must be complete.
class WandOfLivingEarth::RockArmor : public actors::buffs::Buff {
public:
	// Java's instance initializer (:263-265): POSITIVE.
	RockArmor();
	~RockArmor() override = default;

	// Java (:273-283).
	bool act() override;

	// Java: private void addArmor(int wandLevel, int toAdd) (:285-289).
	// Private in Java but called from the enclosing wand class, which C++
	// does not grant access to -- public here. The parameter is renamed lvl
	// because a parameter may not shadow the wandLevel field.
	void addArmor(int lvl, int toAdd);

	// Java: private int armorToGuardian() (:291-293), public here for the
	// same reason.
	int armorToGuardian();

	// Java (:295-304).
	int absorb(int damage);

	// Java (:306-308).
	bool isEmpowered();

	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;
	spd::String iconTextDisplay() override;
	spd::String desc() override;

	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

	// Java's private fields (:267-270), public here because the unit test
	// must observe the accumulation (the Sheep::lifespan convention).
	int32_t wandLevel = 0;
	int32_t armor = 0;
	float powerOfManyTurns = 0.0f;
};

// Java (:365-483).
class WandOfLivingEarth::EarthGuardian : public actors::mobs::npcs::NPC {
public:
	EarthGuardian();
	~EarthGuardian() override = default;

	// Java (:463-481): private class Wandering extends Mob.Wandering. The
	// base class already keeps the Mob reference; guardian_ is Java's
	// implicit outer-class reference.
	class Wandering : public Mob::Wandering {
	public:
		explicit Wandering(EarthGuardian& guardian)
			: Mob::Wandering(guardian), guardian_(guardian) {}
		bool act(bool enemyInFOV, bool justAlerted) override;

	private:
		EarthGuardian& guardian_;
	};

	// Java: public void setInfo(Hero hero, int wandLevel, int healthToAdd)
	// (:386-397). The wandLevel parameter is renamed lvl (no shadowing).
	void setInfo(actors::hero::Hero& hero, int32_t lvl, int32_t healthToAdd);

	int32_t attackSkill(Char* target) override;
	int32_t attackProc(Char* enemy, int32_t damage) override;
	int32_t damageRoll() override;
	int32_t drRoll() override;

	// Java (:427-440).
	spd::String description() override;

	// Port seam (not in Java): Messages.get(this, ...) resolves from the
	// runtime class in Java; -fno-rtti needs the explicit chain (Statue.h's
	// convention).
	const messages::MessageClass* messageClass() const;

	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;

	// Java: private int wandLevel = -1; (:384). Public for the unit test.
	int32_t wandLevel = -1;
};

}  // namespace wands
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
