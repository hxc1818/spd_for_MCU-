// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.GardenRoom
// (SPN v4.0.3). See GardenRoom.h for the scope and representation notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/GardenRoom.h"

#include <cstring>
#include <memory>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Foliage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/IronKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/BlandfruitBush.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Sungrass.h"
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

using spd::game::com::watabou::utils::Random;

using painters::Painter;

namespace {

// Java: Foliage.class -- resolved through the registry by its dotted name.
const char* const kFoliageName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Foliage";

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

// Java: public void paint( Level level ) (:36-65)
void GardenRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::HIGH_GRASS);
	Painter::fill(level, *this, 2, Terrain::GRASS);

	entranceOrThrow(*this, "GardenRoom::paint")
		->set(Door::Type::LOCKED);
	level.addItemToSpawn(spd::makeRef<items::keys::IronKey>(Dungeon::depth));

	// Java evaluates the seed argument before plantPos(level). The seed
	// constructors draw no RNG, but the port keeps the order explicit.
	const int bushes = Random::Int(3);
	if (bushes == 0) {
		const spd::Ref<plants::Sungrass::Seed> seed =
			spd::makeRef<plants::Sungrass::Seed>();
		const int pos = plantPos(level);
		// TODO(Level.plant): Level has no plant() yet (Level.h documents
		// it), so the seed is not placed. Java:
		//   level.plant(seed, pos);
		(void)seed;
		(void)pos;
	} else if (bushes == 1) {
		const spd::Ref<plants::BlandfruitBush::Seed> seed =
			spd::makeRef<plants::BlandfruitBush::Seed>();
		const int pos = plantPos(level);
		// TODO(Level.plant): not ported; Java: level.plant(seed, pos);
		(void)seed;
		(void)pos;
	} else if (Random::Int(5) == 0) {
		const spd::Ref<plants::Sungrass::Seed> sungrass =
			spd::makeRef<plants::Sungrass::Seed>();
		const int pos1 = plantPos(level);
		const spd::Ref<plants::BlandfruitBush::Seed> bush =
			spd::makeRef<plants::BlandfruitBush::Seed>();
		const int pos2 = plantPos(level);
		// TODO(Level.plant): not ported; Java:
		//   level.plant(sungrass, pos1);
		//   level.plant(bush, pos2);
		(void)sungrass;
		(void)pos1;
		(void)bush;
		(void)pos2;
	}

	// Java: Foliage light = (Foliage)level.blobs.get( Foliage.class );
	const spd::Class* const foliageClass = spd::findClass(kFoliageName);
	if (foliageClass == nullptr) {
		// Java's class literal always resolves; a missing registry entry is
		// a port wiring bug, not game data.
		spd::throwJavaException(
			"NullPointerException",
			"GardenRoom::paint: class %s is not in the save registry",
			kFoliageName);
	}

	spd::Ref<actors::blobs::Foliage> light;
	const spd::Ref<actors::blobs::Blob> existing =
		level.blobs.get(foliageClass);
	if (existing != nullptr) {
		if (!existing->isInstanceOf(kFoliageName)) {
			// Java's cast would throw ClassCastException.
			spd::throwJavaException(
				"ClassCastException",
				"GardenRoom::paint: Foliage registry entry holds %s",
				existing->javaClassName());
		}
		light = std::static_pointer_cast<actors::blobs::Foliage>(existing);
	}
	// Java: if (light == null) light = new Foliage();
	if (light == nullptr) {
		light = spd::makeRef<actors::blobs::Foliage>();
	}

	for (int i = top + 1; i < bottom; i++) {
		for (int j = left + 1; j < right; j++) {
			light->seed(level, j + level.width() * i, 1);
		}
	}
	level.blobs.put(foliageClass, light);
}

// Java: private int plantPos( Level level ) (:67-73)
int GardenRoom::plantPos(Level& level) {
	int pos;
	do {
		pos = level.pointToCell(random());
	} while (level.plants.get(pos) != nullptr);
	return pos;
}

bool GardenRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SpecialRoom::isInstanceOf(javaClassName);
}

const char* GardenRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"GardenRoom",
	GardenRoom);

}  // namespace

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
