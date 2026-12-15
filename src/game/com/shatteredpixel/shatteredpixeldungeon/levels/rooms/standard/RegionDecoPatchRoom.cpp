// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.
// RegionDecoPatchRoom (SPN v4.0.3). See RegionDecoPatchRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/RegionDecoPatchRoom.h"

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

using painters::Painter;

// Java: @Override public int minHeight() { return Math.max(5, super.minHeight()); }
// (:31-33)
int RegionDecoPatchRoom::minHeight() const {
	return spd::Math::max(5, PatchRoom::minHeight());
}

// Java: @Override public int minWidth() (:36-38)
int RegionDecoPatchRoom::minWidth() const {
	return spd::Math::max(5, PatchRoom::minWidth());
}

// Java: @Override protected float fill() (:41-46)
// fill scales from ~20% at 4x4, to ~30% at 10x10
float RegionDecoPatchRoom::fill() const {
	int scale = spd::Math::min(width() * height(), 10 * 10);
	return 0.20f + static_cast<float>(scale) / 1024.0f;
}

// Java: @Override protected int clustering() { return 1; } (:48-51)
int RegionDecoPatchRoom::clustering() const {
	return 1;
}

// Java: @Override protected boolean ensurePath() (:53-56)
bool RegionDecoPatchRoom::ensurePath() const {
	return connected.size() > 0;
}

// Java: @Override protected boolean cleanEdges() { return true; } (:58-61)
bool RegionDecoPatchRoom::cleanEdges() const {
	return true;
}

// Java: @Override public void paint(Level level) (:63-73)
void RegionDecoPatchRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);
	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"RegionDecoPatchRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}

	setupPatch(level);
	fillPatch(level, Terrain::REGION_DECO);
}

const char* RegionDecoPatchRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	"RegionDecoPatchRoom",
	RegionDecoPatchRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
