// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   DwarfKing.java (811 lines)
//
// The fourth dungeon boss. Three phases:
//   * phase 1 -- a normal boss that alternates between two abilities (LifeLink
//     to the furthest minion, or teleporting a minion next to the hero) and
//     summons minions from the Metropolis pool. At 50 HP (100 under
//     STRONGER_BOSSES) it clamps there, jumps to the throne, turns IMMOVABLE,
//     gains a DKBarrior shield equal to its full HT, kills every minion and
//     enters phase 2;
//   * phase 2 -- invulnerable except to KingDamager damage; it walks a scripted
//     summon wave list whose thresholds depend on the remaining shield (and on
//     STRONGER_BOSSES). When the shield reaches 0, the king becomes mobile
//     again and enters phase 3;
//   * phase 3 -- isAlive() is Char's again (Java's `|| phase != 3` only keeps
//     phases 1-2 alive while damage() runs the phase transition; deferred
//     damage was Java's kill mechanism), summons whenever fewer than four
//     Summoning buffs exist, and its damage is routed through
//     Viscosity.DeferedDamage in Java.
//
// PORTED (logic identical):
//   * the instance initializer (:82-91), damageRoll (:93-96), attackSkill
//     (:98-101), drRoll (:103-106);
//   * the phase/summons/cooldown fields and save keys (:108-151);
//   * act()'s three phases (:153-301), summonSubject's pool selection
//     (:303-335), getSubjects (:337-345), lifeLinkSubject (:347-372) and
//     teleportSubject (:374-430);
//   * notice()'s BossHealthBar part is UI, see below (:432-444);
//   * isInvulnerable (:446-453), damage (:455-540), isAlive (:542-545),
//     die (:547-593) and isImmune (:595-602) to the extent the ported world
//     can represent them;
//   * the minion classes DKGhoul/DKMonk/DKWarlock/DKGolem (:604-644);
//   * Summoning (:646-768), KingDamager (:770-795) and DKBarrior
//     (:797-809), each registered under its JVM binary name.
//
// GUARDED / UNPORTED DEPENDENCIES (documented at each site in the .cpp):
//   * CityBossLevel -- unported; it owns the throne cell and
//     getSummoningPos(). This header exposes a test seam instead: the arena
//     geometry (throne + four pedestals) can be installed by a test, and
//     summoningPos() reproduces CityBossLevel.getSummoningPos() over it.
//     Without an installed arena the geometry is simply absent (throne -1,
//     no pedestal), which is Java's "no summoning position" branch.
//   * KingsCrown -- die() drops it at the Java site (Level::drop and Heap are
//     ported), including the throne heap dump over the installed arena;
//     Badges, LloydsBeacon and GLog remain unported.
//   * Viscosity.DeferedDamage -- unported; phase 3 damage is applied directly
//     instead of deferred (documented divergence).
//   - RingOfForce, ClericSpell, Wand/WandOfLightning -- compared by dotted
//     name only; RingOfForce's unarmed check is omitted (no gear exists in
//     this build).
//   * BossHealthBar, Bestiary, GameScene.bossSlain, Music/Sample, the sprite
//     package, Beam/Pushing/CellEmitter/particles -- UI, audio and VFX. Each
//     is skipped while the headless sprite is null and refuses loudly if a
//     sprite ever exists (the Goo convention).
//
// C++ SHADOWS, NOT OVERRIDES (frozen bases declare the member non-virtual):
//   * notice() shadows Mob::notice().
//   * DKWarlock::zap() overrides Warlock::zap(), which was made protected
//     virtual here (Java is protected and DKWarlock overrides it).
//   * isImmune(DamageSource) is virtual in Char.h (retrofitted for this port),
//     so DwarfKing::isImmune really overrides.
//
// NAME DEVIATIONS: none. Every Java-private field the unit test drives is
// public here (Guard::chainsUsed convention) and documented as such.
#pragma once

