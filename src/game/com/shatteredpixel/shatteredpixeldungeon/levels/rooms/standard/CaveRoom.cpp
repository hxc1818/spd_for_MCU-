// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.CaveRoom
// (SPN v4.0.3). See CaveRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/CaveRoom.h"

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

namespace {

[[noreturn]] void unportedPatch(const char* method) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s needs the unported PatchRoom base class (patch generation, "
		"PathFinder validation, edge cleanup); PatchRoom.java is not ported at "
		"this commit", method);
}

}  // namespace

// Java: { setSizeCat(); } reached through the virtual sizeCatProbs() override;
// see the header.
CaveRoom::CaveRoom() : StandardRoom(StandardRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{4, 2, 1}; }
// (:30-33)
std::array<float, 3> CaveRoom::sizeCatProbs() const {
	return {4.0f, 2.0f, 1.0f};
}

// Java: @Override public int minHeight() { return Math.max(5, super.minHeight()); }
// (:35-38)
int CaveRoom::minHeight() const {
	return spd::Math::max(5, StandardRoom::minHeight());
}

// Java: @Override public int minWidth() (:40-43)
int CaveRoom::minWidth() const {
	return spd::Math::max(5, StandardRoom::minWidth());
}

// Java: @Override protected float fill() (:45-53)
// fill scales from ~30% at 4x4, to ~60% at 18x18:
// normal ~30-40%, large ~40-50%, giant ~50-60%.
float CaveRoom::fill() {
	const int scale = spd::Math::min(width() * height(), 18 * 18);
	return 0.30f + scale / 1024.0f;
}

// Java: @Override protected int clustering() (:55-58)
int CaveRoom::clustering() {
	return 3;
}

// Java: @Override protected boolean ensurePath() (:60-63)
bool CaveRoom::ensurePath() {
	return connected.size() > 0;
}

// Java: @Override protected boolean cleanEdges() (:65-68)
bool CaveRoom::cleanEdges() {
	return true;
}

// Java's PatchRoom.setupPatch(Level) (:40-92) -- loud fallback, see the header.
void CaveRoom::setupPatch(Level& level) {
	(void)level;
	unportedPatch("CaveRoom::setupPatch()");
}

// Java's PatchRoom.fillPatch(Level, int) (:94-104) -- loud fallback.
void CaveRoom::fillPatch(Level& level, int terrain) {
	(void)level;
	(void)terrain;
	unportedPatch("CaveRoom::fillPatch()");
}

// Java: @Override public void paint(Level level) (:70-80)
void CaveRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);
	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"CaveRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}

	setupPatch(level);
	fillPatch(level, Terrain::WALL);
}

const char* CaveRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredCaveRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.CaveRoom",
	CaveRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
