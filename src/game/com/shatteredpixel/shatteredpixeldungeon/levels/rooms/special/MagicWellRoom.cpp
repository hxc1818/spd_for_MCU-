// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.MagicWellRoom
// (SPN v4.0.3). See MagicWellRoom.h for the scope and representation notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/MagicWellRoom.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/WaterOfAwareness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/WaterOfHealth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/IronKey.h"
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
namespace special {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

using painters::Painter;

namespace {

// Java: private static final Class<?>[] WATERS = {WaterOfAwareness.class,
//                                                   WaterOfHealth.class};
// (:37-38). Both classes are ported and registered in this worktree.
const char* const kWaters[] = {
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.WaterOfAwareness",
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.WaterOfHealth",
};

// Static-archive linkage anchors (Armor.cpp/Food.cpp kLink* pattern): the two
// well waters are named only through kWaters, so a static library drops their
// TUs (and SPD_REGISTER_CLASS initializers) unless something references a
// symbol from them. These never-called thunks supply the constructor
// references; the volatile reads in paint() keep them.
spd::Ref<actors::blobs::WaterOfAwareness> (
	*volatile const kLinkWaterOfAwareness)() = []() {
	return spd::makeRef<actors::blobs::WaterOfAwareness>();
};
spd::Ref<actors::blobs::WaterOfHealth> (*volatile const kLinkWaterOfHealth)() =
	[]() { return spd::makeRef<actors::blobs::WaterOfHealth>(); };

// Java dereferences entrance() directly (a null Door is an NPE there, and an
// empty connection map is a NoSuchElementException before that).
spd::Ref<Room::Door> entranceOrThrow(const SpecialRoom& room,
                                    const char* where) {
	const spd::Ref<Room::Door> door = room.entrance();
	if (door == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: no entrance Door connected (SpecialRoom::entrance)", where);
	}
	return door;
}

}  // namespace

// Java: public void paint( Level level ) (:42-61)
void MagicWellRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	const Point c = center();
	Painter::set(level, c.x, c.y, Terrain::WELL);

	// Java: Class<? extends WellWater> waterClass = overrideWater != null ?
	//       overrideWater : (Class<? extends WellWater>)Random.element(WATERS);
	const spd::Class* waterClass = overrideWater;
	if (waterClass == nullptr) {
		// Linker anchors, not calls: see kLinkWaterOfAwareness.
		(void)kLinkWaterOfAwareness;
		(void)kLinkWaterOfHealth;
		// Java's WATERS array, resolved through the registry.
		const spd::Class* waters[2];
		for (size_t i = 0; i < 2; i++) {
			const spd::Class* const cls = spd::findClass(kWaters[i]);
			if (cls == nullptr) {
				// Java's class literals always resolve; a missing registry
				// entry is a port wiring bug, not game data.
				spd::throwJavaException(
					"NullPointerException",
					"MagicWellRoom::paint: class %s is not in the save "
					"registry",
					kWaters[i]);
			}
			waters[i] = cls;
		}
		// Java: Random.element(WATERS) -- one Int(2) draw.
		waterClass = Random::element(waters, 2);
	}

	// Java: WellWater.seed(c.x + level.width() * c.y, 1, waterClass, level);
	// The inherited static Blob.seed is not polymorphic; call it qualified.
	actors::blobs::Blob::seed(c.x + level.width() * c.y, 1, waterClass, level);

	entranceOrThrow(*this, "MagicWellRoom::paint")
		->set(Door::Type::LOCKED);
	level.addItemToSpawn(
		spd::makeRef<items::keys::IronKey>(Dungeon::depth));
}

bool MagicWellRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SpecialRoom::isInstanceOf(javaClassName);
}

const char* MagicWellRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"MagicWellRoom",
	MagicWellRoom);

}  // namespace

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
