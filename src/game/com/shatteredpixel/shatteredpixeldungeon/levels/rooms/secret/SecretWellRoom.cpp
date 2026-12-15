// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.SecretWellRoom
// (SPN v4.0.3). See SecretWellRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretWellRoom.h"

#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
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
namespace secret {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

using painters::Painter;

namespace {

// Java: the four-branch `well = new Point(...)` chain in paint() (:49-57).
Point wellPoint(const Point& door, int left, int top, int right, int bottom) {
	if (door.x == left) {
		return Point(right - 2, door.y);
	} else if (door.x == right) {
		return Point(left + 2, door.y);
	} else if (door.y == top) {
		return Point(door.x, bottom - 2);
	} else {
		return Point(door.x, top + 2);
	}
}

}  // namespace

// Java: @Override public boolean canConnect(Point p) (:38-42)
// "refuses connections next to corners"
bool SecretWellRoom::canConnect(const Point& p) const {
	return Room::canConnect(p) &&
	       ((p.x > left + 1 && p.x < right - 1) ||
	        (p.y > top + 1 && p.y < bottom - 1));
}

// Java: public void paint(Level level) (:44-70)
void SecretWellRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);

	const spd::Ref<Door> entranceDoor = entrance();
	if (entranceDoor == nullptr) {
		// Java dereferences the null Door here.
		spd::throwJavaException(
			"NullPointerException",
			"SecretWellRoom::paint(): no entrance Door connected");
	}
	const Point well = wellPoint(*entranceDoor, left, top, right, bottom);

	Painter::fill(level, well.x - 1, well.y - 1, 3, 3, Terrain::CHASM);
	Painter::drawLine(level, *entranceDoor, well, Terrain::EMPTY);

	Painter::set(level, well, Terrain::WELL);

	// Java: Class<? extends WellWater> waterClass =
	//           (Class<? extends WellWater>) Random.element(WATERS);
	// WATERS is Class<?>[]{WaterOfAwareness.class, WaterOfHealth.class}
	// (:35-36). One array entry per draw, in Java's declaration order.
	const spd::Class* waters[2] = {
		spd::findClass(
			"com.shatteredpixel.shatteredpixeldungeon.actors.blobs."
			"WaterOfAwareness"),
		spd::findClass(
			"com.shatteredpixel.shatteredpixeldungeon.actors.blobs."
			"WaterOfHealth"),
	};
	const spd::Class* const waterClass = Random::element(waters, 2);

	// Java: WellWater.seed(well.x + level.width() * well.y, 1, waterClass,
	//                       level);
	// seed() is inherited from Blob, so the Java spelling resolves to
	// Blob.seed. It constructs the class through the registry exactly like
	// Java's Reflection.
	actors::blobs::Blob::seed(well.x + level.width() * well.y, 1, waterClass,
	                         level);

	entranceDoor->set(Door::Type::HIDDEN);
}

bool SecretWellRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SecretRoom::isInstanceOf(javaClassName);
}

const char* SecretWellRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredSecretWellRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretWellRoom",
	SecretWellRoom);

}  // namespace

}  // namespace secret
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
