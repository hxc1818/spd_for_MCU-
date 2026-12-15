// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.SecretGardenRoom
// (SPN v4.0.3). See SecretGardenRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretGardenRoom.h"

#include <cstdint>
#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Foliage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfRegrowth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Patch.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Starflower.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/watabou/utils/BArray.h"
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

constexpr const char* kFoliageName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Foliage";
constexpr const char* kLotusName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfRegrowth$Lotus";

// Java indexes level.map unchecked; a bad cell is an
// ArrayIndexOutOfBoundsException there, never undefined behaviour.
int32_t& mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "SecretGardenRoom: map index %d, map %d", cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

// Java: Level.plant(Seed, int) (Level.java:1057-1093). Level::plant is not in
// the C++ Level API at this commit, so its non-visual body is reproduced here
// from the ported pieces (the WandOfRegrowth::plantSeed convention).
void plantSeed(Level& level, plants::Plant::Seed& seed, int cell) {
	const spd::Ref<plants::Plant> existing = level.plants.get(cell);
	if (existing != nullptr) {
		existing->wither();
	}

	const int32_t terr = mapAt(level, cell);
	if (terr == Terrain::HIGH_GRASS || terr == Terrain::FURROWED_GRASS ||
	    terr == Terrain::EMPTY || terr == Terrain::EMBERS ||
	    terr == Terrain::EMPTY_DECO) {
		Level::set(cell, Terrain::GRASS, &level);
		scenes::GameScene::updateMap(cell);
	}

	// Java: we have to get this far as grass placement has RNG implications
	// in levelgen (:1074-1077).
	if (Dungeon::isChallenged(Challenges::NO_HERBALISM)) {
		return;
	}

	const spd::Ref<plants::Plant> plant = seed.couch(cell, &level);
	level.plants.put(cell, plant);

	// Java: GameScene.plantSeed(pos); -- rendering only.

	// Java (:1083-1090): an in-range Lotus triggers a plant that lands on a
	// char immediately.
	for (const spd::Ref<actors::Actor>& a : actors::Actor::chars()) {
		actors::Char* const c = a->asChar();
		if (c != nullptr && std::strcmp(c->javaClassName(), kLotusName) == 0) {
			items::wands::WandOfRegrowth::Lotus* const lotus =
				static_cast<items::wands::WandOfRegrowth::Lotus*>(c);
			if (lotus->inRange(cell) && actors::Actor::findChar(cell) != nullptr) {
				plant->trigger();
				return;
			}
		}
	}
}

}  // namespace

// Java: public void paint(Level level) (:35-71)
void SecretGardenRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::GRASS);

	const spd::game::com::watabou::utils::BoolArray grass =
		Patch::generate(width() - 2, height() - 2, 0.5f, 0, true);
	for (int i = top + 1; i < bottom; i++) {
		for (int j = left + 1; j < right; j++) {
			if (grass[static_cast<size_t>(xyToPatchCoords(j, i))]) {
				mapAt(level, i * level.width() + j) = Terrain::HIGH_GRASS;
			}
		}
	}

	const spd::Ref<Door> entranceDoor = entrance();
	if (entranceDoor == nullptr) {
		// Java dereferences the null Door here.
		spd::throwJavaException(
			"NullPointerException",
			"SecretGardenRoom::paint(): no entrance Door connected");
	}
	entranceDoor->set(Door::Type::HIDDEN);

	// Java evaluates the seed constructor before plantPos()'s draw; the
	// named locals keep that order (C++ does not order function arguments).
	{
		const spd::Ref<plants::Starflower::Seed> seed =
			spd::makeRef<plants::Starflower::Seed>();
		const int pos = plantPos(level);
		plantSeed(level, *seed, pos);
	}
	{
		const spd::Ref<items::wands::WandOfRegrowth::Seedpod::Seed> seed =
			spd::makeRef<items::wands::WandOfRegrowth::Seedpod::Seed>();
		const int pos = plantPos(level);
		plantSeed(level, *seed, pos);
	}
	{
		const spd::Ref<items::wands::WandOfRegrowth::Dewcatcher::Seed> seed =
			spd::makeRef<items::wands::WandOfRegrowth::Dewcatcher::Seed>();
		const int pos = plantPos(level);
		plantSeed(level, *seed, pos);
	}

	if (Random::Int(2) == 0) {
		const spd::Ref<items::wands::WandOfRegrowth::Seedpod::Seed> seed =
			spd::makeRef<items::wands::WandOfRegrowth::Seedpod::Seed>();
		const int pos = plantPos(level);
		plantSeed(level, *seed, pos);
	} else {
		const spd::Ref<items::wands::WandOfRegrowth::Dewcatcher::Seed> seed =
			spd::makeRef<items::wands::WandOfRegrowth::Dewcatcher::Seed>();
		const int pos = plantPos(level);
		plantSeed(level, *seed, pos);
	}

	// Java: Foliage light = (Foliage)level.blobs.get( Foliage.class );
	//       if (light == null) light = new Foliage();
	const spd::Class* const foliageClass = spd::findClass(kFoliageName);
	spd::Ref<actors::blobs::Blob> light = level.blobs.get(foliageClass);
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

// Java: private int plantPos(Level level) (:73-79)
int SecretGardenRoom::plantPos(Level& level) {
	int pos;
	do {
		pos = level.pointToCell(random());
	} while (level.plants.get(pos) != nullptr);
	return pos;
}

// Java: protected int xyToPatchCoords(int x, int y) (:81-83)
int SecretGardenRoom::xyToPatchCoords(int x, int y) {
	return (x - left - 1) + ((y - top - 1) * (width() - 2));
}

bool SecretGardenRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SecretRoom::isInstanceOf(javaClassName);
}

const char* SecretGardenRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredSecretGardenRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretGardenRoom",
	SecretGardenRoom);

}  // namespace

}  // namespace secret
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
