// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.Char
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   Char.java (1468 lines)
// for everything the scheduler, the buff system and the save format touch:
//
//   * the state fields the ported code reads (:168-195, :1296, :1139),
//   * the Actor seam (asChar/charPos/charBuffs) Actor.h's contract requires,
//   * the buff container with Java LinkedHashSet semantics and the exact
//     query family (:1183-1218),
//   * add()/remove()/onRemove()/updateSpriteState() (:1220-1281) with the
//     unported gates turned into loud refusals,
//   * destroy()/die()/isAlive()/isActive() (:1094-1147) with the tracker
//     interactions preserved through the buffObject() seam,
//   * resist()/isImmune() (:1352-1394) over the ported subset of sources,
//   * storeInBundle/restoreFromBundle (:339-366) with Java's exact keys.
//
// REMAINING SEAMS (everything else is ported; each seam is a loud refusal or
// a documented no-op, never a silent half-apply):
//   * the sprite/UI layer: the MobSprite falling tail of die(). attack()'s
//     hit/miss status lines (with the tracked hitMissIcon) and damage()'s
//     status/icon block ARE ported against the real CharSprite back-reference;
//     attack()'s hit/block/miss/parry sounds go through hitSound()/
//     blockSound() (Char.h declares them, Hero overrides them).
//     move()/moveSprite()/interact()/die() and add()'s announce block are
//     ported against the same back-reference.
//   * interact()'s Dungeon.observe() (a loud stub unless a test hook is
//     installed) and GameScene.updateFog() (rendering only).
// Wired in this wave: throwItems(), name(), canInteract(), interact(),
// speed()'s glyph factors, stealth(), the Property resistance/immunity
// tables + RingOfElements, every attack()/hit()/defenseProc() gameplay
// factor, damage()'s LifeLink split, ChampionEnemy factors,
// Charm/Dread recover, Frost/MagicalSleep detach, AntiMagic, BrokenSeal,
// Vorpal/Sickle bleed, Kinetic conservation, Grim and the DeathMark hook --
// plus the combat feedback
// (hitMissIcon tracking, miss/assassinated/executed status lines, the
// floating-damage icon block, the bleed splash and Grim's emitter burst).
//
// REPRESENTATION DECISIONS (each pinned where it happens):
//   * `sprite` keeps its Java name and type (CharSprite*): a non-owning
//     back-reference. The sprite's owner is the scene's mobs group; the
//     sprite clears this pointer in destroy(), and Java's Char.die forwards
//     to sprite.die(). A null sprite means the headless world (no scene).
//   * `Alignment` defaults to NEUTRAL: Java's field default is null, which
//     an enum class cannot express, and NEUTRAL is what every char that
//     never assigns one behaves as.
//   * `fieldOfView` is BoolArray (BArray.h), the port-wide Java boolean[]
//     representation, empty == Java's null. (An earlier batch had
//     std::vector<bool> here; changed when Level::updateFieldOfView -- which
//     takes the very same array -- landed: std::vector<bool> is a bit proxy
//     and cannot be handed to BArray/ShadowCaster. Type change only, no
//     behaviour changed.)
//   * the private `buffs` field becomes `buffs_`: Java names both a field
//     and a method `buffs`, and C++ cannot.
//   * Java's every-method-is-virtual: add(Buff)/remove(Buff)/
//     updateSpriteState()/destroy()/die() are virtual here because Mob
//     overrides exactly those (Mob.java:527, :543, :783, :967, :1023). The
//     earlier batch left them non-virtual when no subclass existed; making
//     them virtual changes no current behaviour and restores Java's dispatch.
//
// C++ SHADOW vs VIRTUAL, spend/spendConstant (see the declarations below):
// frozen Actor.h declares the time-math members non-virtual, so these are
// shadows, not overrides; the divergence note lives with them.
//
// OWNERSHIP: Java's Char is GC-owned and the buffs set pins its buffs. The
// port's Char is Ref-owned (std::enable_shared_from_this; construct with
// spd::makeRef / the registry factory, exactly like every other actor), the
// buffs set holds spd::Ref<Buff> (Java's set pins, a shared_ptr pins), and
// Buff::target stays a raw non-owning Char* (compat.h keeps parent->child
// links owning; Char->buff owns, buff->target borrows, like Actor.h's
// current_).
#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_map.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {

