// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Mob.java (1831 lines)
//
// WHAT THIS IS: the mob base class -- the AI state machine (Sleeping,
// Wandering, Investigating, Hunting, Fleeing, Passive and the Dwarven-vault
// stealth variants), detection, target selection, path-following
// (getCloser/getFurther), swarm-intelligence timing, ally holding/restoring,
// and the exact save format. The states are Java's non-static inner classes
// translated to nested C++ classes holding a `Mob&` owner; every field access
// Java wrote as an implicit outer access is `mob_.` here.
//
// PORTED IN FULL (logic identical):
//   * every field and its Java default (maxLvl is Hero.MAX_LEVEL-1 = 29;
//     Hero.MAX_LEVEL is 30, Hero.java:205);
//   * all AiState classes, including the stealth variants and the state
//     identity swaps in activateSteathGameplayBehaviour();
//   * detectionChance() for every state, swarmAlertRange(), fixTime(float),
//     chooseEnemy(), aggro/clearEnemy/isTargeting/heroShouldInteract,
//     surprisedBy(), canAttack(), cellIsPathable(), getCloser(),
//     getFurther(), beckon(), holdAllies()/restoreAllies()/clearHeldAllies();
//   * storeInBundle/restoreFromBundle with Java's exact keys, including the
//     conditional stealth keys, and restoreEnemy();
//   * act()'s state-machine drive and move()'s path bookkeeping.
//
// SEAMS (function pointers / reduced signatures, in the port's established
// style -- see Actor.h, Char.h, Level.h):
//   * Dungeon.hero -- Hero is only partially ported. Dungeon::heroChar() (see
//     Dungeon.h) is the readable Char view; a test may install a stand-in.
//     Where Java would dereference a null hero, the headless policy is
//     documented at each site: a *query* that only gates a hero-owned effect
//     takes Java's "hero has nothing" value, while an *effect on the hero*
//     refuses loudly. Hero-only reads (lvl, talents) go through the real
//     Dungeon::hero field instead.
//   * Buff classes -- the exact dotted Java names via Char::buff(name)
//     (Buff.h's -fno-rtti rule). Unported buffs can only be attached by test
//     doubles; branches that need their unported members refuse loudly.
//   * sprite -- CharSprite is ported (sprites/CharSprite.*). The port never
//     lets a mob set Char::sprite itself: GameScene owns the scene sprites and
//     links them visually, while Mob::sprite() keeps a session instance per
//     mob for callers outside the scene (released when the mob is destroyed).
//     Visual call sites still guard `sprite == nullptr` and refuse loudly with
//     a non-null sprite whose method is not ported.
//   * Object parameters (damage src, die cause) -- -fno-rtti has no
//     getClass(); damage() takes the dotted class name. die() keeps Char's
//     parameterless signature (Char.h documents the same drop) and the
//     cause-dependent prelude is part of the documented refusal.
//   * Items -- Item and Generator are ported. Java's single `loot` Object is
//     split into typed slots (see the field note in the class): the Class form
//     is the dotted name, the Generator.Category form is an optional enum, and
//     the Item-instance form is not represented (no mob can store one; the
//     mobs that assign an Item in Java express it through the Class slot and
//     their own createLoot()).
//
// LOUD, DOCUMENTED STUBS (each names the Java lines and what to port):
//   an unregistered loot class, sprite() for a spriteClass with no C++
//   sprite, and every branch that mutates the hero without a hero to mutate.
//
// OWNERSHIP: Mob is Ref-owned (Char's enable_shared_from_this). `enemy` and
// `recentlyAttackedBy` are non-owning raw Char pointers, exactly like Java
// references that are also owned by the level/scheduler (compare
// Buff::target). `heldAllies` holds Refs: it deliberately keeps allies alive
// while they are outside level.mobs, which is what Java's ArrayList did for
// the GC.
//
// NAME DEVIATIONS (field/method pairs C++ cannot express): `lootChance` the
// field becomes lootChance_ (the method keeps Java's name), like Char's
// properties_.
#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_map.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"

