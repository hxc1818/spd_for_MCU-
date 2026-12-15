// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.TreasuryRoom
// (SPN v4.0.3). See TreasuryRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/TreasuryRoom.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mimic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/IronKey.h"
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
namespace special {

using spd::game::com::watabou::utils::Random;

using painters::Painter;

using items::Gold;
using items::Heap;
using items::Item;

namespace {

[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Java indexes level.map unchecked; a bad cell is an
// ArrayIndexOutOfBoundsException there, never undefined behaviour.
int32_t& mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "TreasuryRoom: map index %d, map %d", cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

// Java: level.drop( item, pos ).type = heapType;
// TODO(Level::drop): not implemented at this commit (Item/Heap placement) --
// every drop through here aborts after the draws Java makes before it.
void dropAs(Level& level, spd::Ref<Item> item, int pos, Heap::Type type) {
	spd::Ref<Heap> heap = level.drop(item, pos);
	if (heap == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"TreasuryRoom::paint(): Level::drop returned null");
	}
	heap->type = type;
}

}  // namespace

// Java: public void paint( Level level ) (:39-77)
void TreasuryRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	Painter::set(level, center(), Terrain::STATUE);

	Heap::Type heapType =
		Random::Int(2) == 0 ? Heap::Type::CHEST : Heap::Type::HEAP;

	int n = Random::IntRange(2, 3);
	// Java: float mimicChance = 1/5f * MimicTooth.mimicChanceMultiplier();
	float mimicChance = 1 / 5.0f;
	// TODO(MimicTooth): not ported at this commit. Without the trinket
	// equipped the multiplier is exactly 1f, the only state this port can
	// represent (Mimic.h's headless policy); with a hero the lookup is real
	// state and refuses instead of guessing.
	if (Dungeon::hero != nullptr) {
		unportedMethod("TreasuryRoom::paint", "MimicTooth");
	}
	for (int i = 0; i < n; i++) {
		spd::Ref<Item> item = level.findPrizeItem(spd::findClass(
			"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
			"TrinketCatalyst"));
		if (item == nullptr) {
			spd::Ref<Gold> gold = spd::makeRef<Gold>();
			gold->random();
			item = gold;
		}

		int pos;
		do {
			pos = level.pointToCell(random());
		} while (mapAt(level, pos) != Terrain::EMPTY ||
		         level.heaps.get(pos) != nullptr ||
		         level.findMob(pos) != nullptr);
		if (heapType == Heap::Type::CHEST && Dungeon::depth > 1 &&
		    Random::Float() < mimicChance) {
			level.mobs.add(actors::mobs::Mimic::spawnAt(pos, {item}));
		} else {
			dropAs(level, item, pos, heapType);
		}
	}

	if (heapType == Heap::Type::HEAP) {
		for (int i = 0; i < 6; i++) {
			int pos;
			do {
				pos = level.pointToCell(random());
			} while (mapAt(level, pos) != Terrain::EMPTY);
			dropAs(level, spd::makeRef<Gold>(Random::IntRange(5, 12)), pos,
			       Heap::Type::HEAP);
		}
	}

	spd::Ref<Door> door = entrance();
	if (door == nullptr) {
		// Java: entrance().set(...) on a null Door.
		spd::throwJavaException("NullPointerException",
		                        "TreasuryRoom::paint(): no entrance Door");
	}
	door->set(Door::Type::LOCKED);
	level.addItemToSpawn(spd::makeRef<items::keys::IronKey>(Dungeon::depth));
}

const char* TreasuryRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

bool TreasuryRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SpecialRoom::isInstanceOf(javaClassName);
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredTreasuryRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"TreasuryRoom",
	TreasuryRoom);

}  // namespace

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