// Forward declarations only. Buff is completed by
// actors/buffs/Buff.h (which includes this file -- never the other way
// around); CharSprite belongs to the unported sprites package and is only
// ever null-tested here.
namespace buffs {
class Buff;
}
namespace sprites {
class CharSprite;
}
namespace hero {
class Hero;
}
namespace mobs {
class Mob;
}

class Char : public Actor, public std::enable_shared_from_this<Char> {
public:
	// Java: public static int INFINITE_ACCURACY = 1_000_000; (:612) /
	// public static int INFINITE_EVASION = 1_000_000; (:613)
	static constexpr int32_t INFINITE_ACCURACY = 1000000;
	static constexpr int32_t INFINITE_EVASION = 1000000;

	// -----------------------------------------------------------------
	// Java's `Object src` for damage()/die(), represented without RTTI.
	//
	// The Java body asks exactly three questions of src: getClass(), and
	// `src instanceof Char` / `src instanceof Buff` (LifeLink, Hunger,
	// the weapon trackers). So the token carries:
	//   * className -- src.getClass().getName() (never null);
	//   * character -- src when it is a Char (the Java cast), else null;
	//   * buff      -- src when it is a Buff (non-owning: Java's caller
	//                  kept it alive for the duration of the call), else
	//                  null. It lets isImmune()/resist() keep Java's
	//                  isAssignableFrom semantics for buff sources.
	// Constructors are implicit for Char&/Buff& (Java passes them
	// directly) and explicit for a bare class name.
	// -----------------------------------------------------------------
	struct DamageSource {
		const char* className;
		Char* character;
		const buffs::Buff* buff;

		DamageSource(Char& src);
		DamageSource(const buffs::Buff& src);
		explicit DamageSource(const char* javaClassName);

		// Java's `src instanceof Name`: the buff instance answers with its
		// full isInstanceOf chain; a bare class name matches exactly.
		bool isInstanceOf(const char* javaClassName) const;
	};

	// Java: public int pos = 0; (:168).
	int32_t pos = 0;

	// Java: public CharSprite sprite; (:170). Non-owning: the scene's mobs
	// group owns the sprite, the sprite clears this back-reference when it is
	// destroyed.
	sprites::CharSprite* sprite = nullptr;

	// Java: public int HT; (:172) / public int HP; (:173).
	int32_t HT = 0;
	int32_t HP = 0;

	// Java: protected float baseSpeed = 1; (:175). speed() (ported) reads
	// it as the base for the buff factors.
	float baseSpeed = 1.0f;

	// Java: public int paralysed = 0; (:178) / public boolean rooted
	// (:179) / public boolean flying (:180) / public int invisible (:181).
	int32_t paralysed = 0;
	bool rooted = false;
	bool flying = false;
	int32_t invisible = 0;

	// Java (:184-188): public enum Alignment { ENEMY, NEUTRAL, ALLY }.
	enum class Alignment { ENEMY, NEUTRAL, ALLY };

	// Java: public Alignment alignment; (:189) -- null in Java until
	// assigned; see the header comment for why the default is NEUTRAL.
	Alignment alignment = Alignment::NEUTRAL;

	// Java: public int viewDistance = 8; (:191).
	int32_t viewDistance = 8;

	// Java: public boolean[] fieldOfView = null; (:193). BoolArray, see the
	// representation note above.
	spd::game::com::watabou::utils::BoolArray fieldOfView;

	// Java (:1296): protected int previousPos = -1.
	int32_t previousPos = -1;

	// Java (:1139): public boolean deathMarked = false.
	bool deathMarked = false;

	// Java: public boolean needsShieldUpdate = true; (:792) and
	// public boolean needsIncomingDOTUpdate = true; (:809). Set by the
	// shield/DOT buffs whenever their contribution changes; shielding()/
	// incomingDOT() cache while it is false.
	bool needsShieldUpdate = true;
	bool needsIncomingDOTUpdate = true;

	// -----------------------------------------------------------------
	// The Actor.h Char seam. asChar()/charPos() are trivial reads; both
	// stay inline. charBuffs() lives in Char.cpp because building
	// std::vector<Ref<Actor>> out of the buffs set needs a complete Buff.
	// -----------------------------------------------------------------
	Char* asChar() override { return this; }
	int32_t charPos() const override { return pos; }
	std::vector<spd::Ref<Actor>> charBuffs() const override;

