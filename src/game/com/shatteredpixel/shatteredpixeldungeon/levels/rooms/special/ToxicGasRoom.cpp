// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.ToxicGasRoom
// (SPN v4.0.3). See ToxicGasRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/ToxicGasRoom.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfPurity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace special {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

using painters::Painter;

using items::Gold;
using items::Heap;
using items::Item;
using traps::Trap;

namespace {

const char* const kToxicGasName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas";
const char* const kToxicGasSeedName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"ToxicGasRoom$ToxicGasSeed";
const char* const kToxicVentName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"ToxicGasRoom$ToxicVent";
const char* const kTrinketCatalystName =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
	"TrinketCatalyst";

// Dungeon.level for Java's direct dereference.
Level& levelOrThrow(const char* method) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", method);
	}
	return *Dungeon::level;
}

// Java array indexing is checked; C++ vector indexing is not.
int32_t& elementAt(std::vector<int32_t>& v, int index, const char* where) {
	if (index < 0 || static_cast<size_t>(index) >= v.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, index,
		                        static_cast<int>(v.size()));
	}
	return v[static_cast<size_t>(index)];
}

int32_t& mapAt(Level& level, int cell, const char* where) {
	return elementAt(level.map, cell, where);
}

// Java: Level::setTrap(Trap trap, int pos) is not ported at this commit. Its
// whole body (Level.java:1091-1099) is traps.remove + trap.set + traps.put +
// GameScene.updateMap, all reachable through Level's public members, so it is
// reproduced here instead of silently dropping the trap from the level.
void setTrapAt(Level& level, const spd::Ref<Trap>& trap, int pos) {
	spd::Ref<Trap> existingTrap = level.traps.get(pos);
	if (existingTrap != nullptr) {
		level.traps.remove(pos);
	}
	trap->set(pos);
	level.traps.put(pos, trap);
	scenes::GameScene::updateMap(pos);
}

// Java: level.drop( item, pos ).type = type;
// TODO(Level::drop): not implemented at this commit (Item/Heap placement) --
// every drop through here aborts after the draw Java makes before it.
void dropAs(Level& level, spd::Ref<Item> item, int pos, Heap::Type type) {
	spd::Ref<Heap> heap = level.drop(item, pos);
	if (heap == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ToxicGasRoom::paint(): Level::drop returned null");
	}
	heap->type = type;
}

}  // namespace

// Java: @Override public int minWidth() { return 7; } (:44-45)
int ToxicGasRoom::minWidth() const {
	return 7;
}

// Java: public int minHeight() { return 7; } (:46)
int ToxicGasRoom::minHeight() const {
	return 7;
}

// Java: @Override public void paint(Level level) (:48-111)
void ToxicGasRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	Painter::set(level, center(), Terrain::STATUE);

	for (const Point& p : getPoints()) {
		int cell = level.pointToCell(p);
		if (mapAt(level, cell, "ToxicGasRoom::paint") == Terrain::EMPTY) {
			// as if gas has been spreading in the room for a while
			(void)actors::blobs::Blob::seed(cell, 30,
			                                spd::findClass(kToxicGasName),
			                                level);
		}
	}

	int traps = spd::Math::min(width() - 2, height() - 2);

	for (int i = 0; i < traps; i++) {
		int cell;
		do {
			cell = level.pointToCell(random(2));
		} while (mapAt(level, cell, "ToxicGasRoom::paint") != Terrain::EMPTY);
		// Java: level.setTrap(new ToxicVent().reveal(), cell);
		// TODO(Level::setTrap): not ported at this commit -- setTrapAt() above
		// reproduces its Java body from public members.
		spd::Ref<ToxicGasRoom::ToxicVent> vent =
			spd::makeRef<ToxicGasRoom::ToxicVent>();
		vent->reveal();
		setTrapAt(level, vent, cell);
		(void)actors::blobs::Blob::seed(cell, 12,
		                                spd::findClass(kToxicGasSeedName),
		                                level);
		Painter::set(level, cell, Terrain::INACTIVE_TRAP);
	}

	// skeleton with 2x gold, somewhat far from entry
	// then 2 chests with regular gold (no mimics, chance for trinket catalyst)
	// we generate excess positions to ensure skull is far from entrance
	spd::ArrayList<int32_t> goldPositions;
	for (int i = 0; i < 8; i++) {
		int posToAdd;
		do {
			posToAdd = level.pointToCell(random(2));
		} while (mapAt(level, posToAdd, "ToxicGasRoom::paint") ==
		             Terrain::STATUE ||
		         goldPositions.contains(posToAdd));
		goldPositions.add(posToAdd);
	}

	int furthestPos = -1;
	int entryPos = level.pointToCell(*entrance());
	for (int i : goldPositions) {
		if (furthestPos == -1 ||
		    level.trueDistance(entryPos, i) >
			    level.trueDistance(entryPos, furthestPos)) {
			furthestPos = i;
		}
	}

	// Java: goldPositions.remove((Integer) furthestPos) -- removes by VALUE.
	// The port's ArrayList<int> remove(int) is index-based (Java's Integer
	// overload is disabled for integral T), so find the index first.
	const int furthestIndex = goldPositions.indexOf(furthestPos);
	if (furthestIndex >= 0) {
		goldPositions.remove(furthestIndex);
	}
	spd::Ref<Gold> mainGold = spd::makeRef<Gold>();
	mainGold->random();
	mainGold->quantity(mainGold->quantity() * 2);
	dropAs(level, mainGold, furthestPos, Heap::Type::SKELETON);

	for (int i = 0; i < 2; i++) {
		spd::Ref<Item> item = level.findPrizeItem(spd::findClass(kTrinketCatalystName));
		if (item == nullptr) {
			spd::Ref<Gold> gold = spd::makeRef<Gold>();
			gold->random();
			item = gold;
		}
		dropAs(level, item, goldPositions.remove(0), Heap::Type::CHEST);
	}

	level.addItemToSpawn(spd::makeRef<items::potions::PotionOfPurity>());

	entrance()->set(Door::Type::REGULAR);
}

// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
// (:113-120)
bool ToxicGasRoom::canPlaceCharacter(const Point& p, Level& l) const {
	if (!SpecialRoom::canPlaceCharacter(p, l)) {
		return false;
	}
	spd::Ref<actors::blobs::Blob> gas =
		l.blobs.get(spd::findClass(kToxicGasName));
	if (gas == nullptr || gas->volume == 0) {
		return true;
	}
	const int cell = l.pointToCell(p);
	std::vector<int32_t>& cur = gas->cur;
	return elementAt(cur, cell, "ToxicGasRoom::canPlaceCharacter") == 0;
}

// Java: @Override public boolean canPlaceTrap(Point p) (:122-125) -- the room
// is already filled with trap-hazards, no need to add more.
bool ToxicGasRoom::canPlaceTrap(const Point& p) const {
	(void)p;
	return false;
}

const char* ToxicGasRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

bool ToxicGasRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SpecialRoom::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// ToxicGasSeed (:127-155)
// ---------------------------------------------------------------------------

const char* ToxicGasRoom::ToxicGasSeed::javaClassName() const {
	return kToxicGasSeedName;
}

// Java: @Override protected void evolve() (:129-153)
void ToxicGasRoom::ToxicGasSeed::evolve() {
	int cell;
	Level& level = levelOrThrow("ToxicGasSeed::evolve");
	spd::Ref<actors::blobs::Blob> gas =
		level.blobs.get(spd::findClass(kToxicGasName));
	for (int i = area.top - 1; i <= area.bottom; i++) {
		for (int j = area.left - 1; j <= area.right; j++) {
			cell = j + i * level.width();
			if (level.insideMap(cell)) {
				if (mapAt(level, cell, "ToxicGasSeed::evolve") !=
				    Terrain::INACTIVE_TRAP) {
					elementAt(off, cell, "ToxicGasSeed::evolve") = 0;
					continue;
				}

				elementAt(off, cell, "ToxicGasSeed::evolve") =
					elementAt(cur, cell, "ToxicGasSeed::evolve");
				volume += elementAt(off, cell, "ToxicGasSeed::evolve");

				if (gas == nullptr || gas->volume == 0) {
					// Java: GameScene.add(Blob.seed(cell, off[cell],
					//       ToxicGas.class));
					(void)actors::blobs::Blob::seed(
						cell, elementAt(off, cell, "ToxicGasSeed::evolve"),
						spd::findClass(kToxicGasName));
					// TODO(GameScene::add): not ported at this commit -- the
					// blob map is already updated by Blob.seed; only the gas
					// sprite/emitter half is missing.
				} else if (elementAt(gas->cur, cell, "ToxicGasSeed::evolve") <=
				           9 * elementAt(off, cell, "ToxicGasSeed::evolve")) {
					(void)actors::blobs::Blob::seed(
						cell, elementAt(off, cell, "ToxicGasSeed::evolve"),
						spd::findClass(kToxicGasName));
				}
			}
		}
	}
}

// ---------------------------------------------------------------------------
// ToxicVent (:157-177)
// ---------------------------------------------------------------------------

// Java's instance initializer (:159-165).
ToxicGasRoom::ToxicVent::ToxicVent() {
	color = BLACK;
	shape = GRILL;

	canBeHidden = false;
	active = false;
}

const char* ToxicGasRoom::ToxicVent::javaClassName() const {
	return kToxicVentName;
}

bool ToxicGasRoom::ToxicVent::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kToxicVentName) == 0 ||
	       Trap::isInstanceOf(javaClassName);
}

const messages::MessageClass* ToxicGasRoom::ToxicVent::messageClass() const {
	static const messages::MessageClass kChain{kToxicVentName,
	                                           Trap::messageClass()};
	return &kChain;
}

// Java: @Override public String desc() (:167-170)
spd::String ToxicGasRoom::ToxicVent::desc() {
	return messages::Messages::get(messageClass(), "desc");
}

// Java: @Override public void activate() (:172-175) -- does nothing.
void ToxicGasRoom::ToxicVent::activate() {}

// The generated registry drops its unportedClass() stub for these names when
// these registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredToxicGasRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"ToxicGasRoom",
	ToxicGasRoom);

const bool kRegisteredToxicGasSeed = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"ToxicGasRoom$ToxicGasSeed",
	ToxicGasRoom::ToxicGasSeed);

const bool kRegisteredToxicVent = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"ToxicGasRoom$ToxicVent",
	ToxicGasRoom::ToxicVent);

}  // namespace

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