namespace spd {
namespace game {
namespace com {

// com.watabou.noosa.tweeners.AlphaTweener -- the stealth shadow's fade-out.
namespace watabou {
namespace noosa {
namespace tweeners {
class AlphaTweener;
}  // namespace tweeners
}  // namespace noosa
}  // namespace watabou

namespace shatteredpixel {
namespace shatteredpixeldungeon {

// Unported dependencies, forward-declared in their Java packages.
namespace items {
class Item;
}  // namespace items
namespace levels {
class Level;
}  // namespace levels
namespace actors {
namespace sprites {
class CharSprite;
}  // namespace sprites
}  // namespace actors

namespace actors {
namespace mobs {

class Mob : public Char {
public:
	// Java: public interface AiState { boolean act(boolean enemyInFOV,
	//                                             boolean justAlerted); }
	// (:1216-1218)
	class AiState {
	public:
		virtual ~AiState() = default;
		virtual bool act(bool enemyInFOV, bool justAlerted) = 0;
	};

	Mob();
	// Releases this mob's session sprite from the sprite pool (see sprite()),
	// clearing the sprite's Char back-pointer first so no ref outlives its mob.
	~Mob() override;

	// -----------------------------------------------------------------
	// Fields (:119-143).
	// -----------------------------------------------------------------

	// Java: public AiState SLEEPING/HUNTING/INVESTIGATING/WANDERING/
	// FLEEING/PASSIVE (:119-124), public AiState state = SLEEPING (:125).
	// The state objects are per-instance (Java inner classes capture the
	// outer mob), and comparisons are Java's identity comparisons --
	// Ref equality is identity.
	spd::Ref<AiState> SLEEPING;
	spd::Ref<AiState> HUNTING;
	spd::Ref<AiState> INVESTIGATING;
	spd::Ref<AiState> WANDERING;
	spd::Ref<AiState> FLEEING;
	spd::Ref<AiState> PASSIVE;
	spd::Ref<AiState> state;

	// Java: public Class<? extends CharSprite> spriteClass; (:127). The
	// dotted Java class name; Mob::newSprite() resolves it through the sprite
	// registry in Mob.cpp.
	const char* spriteClass = nullptr;

	// Java: protected int target = -1; (:129)
	int32_t target = -1;

	// Java: public int defenseSkill = 0; (:131) -- trailing underscore:
	// Java also has a method named defenseSkill(Char) and C++ cannot have
	// both spellings in one class.
	int32_t defenseSkill_ = 0;

	// Java: public int EXP = 1; (:133)
	int32_t EXP = 1;

	// Java: public int maxLvl = Hero.MAX_LEVEL-1; (:134) -- 29, because
	// Hero.MAX_LEVEL is 30 (Hero.java:205).
	int32_t maxLvl = 29;

	// Java: protected Char enemy; (:136). Non-owning, see the header.
	Char* enemy = nullptr;
	// Java: protected int enemyID = -1; (:137) -- save/restore only.
	int32_t enemyID = -1;
	// Java: protected boolean enemySeen; (:138)
	bool enemySeen = false;
	// Java: protected boolean alerted = false; (:139)
	bool alerted = false;

	// Java: protected static final float TIME_TO_WAKE_UP = 1f; (:141)
	static constexpr float TIME_TO_WAKE_UP = 1.0f;

	// Java: protected boolean firstAdded = true; (:143)
	bool firstAdded = true;

	// Java: protected boolean intelligentAlly = false; (:355)
	bool intelligentAlly = false;

	// -----------------------------------------------------------------
	// Scheduler hook (:144-152).
	// -----------------------------------------------------------------
	void onAdd() override;

	// -----------------------------------------------------------------
	// Save (:154-256). Keys are Java's verbatim.
	// -----------------------------------------------------------------
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: public void restoreEnemy() (:254-256)
	void restoreEnemy();