	// -----------------------------------------------------------------
	// act() (:197-209) -- resize fieldOfView, refresh it, throw items when
	// IMMOVABLE. Java's Char.act returns false (the Actor loop's "do not
	// keep processing"); Mob::act calls it for the FOV side effect only.
	// throwItems() is a loud refusal (see the NOT PORTED list).
	// -----------------------------------------------------------------
	bool act() override;

	// -----------------------------------------------------------------
	// Name and interaction (:228-310). All three are virtual because Java's
	// methods are and subclasses override them (Mimic overrides name() and
	// interact(), NPC overrides interact()).
	// -----------------------------------------------------------------
	// Java: public String name() (:228-230) -- Messages.get(this, "name").
	// The port's message chain is Char's own (Object -> Actor -> Char); a
	// subclass with a different chain overrides name() like Mimic does.
	virtual spd::String name();

	// Java: public boolean canInteract(Char c) (:232-243).
	virtual bool canInteract(Char* c);

	// Java: public boolean interact(Char c) (:246-310). The position swap is
	// ported; sprite moves, Dungeon.observe() and GameScene.updateFog() are
	// the documented seams (see Char.cpp).
	virtual bool interact(Char* c);

	// -----------------------------------------------------------------
	// Buff queries (:1183-1218). Java passes Class objects; with -fno-rtti
	// the "class" IS the dotted Java name, so:
	//   * buff(name)      -- exact class match (Java b.getClass() == c);
	//   * buffs()         -- the whole set, in insertion order;
	//   * buffs(name)     -- every buff assignable from that class (Java
	//                        c.isInstance(b)), via Buff::isInstanceOf;
	//   * an empty Ref is Java's null.
	// Java's HashSet return order was never stable; the compat
	// LinkedHashSet's insertion order is (java_map.h's pinned decision).
	// -----------------------------------------------------------------
	spd::LinkedHashSet<spd::Ref<buffs::Buff>> buffs() const;
	spd::LinkedHashSet<spd::Ref<buffs::Buff>> buffs(const char* buffName) const;
	spd::Ref<buffs::Buff> buff(const char* buffName) const;

	// Java: public synchronized boolean isCharmedBy(Char) (:1210-1218).
	// Non-const reference: Java's ch.id() can lazily allocate on the
	// argument, and Actor::id() is not const.
	bool isCharmedBy(Char& ch) const;

	// -----------------------------------------------------------------
	// Membership (:1220-1281). Java passes the buff object; the port
	// passes its Ref (Buff::attachTo hands out selfRef()). Virtual:
	// Mob overrides both (Mob.java:527, :543).
	// -----------------------------------------------------------------
	virtual bool add(const spd::Ref<buffs::Buff>& buff);
	virtual bool remove(const spd::Ref<buffs::Buff>& buff);
	void remove(const char* buffName);
	virtual void updateSpriteState();

	// -----------------------------------------------------------------
	// Death (:1094-1147). Java's die(Object src) skips the sprite death for
	// a Chasm source; die(const DamageSource&) carries that token to the
	// virtual override point die() (see deathCause()). The `sprite instanceof
	// MobSprite` check runs through MobSprite::asMobSprite() (the -fno-rtti
	// identity stand-in) and the MobSprite.fall() tail is ported -- see die()
	// in Char.cpp. Virtual: Mob overrides both (Mob.java:967 destroy,
	// :1023 die).
	// -----------------------------------------------------------------
	virtual void destroy();
	virtual void die();

	// Java: die(Object src) with the cause token. Not virtual: the port's
	// override point stays the parameterless die() every subclass already
	// overrides; this entry point records the token and forwards to it, so
	// Char::die() can skip the sprite block for a Chasm source and a
	// subclass override can read deathCause() to reproduce Java's cause
	// tests (Mob's Chasm EXP halving, Ghoul's life-link skip, ...).
	void die(const DamageSource& src);

	// The cause passed to the in-flight die(), or null when die() was called
	// directly (the port's bare call sites have no Java cause to give).
	const DamageSource* deathCause() const { return deathCause_; }
	// Java's isAlive() is virtual and Hero overrides it (Berserk keeps a
	// 0-HP hero alive, Hero.java:2328-2338); the port makes it virtual so
	// Char::damage's die() decision dispatches like Java.
	virtual bool isAlive() const;
	bool isActive() const;

