// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.StripedRoom
// (SPN v4.0.3). See StripedRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/StripedRoom.h"

#include <cstring>

#include "compat/compat.h"
#include "compat/java_math.h"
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

// Java's instance initialiser dispatches sizeCatProbs() virtually; the
// deferred tag keeps the draw count at one with the override below.
StripedRoom::StripedRoom() : StandardRoom(StandardRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{2, 1, 0}; }
// (:34-36)
std::array<float, 3> StripedRoom::sizeCatProbs() const {
	return {2.0f, 1.0f, 0.0f};
}

// Java: @Override public void merge(Level l, Room other, Rect merge,
//                                  int mergeTerrain) (:39-46)
//
// Java's parameter is named `merge`, the same as the method; renamed mergeRect
// here (the project bans shadowing, and a local named merge would hide the
// method for every unqualified call).
void StripedRoom::merge(Level& l, Room& other,
                        const spd::game::com::watabou::utils::Rect& mergeRect,
                        int mergeTerrain) {
	if (other.isInstanceOf(JAVA_CLASS_NAME) && mergeTerrain == Terrain::EMPTY) {
		Room::merge(l, other, mergeRect, Terrain::EMPTY_SP);
	} else {
		Room::merge(l, other, mergeRect, mergeTerrain);
	}
}

// Java: @Override public void paint(Level level) (:49-73)
void StripedRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"StripedRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}

	if (sizeCat == &SizeCategory::NORMAL) {
		Painter::fill(level, *this, 1, Terrain::EMPTY_SP);
		if (width() > height() ||
		    (width() == height() && Random::Int(2) == 0)) {
			for (int i = left + 2; i < right; i += 2) {
				Painter::fill(level, i, top + 1, 1, height() - 2,
				              Terrain::HIGH_GRASS);
			}
		} else {
			for (int i = top + 2; i < bottom; i += 2) {
				Painter::fill(level, left + 1, i, width() - 2, 1,
				              Terrain::HIGH_GRASS);
			}
		}
	} else if (sizeCat == &SizeCategory::LARGE) {
		const int layers = (spd::Math::min(width(), height()) - 1) / 2;
		for (int i = 1; i <= layers; i++) {
			Painter::fill(level, *this, i,
			              (i % 2 == 1) ? Terrain::EMPTY_SP
			                          : Terrain::HIGH_GRASS);
		}
	}
}

// Java's `other instanceof StripedRoom` (room family test).
bool StripedRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       StandardRoom::isInstanceOf(javaClassName);
}

const char* StripedRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredStripedRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.StripedRoom",
	StripedRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
