// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.stones.
// Runestone (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/stones/
//   Runestone.java (109 lines)
// for the headless item core:
//
//   * the instance initializer (:35-38): stackable = true and
//     defaultAction = AC_THROW;
//   * the `anonymous` flag and anonymize() (:40-46);
//   * onThrow() (:48-64): the four-way branch (an InventoryStone, MagicImmune,
//     a pit with nobody standing on it, otherwise activate) and its tail
//     (pressCell when the cell is empty, Invisibility.dispel);
//   * activate() (:66): abstract in Java, pure virtual here;
//   * isUpgradable()/isIdentified() (:68-76) and value()/energyVal() (:78-86);
//   * the nested PlaceHolder (:88-108): no-op activate, isSimilar() =
//     "instanceof Runestone", empty info().
//
// WHAT IS A LOUD STUB (aborts naming the missing classes, never a silent
// no-op):
//   * Java's super.onThrow(cell) -- Item::onThrow reaches Level::drop, which is
//     not ported. So throwing a non-anonymous stone into a pit (or with
//     MagicImmune, or throwing any InventoryStone) aborts there. Anonymous
//     stones skip it exactly like Java.
//   * the hero-dependent branches: Dungeon.hero is a Ref that is empty in most
//     headless runs. Java NPEs on Dungeon.hero.buff(...) / Dungeon.level.pit,
//     so the port throws the same NullPointerException instead of
//     dereferencing null; a non-null hero is required to reach activate().
//   * Talent.onRunestoneUsed() is called with the ported Class registry entry;
//     curUser must be set (Item::execute does that in Java, setCurrent() here),
//     otherwise Java would NPE inside the talent hook and the port says so.
//
// NOT PORTED (documented, never silently changed):
//   * Catalog.countUse(getClass()) (:57) -- Catalog is unported. It only
//     records journal statistics, so it is a TODO at the Java call site, the
//     same policy Item::collect and Scroll::setKnown follow.
//   * the image assignments in anonymize() and PlaceHolder's initializer
//     (ItemSpriteSheet.STONE_HOLDER) -- an unported asset id, so image_ keeps
//     Item's default (the Dagger policy).
//
// BUNDLE: Runestone adds no save keys (Item's format is the whole item), so
// store/restore are inherited unchanged.
#pragma once

#include <cstdint>

#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace stones {

// Java: public abstract class Runestone extends Item (Runestone.java:33).
// Abstract in Java and here: activate() is pure virtual. Concrete subclasses
// register themselves (PlaceHolder does, in Runestone.cpp).
class Runestone : public Item {
public:
	// Java (:35-38): the instance initializer.
	Runestone();
	~Runestone() override = default;

	// Java (:43-46). Java also assigns image = ItemSpriteSheet.STONE_HOLDER;
	// the sprite sheet is unported (see the header note).
	void anonymize();

	// Java (:48-64). Public here like Item::onThrow (Java declares it
	// protected; Item.h exposes the whole onThrow family).
	void onThrow(int32_t cell) override;

	// Java (:66): protected abstract void activate(int cell). Protected here,
	// like Java; Runestone::onThrow is the caller.
	virtual void activate(int32_t cell) = 0;

	// Java (:68-71).
	bool isUpgradable() override;

	// Java (:73-76): runestones are always identified.
	bool isIdentified() override;

	// Java (:78-81) / (:83-86).
	int value() override;
	int energyVal() override;

	// Java (:88-108): public static class PlaceHolder extends Runestone.
	// Defined out of line below: a nested class cannot derive from its own
	// still-incomplete enclosing class.
	class PlaceHolder;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:42): protected boolean anonymous = false;
	bool anonymous = false;
};

// Java (:88-108). The only concrete type in this file, so the only one the
// class registry knows.
class Runestone::PlaceHolder : public Runestone {
public:
	// Java (:90-92): the instance initializer (image only -- unported).
	PlaceHolder();

	// Java (:94-97): does nothing.
	void activate(int32_t cell) override;

	// Java (:99-102): item instanceof Runestone.
	bool isSimilar(const Item& item) const override;

	// Java (:104-107): "".
	spd::String info() override;

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace stones
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