	// -----------------------------------------------------------------
	// Effectiveness (:1352-1394). Java takes the effect's Class; the port
	// takes the effect INSTANCE (its javaClassName()/isInstanceOf() answer
	// the class questions), because that is what every ported call site
	// holds: Buff::attachTo passes the fresh buff, Buff's statics pass the
	// fresh instance. Sources consulted: the char's own set, the Property
	// tables, every attached buff's set, and RingOfElements (Brimstone is a
	// glyphLevel clause in isImmune).
	//
	// The DamageSource overloads are the same queries for damage()'s src
	// token: when the token carries a Buff instance the full isInstanceOf
	// semantics apply; a bare class name matches exactly (documented in
	// Char.cpp).
	// -----------------------------------------------------------------
	float resist(const buffs::Buff& effect) const;
	// Both isImmune overloads are virtual because Java subclasses override
	// isImmune(Class) and Char itself calls it with a Buff (Doom's damage
	// amplification) and with a DamageSource: DwarfKing makes itself immune
	// to Doom's amplification in phase 2+ (DwarfKing.java:595-602).
	virtual bool isImmune(const buffs::Buff& effect) const;
	float resist(const DamageSource& effect) const;
	virtual bool isImmune(const DamageSource& effect) const;

	// -----------------------------------------------------------------
	// Combat (:368-1092).
	//
	// PORTED: hit() (:615-685), attack() (:368-610), attackProc()
	// (:716-721), defenseProc() (:723-755), damage() (:830-1075),
	// incomingDOT() (:811-828), shielding() (:794-805), glyphLevel()
	// (:759-768) and defenseVerb() (:697-699), each with the unported
	// branches made loud (see Char.cpp).
	//
	// The virtual signatures Mob/Hero override (:689-711) have Char's base
	// bodies.
	// -----------------------------------------------------------------
	virtual int32_t attackSkill(Char* target);
	virtual int32_t defenseSkill(Char* enemy);
	virtual spd::String defenseVerb();
	virtual int32_t drRoll();
	virtual int32_t damageRoll();
	virtual int32_t attackProc(Char* enemy, int32_t damage);
	virtual int32_t defenseProc(Char* enemy, int32_t damage);

	// Java: public void hitSound(float pitch) (:324-326) -- plays HIT at
	// `pitch`. Virtual like Java: Hero overrides both (Hero.java:435-454).
	virtual void hitSound(float pitch);
	// Java: public boolean blockSound(float pitch) (:328-330) -- false.
	virtual bool blockSound(float pitch);

	// Java: static boolean hit(Char, Char, boolean) (:615-617) and
	// static boolean hit(Char, Char, float, boolean) (:619-685).
	static bool hit(Char* attacker, Char* defender, bool magic);
	static bool hit(Char* attacker, Char* defender, float accMulti, bool magic);

	// Test seam: Java's private static hitMissIcon (:687) has no getter, and
	// the status lines that consume it are sprite-only in a headless build.
	static int hitMissIconForTest();

	// Java: final public boolean attack(Char) (:368-370) and
	// public boolean attack(Char, float, float, float) (:372-610).
	// The 4-arg overload is virtual like Java: Hero, Goo, RotLasher, DM300
	// and CrystalGuardian all override it.
	bool attack(Char* enemy);
	virtual bool attack(Char* enemy, float dmgMulti, float dmgBonus,
	                    float accMulti);

	// Java: public int glyphLevel(Class<? extends Armor.Glyph>) (:759-768).
	// The class is the dotted name (-fno-rtti); Hero overrides it.
	virtual int32_t glyphLevel(const char* glyphClassName);

	// Java: public int shielding() (:794-805) -- the sum of the attached
	// ShieldBuffs, cached until needsShieldUpdate.
	int32_t shielding();

	// Java: public int incomingDOT() (:811-828) -- the resisted total of the
	// attached DOTbuffs, cached until needsIncomingDOTUpdate.
	int32_t incomingDOT();

	// Java: public void damage(int dmg, Object src) (:830-1075). Virtual:
	// Mob overrides it (Mob.java:939) and Hero does too (:1639).
	virtual void damage(int32_t dmg, const DamageSource& src);

	// Java: public boolean canSurpriseAttack() (:786-788) -- true by default.
	virtual bool canSurpriseAttack();

