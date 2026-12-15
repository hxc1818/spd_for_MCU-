// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.GrassyGraveRoom
// (SPN v4.0.3). See GrassyGraveRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/GrassyGraveRoom.h"

#include <cstring>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

using spd::game::com::watabou::utils::Random;

using painters::Painter;

// Java: @Override public void merge(Level l, Room other, Rect merge,
//                                    int mergeTerrain) (:36-44)
void GrassyGraveRoom::merge(Level& l, Room& other,
                            const spd::game::com::watabou::utils::Rect& merge,
                            int mergeTerrain) {
	if (mergeTerrain == Terrain::EMPTY &&
	    (other.isInstanceOf(GrassyGraveRoom::JAVA_CLASS_NAME) ||
	     other.isInstanceOf(
		     "com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		     "PlantsRoom"))) {
		Room::merge(l, other, merge, Terrain::GRASS);
	} else {
		Room::merge(l, other, merge, mergeTerrain);
	}
}

// Java: @Override public void paint(Level level) (:46-69)
void GrassyGraveRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"GrassyGraveRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}

	Painter::fill(level, *this, 1, Terrain::GRASS);

	const int w = width() - 2;
	const int h = height() - 2;
	const int nGraves = spd::Math::max(w, h) / 2;

	const int index = Random::Int(nGraves);

	const int shift = Random::Int(2);
	for (int i = 0; i < nGraves; i++) {
		const int pos =
			w > h
				? left + 1 + shift + i * 2 +
					  (top + 2 + Random::Int(h - 2)) * level.width()
				: (left + 2 + Random::Int(w - 2)) +
					  (top + 1 + shift + i * 2) * level.width();
		// Java: level.drop(i == index ? Generator.random() : new Gold().random(),
		//                      pos).type = Heap.Type.TOMB;
		// The ternary picks one branch only, so the RNG draw order is Java's.
		spd::Ref<items::Item> item;
		if (i == index) {
			item = items::Generator::random();
		} else {
			item = spd::makeRef<items::Gold>();
			item->random();
		}
		const spd::Ref<items::Heap> heap = level.drop(item, pos);
		if (heap == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"GrassyGraveRoom::paint(): Level::drop returned null");
		}
		heap->type = items::Heap::Type::TOMB;
	}
}

// Java's `instanceof GrassyGraveRoom`: answer for this class and its bases.
bool GrassyGraveRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       StandardRoom::isInstanceOf(javaClassName);
}

const char* GrassyGraveRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredGrassyGraveRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	"GrassyGraveRoom",
	GrassyGraveRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