	// -----------------------------------------------------------------
	// Sprite (:258-260).
	// -----------------------------------------------------------------
	// Java: public CharSprite sprite() { return Reflection.newInstance(
	//     spriteClass); } -- a NEW instance on every call. The scene owns the
	// mob's real sprite through Char::sprite (GameScene links it), so when
	// that field is set this returns it -- Java's single sprite field stays
	// authoritative. Otherwise the port keeps one session instance alive per
	// mob, keyed by the mob object, so repeated calls return the same
	// instance. The Mob destructor erases that entry (and clears its
	// back-pointer), so no pooled sprite outlives its mob. With no C++ sprite
	// for spriteClass the call refuses loudly, exactly like the unported-class
	// policy.
	virtual actors::sprites::CharSprite* sprite();

	// Port-only: number of live session sprites held by the pool. Lets tests
	// pin reuse and release-on-destruction without reaching into Mob.cpp.
	static int sessionSpriteCount();

	// Port-only: Java's sprite() is Reflection.newInstance(spriteClass), i.e.
	// a NEW instance on every call. The port's sprite() instead hands out one
	// session-owned instance (Char::sprite is a raw pointer, see Mob.cpp);
	// this factory keeps Java's "new instance" half for callers that own their
	// sprite (BossHealthBar's skull: Java `skull = boss.sprite()`), and
	// returns null instead of refusing when spriteClass has no C++ sprite.
	spd::Ref<actors::sprites::CharSprite> newSprite();

	// -----------------------------------------------------------------
	// The turn (:262-313).
	// -----------------------------------------------------------------
	bool act() override;

	// Java: public int swarmAlertRange() (:341-344)
	int swarmAlertRange();

	// Java: @Override public void fixTime(float decrement) (:346-352).
	//
	// C++ SHADOW, NOT AN OVERRIDE: Actor::fixTime(float) is non-virtual
	// (frozen Actor.h; the same divergence Char.h documents for spend()),
	// so Actor::fixTime()'s static loop binds the base and skips the
	// swarm-time adjustment. Direct calls on a Mob dispatch here. Retire
	// this note when Actor.h's time-math members become virtual.
	void fixTime(float decrement);

	// -----------------------------------------------------------------
	// Targeting (:357-524).
	// -----------------------------------------------------------------
	virtual Char* chooseEnemy();

	// Java: @Override public boolean add(Buff buff) (:526-540)
	bool add(const spd::Ref<buffs::Buff>& buff) override;

	// Java: @Override public boolean remove(Buff buff) (:542-557)
	bool remove(const spd::Ref<buffs::Buff>& buff) override;

	// Java: protected boolean canAttack(Char enemy) (:559-569)
	virtual bool canAttack(Char* enemy);

	// -----------------------------------------------------------------
	// Movement (:571-727).
	// -----------------------------------------------------------------
	bool getCloser(int target);
	bool getFurther(int target);

	// Java: @Override public void move(int step, boolean travelling)
	// (:732-780) -- the stealth movement-shadow visuals (a second sprite of
	// this mob's class plus its alpha fade) are ported; see Mob.cpp.
	void move(int step, bool travelling) override;

	// Port-only accessors for Java's `CharSprite movementShadow;
	// AlphaTweener shadowFade;` fields (:729-730). The state lives in a side
	// table in Mob.cpp keyed by this mob (a data member would change the
	// class layout every other mob TU is compiled against); ~Mob releases it.
	actors::sprites::CharSprite* movementShadow() const;
	watabou::noosa::tweeners::AlphaTweener* shadowFade() const;

	// Java: @Override public void updateSpriteState() (:782-788)
	void updateSpriteState() override;

	// Java: public float attackDelay() (:790-794)
	virtual float attackDelay();

	// Java: protected boolean doAttack(Char enemy) (:796-808). With a linked
	// sprite and either sprite visible, the attack animation plays and the
	// action completes later through onAttackComplete(); otherwise (or
	// headless) it is attack(enemy) + Invisibility.dispel(this) +
	// spend(attackDelay()).
	bool doAttack(Char* enemy);

	// Java: @Override public void onAttackComplete() (:810-816)
	void onAttackComplete() override;

	// Java: @Override public int defenseSkill(Char enemy) (:818-840)
	int32_t defenseSkill(Char* enemy) override;

