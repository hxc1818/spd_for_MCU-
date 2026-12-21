// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   Hero.java (2696 lines)
//
// WHAT THIS IS: the Hero class core -- the state the scheduler, the save
// format and the movement code touch:
//
//   * the constants (MAX_LEVEL = 30, STARTING_STR = 10, TIME_TO_REST,
//     TIME_TO_SEARCH, HUNGER_FOR_SEARCH) and the fields Hero.java declares
//     (:213-247), with their Java defaults;
//   * the constructor (:249-258): HP = HT = 20, STR = 10, belongings, the
//     HERO_PRIO priority and ALLY alignment (instance initializer :199-203);
//   * updateHT()/STR()'s headless branches (:260-292);
//   * className() (:422-424);
//   * spend/spendConstant/spendAndNext/spendAndNextConstant (:822-842),
//     busy/interrupt/resume (:944-1012), next() (:2687-2691);
//   * act()'s paralysed/resting/curAction dispatch (:844-942), actMove()
//     (:1025-1041) and the headless getCloser() (:1819-1930);
//   * attackTarget() (:1512-1514) and the visible-enemy accessors
//     (:1805-1815), including the headless part of checkVisibleMobs()
//     (:1726-1803);
//   * earnExp() (:2022-2120) including the artifact/buff charge gains;
//     maxExp() (:2122-2128);
//   * storeInBundle/restoreFromBundle (:306-352) with Java's exact keys.
//
// FIELD NAME MAP (Java field vs Java method of the same name -- the field gets
// the underscore, the method keeps the Java spelling; the Item.h rule):
//
//   Java field            C++ field          Java method that forced it
//   int STR                STR_               int STR()
//   boolean ready          ready_             void ready()
//   Char attackTarget      attackTarget_      Char attackTarget()
//   ArrayList visibleEnemies visibleEnemies_  int visibleEnemies()
//   int attackSkill        attackSkill_       int attackSkill(Char)
//   int defenseSkill       defenseSkill_      int defenseSkill(Char)
//   boolean canSelfTrample canSelfTrample_    boolean canSelfTrample()
//
// LOUD, DOCUMENTED STUBS (each aborts naming the missing classes, never a
// silent no-op):
//   * the combat family is now wired where its dependencies exist:
//     attackSkill/defenseSkill/drRoll/damageRoll/defenseProc/attackDelay/
//     attackProc/glyphLevel/defenseVerb/speed are Java's logic with only the
//     named refusals left (Scimitar$SwordDance, Quarterstaff$DefensiveStance,
//     RoundShield$GuardTracker, Weapon.Enchantment's proc multiplier, the
//     sprite/audio tails -- see Hero.cpp). attack() is Hero's override of
//     Char's virtual 4-arg entry, with its talent-tracker cleanup tails.
//     hitSound/blockSound are complete overrides of Char's base methods; the
//     only remaining tail is shoot: MissileWeapon's attack flow.
//   * death/revival: die/reallyDie are PARTIAL (the ankh scan, the blessed-ankh
//     revive, the unblessed-ankh WndResurrect window, the scheduler fix, the
//     level secret-discovery loop, Bones, the identify pass, the item scatter,
//     GhostHero, the DEATH sample and Dungeon::deleteGame are real). The
//     Hero.Doom interface is ported and die/reallyDie dispatch to it; the
//     concrete onDeath bodies (Burning, Poison, Corrosion, Hunger, ToxicGas,
//     Chasm) are ported, and reallyDie calls GameScene::gameOver().
//     resurrect/live are
//     wired up to the ownership guard (an unmanaged Hero refuses).
//   * search() is wired except UI-only calls (the cursed talisman modifiers
//     are real).
//   * onOperateComplete() -- keys, notes, level edits and GLog (pinned by the
//     existing fatal test, see the wave 36B report).
//   * rest() -- wired; only the sprite status line is skipped.
//
// NOT PORTED AT ALL (no ported caller; documented rather than half-ported):
//   * move(int, boolean) (:2341-2363) -- a sound-only override (Sample,
//     Assets); the inherited Char::move is behaviourally identical headless.
//   * add(Buff)/remove(Buff) (:2135-2181) -- hero messages and sprite state;
//     the inherited Char bodies run instead.
//   * name() (:427-433) -- HeroDisguise buff or className(); Char::name() is
//     not declared in the port at all.
//   * onMotionComplete() (:2398-2400) -- its only statement is
//     GameScene.checkKeyHold(), UI-only; the inherited body is already empty.
//   * isStarving() (:2130-2132) -- Buff.affect(Hunger), unported.
//   * interact/talk/read/use and every scene/window action -- UI.
//
// SEAMS (documented reductions, not silent no-ops):
//   * talents: the Talent enum, its table, the nested trackers and the
//     init/save/restore code are ported (Talent.h). The hook branches that
//     need unported items/buffs refuse loudly, and Hero::bonusTalentPoints
//     refuses when a Divine Inspiration tracker is attached.
//   * armorAbility: the ArmorAbility base and every concrete ability are
//     ported (abilities/); each ability's remaining seams are listed in its
//     own header. The slot is restored through the save registry.
//   * Dungeon.hero: Dungeon::heroChar() is the Char-level seam (Dungeon.h).
//     This class does not install it -- the owner of the hero (a test today,
//     Dungeon::init later) does. Tests also install Actor::setHeroProvider /
//     setHeroAliveCheck when the scheduler needs the hero.
//   * root-package statics (Assets, Badges, Bones, GamesInProgress,
//     SPDSettings, ShatteredPixelDungeon): unported. No empty C++ stand-in is
//     invented for them (that would invite callers); every stub that needs one
//     names it in its abort message.
//
// C++ SHADOW vs VIRTUAL: Actor::next(), Actor::spend()/spendConstant() and
// Char::isAlive() are non-virtual in the port, so Hero::next(), Hero::spend(),
// Hero::spendConstant() and Hero::isAlive() are SHADOWS, not overrides. Calls
// written inside Hero bind them (Java's dispatch); calls through Actor*/Char*
// bind the base and skip them. The gate bodies of spend/spendConstant are
// Char's loud refusals for unported buffs, so the divergence is currently
// unobservable; next()'s alive guard is observable only for a dead Hero.
#pragma once