#include <cstdint>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Ghoul.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Golem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Monk.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Warlock.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class DwarfKing : public Mob {
public:
	DwarfKing();
	~DwarfKing() override = default;

	const char* javaClassName() const override;

	// -----------------------------------------------------------------
	// Java-private state (:108-119), public for the unit test (compare
	// Guard::chainsUsed / Goo::pumpedUp).
	// -----------------------------------------------------------------
	int32_t phase = 1;
	int32_t summonsMade = 0;
	float summonCooldown = 0.0f;
	float abilityCooldown = 0.0f;
	// Java: private final int MIN_COOLDOWN/MAX_COOLDOWN (:113-114). `final`
	// is not expressible with the challenge-dependent initialiser plus the
	// bundle-free restore; they are assigned in the constructor.
	int32_t MIN_COOLDOWN = 10;
	int32_t MAX_COOLDOWN = 14;
	int32_t lastAbility = 0;

	// Java (:117-119).
	static constexpr int32_t NONE = 0;
	static constexpr int32_t LINK = 1;
	static constexpr int32_t TELE = 2;

	// -----------------------------------------------------------------
	// Stats (:93-106).
	// -----------------------------------------------------------------
	int32_t damageRoll() override;
	int32_t attackSkill(Char* target) override;
	int32_t drRoll() override;

	// -----------------------------------------------------------------
	// The turn (:153-301).
	// -----------------------------------------------------------------
	bool act() override;

	// Java: @Override public void notice() (:432-444). C++ SHADOW of Mob's
	// non-virtual notice() (the Goo.h divergence note).
	void notice() override;

	// Java: @Override public boolean isInvulnerable(Class effect)
	// (:446-453). The port's parameter is the dotted class name.
	bool isInvulnerable(const char* effect) override;

	// Java: @Override public void damage(int dmg, Object src) (:455-540)
	void damage(int32_t dmg, const Char::DamageSource& src) override;

	// Java: @Override public boolean isAlive() (:542-545)
	bool isAlive() const override;

	// Java: @Override public void die(Object cause) (:547-593). The cause is
	// gone with Char's (Char.h); the unported drops are documented in the
	// .cpp.
	void die() override;

	// Java: @Override public boolean isImmune(Class effect) (:595-602).
	// Overrides both of Char's -fno-rtti queries: Char::damage asks the Buff
	// overload for Doom's amplification, and the DamageSource overload is what
	// damage()/Buff factories hold.
	bool isImmune(const buffs::Buff& effect) const override;
	bool isImmune(const Char::DamageSource& effect) const override;

	// -----------------------------------------------------------------
	// Save (:121-151).
	// -----------------------------------------------------------------
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// -----------------------------------------------------------------
	// PORT SEAM -- CityBossLevel is unported.
	//
	// Java reads CityBossLevel.throne (a static int) and casts Dungeon.level
	// to CityBossLevel for getSummoningPos(). No CityBossLevel can exist in
	// this build (its registry factory is an unported-class stub), so without
	// an installed arena both reads are simply absent: throne -1 never
	// matches a Char position, and an empty pedestal list is Java's "no
	// summoning position" (-1). Tests install the geometry to exercise the
	// arena behaviour.
	// -----------------------------------------------------------------
	static void setBossArenaForTest(int32_t throne,
	                                const std::vector<int32_t>& pedestals);
	static void clearBossArenaForTest();

	// Java: CityBossLevel.getSummoningPos() (:232-254), reproduced over the
	// installed arena: a random pedestal with no inbound Summoning, or -1.
	// Public because the unit test drives it (Java-private in the level).
	int32_t summoningPos();

	// -----------------------------------------------------------------
	// The helpers Java keeps private (:303-430), public for the unit test.
	// -----------------------------------------------------------------
	// Java: private boolean summonSubject(int delay) (:303-325)
	bool summonSubject(int delay);
	// Java: private boolean summonSubject(int delay, Class<?extends Mob> type)
	// (:327-335). The Class parameter is the dotted Java name.
	bool summonSubject(int delay, const char* type);
	// Java: private HashSet<Mob> getSubjects() (:337-345). Java's HashSet
	// (which pins its elements) becomes an ArrayList of Refs: the callers kill
	// the subjects, and a raw pointer would dangle once die() removes the last
	// owner. The mobs set already dedups.
	spd::ArrayList<spd::Ref<Mob>> getSubjects();
	// Java: private boolean lifeLinkSubject() (:347-372)
	bool lifeLinkSubject();
	// Java: private boolean teleportSubject() (:374-430)
	bool teleportSubject();

	// -----------------------------------------------------------------
	// Nested classes. Forward-declared here, defined after DwarfKing's
	// closing brace (the port's nested-class rule).
	// -----------------------------------------------------------------
	class DKGhoul;
	class DKMonk;
	class DKWarlock;
	class DKGolem;
	class Summoning;
	class KingDamager;
	class DKBarrior;

