// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.ChasmRoom
// (SPN v4.0.3). See ChasmRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/ChasmRoom.h"

#include <cstring>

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
ChasmRoom::ChasmRoom() : StandardRoom(StandardRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{4, 2, 1}; }
// (:32-35)
std::array<float, 3> ChasmRoom::sizeCatProbs() const {
	return {4.0f, 2.0f, 1.0f};
}

// Java: @Override public int minHeight() { return Math.max(5, super.minHeight()); }
// (:37-40)
int ChasmRoom::minHeight() const {
	return spd::Math::max(5, StandardRoom::minHeight());
}

// Java: @Override public int minWidth() (:42-45)
int ChasmRoom::minWidth() const {
	return spd::Math::max(5, StandardRoom::minWidth());
}

// Java: @Override protected float fill() (:47-55)
// fill scales from ~30% at 4x4, to ~60% at 18x18.
float ChasmRoom::fill() {
	const int scale = spd::Math::min(width() * height(), 18 * 18);
	return 0.30f + scale / 1024.0f;
}

// Java: @Override protected int clustering() (:57-60)
int ChasmRoom::clustering() {
	return 1;
}

// Java: @Override protected boolean ensurePath() (:62-65)
bool ChasmRoom::ensurePath() {
	return connected.size() > 0;
}

// Java: @Override protected boolean cleanEdges() (:67-70)
bool ChasmRoom::cleanEdges() {
	return true;
}

// Java's PatchRoom.setupPatch(Level) (:40-92) -- loud fallback, see the header.
void ChasmRoom::setupPatch(Level& level) {
	(void)level;
	unportedPatch("ChasmRoom::setupPatch()");
}

// Java's PatchRoom.fillPatch(Level, int) (:94-104) -- loud fallback.
void ChasmRoom::fillPatch(Level& level, int terrain) {
	(void)level;
	(void)terrain;
	unportedPatch("ChasmRoom::fillPatch()");
}

// Java: @Override public void merge(Level l, Room other, Rect merge,
//                                    int mergeTerrain) (:72-81)
void ChasmRoom::merge(Level& l, Room& other,
                      const spd::game::com::watabou::utils::Rect& merge,
                      int mergeTerrain) {
	if (mergeTerrain == Terrain::EMPTY &&
	    (other.isInstanceOf(ChasmRoom::JAVA_CLASS_NAME) ||
	     // PlatformRoom is unported, so this can never match yet.
	     other.isInstanceOf(
		     "com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
		     "PlatformRoom"))) {
		Room::merge(l, other, merge, Terrain::CHASM);
		const spd::Ref<Door> door = connected.get(&other);
		if (door == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"ChasmRoom::merge(): connected room has no Door yet");
		}
		Painter::set(l, *door, Terrain::EMPTY);
	} else {
		Room::merge(l, other, merge, mergeTerrain);
	}
}

// Java's `instanceof ChasmRoom`: answer for this class and its bases.
bool ChasmRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       StandardRoom::isInstanceOf(javaClassName);
}

// Java: @Override public void paint(Level level) (:83-94)
void ChasmRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);
	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"ChasmRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
	}

	setupPatch(level);

	fillPatch(level, Terrain::CHASM);
}

const char* ChasmRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

namespace {

const bool kRegisteredChasmRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.ChasmRoom",
	ChasmRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