#include <cstdint>
#include <memory>
#include <optional>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace levels {
class Level;
}

namespace actors {

namespace mobs {
class Mob;
}

namespace buffs {
class Berserk;
}  // namespace buffs

namespace hero {

namespace abilities {
class ArmorAbility;
}  // namespace abilities

class Hero : public Char {
public:
	// Java: public static final int MAX_LEVEL = 30; (:205)
	static constexpr int32_t MAX_LEVEL = 30;
	// Java: public static final int STARTING_STR = 10; (:207)
	static constexpr int32_t STARTING_STR = 10;
	// Java (:209-211): private, exposed here like Challenges' constants (they
	// are compile-time values tests pin, with no state).
	static constexpr float TIME_TO_REST = 1.0f;
	static constexpr float TIME_TO_SEARCH = 2.0f;
	static constexpr float HUNGER_FOR_SEARCH = 6.0f;

	// Java (:213-247). Declaration order kept; see the FIELD NAME MAP above.
	HeroClass heroClass = HeroClass::ROGUE;
	HeroSubClass subClass = HeroSubClass::NONE;

	// Java: public ArmorAbility armorAbility = null; (:215). The base and all
	// concrete abilities are ported (HeroClass::armorAbilities() returns
	// them), but nothing selects one yet, so the slot stays empty until a
	// selection flow sets it.
	spd::Ref<abilities::ArmorAbility> armorAbility;

	// Java: public ArrayList<LinkedHashMap<Talent, Integer>> talents = new
	// ArrayList<>(); (:216) and
	// public LinkedHashMap<Talent, Talent> metamorphedTalents = new
	// LinkedHashMap<>(); (:217). Filled by Talent::initClassTalents and
	// friends; Talent::store/restoreTalentsFromBundle persist them.
	spd::ArrayList<spd::LinkedHashMap<Talent, int32_t>> talents;
	spd::LinkedHashMap<Talent, Talent> metamorphedTalents;