protected:
	// Java: Char.throwItems() (:211-226), fully ported.
	void throwItems() override;

private:
	// The Ref `this` needs wherever Java passed the DwarfKing into the buff
	// factories. Unmanaged instances are outside the ownership contract and
	// refuse loudly.
	spd::Ref<DwarfKing> selfRef();
};

// ---------------------------------------------------------------------------
// The minion classes (:604-644).
// ---------------------------------------------------------------------------

// Java: public static class DKGhoul extends Ghoul (:604-615)
class DwarfKing::DKGhoul : public Ghoul {
public:
	DKGhoul();
	~DKGhoul() override = default;

	const char* javaClassName() const override;

	// Java (:610-614): partnerID = -2 (no partners), then Ghoul's turn.
	bool act() override;

	// Java inherits Ghoul.die(), whose host search still treats the
	// DwarfKing$DKGhoul name as an unported subclass and refuses
	// (tests/mobs/test_ghoul.cpp pins that until this wave). Run Mob's death
	// directly -- Java's no-host branch -- so a DK minion can die; the
	// downed/revive divergence is documented in the .cpp.
	void die() override;
};

// Java: public static class DKMonk extends Monk (:617-622)
class DwarfKing::DKMonk : public Monk {
public:
	DKMonk();
	~DKMonk() override = default;

	const char* javaClassName() const override;
};

// Java: public static class DKWarlock extends Warlock (:624-637)
class DwarfKing::DKWarlock : public Warlock {
public:
	DKWarlock();
	~DKWarlock() override = default;

	const char* javaClassName() const override;

protected:
	// Java (:630-636): a hero hit costs 400 boss score before Warlock.zaps.
	void zap() override;
};

// Java: public static class DKGolem extends Golem (:639-644)
class DwarfKing::DKGolem : public Golem {
public:
	DKGolem();
	~DKGolem() override = default;

	const char* javaClassName() const override;
};

// ---------------------------------------------------------------------------
// The nested buffs (:646-809).
// ---------------------------------------------------------------------------

// Java: public static class Summoning extends Buff (:646-768)
class DwarfKing::Summoning : public buffs::Buff {
public:
	Summoning();
	~Summoning() override = default;

	// Java-private fields (:648-652), public for the unit test.
	int32_t delay = 0;
	int32_t pos = 0;
	// Java: private Class<?extends Mob> summon; -- the dotted Java name (the
	// registry key).
	const char* summon = nullptr;
	// Java: private Emitter particles; (:652) -- non-owning; the scene group
	// owns the emitter created by fx().
	watabou::noosa::particles::Emitter* particles = nullptr;

	// Java: public int getPos() (:654-656)
	int32_t getPos() const;

	// Java: @Override public boolean act() (:658-727)
	bool act() override;

	// Java: @Override public void fx(boolean on) (:729-747)
	void fx(bool on) override;

	// Java: @Override public void storeInBundle(Bundle) (:753-759) /
	// restoreFromBundle (:761-767)
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java: public static class KingDamager extends Buff (:770-795)
class DwarfKing::KingDamager : public buffs::Buff {
public:
	// Java's instance initializer (:772-774): revivePersists = true.
	KingDamager();
	~KingDamager() override = default;

	// Java: @Override public boolean act() (:776-783)
	bool act() override;

	// Java: @Override public void detach() (:785-794) -- damages every
	// DwarfKing on the level.
	void detach() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java: public static class DKBarrior extends Barrier (:797-809)
class DwarfKing::DKBarrior : public buffs::Barrier {
public:
	~DKBarrior() override = default;

	// Java: @Override public boolean act() (:799-803)
	bool act() override;

	// Java: @Override public int icon() (:805-808)
	int32_t icon() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
