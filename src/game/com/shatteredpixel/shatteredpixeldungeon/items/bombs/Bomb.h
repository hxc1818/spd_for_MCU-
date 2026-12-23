// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bombs.Bomb
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/bombs/
//   Bomb.java (449 lines)
//
// PORTED:
//   * the instance initializer (:68-75): defaultAction LIGHTTHROW,
//     usesTargeting, stackable (the BOMB sprite id is an unported asset);
//   * isSimilar() (:84-87, comparing the fuse identity like Java's `==`),
//     explodesDestructively()/explosionRange() (:89-95),
//     actions()/execute() (:97-114, the LIGHTTHROW action rewrites itself to
//     THROW and arms the static lightingFuse flag),
//     createFuse() (:116-118), onThrow() (:120-126, arms a Fuse two turns
//     later unless the cell is a pit), doPickUp() (:128-136, snuffing a lit
//     fuse first), isUpgradable()/isIdentified() (:218-226),
//     value() (:243-246) and desc() (:248-257);
//   * explode() (:138-216): the destructive blast -- flamable terrain is
//     destroyed, heaps on affected cells explode, affected chars take
//     NormalIntRange(4 + scalingDepth, 12 + 3*scalingDepth) minus drRoll() as a
//     Bomb-sourced hit, and Dungeon.observe() runs when terrain changed;
//   * the nested Fuse actor (:277-330): ignite(), act() (find the bomb in a
//     heap, trigger it, or clear the fuse when it is gone), trigger()
//     (heap.remove -> explode -> snuff), freeze() and snuff();
//   * the nested ConjuredBomb (:275) and DoubleBomb (:333-352) classes;
//   * storeInBundle()/restoreFromBundle() (:259-272) with Java's "fuse" key;
//   * javaClassName()/messageClass() and SPD_REGISTER_CLASS for Bomb and its
//     ported nested classes.
//
// NOT PORTED (no ported caller / missing dependency):
//   * glowing() (:238-241) -- ItemSprite.Glowing belongs to the unported sprite
//     layer (Item.h documents the same omission for the base class);
//   * EnhanceBomb (:354-448) -- it extends Recipe, and Recipe is not ported.
//     Its table also names nine Bomb subclasses plus GooBlob and MetalShard,
//     none of which exist in this tree. When Recipe and those ingredients land,
//     this is a plain data table plus testIngredients()/cost()/brew()/
//     sampleOutput();
//   * DoubleBomb's hero/sprite tail (:341-351) -- SPDSettings, Languages,
//     HeroSprite.showStatus; doPickUp() below refuses there, and Item's own
//     doPickUp() (Belongings) is a loud stub first.
//
// GUARDED (unported dependencies; each .cpp site names the Java lines):
//   * GLog.w(Messages.get(this, "snuff_fuse")) in doPickUp() -- GLog is
//     unported; the fuse is still snuffed;
//   * Catalog.countUse(bomb.getClass()) in Fuse.trigger() -- Catalog is
//     journal bookkeeping, skipped like Runestone's/ScrollOfUpgrade's;
//   * the explosion's hero-death tail (Badges/GLog/Dungeon.fail) -- a loud
//     refusal exactly where Java would run it;
//   * all VFX/audio (Blast/Smoke particles, the blast sound).
//
// OWNERSHIP: Bomb is Ref-owned through Item. Java's Fuse.bomb reference is
// strong, but a shared_ptr cycle (Bomb -> Fuse -> Bomb) would leak, so the
// port inverts the edge: Bomb::fuse owns the Fuse and Fuse::bomb_ is a
// non-owning pointer to the Bomb, whose heap/inventory keeps it alive exactly
// as Java's heap did. During Fuse::act() the heap's own Ref pins the Bomb
// across heap.remove(), so the object cannot die mid-trigger. Fuse derives
// enable_shared_from_this (like Buff) because snuff() must hand Actor::remove
// a Ref to itself; construct it with spd::makeRef or the registry.
#pragma once

#include <cstdint>
#include <memory>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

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

class Heap;