	// Java: private int attackSkill = 10; (:219)
	int32_t attackSkill_ = 10;
	// Java: private int defenseSkill = 5; (:220)
	int32_t defenseSkill_ = 5;

	// Java: public boolean ready = false; (:222)
	bool ready_ = false;
	// Java: public boolean damageInterrupt = true; (:223)
	bool damageInterrupt = true;
	// Java: public HeroAction curAction = null; (:224)
	spd::Ref<HeroAction> curAction;
	// Java: public HeroAction lastAction = null; (:225)
	spd::Ref<HeroAction> lastAction;

	// Java: public boolean resting = false; (:230)
	bool resting = false;

	// Java: public Belongings belongings; (:232) -- a value member here.
	Belongings belongings;

	// Java: public int STR; (:234)
	int32_t STR_ = 0;

	// Java: public float awareness; (:236)
	float awareness = 0.0f;

	// Java: public int lvl = 1; (:238) / public int exp = 0; (:239)
	int32_t lvl = 1;
	int32_t exp = 0;

	// Java: public int HTBoost = 0; (:241)
	int32_t HTBoost = 0;

	// Java: public ArrayList<Mob> mindVisionEnemies = new ArrayList<>(); (:247)
	spd::ArrayList<spd::Ref<mobs::Mob>> mindVisionEnemies;

	// Java: public boolean waitOrPickup = false; (:1123)
	bool waitOrPickup = false;

	Hero();
	~Hero() override = default;

	// Java class name, for the save registry.
	const char* javaClassName() const override;

	// -----------------------------------------------------------------
	// Stats (:260-292).
	// -----------------------------------------------------------------

	// Java: public void updateHT(boolean boostHP) (:260-275). Headless branch:
	// RingOfMight's multiplier is 1 with no ring (a non-null ring refuses) and
	// the ElixirOfMight.HTBoost buff cannot exist here (a non-null one
	// refuses), so the base formula is Java's exact result.
	void updateHT(bool boostHP);

	// Java: public int STR() (:277-292). RingOfMight's bonus, AdrenalineSurge
	// and the STRONGMAN talent are unported; each is guarded/documented in
	// Hero.cpp. With no gear/buffs/talents this is exactly `STR`.
	int32_t STR() const;

