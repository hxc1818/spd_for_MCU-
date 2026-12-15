// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.BurnedRoom
// (SPN v4.0.3). See BurnedRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/BurnedRoom.h"

#include <cstddef>
#include <cstdint>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/TrapMechanism.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/BurningTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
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

using traps::BurningTrap;
using traps::Trap;

namespace {

// Java indexes level.map unchecked; a bad cell is an
// ArrayIndexOutOfBoundsException there, never undefined behaviour.
int32_t& mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "BurnedRoom: map index %d, map %d", cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

// Java: public Trap setTrap(Trap trap, int pos) (Level.java). Level::setTrap
// is NOT ported at this commit (Level.h), so its ported part is inlined here
// exactly like MinefieldRoom's setTrapInline: replace any existing trap, set
// the trap's position and store it. Java's trailing GameScene.updateMap(pos)
// is rendering only.
spd::Ref<Trap> setTrapInline(Level& level, spd::Ref<Trap> trap, int pos) {
	if (level.traps.get(pos) != nullptr) {
		level.traps.remove(pos);
	}
	trap->set(pos);
	level.traps.put(pos, trap);
	return trap;
}

}  // namespace

// Java: { setSizeCat(); } reached through the virtual sizeCatProbs() override;
// PatchRoom forwards StandardRoom's DeferSizeCat tag. See the header.
BurnedRoom::BurnedRoom() : PatchRoom(PatchRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{4, 1, 0}; }
// (:35-38)
std::array<float, 3> BurnedRoom::sizeCatProbs() const {
	return {4.0f, 1.0f, 0.0f};
}

// Java: @Override public boolean canMerge(Level l, Room other, Point p,
//                                          int mergeTerrain) (:40-44)
bool BurnedRoom::canMerge(Level& l, Room& other, const Point& p,
                          int mergeTerrain) {
	(void)other;
	(void)mergeTerrain;
	const int cell = l.pointToCell(pointInside(p, 1));
	return mapAt(l, cell) == Terrain::EMPTY;
}

// Java: @Override protected float fill() (:46-51)
// past 8x8 each point of width/height decreases fill by 3%, e.g. a 14x14 burned
// room has a fill of 54%.
float BurnedRoom::fill() const {
	return spd::Math::min(1.0f, 1.48f - (width() + height()) * 0.03f);
}

// Java: @Override protected int clustering() (:53-56)
int BurnedRoom::clustering() const {
	return 2;
}

// Java: @Override protected boolean ensurePath() (:58-61)
bool BurnedRoom::ensurePath() const {
	return false;
}

// Java: @Override protected boolean cleanEdges() (:63-66)
bool BurnedRoom::cleanEdges() const {
	return false;
}

// PatchRoom::xyToPatchCoords is non-const; see the header.
int BurnedRoom::patchIndex(const Point& p) const {
	return const_cast<BurnedRoom*>(this)->xyToPatchCoords(p.x, p.y);
}

// Java: @Override public boolean canPlaceWater(Point p) (:120-123)
bool BurnedRoom::canPlaceWater(const Point& p) const {
	return !inside(p) || !patch[static_cast<size_t>(patchIndex(p))];
}

// Java: @Override public boolean canPlaceGrass(Point p) (:125-128)
bool BurnedRoom::canPlaceGrass(const Point& p) const {
	return !inside(p) || !patch[static_cast<size_t>(patchIndex(p))];
}

// Java: @Override public boolean canPlaceTrap(Point p) (:130-133)
bool BurnedRoom::canPlaceTrap(const Point& p) const {
	return !inside(p) || !patch[static_cast<size_t>(patchIndex(p))];
}

// Java: @Override public void paint(Level level) (:68-118)
void BurnedRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);
	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"BurnedRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}

	setupPatch(level);

	const float revealedChance =
		items::trinkets::TrapMechanism::revealHiddenTrapChance();
	float revealInc = 0;
	for (int i = top + 1; i < bottom; i++) {
		for (int j = left + 1; j < right; j++) {
			if (!patch[static_cast<size_t>(xyToPatchCoords(j, i))]) {
				continue;
			}
			const int cell = i * level.width() + j;
			int t;
			switch (Random::Int(5)) {
				case 0:
				default:
					t = Terrain::EMPTY;
					break;
				case 1:
					t = Terrain::EMBERS;
					break;
				case 2: {
					t = Terrain::TRAP;
					spd::Ref<BurningTrap> trap = spd::makeRef<BurningTrap>();
					trap->reveal();
					setTrapInline(level, trap, cell);
					break;
				}
				case 3:
					revealInc += revealedChance;
					if (revealInc >= 1) {
						t = Terrain::TRAP;
						spd::Ref<BurningTrap> trap = spd::makeRef<BurningTrap>();
						trap->reveal();
						setTrapInline(level, trap, cell);
						revealInc--;
					} else {
						t = Terrain::SECRET_TRAP;
						spd::Ref<BurningTrap> trap = spd::makeRef<BurningTrap>();
						trap->hide();
						setTrapInline(level, trap, cell);
					}
					break;
				case 4: {
					t = Terrain::INACTIVE_TRAP;
					spd::Ref<BurningTrap> trap = spd::makeRef<BurningTrap>();
					trap->reveal();
					trap->active = false;
					setTrapInline(level, trap, cell);
					break;
				}
			}
			mapAt(level, cell) = t;
		}
	}
}

const char* BurnedRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredBurnedRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	"BurnedRoom",
	BurnedRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
