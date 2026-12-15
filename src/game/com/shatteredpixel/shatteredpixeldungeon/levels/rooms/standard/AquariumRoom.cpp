// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.AquariumRoom
// (SPN v4.0.3). See AquariumRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/AquariumRoom.h"

#include <cstdint>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Piranha.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

using painters::Painter;

namespace {

// Java indexes level.map unchecked (ArrayIndexOutOfBoundsException there);
// a std::vector index would be undefined behaviour, so reproduce the throw.
int32_t mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "AquariumRoom: map index %d (length %d)", cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

}  // namespace

// Java: { setSizeCat(); } reached through the virtual sizeCatProbs() override;
// see the header.
AquariumRoom::AquariumRoom() : StandardRoom(StandardRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public int minWidth() { return Math.max(super.minWidth(), 7); }
// (:32-35)
int AquariumRoom::minWidth() const {
	return spd::Math::max(StandardRoom::minWidth(), 7);
}

// Java: @Override public int minHeight() (:37-40)
int AquariumRoom::minHeight() const {
	return spd::Math::max(StandardRoom::minHeight(), 7);
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{3, 1, 0}; }
// (:42-45)
std::array<float, 3> AquariumRoom::sizeCatProbs() const {
	return {3.0f, 1.0f, 0.0f};
}

// Java: @Override public boolean canPlaceItem(Point p, Level l) (:47-50)
bool AquariumRoom::canPlaceItem(const Point& p, Level& l) const {
	return StandardRoom::canPlaceItem(p, l) &&
	       mapAt(l, l.pointToCell(p)) != Terrain::WATER;
}

// Java: @Override public boolean canPlaceCharacter(Point p, Level l) (:52-55)
bool AquariumRoom::canPlaceCharacter(const Point& p, Level& l) const {
	return StandardRoom::canPlaceCharacter(p, l) &&
	       mapAt(l, l.pointToCell(p)) != Terrain::WATER;
}

// Java: @Override public void paint(Level level) (:57-78)
void AquariumRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);
	Painter::fill(level, *this, 2, Terrain::EMPTY_SP);
	Painter::fill(level, *this, 3, Terrain::WATER);

	const int minDim = spd::Math::min(width(), height());
	const int numFish = (minDim - 4) / 3;  // 1-3 fish, depending on room size

	for (int i = 0; i < numFish; i++) {
		const spd::Ref<actors::mobs::Piranha> piranha =
			actors::mobs::Piranha::random();
		do {
			piranha->pos = level.pointToCell(random(3));
			// Java's `level.map[piranha.pos] != Terrain.WATER ||
			// level.findMob(piranha.pos) != null`, short-circuiting in that
			// order (the map read comes first).
		} while (mapAt(level, piranha->pos) != Terrain::WATER ||
		         level.findMob(piranha->pos) != nullptr);
		level.mobs.add(piranha);
	}

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"AquariumRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}
}

const char* AquariumRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredAquariumRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	"AquariumRoom",
	AquariumRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
