// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// WellWater (SPN v4.0.3), implementation. WellWater.h owns the scope and the
// guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/WellWater.h"

#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/WaterOfAwareness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/WaterOfHealth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace blobs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.WellWater";
const char* const kWaterOfHealthName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.WaterOfHealth";
const char* const kWaterOfAwarenessName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.WaterOfAwareness";

// affectCell() names the two concrete waters only through the registry
// strings, so these never-invoked thunks keep their SPD_REGISTER_CLASS
// initializers alive in a static archive (Foliage.cpp's kLinkFire pattern).
spd::Ref<WaterOfHealth> (*volatile const kLinkWaterOfHealth)() = []() {
	return spd::makeRef<WaterOfHealth>();
};

spd::Ref<WaterOfAwareness> (*volatile const kLinkWaterOfAwareness)() = []() {
	return spd::makeRef<WaterOfAwareness>();
};

// Java dereferences Dungeon.level directly (NPE when null); keep it loud.
levels::Level& currentLevel(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java array access throws ArrayIndexOutOfBoundsException; the port cannot
// index out of bounds silently (undefined behaviour), so every access Java
// performed unchecked goes through Blob.cpp's helpers.
int32_t javaGet(const std::vector<int32_t>& a, int32_t i, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)];
}

void javaSet(std::vector<int32_t>& a, int32_t i, int32_t value,
             const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	a[static_cast<size_t>(i)] = value;
}

// Java's boolean[] (Level::passable/avoid/visited) access: unchecked in Java.
uint8_t flagAt(const spd::game::com::watabou::utils::BoolArray& a, int32_t i,
               const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)];
}

}  // namespace

// Java's instance initializer (:37-39).
WellWater::WellWater() {
	alwaysVisible = true;
}

// Java: @Override protected void evolve() (:41-54). Unlike Blob::evolve this
// neither averages with neighbours nor decays: the field is just re-summed.
void WellWater::evolve() {
	levels::Level& level = currentLevel("WellWater::evolve");
	const int32_t width = level.width();
	if (width == 0) {
		// Java: j + i * width is fine, but insideMap() divides by width.
		spd::throwJavaException("ArithmeticException",
		                        "WellWater::evolve: level width is 0");
	}

	int32_t cell;
	// Java: boolean seen = false; -- never read in this Java version; kept
	// for a faithful diff.
	bool seen = false;
	for (int32_t i = area.top - 1; i <= area.bottom; i++) {
		for (int32_t j = area.left - 1; j <= area.right; j++) {
			cell = j + i * width;
			if (level.insideMap(cell)) {
				javaSet(off, cell, javaGet(cur, cell, "WellWater::evolve"),
				        "WellWater::evolve");
				volume += javaGet(off, cell, "WellWater::evolve");
			}
		}
	}
	(void)seen;
}

// Java: protected boolean affect( int pos ) (:56-105)
bool WellWater::affect(int32_t pos) {
	levels::Level& level = currentLevel("WellWater::affect");

	// Java: pos == Dungeon.hero.pos -- an NPE when there is no hero.
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"WellWater::affect: Dungeon.hero is null (WellWater.java:60)");
	}

	if (pos == Dungeon::hero->pos && affectHero(Dungeon::hero)) {
		clear(pos);
		return true;
	}

	const spd::Ref<items::Heap> heap = level.heaps.get(pos);
	if (heap != nullptr) {
		const spd::Ref<items::Item> oldItem = heap->peek();
		// Java passes null to affectItem when the heap is empty; the
		// subclasses dereference it exactly where Java would NPE.
		const spd::Ref<items::Item> newItem = affectItem(oldItem, pos);

		if (newItem != nullptr) {
			if (newItem == oldItem) {
				// Java: empty branch -- the heap already holds newItem.
			} else if (oldItem->quantity() > 1) {
				oldItem->quantity(oldItem->quantity() - 1);
				heap->drop(newItem);
			} else {
				heap->replace(oldItem, newItem);
			}

			// Java: heap.sprite.link(); -- the heap's sprite is non-owning and
			// null headless (Java's is always non-null).
			if (heap->sprite != nullptr) {
				heap->sprite->link();
			}
			clear(pos);
			return true;
		}

		int32_t newPlace;
		do {
			newPlace = pos +
			           spd::game::com::watabou::utils::PathFinder::NEIGHBOURS8
			               [static_cast<size_t>(
			                   spd::game::com::watabou::utils::Random::Int(8))];
		} while (flagAt(level.passable, newPlace, "WellWater::affect") == 0 &&
		         flagAt(level.avoid, newPlace, "WellWater::affect") == 0);

		// Java: Dungeon.level.drop( heap.pickUp(), newPlace ).sprite.drop( pos );
		// Level::drop is a LOUD STUB in this build (Item/Heap); the returned
		// heap's sprite is null headless (Java's is always non-null).
		const spd::Ref<items::Heap> dropped = level.drop(heap->pickUp(), newPlace);
		if (dropped != nullptr && dropped->sprite != nullptr) {
			dropped->sprite->drop(pos);
		}
		return false;
	}

	return false;
}

// Java: public static void affectCell( int cell ) (:111-143)
void WellWater::affectCell(int32_t cell) {
	// Linker anchors, not calls: see kLinkWaterOfHealth/kLinkWaterOfAwareness.
	(void)kLinkWaterOfHealth;
	(void)kLinkWaterOfAwareness;

	levels::Level& level = currentLevel("WellWater::affectCell");

	// Java: Class<?>[] waters = {WaterOfHealth.class, WaterOfAwareness.class};
	const char* const waters[] = {kWaterOfHealthName, kWaterOfAwarenessName};

	for (const char* waterName : waters) {
		const spd::Class* const waterClass = spd::findClass(waterName);
		if (waterClass == nullptr) {
			// The class is unregistered: Java's blobs.get(waterClass) would
			// be null too (no blob of an unknown class can be stored).
			continue;
		}
		const spd::Ref<Blob> stored = level.blobs.get(waterClass);
		if (stored == nullptr) {
			continue;
		}
		// Java: (WellWater) Dungeon.level.blobs.get( waterClass ) -- a
		// ClassCastException for a mismatched entry, kept loud instead of
		// the UB a blind pointer cast would be.
		if (!stored->isInstanceOf(kName)) {
			spd::throwJavaException(
				"ClassCastException",
				"WellWater::affectCell: %s is not a WellWater", waterName);
		}
		const spd::Ref<WellWater> water =
			std::static_pointer_cast<WellWater>(stored);

		if (water->volume > 0 &&
		    javaGet(water->cur, cell, "WellWater::affectCell") > 0 &&
		    water->affect(cell)) {
			levels::Level::set(cell, levels::Terrain::EMPTY_WELL);
			scenes::GameScene::updateMap(cell);

			if (water->landmark() != nullptr) {
				if (water->volume <= 0) {
					// Java: Notes.remove(water.landmark()); -- Notes is
					// unported (journal bookkeeping, see WellWater.h).
				} else {
					bool removing = true;
					for (int32_t i = 0;
					     i < static_cast<int32_t>(water->cur.size()); i++) {
						if (javaGet(water->cur, i, "WellWater::affectCell") >
						        0 &&
						    flagAt(level.visited, i,
						           "WellWater::affectCell") != 0) {
							removing = false;
							break;
						}
					}
					// Java: if (removing) Notes.remove(water.landmark());
					(void)removing;
				}
			}

			return;
		}
	}
}

const char* WellWater::javaClassName() const {
	return kName;
}

bool WellWater::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Blob::isInstanceOf(javaClassName);
}

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