	// Java: public float speed() (:770-783) -- baseSpeed with every buff and
	// glyph factor wired.
	virtual float speed();

	// Java: public float stealth() (:1283-1289) -- Obfuscation's glyph boost.
	virtual float stealth();

	// Java: public boolean isInvulnerable(Class effect) (:1398-1400). The
	// parameter is the dotted class name; Java's base body ignores it
	// anyway (it checks two buffs). Virtual like Java.
	virtual bool isInvulnerable(const char* effect);

	// -----------------------------------------------------------------
	// Movement (:1291-1336). move(int) is `final` in Java and delegates to
	// the overridable move(int, boolean) -- Mob overrides the latter.
	// -----------------------------------------------------------------
	void move(int step);
	virtual void move(int step, bool travelling);

	// Java: public int distance(Char other) (:1329-1331).
	int distance(const Char& other) const;

	// Java: onMotionComplete()/onAttackComplete()/onOperateComplete()
	// (:1338-1350) -- the sprite callbacks. The base bodies are fully
	// portable: motion does nothing (the actor thread already accounts for
	// motion), attack/operate call next(). Virtual like Java; Mob overrides
	// onAttackComplete().
	virtual void onMotionComplete();
	virtual void onAttackComplete();
	virtual void onOperateComplete();

	// Java: protected boolean moveSprite(int from, int to) (:312-322).
	// With a linked sprite this is the exact Java port (visible/parent/FOV
	// test, then move() or turnTo()+place()); with the headless null sprite
	// it returns true without a visual (Java would NPE), the same policy
	// Char::move documents.
	virtual bool moveSprite(int from, int to);

	// Java: public boolean[] modifyPassable(boolean[] passable) (:1333-1336)
	// -- identity in the base class; some chars can pass over terrain
	// others cannot. Returns the same array (Java returns `passable`).
	virtual spd::game::com::watabou::utils::BoolArray& modifyPassable(
		spd::game::com::watabou::utils::BoolArray& passable);

	// -----------------------------------------------------------------
	// Properties (:1402-1467). The enum constants are Java's; the
	// per-constant resistance/immunity class tables are NOT PORTED (they
	// name dozens of classes) -- resist()/isImmune() document the omission.
	// -----------------------------------------------------------------
	enum class Property {
		BOSS,
		MINIBOSS,
		BOSS_MINION,
		UNDEAD,
		DEMONIC,
		INORGANIC,
		FIERY,
		ICY,
		ACIDIC,
		ELECTRIC,
		LARGE,
		IMMOVABLE,
		OBJECT,
		STATIC,
	};

	// Java (:1455-1461): Property.resistances()/immunities() -- the
	// per-constant class tables, as lists of dotted Java class names (the
	// port's -fno-rtti class identity). C++ enums cannot have member
	// functions, so Java's enum methods become these free functions, the
	// same shape heroSubClassTitle() uses. Each returns a fresh list,
	// exactly like Java's new HashSet<>(...).
	static spd::ArrayList<spd::String> propertyResistances(Property p);
	static spd::ArrayList<spd::String> propertyImmunities(Property p);

	// Java: public HashSet<Property> properties() (:1404-1411) -- a copy,
	// with LARGE added for a ChampionEnemy.Giant buff. const: no Java
	// subclass mutates the receiver, and Level's hasProp seam takes a
	// const Char*.
	spd::HashSet<Property> properties() const;

	// Java: public static boolean hasProp(Char ch, Property p) (:1465-1467)
	// -- null-safe, exactly like Java.
	static bool hasProp(const Char* ch, Property p);

	// -----------------------------------------------------------------
	// Bundlable (:339-366). Key spellings are Java's, verbatim.
	// -----------------------------------------------------------------
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;
	// javaClassName() stays pure, like Actor's: an abstract class has no
	// save name, every concrete subclass spells its own.

protected:
	// Java: protected PathFinder.Path path; (:176). The movement path, owned
	// by Char and read/mutated by Mob.getCloser(). Protected exactly like
	// Java (Mob is a subclass).
	spd::game::com::watabou::utils::PathFinder::Path path;

	// Java: protected HashSet<Property> properties = new HashSet<>(); (:1402)
	// -- renamed with the trailing underscore because Java also has a method
	// named properties().
	spd::HashSet<Property> properties_;

