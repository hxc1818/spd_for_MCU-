// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Elemental.java (619 lines, including FireElemental,
//   NewbornFireElemental, AllyNewBornElemental, FrostElemental,
//   ShockElemental and ChaosElemental)
//
// A flying ranged caster. Adjacent targets are attacked in melee; a target on
// a clear MAGIC_BOLT line is zapped once rangedCooldown has gone negative. The
// zap rolls to hit, runs the subclass's rangedProc(), then resets the cooldown
// to NormalIntRange(3, 5). Every melee hit also runs meleeProc(). Each
// subclass carries a list of "harmful" buff classes: Elemental::add() rejects
// those with a chunk of damage instead of attaching them.
//
// PORTED: the instance initializer (:70-78), damageRoll (:82-90), attackSkill
// (:92-100), setSummonedALly (:102-108), drRoll (:110-113), act's cooldown
// tick (:117-124), die (:126-130), canAttack (:132-139), doAttack
// (:141-159), attackProc (:161-167), zap (:169-183), onZapComplete
// (:185-188), add (:190-198), the save keys (:205-225), and the subclasses'
// stats/procs.
//
// SEAMS / LIMITATIONS (unported dependencies, documented at each site in the
// .cpp):
//   * CharSprite -- the sprite package is unported. Every visual branch is
//     guarded by a null sprite (the only representable state) and refuses
//     loudly if a sprite ever exists.
//   * RatSkull.exoticChanceMultiplier() in random(): RatSkull is unported.
//     With no RatSkull equipped Java returns 1f, the only state this port can
//     represent, so the factor is written as 1f with a TODO.
//   * Shocking.arc(): the enchantment is unported. Its gameplay half (the
//     distance-map spread and the 40% damage) is reproduced locally; the
//     Lightning.Arc/particle half is VFX and is skipped headless.
//   * CursedWand in ChaosElemental: unported, so both procs are loud
//     refusals. Its stats and cooldown bookkeeping are still faithful.
//   * ScrollOfRecharging / ScrollOfTransmutation loot and Embers: the item
//     classes are unported; the loot names are kept with TODOs.
//   * Statistics quest scores are ported; Music/GLog/CellEmitter are not.
//
// NESTED CLASSES: the concrete subclasses are registered under their JVM
// binary names (with '$'); the abstract base is not restorable and is not
// registered. They are defined after Elemental's closing brace because C++
// regards the enclosing class as incomplete inside its own
// member-specification (the Shaman convention).
#pragma once

#include <cstdint>
#include <vector>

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

class Elemental : public Mob {
public:
	Elemental();

	// Java: @Override public int damageRoll() (:82-90)
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill( Char target ) (:92-100)
	int32_t attackSkill(Char* target) override;

	// Java: public void setSummonedALly() (:102-108)
	void setSummonedALly();

	// Java: @Override public int drRoll() (:110-113)
	int32_t drRoll() override;

	// Java: @Override protected boolean act() (:117-124) -- ticks the ranged
	// cooldown down while HUNTING.
	bool act() override;

	// Java: @Override public void die(Object cause) (:126-130). The cause is
	// gone with Char's signature (Char.h documents the same drop).
	void die() override;

	// Java: @Override protected boolean canAttack( Char enemy ) (:132-139).
	bool canAttack(Char* enemy) override;

	// Java: protected boolean doAttack(Char enemy) (:141-159).
	//
	// C++ SHADOW, NOT AN OVERRIDE: Mob::doAttack(Char*) is non-virtual in the
	// frozen base (Mob.h), so Mob::Hunting's static Mob::doAttack call cannot
	// dispatch here; direct calls on an Elemental (and tests) bind here,
	// exactly like Shaman::doAttack and DM100::doAttack.
	bool doAttack(Char* enemy);

	// Java: @Override public int attackProc( Char enemy, int damage )
	// (:161-167) -- the base proc, then meleeProc().
	int32_t attackProc(Char* enemy, int32_t damage) override;

	// Java: public void onZapComplete() (:185-188). Virtual because Java's
	// ChaosElemental overrides it (and deliberately does NOT call next()).
	virtual void onZapComplete();

	// Java: @Override public boolean add( Buff buff ) (:190-198). A buff whose
	// exact class is in harmfulBuffs deals damage instead of attaching.
	bool add(const spd::Ref<buffs::Buff>& buff) override;

	// Java: @Override public void storeInBundle( Bundle bundle )
	// (:208-213) / restoreFromBundle( Bundle bundle ) (:215-225).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: public static Class<? extends Elemental> random() (:604-618).
	// Java's Class object is the Bundlable registry entry (-fno-rtti).
	static const spd::Class* random();

	// Java's concrete nested subclasses (:227-602), declared here and defined
	// after Elemental's closing brace (see the header note).
	class FireElemental;
	class NewbornFireElemental;
	class AllyNewBornElemental;
	class FrostElemental;
	class ShockElemental;
	class ChaosElemental;

protected:
	// Java: protected int rangedCooldown = Random.NormalIntRange( 3, 5 );
	// (:115). The draw happens in the constructor, before any subclass
	// initializer runs, exactly like Java's field initializer.
	int32_t rangedCooldown = 0;