	// -----------------------------------------------------------------
	// Save (:294-352). Keys are Java's verbatim.
	// -----------------------------------------------------------------
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: public static void preview(GamesInProgress.Info info, Bundle
	// bundle) (:354-365), now that GamesInProgress::Info is ported.
	static void preview(GamesInProgress::Info& info, spd::Bundle& bundle);

	// Port-only reduced overload kept for the existing fatal-path test: it
	// has no Info to fill, so it keeps the loud refusal. Prefer the overload
	// above, which is Java's method.
	static void preview(spd::Bundle& bundle);

	// -----------------------------------------------------------------
	// Talents (:367-420).
	// -----------------------------------------------------------------
	bool hasTalent(Talent talent) const;
	int32_t pointsInTalent(Talent talent) const;
	// Java: public void upgradeTalent(Talent talent) (:381-389).
	void upgradeTalent(Talent talent);
	// Java: public int talentPointsSpent(int tier) (:391-397).
	int32_t talentPointsSpent(int32_t tier) const;
	// Java: public int talentPointsAvailable(int tier) (:399-407).
	int32_t talentPointsAvailable(int32_t tier) const;
	// Java: public int bonusTalentPoints(int tier) (:409-419).
	int32_t bonusTalentPoints(int32_t tier) const;

	// -----------------------------------------------------------------
	// Identity (:422-424).
	// -----------------------------------------------------------------
	spd::String className() const;

	// -----------------------------------------------------------------
	// Time (:822-842). Public shadows of Char's protected members, exactly
	// like Java (Char declares them protected, Hero overrides them public).
	// -----------------------------------------------------------------
	void spend(float time);
	void spendConstant(float time);
	void spendAndNextConstant(float time);
	void spendAndNext(float time);

	// -----------------------------------------------------------------
	// The turn (:844-1041).
	// -----------------------------------------------------------------
	bool act() override;

	// Java: public void busy() (:944-946)
	void busy();

	// Java: public void interrupt() (:996-1005)
	void interrupt();
	// Java: public void resume() (:1007-1012)
	void resume();

	// Java: public boolean canSelfTrample() (:1015-1023). Public like Java:
	// Toolbar's trample branch calls it. True only after ready() (or a move)
	// armed the flag and while standing on trample-able terrain.
	bool canSelfTrample();

	// Java: @Override public void next() (:2687-2691) -- a SHADOW here (see
	// the header note).
	void next();

	// Java: public Char attackTarget() (:1512-1514)
	Char* attackTarget();

	// Java: public void rest(boolean fullRest) (:1516-1532). Wired: the time
	// spend, HOLD_FAST and PATIENT_STRIKE; the wait status is a sprite seam.
	void rest(bool fullRest);

	// Java: public boolean handle( int cell ) (:1932-2020). Turns a selected
	// cell into the hero's queued HeroAction: alchemy, mob interact/attack,
	// mine, heap pickup/chest/buy, locked door, level transition, or move.
	// `cell == -1` is Java's "nothing selected" sentinel and returns false.
	// The stale-fieldOfView refresh goes through Dungeon::observe() (see the
	// .cpp seam); the MiningLevel/Pickaxe branch keeps Java's condition but
	// never fires while Pickaxe is unported.
	bool handle(int32_t cell);

	// -----------------------------------------------------------------
	// Visible enemies (:1726-1815).
	// -----------------------------------------------------------------
	int32_t visibleEnemies() const;
	spd::Ref<mobs::Mob> visibleEnemy(int32_t index) const;
	spd::ArrayList<spd::Ref<mobs::Mob>> getVisibleEnemies() const;

	// Java: public void checkVisibleMobs() (:1726-1803). Ported except the
	// UI-only QuickSlotButton.target crosshair update; target selection runs
	// through autoAim/Ballistica.
	void checkVisibleMobs();

	// -----------------------------------------------------------------
	// Experience (:2022-2128).
	// -----------------------------------------------------------------

	// Java: public void earnExp(int exp, Class source) (:2022-2120). `source`
	// is the dotted Java class name (nullptr == Java null), the -fno-rtti
	// reduction. Ported: the artifact/buff charge gains, the item and
	// furrow-counter shares, and the exp/level loop with its UI tail.
	void earnExp(int32_t exp, const char* sourceClassName);

	// Java: public int maxExp() (:2122-2124)
	int32_t maxExp() const;
	// Java: public static int maxExp(int lvl) (:2126-2128)
	static int32_t maxExp(int32_t lvl);

	// Java: public static int heroDamageIntRange(int min, int max)
	// (:713-719): the Thirteen Leaf Clover roll, else NormalIntRange. The
	// Random.Float() draw always happens, exactly like Java.
	static int32_t heroDamageIntRange(int32_t min, int32_t max);

	// Java: public boolean search(boolean intentional) (:2502-2651). Wired:
	// the talent radius/shape, Foresight's scan, the trap/secret probability
	// table, the cursed-talisman modifiers, level.discover, hunger and the
	// interrupt; GameScene and the sprite status are seams. Virtual like
	// Java, so a test double can replace it while exercising getCloser().
	virtual bool search(bool intentional);

	// -----------------------------------------------------------------
	// Char overrides. The Java bodies are ported with guarded refusals for
	// the unported gear/talents/UI; see Hero.cpp for each seam.
	// -----------------------------------------------------------------
	int32_t attackSkill(Char* target) override;
	// Java: @Override public boolean attack(Char enemy, float dmgMulti,
	// float dmgBonus, float accMulti) (:500-512). The 1-arg overload stays
	// Char's (Java declares it final).
	using Char::attack;
	bool attack(Char* enemy, float dmgMulti, float dmgBonus,
	            float accMulti) override;
	int32_t defenseSkill(Char* enemy) override;
	int32_t drRoll() override;
	int32_t damageRoll() override;
	int32_t attackProc(Char* enemy, int32_t damage) override;
	int32_t defenseProc(Char* enemy, int32_t damage) override;
	bool canSurpriseAttack() override;
	float speed() override;
	// Java: public int glyphLevel(Class<? extends Armor.Glyph> cls)
	// (:1626-1636). The class is the dotted name (-fno-rtti).
	int32_t glyphLevel(const char* glyphClassName) override;
	// Java: public String defenseVerb() (:617-644)
	spd::String defenseVerb() override;

	// Java: public boolean canAttack(Char enemy) (:751-...) -- not a Char
	// member in Java either; Mob has its own. Ported for the representable
	// branches, see Hero.cpp.
	bool canAttack(Char* enemy);

	void onAttackComplete() override;
	void onOperateComplete() override;

	// Java: public static interface Doom { public void onDeath(); }
	// (:2693-2695). Implemented by the death causes that carry their own
	// death handling (Burning, Poison, Corrosion, Hunger, ToxicGas, Chasm).
	class Doom {
	public:
		virtual ~Doom() = default;
		virtual void onDeath() = 0;
	};

	// Port addition: `if (cause instanceof Hero.Doom) ((Hero.Doom)
	// cause).onDeath();` -- Java's test-and-call, shared by die() and
	// reallyDie(). A null cause is Java's `cause == null` (no call).
	static void doomOnDeath(Doom* cause);

	// Port addition: `cause instanceof Hero.Doom` for the cause token the
	// port can carry (Char::DamageSource, dotted class names). -fno-rtti,
	// so each ported implementor is recognised by its Java name chain and
	// cast through its concrete type. Returns null for a non-Doom cause.
	static Doom* doomOf(const Char::DamageSource& cause);

	// Java: @Override public void die(Object cause) (:2183-2249). PARTIAL:
	// the ankh scan, the blessed revive and the unblessed WndResurrect window
	// are real, and the unblessed branch calls the Doom cause's onDeath()
	// exactly like Java; the tail reaches reallyDie. The cause is gone with
	// Char's parameterless die(), so the override resolves it from the last
	// damage() source (see the overload below).
	void die() override;

	// Port addition: the cause-carrying entry point die() forwards to.
	// Char::die() has no parameter in the port; damage() records its source
	// so the Java body still sees `cause`. A bare die() with no preceding
	// damage() has no cause at all -- Java's callers pass one explicitly
	// (die(null) in several places), and the port cannot recover it -- so
	// lastDamageSource_ is the best available token and is consumed here.
	void die(Doom* cause);

	// Port addition: carry an explicit cause into a direct die() call, for
	// callers that hold Java's `cause` but do not go through damage() (the
	// port's die() has no parameter). Resolves the cause through doomOf(),
	// so a Doom source runs Hero.Doom.onDeath exactly like Java's
	// `cause instanceof Hero.Doom` test. A non-Doom cause is Java's no-op.
	void die(const Char::DamageSource& cause);

	// Java: public static void reallyDie(Object cause) (:2253-2327). PARTIAL:
	// the level secret-discovery loop, Bones, observe/updateFog, the identify
	// pass, the item scatter, GhostHero, GameScene::gameOver, the DEATH sample,
	// the Doom cause's onDeath and Dungeon::deleteGame are real. The cause
	// token is the dotted class name (nullptr == Java's null) plus the Doom
	// object when the caller has one; when only the name is known it is
	// resolved through doomOf() at the onDeath site.
	static void reallyDie(const char* causeClassName, Doom* cause = nullptr);

	// Java: @Override public boolean isAlive() (:2328-2338) -- now a real
	// override (Char::isAlive is virtual in this batch).
	bool isAlive() const override;

	// Java: public void resurrect() (:2653-2685). Wired against the ported
	// LostInventory/HolyTome/holster activation; the UI tail is a seam.
	void resurrect();

	// Java: public void live() (:456-462).
	void live();

	// Java: public int tier() (:464-473) -- the avatar tier: 6 for class
	// armor, the armor's own tier otherwise, 0 with no armor. StatusPane
	// refreshes the avatar when it changes.
	int32_t tier();

	// -----------------------------------------------------------------
	// Java: public void damage(int dmg, Object src) (:1639-1724). The source
	// is Char's DamageSource token. PARTIAL: the plain-damage path (interrupt,
	// HP math, flash threshold) is ported; every unported buff/ring/UI branch
	// refuses (see Hero.cpp).
	// -----------------------------------------------------------------
	void damage(int32_t dmg, const Char::DamageSource& src) override;
	// Java: public void hitSound(float pitch) (:435-445). Complete: the weapon
	// branch and both unarmed branches (Force-ring pitch gate and the 1.1x
	// default) run Char::hitSound.
	void hitSound(float pitch) override;
	// Java: public boolean blockSound(float pitch) (:447-454). Complete: the
	// parry branch plays HIT_PARRY, the fallback is Char::blockSound (false).
	bool blockSound(float pitch) override;
	// Java: public float attackDelay() (:790-820)
	float attackDelay();
	// Java: public boolean shoot(Char enemy, MissileWeapon wep) (:475-498).
	// MissileWeapon is unported; the ported weapon base stands in.
	bool shoot(Char* enemy, items::KindOfWeapon* wep);

private:
	// Java: private Berserk berserk; (:2326) -- cached by isAlive(); mutable
	// because the port's isAlive() is const while Java's method is not.
	mutable spd::Ref<buffs::Berserk> berserk_;

	// Java: private boolean canSelfTrample = false; (:1014)
	bool canSelfTrample_ = false;

	// The last damage()'s source: Java's die(Object cause) parameter, which
	// Char::die() does not carry in the port. damage() records it; die()
	// resolves it to a Doom (if any) and consumes it. A bare die() with no
	// preceding damage() has no cause, and a later direct die() with its own
	// Java cause (e.g. Berserk calling target.die(this)) is attributed to the
	// last damage source instead -- the documented limitation of carrying
	// the token out of band. Callers that hold the cause can instead use the
	// die(const Char::DamageSource&) overload. Irreducible bare-die sites
	// (Java passes a non-Doom token or null): Berserk's target.die(this),
	// Brute/ArmoredBrute target.die(null), SmokeBomb ch.die(null),
	// YogDzewa's Actor.findChar(...).die(null).
	std::optional<Char::DamageSource> lastDamageSource_;

	// Java: RingOfForce.fightingUnarmed(this), reduced to the branches this
	// build can represent; refuses when a weapon needs RingOfForce's tables.
	bool fightingUnarmed();
	// Java: private boolean walkingToVisibleTrapInFog = false; (:1817)
	bool walkingToVisibleTrapInFog = false;
	// Java: private Char attackTarget; (:228) -- see the FIELD NAME MAP.
	Char* attackTarget_ = nullptr;
	// Java: private ArrayList<Mob> visibleEnemies; (:243)
	spd::ArrayList<spd::Ref<mobs::Mob>> visibleEnemies_;

	// Java: private void ready() (:948-994). The flag updates are real; the
	// UI calls are rendering-only, and the VaultLevel warning needs unported
	// classes (see Hero.cpp).
	void ready();

	// Java: private boolean actMove(HeroAction.Move action) (:1025-1041)
	bool actMove(HeroAction::Move& action);

	// Java: private boolean getCloser(int target) (:1819-1930). Headless: the
	// path/adjacency decisions, Chasm, GreaterHaste, Momentum and the move are
	// Java's; the sprite branch is the seam, and search() is the normal
	// virtual call.
	bool getCloser(int32_t target);

	// The curAction handlers (:1043-1467). Each is ported up to its
	// sprite/window seam (see Hero.cpp).
	bool actInteract(HeroAction::Interact& action);
	bool actBuy(HeroAction::Buy& action);
	bool actPickUp(HeroAction::PickUp& action);
	bool actOpenChest(HeroAction::OpenChest& action);
	bool actUnlock(HeroAction::Unlock& action);
	bool actMine(HeroAction::Mine& action);
	bool actTransition(HeroAction::LvlTransition& action);
	bool actAttack(HeroAction::Attack& action);
	bool actAlchemy(HeroAction::Alchemy& action);

	// Dungeon.level for the direct dereferences above: Java NPEs on null, the
	// port refuses loudly instead of dereferencing a null Ref.
	levels::Level& requireLevel();

	// Java NPEs/AIOOBEs on a null or stale fieldOfView; the port refuses.
	bool fovAt(int32_t cell) const;
};

}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
