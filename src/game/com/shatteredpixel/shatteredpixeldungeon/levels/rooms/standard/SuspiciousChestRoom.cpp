// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.
// SuspiciousChestRoom (SPN v4.0.3). See SuspiciousChestRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/SuspiciousChestRoom.h"

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mimic.h"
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

namespace {

// Java: MimicTooth.mimicChanceMultiplier() (MimicTooth.java:52-62).
//
// MimicTooth is unported. Headless policy (same as Mimic.h): with no hero,
// trinketLevel() is Java's -1, and mimicChanceMultiplier(-1) returns exactly
// 1f. With a hero the trinket level would matter, so refuse loudly.
float mimicChanceMultiplier() {
	if (Dungeon::hero == nullptr) {
		return 1.0f;
	}
	spd::throwJavaException(
		"UnsupportedOperationException",
		"SuspiciousChestRoom::paint(): needs MimicTooth, which is not ported");
}

}  // namespace

SuspiciousChestRoom::SuspiciousChestRoom() = default;

// Java: @Override public int minWidth() { return Math.max(5, super.minWidth()); }
// (:37-39)
int SuspiciousChestRoom::minWidth() const {
	return spd::Math::max(5, StandardRoom::minWidth());
}

// Java: @Override public int minHeight() (:42-44)
int SuspiciousChestRoom::minHeight() const {
	return spd::Math::max(5, StandardRoom::minHeight());
}

// Java: @Override public void paint(Level level) (:47-71)
void SuspiciousChestRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"SuspiciousChestRoom::paint(): connected room has no Door "
				"yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}

	spd::Ref<items::Item> i = level.findPrizeItem();

	if (i == nullptr) {
		// Java: i = new Gold().random(); -- random() returns `this`; the Ref
		// keeps ownership.
		spd::Ref<items::Gold> gold = spd::makeRef<items::Gold>();
		gold->random();
		i = gold;
	}

	// Java: int center = level.pointToCell(center()); -- the local shadows the
	// method in Java; renamed cell here (the project bans shadowing).
	const int cell = level.pointToCell(center());

	Painter::set(level, cell, Terrain::PEDESTAL);

	const float mimicChance = 1 / 3.0f * mimicChanceMultiplier();
	if (Random::Float() < mimicChance) {
		level.mobs.add(actors::mobs::Mimic::spawnAt(cell, {i}));
	} else {
		level.drop(i, cell)->type = items::Heap::Type::CHEST;
	}
}

const char* SuspiciousChestRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredSuspiciousChestRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	"SuspiciousChestRoom",
	SuspiciousChestRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