	// Java: protected boolean summonedALly; (:80) -- Java's spelling, kept.
	bool summonedALly = false;

	// Java: protected ArrayList<Class<? extends Buff>> harmfulBuffs
	// (:203). -fno-rtti represents Class by its dotted Java name.
	std::vector<const char*> harmfulBuffs;

	// Java: protected abstract void meleeProc( Char enemy, int damage );
	// (:200) / protected abstract void rangedProc( Char enemy ); (:201)
	virtual void meleeProc(Char* enemy, int32_t damage) = 0;
	virtual void rangedProc(Char* enemy) = 0;

	// Java: protected void zap() (:169-183). Overridden by
	// NewbornFireElemental (:356-385) and ChaosElemental (:576-585).
	virtual void zap();
};

// ---------------------------------------------------------------------------
// Java's static nested classes, in declaration order.
// ---------------------------------------------------------------------------

// Java: public static class FireElemental extends Elemental (:227-256)
class Elemental::FireElemental : public Elemental {
public:
	FireElemental();

	const char* javaClassName() const override;

protected:
	// Java: @Override protected void meleeProc( Char enemy, int damage )
	// (:241-247)
	void meleeProc(Char* enemy, int32_t damage) override;
	// Java: @Override protected void rangedProc( Char enemy ) (:249-255)
	void rangedProc(Char* enemy) override;
};

// Java: public static class NewbornFireElemental extends FireElemental
// (:258-467) -- the wandmaker-quest fire elemental with a charged,
// dodgeable "fireball" attack.
class Elemental::NewbornFireElemental : public Elemental::FireElemental {
public:
	NewbornFireElemental();

	const char* javaClassName() const override;

	// Java: @Override protected boolean act() (:272-293)
	bool act() override;

	// Java: @Override protected boolean canAttack( Char enemy ) (:295-302)
	bool canAttack(Char* enemy) override;

	// Java: protected boolean doAttack( Char enemy ) (:304-353). Shadow, not
	// override -- see Elemental::doAttack.
	bool doAttack(Char* enemy);

	// Java: @Override public int attackSkill(Char target) (:387-394)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int damageRoll() (:396-403)
	int32_t damageRoll() override;

	// Java: @Override public void die(Object cause) (:413-434)
	void die() override;

	// Java: @Override public boolean reset() (:436-439)
	bool reset() override;

	// Java: @Override public String description() (:441-452)
	spd::String description() override;

	// Java: @Override public void storeInBundle(Bundle bundle)
	// (:456-460) / restoreFromBundle(Bundle bundle) (:462-466)
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

protected:
	// Java: @Override protected void zap() (:355-385)
	void zap() override;

	// Java: @Override protected void meleeProc(Char enemy, int damage)
	// (:405-411)
	void meleeProc(Char* enemy, int32_t damage) override;

private:
	// Java: private int targetingPos = -1; (:270)
	int32_t targetingPos = -1;
};

// Java: public static class AllyNewBornElemental extends NewbornFireElemental
// (:469-478) -- the summonable variant: no ranged attack, not a miniboss.
class Elemental::AllyNewBornElemental : public Elemental::NewbornFireElemental {
public:
	AllyNewBornElemental();

	const char* javaClassName() const override;
};

// Java: public static class FrostElemental extends Elemental (:480-506)
class Elemental::FrostElemental : public Elemental {
public:
	FrostElemental();

	const char* javaClassName() const override;

protected:
	// Java: @Override protected void meleeProc( Char enemy, int damage )
	// (:493-499)
	void meleeProc(Char* enemy, int32_t damage) override;
	// Java: @Override protected void rangedProc( Char enemy ) (:501-505)
	void rangedProc(Char* enemy) override;
};

// Java: public static class ShockElemental extends Elemental (:508-556)
class Elemental::ShockElemental : public Elemental {
public:
	ShockElemental();

	const char* javaClassName() const override;

protected:
	// Java: @Override protected void meleeProc( Char enemy, int damage )
	// (:519-547)
	void meleeProc(Char* enemy, int32_t damage) override;
	// Java: @Override protected void rangedProc( Char enemy ) (:549-555)
	void rangedProc(Char* enemy) override;
};

// Java: public static class ChaosElemental extends Elemental (:558-602)
class Elemental::ChaosElemental : public Elemental {
public:
	ChaosElemental();

	const char* javaClassName() const override;

	// Java: @Override public void onZapComplete() (:587-591) -- no next():
	// the wand effect's callback continues the turn instead.
	void onZapComplete() override;

protected:
	// Java: @Override protected void meleeProc( Char enemy, int damage )
	// (:567-573)
	void meleeProc(Char* enemy, int32_t damage) override;
	// Java: @Override protected void zap() (:575-585)
	void zap() override;
	// Java: @Override protected void rangedProc( Char enemy ) (:593-601)
	void rangedProc(Char* enemy) override;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