	// Java: @Override public int defenseProc(Char enemy, int damage)
	// (:842-900), with the unported branches made loud (see Mob.cpp).
	int32_t defenseProc(Char* enemy, int32_t damage) override;

	// Java: @Override public float speed() (:902-905)
	float speed() override;

	// Java: public final boolean surprisedBy(Char enemy) (:907-909)
	bool surprisedBy(Char* enemy);
	// Java: public boolean surprisedBy(Char enemy, boolean attacking)
	// (:911-915)
	virtual bool surprisedBy(Char* enemy, bool attacking);

	// Java: public boolean heroShouldInteract() (:917-920)
	bool heroShouldInteract();

	// Java: public void aggro(Char ch) (:922-927)
	void aggro(Char* ch);

	// Java: public void clearEnemy() (:929-933)
	void clearEnemy();

	// Java: public boolean isTargeting(Char ch) (:935-937)
	bool isTargeting(Char* ch);

	// Java: @Override public void damage(int dmg, Object src) (:939-963).
	// The port takes Char's DamageSource token (-fno-rtti). The prelude is
	// ported; the source-type branches that need Wand/ClericSpell/
	// ArmorAbility refuse loudly.
	void damage(int32_t dmg, const Char::DamageSource& src) override;

	// Java: @Override public void destroy() (:966-1020). The Char part, the
	// level.mobs removal and the hero tail (MindVision reveal, Statistics/
	// Badges/Bestiary/AscensionChallenge, Hero::earnExp, vault ring IDing,
	// MonkEnergy) are ported; only the floating "+exp" sprite effect is
	// skipped. A heroChar stand-in without the real Dungeon.hero refuses the
	// enemy tail loudly.
	void destroy() override;

	// Java: @Override public void die(Object cause) (:1022-1074). The cause
	// is Char's in-flight token (Char::deathCause()): the Chasm EXP halving,
	// the hurt-assist tracker, the Lethal Momentum/Haste talent triggers and
	// the SoulMark Wraith spawn are ported. The bare-class-token limit for
	// Weapon/Weapon.Enchantment causes is Char.h's.
	void die() override;

	// -----------------------------------------------------------------
	// Loot (:1076-1166).
	// -----------------------------------------------------------------

	// Java: public float lootChance() (:1076-1095). With no hero, the
	// ring/talent/trinket multipliers are all 1 (no belongings can exist),
	// so the raw field is exact. With a live hero the full multiplier chain
	// runs: RingOfWealth's Wealth buff, the BountyHunter/Preparation talent
	// bonus and ShardOfOblivion. Virtual like Java: a subclass may override
	// it and rollToDropLoot() dispatches.
	virtual float lootChance();

	// Java: public void rollToDropLoot() (:1097-1134). The level gate and
	// the RNG draw are real; the drop, ring, lucky and soul-eater tails
	// refuse (see Mob.cpp). Virtual like lootChance() and createLoot(): a
	// subclass (CausticSlime, Thief, ...) overrides it and die() dispatches
	// polymorphically.
	virtual void rollToDropLoot();

	// Java: protected Object loot = null; (:1136). One Java slot holding one
	// of three runtime forms; -fno-rtti cannot inspect an Object, so the port
	// keeps typed slots:
	//   * loot         -- the Class<? extends Item> form, dotted Java name
	//                     (Gnoll/Crab already use it);
	//   * lootCategory -- the Generator.Category form.
	// The Item-instance form is not represented: no mob can store one, so
	// createLoot() returns null for the empty slots, exactly like Java's
	// else branch for a null slot.
	const char* loot = nullptr;
	std::optional<items::Generator::Category> lootCategory;

	// Java: protected float lootChance = 0; (:1137) -- trailing underscore:
	// Java also has a method named lootChance().
	float lootChance_ = 0.0f;

	// Java: public Item createLoot() (:1140-1166). The Class and
	// Generator.Category forms are ported; the Item-instance form refuses
	// (see Mob.cpp).
	virtual spd::Ref<items::Item> createLoot();

	// Java: public float spawningWeight() (:1169-1171) -- 1 by default.
	virtual float spawningWeight();

	// Java: public boolean reset() (:1173-1175) -- false by default.
	virtual bool reset();