	// Java: protected void throwItems() (:211-226). Ported against the live
	// Heap/Level::heaps; Level::drop and the heap sprite tail are the seams
	// (see Char.cpp).
	virtual void throwItems();

	// Java: protected final HashSet<Class> resistances (:1352) and
	// immunities (:1374). No method of Char collides with these names, so
	// unlike Buff's they keep the Java spelling. Modelled as ArrayList of
	// dotted names (std::hash<spd::String> does not exist yet; the merge
	// helpers in Char.cpp reproduce Java's HashSet dedup at collection
	// time). Fill through Char.cpp's addAllDistinct only.
	spd::ArrayList<spd::String> resistances;
	spd::ArrayList<spd::String> immunities;

	// -----------------------------------------------------------------
	// Java: @Override protected void spendConstant(float) (:1150-1164)
	// and protected void spend(float) (:1166-1181).
	//
	// C++ SHADOWS, NOT VIRTUAL OVERRIDES: frozen Actor.h declares
	// spend/spendConstant/postpone non-virtual (only asChar/charPos/
	// charBuffs/act/onAdd/onRemove are virtual there), so a Char-typed
	// expression binds these shadows and behaves exactly like Java, but an
	// Actor-typed one (Actor::clearTime, Actor::delayChar) binds the base
	// and SKIPS these gates, where Java's virtual dispatch would honour
	// them. The divergence is LIVE now that timeFreeze/TimeBubble/Slow/
	// Chill/Speed are ported and their processTime/speedFactor bodies run:
	// Actor.h's time-math members need `virtual` added, then this note is
	// retired. (No current caller goes through Actor* -- the scheduler's
	// time math is reached as Char* from Char::act subclasses.)
	// -----------------------------------------------------------------
	void spendConstant(float time);
	void spend(float time);

	// Java: protected int cachedIncomingDOT = 0; (:808) and
	// private int cachedShield = 0; (:791). cachedShield is private in Java;
	// both are only read by their own accessor, so the access level here is
	// kept where C++ can (protected for the former).
	int32_t cachedIncomingDOT = 0;

	// Java: @Override protected synchronized void onRemove()
	// (:1270-1275) -- detach every buff when the scheduler drops the char.
	void onRemove() override;

public:
	// -fno-rtti `instanceof Hero` + `(Hero) ch` cast. Hero has no subclasses
	// in the Java tree, so the exact class-name comparison is faithful; a
	// non-Hero returns null. Defined in Char.cpp (Hero is incomplete here).
	hero::Hero* asHero();

	// -fno-rtti `instanceof Mob` + `(Mob) ch` cast. No exact class-name test
	// can answer this (Mob has many subclasses and test doubles derive from
	// Char), so the exact identity test is membership in Level::mobs, a
	// HashSet<Ref<Mob>> (Hero::handle and CellSelector::onClick use the same
	// technique). A Mob outside a level answers null: a false negative, never
	// an unsound downcast. Defined in Char.cpp (Mob is incomplete here).
	mobs::Mob* asMob();

private:
	// Java: private int cachedShield = 0; (:791)
	int32_t cachedShield = 0;

	// The cause token for the in-flight die(const DamageSource&) call:
	// Java's die(Object src) parameter, which the port cannot add to the
	// virtual override point without touching every subclass. Points at the
	// caller's token, which outlives the synchronous call; restored when the
	// nested die() returns.
	const DamageSource* deathCause_ = nullptr;

	// Java: private static int hitMissIcon = -1; (:687). Set by hit() for the
	// hit/miss reason, consumed (and reset) by attack()'s miss status line and
	// damage()'s floating-damage icon block.
	static int hitMissIcon;

	// Java: private LinkedHashSet<Buff> buffs (:195). Trailing underscore:
	// Java also has a method named buffs(). A LinkedHashSet pins its
	// elements in Java; a set of Refs pins them here.
	spd::LinkedHashSet<spd::Ref<buffs::Buff>> buffs_;

	// The Ref-the-Java-flows-need helper (Actor::add/remove take Refs;
	// `this` is not one). Java's GC could never hand out a dangling
	// reference, so an unmanaged (stack/static) Char is outside the port's
	// ownership contract and the guard refuses it loudly -- Char.cpp.
	spd::Ref<Actor> selfRefAsActor();
};

}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
