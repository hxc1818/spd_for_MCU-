// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.RunestoneRoom
// (SPN v4.0.3). See RunestoneRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/RunestoneRoom.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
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

using items::Generator;
using items::Item;

namespace {

// Java indexes level.map unchecked; a bad cell is an
// ArrayIndexOutOfBoundsException there, never undefined behaviour.
int32_t& mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "RunestoneRoom: map index %d, map %d", cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

// Java: private static Item prize( Level level ) (:67-78)
spd::Ref<Item> prize(Level& level) {
	// Java: level.findPrizeItem( TrinketCatalyst.class )
	spd::Ref<Item> prizeItem = level.findPrizeItem(spd::findClass(
		"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
		"TrinketCatalyst"));
	if (prizeItem == nullptr) {
		// Java: level.findPrizeItem( Runestone.class )
		prizeItem = level.findPrizeItem(spd::findClass(
			"com.shatteredpixel.shatteredpixeldungeon.items.stones."
			"Runestone"));
		if (prizeItem == nullptr) {
			prizeItem = Generator::random(Generator::Category::STONE);
		}
	}
	return prizeItem;
}

}  // namespace

// Java: @Override public int minWidth() { return 6; } (:37-38)
int RunestoneRoom::minWidth() const {
	return 6;
}

// Java: @Override public int minHeight() { return 6; } (:40-43)
int RunestoneRoom::minHeight() const {
	return 6;
}

// Java: @Override public void paint( Level level) (:45-65)
void RunestoneRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::CHASM);

	spd::Ref<Door> entranceDoor = entrance();
	if (entranceDoor == nullptr) {
		// Java: Painter.drawInside(level, this, null, ...) dereferences it.
		spd::throwJavaException("NullPointerException",
		                        "RunestoneRoom::paint(): no entrance Door");
	}
	Painter::drawInside(level, *this, *entranceDoor, 2, Terrain::EMPTY_SP);
	Painter::fill(level, *this, 2, Terrain::EMPTY);

	int n = Random::NormalIntRange(2, 3);
	int dropPos;
	for (int i = 0; i < n; i++) {
		do {
			dropPos = level.pointToCell(random());
		} while (mapAt(level, dropPos) != Terrain::EMPTY ||
		         level.heaps.get(dropPos) != nullptr);
		// TODO(Level::drop): not implemented at this commit (Item/Heap
		// placement) -- aborts after the draw Java makes before it.
		(void)level.drop(prize(level), dropPos);
	}

	entrance()->set(Door::Type::LOCKED);
	level.addItemToSpawn(spd::makeRef<items::keys::IronKey>(Dungeon::depth));
}

const char* RunestoneRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

bool RunestoneRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SpecialRoom::isInstanceOf(javaClassName);
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredRunestoneRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"RunestoneRoom",
	RunestoneRoom);

}  // namespace

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