namespace bombs {

class Bomb : public Item {
public:
	// Java: public static class Fuse extends Actor (:277-330).
	class Fuse : public actors::Actor,
	             public std::enable_shared_from_this<Fuse> {
	public:
		Fuse();
		~Fuse() override = default;

		// Java: public Fuse ignite(Bomb bomb) (:285-288). Virtual: Java's
		// ArcaneBombFuse override schedules its goo warning, and the live
		// callers (Bomb::onThrow, Bomb::restoreFromBundle) hold a Fuse.
		// Java's null Bomb would NPE on the first use; the port documents
		// that bomb must be a live object owned elsewhere (see OWNERSHIP).
		virtual Fuse& ignite(Bomb& bomb);

		// Java: public boolean freeze() (:321-325). Virtual: NoisemakerFuse
		// refuses once its alarm is armed.
		virtual bool freeze();

		// Java: public void snuff() (:327-329) -- Actor.remove(this).
		// Virtual: ArcaneBombFuse also stops its goo emitters.
		virtual void snuff();

		const char* javaClassName() const override;

	protected:
		// Java: @Override protected boolean act() (:290-312).
		bool act() override;

		// Java: protected void trigger(Heap heap) (:314-319). Virtual:
		// NoisemakerFuse arms its alarm on the first trigger.
		virtual void trigger(Heap& heap);

	private:
		// Java: protected Bomb bomb (:283). Non-owning here; see the
		// OWNERSHIP note in the header comment.
		Bomb* bomb_ = nullptr;
	};

	Bomb();
	~Bomb() override = default;

	// Java: public Fuse fuse (:77).
	spd::Ref<Fuse> fuse;

	// Java: public boolean explodesDestructively() (:89-91).
	virtual bool explodesDestructively();

	// PORT ADDITION: Java's Fuse is nested in Bomb, so its
	// bomb.explosionRange() reaches the protected member (same package). A
	// C++ nested class has no such access through a Bomb&, so ArcaneBombFuse
	// uses this public forwarder -- still the virtual call, for every Bomb.
	int32_t explosionRangeForFuse();

	// Java: @Override public boolean isSimilar(Item item) (:84-87).
	bool isSimilar(const Item& item) const override;

	// Java: @Override public ArrayList<String> actions(Hero hero) (:97-102).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java: @Override public void execute(Hero hero, String action)
	// (:104-114).
	void execute(actors::hero::Hero* hero,
	             const spd::String& action) override;

	// Java: @Override public boolean doPickUp(Hero hero, int pos) (:128-136).
	bool doPickUp(actors::hero::Hero* hero, int32_t pos) override;

	// Java: public void explode(int cell) (:138-216). Virtual: every
	// specialized bomb overrides it (Firebomb, ArcaneBomb, ...), and the Fuse
	// calls it through a Bomb*.
	virtual void explode(int32_t cell);

	// Java: @Override public boolean isUpgradable() (:218-221).
	bool isUpgradable() override;
	// Java: @Override public boolean isIdentified() (:223-226).
	bool isIdentified() override;

	// Java: @Override public Item random() (:228-236). The DoubleBomb roll is
	// kept alive by this Bomb and returned by reference (see randomResult_).
	Item& random() override;

	// Java: @Override public int value() (:243-246).
	int value() override;

	// Java: @Override public String desc() (:248-257).
	spd::String desc() override;

	// Java: @Override public void storeInBundle(Bundle) (:261-265) and
	// restoreFromBundle(Bundle) (:267-272). Key "fuse" verbatim.
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

	// Java's nested subclasses (:275, :333-352), declared here and defined
	// after Bomb's closing brace -- a nested class cannot derive from its
	// still-incomplete enclosing class (see Elemental.h for the same shape).
	class ConjuredBomb;
	class DoubleBomb;

protected:
	// Java: @Override protected void onThrow(int cell) (:120-126).
	void onThrow(int32_t cell) override;

	// Java: protected Fuse createFuse() (:116-118).
	virtual spd::Ref<Fuse> createFuse();

	// Java: protected int explosionRange() (:93-95).
	virtual int32_t explosionRange();

private:
	// Java: private static boolean lightingFuse = false (:80).
	static bool lightingFuse;

	// PORT ADDITION (Wave 77): Java's random() returns a fresh DoubleBomb on
	// a 0 roll. A C++ Item& cannot transfer ownership, so the rolled item is
	// kept alive here and the returned reference points at it. Callers that
	// ignore the result (Generator) behave exactly like Java; a caller that
	// needs to own it (ArmoryRoom) still detects the identity change.
	spd::Ref<Item> randomResult_;

	// Java: private static final String AC_LIGHTTHROW = "LIGHTTHROW"
	// (:82). Private in Java; only Bomb.cpp uses it.
	static constexpr const char* AC_LIGHTTHROW = "LIGHTTHROW";
};

// ---------------------------------------------------------------------------
// Java's static nested classes, in declaration order.
// ---------------------------------------------------------------------------

// Java: public static class ConjuredBomb extends Bomb (:275).
class Bomb::ConjuredBomb : public Bomb {
public:
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

// Java: public static class DoubleBomb extends Bomb (:333-352).
class Bomb::DoubleBomb : public Bomb {
public:
	DoubleBomb();
	bool doPickUp(actors::hero::Hero* hero, int32_t pos) override;
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace bombs
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
