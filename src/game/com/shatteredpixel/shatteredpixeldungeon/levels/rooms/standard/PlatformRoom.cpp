// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.PlatformRoom
// (SPN v4.0.3). See PlatformRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/PlatformRoom.h"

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
using spd::game::com::watabou::utils::Rect;

using painters::Painter;

namespace {

// Java: other instanceof ChasmRoom. ChasmRoom is not ported at this commit,
// so no live object can answer true; the name test is future-proof for when
// it lands with its own isInstanceOf() chain.
const char* const kChasmRoomName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.ChasmRoom";

}  // namespace

// Java: { setSizeCat(); } reached through the virtual sizeCatProbs() override;
// see the header.
PlatformRoom::PlatformRoom() : StandardRoom(StandardRoom::DeferSizeCat{}) {
	setSizeCat();
}

// Java: @Override public int minWidth() { return Math.max(super.minWidth(), 6); }
// (:35-38)
int PlatformRoom::minWidth() const {
	return spd::Math::max(StandardRoom::minWidth(), 6);
}

// Java: @Override public int minHeight() (:40-43)
int PlatformRoom::minHeight() const {
	return spd::Math::max(StandardRoom::minHeight(), 6);
}

// Java: @Override public float[] sizeCatProbs() { return new float[]{6, 3, 1}; }
// (:45-48)
std::array<float, 3> PlatformRoom::sizeCatProbs() const {
	return {6.0f, 3.0f, 1.0f};
}

// Java: @Override public void merge(Level l, Room other, Rect merge,
//                                    int mergeTerrain) (:50-59)
void PlatformRoom::merge(Level& l, Room& other, const Rect& merge,
                         int mergeTerrain) {
	if (mergeTerrain != Terrain::CHASM && connected.containsKey(&other) &&
	    (other.isInstanceOf(JAVA_CLASS_NAME) ||
	     other.isInstanceOf(kChasmRoomName))) {
		StandardRoom::merge(l, other, merge, Terrain::CHASM);
		const spd::Ref<Door>& door = connected.get(&other);
		if (door == nullptr) {
			// Java: connected.get(other) is null here if the edge is not a
			// real Door yet, and Painter.set dereferences it.
			spd::throwJavaException(
				"NullPointerException",
				"PlatformRoom::merge(): connected room has no Door yet");
		}
		Painter::set(l, *door, Terrain::EMPTY_SP);
	} else {
		StandardRoom::merge(l, other, merge, mergeTerrain);
	}
}

// Java: @Override public void paint(Level level) (:61-80)
void PlatformRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);

	Painter::fill(level, *this, 1, Terrain::CHASM);

	spd::ArrayList<Rect> platforms;
	splitPlatforms(Rect(left + 2, top + 2, right - 2, bottom - 2), platforms);

	for (const Rect& platform : platforms) {
		Painter::fill(level, platform.left, platform.top, platform.width() + 1,
		              platform.height() + 1, Terrain::EMPTY_SP);
	}

	for (const auto& entry : connected.entries()) {
		if (entry.value == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"PlatformRoom::paint(): connected room has no Door yet");
		}
		entry.value->set(Door::Type::REGULAR);
		Painter::drawInside(level, *this, *entry.value, 2, Terrain::EMPTY_SP);
	}
}

// Java: private void splitPlatforms(Rect curPlatform,
//                                   ArrayList<Rect> allPlatforms) (:82-114)
void PlatformRoom::splitPlatforms(const Rect& curPlatform,
                                  spd::ArrayList<Rect>& allPlatforms) {
	int curArea = (curPlatform.width() + 1) * (curPlatform.height() + 1);

	// chance to split scales between 0% and 100% between areas of 25 and 36
	if (Random::Float() < static_cast<float>(curArea - 25) / 11.0f) {
		if (curPlatform.width() > curPlatform.height() ||
		    (curPlatform.width() == curPlatform.height() &&
		     Random::Int(2) == 0)) {
			// split the platform
			int splitX =
				Random::IntRange(curPlatform.left + 2, curPlatform.right - 2);
			splitPlatforms(
				Rect(curPlatform.left, curPlatform.top, splitX - 1,
				     curPlatform.bottom),
				allPlatforms);
			splitPlatforms(
				Rect(splitX + 1, curPlatform.top, curPlatform.right,
				     curPlatform.bottom),
				allPlatforms);

			// add a bridge between
			int bridgeY =
				Random::NormalIntRange(curPlatform.top, curPlatform.bottom);
			allPlatforms.add(Rect(splitX - 1, bridgeY, splitX + 1, bridgeY));
		} else {
			// split the platform
			int splitY =
				Random::IntRange(curPlatform.top + 2, curPlatform.bottom - 2);
			splitPlatforms(
				Rect(curPlatform.left, curPlatform.top, curPlatform.right,
				     splitY - 1),
				allPlatforms);
			splitPlatforms(
				Rect(curPlatform.left, splitY + 1, curPlatform.right,
				     curPlatform.bottom),
				allPlatforms);

			// add a bridge between
			int bridgeX =
				Random::NormalIntRange(curPlatform.left, curPlatform.right);
			allPlatforms.add(Rect(bridgeX, splitY - 1, bridgeX, splitY + 1));
		}
	} else {
		allPlatforms.add(curPlatform);
	}
}

// -fno-rtti type test (Room.h): true for PlatformRoom and its bases.
bool PlatformRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       StandardRoom::isInstanceOf(javaClassName);
}

const char* PlatformRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard."
	"PlatformRoom",
	PlatformRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
