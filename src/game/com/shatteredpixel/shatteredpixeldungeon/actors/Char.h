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
// NOT PORTED (each entry: why it is omitted, and what to do when its batch
// lands). All of them are gameplay that needs Dungeon/Level/gear/sprites,
// none has a ported call site, and the class stays useful without them --
// omitting beats stubbing, because a stub would invite callers the port
// cannot serve yet:
//   * act() stays PURE (Java :197-209 resizes fieldOfView via
//     Dungeon.level.updateFieldOfView and throwItems()s). Java's Char
//     overrides Actor.act; this port keeps Char abstract with act unported,
//     so every concrete subclass must still spell its own act() exactly as
//     every Java subclass does.
//   * throwItems() (:211-226) -- Dungeon.level.heaps/pathable, Heap, items.
//   * name() (:228-230) -- Messages.get(this, "name"); nothing ported reads
//     a char's display name yet (Buff::name is the ported Messages user).
//     Trivial to add with the first caller.
//   * canInteract/interact/interactHero (:232-...) -- Dungeon.level.adjacent.
//   * the entire combat family (:368-1092: attack/damage/HP bookkeeping,
//     shielding, glyphLevel, stealth, elemental resist helpers) -- needs
//     Random, items, glyphs, talents; the Hero/Mob batches own it.
//   * move/travel (:1291-1327) and distance() -- Dungeon.level terrain,
//     Vertigo, Door.
//   * modifyPassable (:1333-1336), onMotionComplete/onAttackComplete/
//     onOperateComplete (:1338-1350) -- sprite callbacks, no ported caller.
//   * isInvulnerable (:1398-1400) -- two name queries; goes with the freeze
//     and Invulnerability buffs that make it meaningful.
//   * speed() and the baseSpeed consumers -- glyph gear.
//   * properties()/Property/hasProp (:1402-1467) -- the enum's resistance
//     tables name dozens of unported classes; resist()/isImmune() below
//     document their omitted contribution instead of half-porting it.
//
// REPRESENTATION DECISIONS (each pinned where it happens):
//   * `sprite` stays a field with its Java name but an opaque pointer type;
//     every dereference in this batch is behind `sprite != nullptr`, and
//     the announce block in add() refuses loudly if a sprite ever exists.
//   * `Alignment` defaults to NEUTRAL: Java's field default is null, which
//     an enum class cannot express, and NEUTRAL is what every char that
//     never assigns one behaves as.
//   * `fieldOfView` is std::vector<bool>, empty == Java's null (Java's only
//     null-guard, act()'s length check, is unported anyway).
//   * the private `buffs` field becomes `buffs_`: Java names both a field
//     and a method `buffs`, and C++ cannot.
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

class Char : public Actor, public std::enable_shared_from_this<Char> {
public:
	// Java: public int pos = 0; (:168).
	int32_t pos = 0;

	// Java: public CharSprite sprite; (:170). Null until the sprites batch;
	// see the header comment's representation decisions.
	sprites::CharSprite* sprite = nullptr;

	// Java: public int HT; (:172) / public int HP; (:173).
	int32_t HT = 0;
	int32_t HP = 0;

	// Java: protected float baseSpeed = 1; (:175). Ported for the state's
	// sake; speed(), its only reader, is not ported.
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

	// Java: public boolean[] fieldOfView = null; (:193).
	std::vector<bool> fieldOfView;

	// Java (:1296): protected int previousPos = -1.
	int32_t previousPos = -1;

	// Java (:1139): public boolean deathMarked = false.
	bool deathMarked = false;

	// -----------------------------------------------------------------
	// The Actor.h Char seam. asChar()/charPos() are trivial reads; both
	// stay inline. charBuffs() lives in Char.cpp because building
	// std::vector<Ref<Actor>> out of the buffs set needs a complete Buff.
	// -----------------------------------------------------------------
	Char* asChar() override { return this; }
	int32_t charPos() const override { return pos; }
	std::vector<spd::Ref<Actor>> charBuffs() const override;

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
	// passes its Ref (Buff::attachTo hands out selfRef()).
	// -----------------------------------------------------------------
	bool add(const spd::Ref<buffs::Buff>& buff);
	bool remove(const spd::Ref<buffs::Buff>& buff);
	void remove(const char* buffName);
	void updateSpriteState();

	// -----------------------------------------------------------------
	// Death (:1094-1147). Java's die takes the damage source to pick a
	// falling visual; the visual tail is unported, so the parameter is
	// gone -- see die() in Char.cpp.
	// -----------------------------------------------------------------
	void destroy();
	void die();
	bool isAlive() const;
	bool isActive() const;

	// -----------------------------------------------------------------
	// Effectiveness (:1352-1394). Java takes the effect's Class; the port
	// takes the effect INSTANCE (its javaClassName()/isInstanceOf() answer
	// the class questions), because that is what every ported call site
	// holds: Buff::attachTo passes the fresh buff, Buff's statics pass the
	// fresh instance. Sources consulted: the char's own set and every
	// attached buff's set. NOT consulted (documented in Char.cpp): the
	// Property tables and the gear clauses (RingOfElements/Brimstone).
	// -----------------------------------------------------------------
	float resist(const buffs::Buff& effect) const;
	bool isImmune(const buffs::Buff& effect) const;

	// -----------------------------------------------------------------
	// Bundlable (:339-366). Key spellings are Java's, verbatim.
	// -----------------------------------------------------------------
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;
	// javaClassName() stays pure, like Actor's: an abstract class has no
	// save name, every concrete subclass spells its own.

protected:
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
	// them. The divergence is currently unobservable -- the gate bodies
	// are loud refusals for unported buff classes that cannot be attached
	// at all -- but the day timeFreeze/TimeBubble/Slow/Speed get ported,
	// Actor.h's time-math members need `virtual` added and these comments
	// retired. This note is the pointer.
	// -----------------------------------------------------------------
	void spendConstant(float time);
	void spend(float time);

	// Java: @Override protected synchronized void onRemove()
	// (:1270-1275) -- detach every buff when the scheduler drops the char.
	void onRemove() override;

private:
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