	// Java: public void beckon(int cell) (:1177-1185)
	void beckon(int cell);

	// Java: public String name() -- resolved from javaClassName() through
	// Mob's message chain instead of Char's missing "name" key.
	spd::String name() override;

	// Java: public String description() (:1187-1189) -- Messages.get(this,
	// "desc") resolved from javaClassName() through the Mob message chain.
	virtual spd::String description();

	// Port seam for Java's Messages.get(this, ...): the MessageClass chain of
	// this mob's runtime class -- javaClassName() followed by Mob's own Java
	// ancestors (Mob -> Char -> Actor -> Object). Intermediate mob superclasses
	// are not representable without RTTI.
	const messages::MessageClass* messageClass() const;

	// Java: public String info() (:1191-1199) -- description() plus every
	// ChampionEnemy buff's name/desc.
	virtual spd::String info();

	// Java: public void notice() (:1201-1203)
	virtual void notice();

	// Java: public void yell(String str) (:1205-1208)
	void yell(const spd::String& str);

	// Java: public Notes.Landmark landmark() (:1212-1214). Notes is
	// unported; the port returns the dotted Java class name of the landmark,
	// or nullptr for Java's null. Base: nullptr, exactly Java.
	virtual const char* landmark();

	// -----------------------------------------------------------------
	// Stealth gameplay (the dwarven vault) (:1554-1730). The state swaps
	// and detection logic are real; the hero-notification visuals refuse.
	// -----------------------------------------------------------------
	void activateSteathGameplayBehaviour();
	void setupStealthGameplayWanderPositions(
		const std::vector<int32_t>& wanderPositions, int startingIdx);

	// -----------------------------------------------------------------
	// Allies (:1732-1829).
	// -----------------------------------------------------------------
	static void holdAllies(levels::Level& level);
	static void holdAllies(levels::Level& level, int holdFromPos);
	static void restoreAllies(levels::Level& level, int pos);
	static void restoreAllies(levels::Level& level, int pos, int gravitatePos);
	static void clearHeldAllies();

	// -----------------------------------------------------------------
	// The AiState classes. Java's inner classes; each holds its outer Mob.
	// Java declares them protected, the port keeps them public so tests and
	// subclasses can name the states and their TAG constants (which are
	// public in Java anyway).
	// -----------------------------------------------------------------

	class Sleeping : public AiState {
	public:
		static constexpr const char* TAG = "SLEEPING";
		explicit Sleeping(Mob& mob) : mob_(mob) {}
		bool act(bool enemyInFOV, bool justAlerted) override;

	protected:
		// chance is 1 in (distance + stealth)
		virtual float detectionChance(Char* enemy);
		virtual void awaken(bool enemyInFOV);
		Mob& mob_;
	};

	class Wandering : public AiState {
	public:
		static constexpr const char* TAG = "WANDERING";
		explicit Wandering(Mob& mob) : mob_(mob) {}
		bool act(bool enemyInFOV, bool justAlerted) override;

		// Java: protected int randomDestination() (:1350-1352). Public in
		// C++: other nested states (Hunting, Investigating) call it and
		// C++ nested classes are not friends of each other.
		virtual int randomDestination();

	protected:
		// chance is 1 in (distance/2 + stealth)
		virtual float detectionChance(Char* enemy);
		virtual bool noticeEnemy();
		bool continueWandering();
		Mob& mob_;
	};

	class Investigating : public Wandering {
	public:
		static constexpr const char* TAG = "INVESTIGATING";
		explicit Investigating(Mob& mob) : Wandering(mob) {}
		bool act(bool enemyInFOV, bool justAlerted) override;
	};

	class Hunting : public AiState {
	public:
		static constexpr const char* TAG = "HUNTING";
		explicit Hunting(Mob& mob) : mob_(mob) {}
		bool act(bool enemyInFOV, bool justAlerted) override;

	protected:
		bool handleRecentAttackers();
		// prevents rare infinite loop cases
		bool recursing = false;
		bool handleUnreachableTarget(bool enemyInFOV, bool justAlerted);
		Mob& mob_;
	};

