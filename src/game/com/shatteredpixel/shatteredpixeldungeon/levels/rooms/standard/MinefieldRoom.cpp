// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.MinefieldRoom
// (SPN v4.0.3). See MinefieldRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/MinefieldRoom.h"

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/ExplosiveTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

using painters::Painter;

using traps::ExplosiveTrap;
using traps::Trap;

namespace {

// Java indexes level.map unchecked; a bad cell is an
// ArrayIndexOutOfBoundsException there, never undefined behaviour.
int32_t& mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "MinefieldRoom: map index %d, map %d", cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

// Java: public Trap setTrap(Trap trap, int pos) (Level.java). Level::setTrap
// is NOT ported at this commit (Level.h), so its ported part is inlined here:
// replace any existing trap, set the trap's position and store it. Java's
// trailing GameScene.updateMap(pos) is rendering only.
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
// see the header.
MinefieldRoom::MinefieldRoom() : StandardRoom(StandardRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{4, 1, 0}; }
// (:36-39)
std::array<float, 3> MinefieldRoom::sizeCatProbs() const {
	return {4.0f, 1.0f, 0.0f};
}

// Java: @Override public boolean canMerge(Level l, Room other, Point p,
//                                          int mergeTerrain) (:41-45)
bool MinefieldRoom::canMerge(Level& l, Room& other, const Point& p,
                             int mergeTerrain) {
	(void)other;
	(void)mergeTerrain;
	int cell = l.pointToCell(pointInside(p, 1));
	return mapAt(l, cell) == Terrain::EMPTY;
}

// Java: @Override public void paint(Level level) (:47-97)
void MinefieldRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);
	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"MinefieldRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}

	// Java: (int)Math.round(Math.sqrt(square())). `square()` here is Room's
	// area with the INCLUSIVE width()/height(): calling Rect::square() would
	// dispatch to Rect's non-virtual width()/height() and lose the +1 (Room.h).
	int mines = static_cast<int>(spd::Math::round(spd::Math::sqrt(
		static_cast<double>(width() * height()))));

	if (sizeCat == &SizeCategory::NORMAL) {
		mines -= 3;
	} else if (sizeCat == &SizeCategory::LARGE) {
		mines += 3;
	} else if (sizeCat == &SizeCategory::GIANT) {
		mines += 9;
	}

	// Java: TrapMechanism.revealHiddenTrapChance(). TODO(TrapMechanism): the
	// trinket is not ported at this commit. With no trinket equipped,
	// trinketLevel() is -1 and Java returns exactly 0f, so this is the exact
	// no-trinket value rather than a guess; restore the call when it lands.
	float revealedChance = 0.0f;
	float revealInc = 0;
	for (int i = 0; i < mines; i++) {
		int pos;
		do {
			pos = level.pointToCell(random(1));
		} while (level.traps.get(pos) != nullptr);

		// randomly places some embers around the mines
		for (int j = 0; j < 8; j++) {
			if (PathFinder::NEIGHBOURS8.empty()) {
				// Java: NEIGHBOURS8 is null before PathFinder.setMapSize().
				spd::throwJavaException(
					"NullPointerException",
					"MinefieldRoom::paint(): PathFinder.setMapSize() was never "
					"called");
			}
			int c = PathFinder::NEIGHBOURS8[static_cast<size_t>(Random::Int(8))];
			if (level.traps.get(pos + c) == nullptr &&
			    mapAt(level, pos + c) == Terrain::EMPTY) {
				Painter::set(level, pos + c, Terrain::EMBERS);
			}
		}

		revealInc += revealedChance;
		if (revealInc >= 1) {
			Painter::set(level, pos, Terrain::TRAP);
			spd::Ref<ExplosiveTrap> trap = spd::makeRef<ExplosiveTrap>();
			trap->reveal();
			setTrapInline(level, trap, pos);
			revealInc--;
		} else {
			Painter::set(level, pos, Terrain::SECRET_TRAP);
			spd::Ref<ExplosiveTrap> trap = spd::makeRef<ExplosiveTrap>();
			trap->hide();
			setTrapInline(level, trap, pos);
		}
	}
}

const char* MinefieldRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	"MinefieldRoom",
	MinefieldRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
