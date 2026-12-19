// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// WellWater (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/
//   WellWater.java (144 lines): the shared behavior of the two well waters.
//   Unlike a gas it neither diffuses nor decays -- evolve() copies cur into
//   off and re-sums volume without calling Blob::evolve() -- and affect(pos)
//   applies the subclass effect to the hero standing on the cell or to the
//   item on the heap there, clearing the cell when the effect lands.
//
// PORTED:
//   * the instance initializer `alwaysVisible = true` (:37-39);
//   * evolve() (:41-54);
//   * affect() (:56-105): the hero branch, the heap branch (same item / stack
//     decrement + drop / replace) and the "item not affected" branch that
//     picks the item up and drops it on a neighbouring passable-or-avoid cell;
//   * affectCell() (:111-143): the well terrain rewrite and the landmark
//     bookkeeping scan.
//
// GUARDS (never a silent state change):
//   * journal.Notes is NOT ported: landmark() returns the dotted enum constant
//     name (Mob.h/Foliage.h convention) and Notes.remove() is skipped with a
//     comment -- journal bookkeeping, not gameplay state (DemonSpawner.cpp).
//   * GameScene.updateMap(cell) IS ported (the real tilemap repaint) and is
//     called exactly like Java.
//   * Heap::sprite / the dropped heap's sprite are ItemSprite, unported: the
//     headless sprite is null and the calls are skipped; a non-null sprite
//     refuses loudly (Item.h's unportedMethod convention).
//   * Dungeon.level.drop() is a LOUD STUB in this build (Item/Heap), so the
//     "move the heap item" branch aborts at that call -- the same failure the
//     Java code would only avoid because its Level::drop exists.
//
// WellWater is abstract in Java (affectHero/affectItem), so it is NOT
// registered in the class registry (SPD_REGISTER_CLASS needs `new T()`).
// WaterOfHealth/WaterOfAwareness register themselves in their own .cpp.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace items {
class Item;
}

namespace actors {
namespace hero {
class Hero;
}

namespace blobs {

class WellWater : public Blob {
public:
	// Java's instance initializer (:37-39).
	WellWater();

	// Java: public static void affectCell( int cell ) (:111-143)
	static void affectCell(int32_t cell);

	// -fno-rtti seams (see Blob.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java: @Override protected void evolve() (:41-54)
	void evolve() override;

	// Java: protected boolean affect( int pos ) (:56-105)
	bool affect(int32_t pos);

	// Java: protected abstract boolean affectHero( Hero hero ) (:107).
	// The Ref is the port's Java object reference (compat.h).
	virtual bool affectHero(const spd::Ref<hero::Hero>& hero) = 0;

	// Java: protected abstract Item affectItem( Item item, int pos ) (:109).
	// Java null is the empty Ref (compat.h).
	virtual spd::Ref<items::Item> affectItem(spd::Ref<items::Item> item,
	                                        int32_t pos) = 0;
};

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