	class Fleeing : public AiState {
	public:
		static constexpr const char* TAG = "FLEEING";
		explicit Fleeing(Mob& mob) : mob_(mob) {}
		bool act(bool enemyInFOV, bool justAlerted) override;

	protected:
		virtual void escaped();
		virtual void nowhereToRun();
		Mob& mob_;
	};

	class Passive : public AiState {
	public:
		static constexpr const char* TAG = "PASSIVE";
		explicit Passive(Mob& mob) : mob_(mob) {}
		bool act(bool enemyInFOV, bool justAlerted) override;

	protected:
		Mob& mob_;
	};

	class StealthGameplayInvestigating : public Investigating {
	public:
		explicit StealthGameplayInvestigating(Mob& mob) : Investigating(mob) {}
		bool act(bool enemyInFOV, bool justAlerted) override;

	protected:
		float detectionChance(Char* enemy) override;
	};

	class StealthGameplayWandering : public Wandering {
	public:
		explicit StealthGameplayWandering(Mob& mob) : Wandering(mob) {}
		bool act(bool enemyInFOV, bool justAlerted) override;

	protected:
		float detectionChance(Char* enemy) override;
		bool noticeEnemy() override;
		int randomDestination() override;
	};

	class StealthGameplaySleeping : public Sleeping {
	public:
		explicit StealthGameplaySleeping(Mob& mob) : Sleeping(mob) {}
		bool act(bool enemyInFOV, bool justAlerted) override;

	protected:
		void awaken(bool enemyInFOV) override;
		// chance is 1 in (distance + stealth)^2, 0 below 10%
		float detectionChance(Char* enemy) override;
	};

private:
	// Java: private static final String STATE/SEEN/TARGET/MAX_LVL/ENEMY_ID/
	// SWARM_TIME/USING_STEALTH/INVEST_TURNS/WANDER_POSITIONS/WANDER_POS_IDX
	// -- the save keys live in Mob.cpp, verbatim.

	// Java's `sprite` FIELD (Char) is hidden inside Mob by the port's
	// sprite() factory (Java's method). A base-qualified read spells it; a
	// direct `sprite` would name the method overload set.
	actors::sprites::CharSprite* spriteField() const;

	// The AI's direct fieldOfView reads: Java NPEs/AIOOBEs on a null or stale
	// array, the port refuses loudly.
	bool fovAt(int pos) const;

	// Dungeon.level for the AI's direct dereferences: Java NPEs when it is
	// null, the port refuses loudly instead of dereferencing a null Ref.
	levels::Level& requireLevel();

	// Java: private boolean cellIsPathable(int cell) (:571-589)
	bool cellIsPathable(int cell);

	// Java: private float timeSeenAt = Float.MAX_VALUE; (:315)
	float timeSeenAt;

	// Java: protected void processSwarmIntel(boolean enemyInFOV)
	// (:317-339)
	void processSwarmIntel(bool enemyInFOV);

	// Java: private boolean usingStealthGamePlay; (:1582)
	bool usingStealthGamePlay = false;
	// Java: private int investigatingTurns; (:1585)
	int32_t investigatingTurns = 0;
	// Java: private int wanderPosIdx = 0; (:1616) and private int[]
	// wanderPositions; (:1617). std::nullopt is Java's null array.
	int32_t wanderPosIdx = 0;
	std::optional<std::vector<int32_t>> wanderPositions;

	// Java: protected ArrayList<Char> recentlyAttackedBy = new ArrayList<>();
	// (:1357). Non-owning pointers, see the header.
	spd::ArrayList<Char*> recentlyAttackedBy;

	// Java: private static ArrayList<Mob> heldAllies = new ArrayList<>();
	// (:1732)
	static spd::ArrayList<spd::Ref<Mob>> heldAllies;

protected:
	// The Ref `this` needs wherever Java passed the Mob into the Level
	// containers (mobs.remove/add take Ref<Mob>) or into UI state
	// (BossHealthBar::assignBoss). Unmanaged instances are outside the
	// ownership contract and refuse loudly.
	spd::Ref<Mob> selfRef();
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
