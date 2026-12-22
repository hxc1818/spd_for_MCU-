// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.DeadEndLevel (SPN v4.0.3).
// See DeadEndLevel.h for what is ported and what is guarded.
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/DeadEndLevel.h"

#include <cstddef>
#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

using spd::game::com::watabou::utils::Random;

namespace {

// Java: private static final int SIZE = 5; (:39)
constexpr int32_t SIZE = 5;

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here: tools/gen_class_registry.py recognises registrations
// by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.DeadEndLevel",
	DeadEndLevel);

}  // namespace

// Java: the instance initializer (:41-44)
DeadEndLevel::DeadEndLevel() {
	color1 = 0x534f3e;
	color2 = 0xb9d661;
}

const char* DeadEndLevel::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.levels.DeadEndLevel";
}

// Java: @Override public String tilesTex() (:46-49)
const char* DeadEndLevel::tilesTex() const {
	return Assets::Environment::TILES_CAVES;
}

// Java: @Override public String waterTex() (:51-54)
const char* DeadEndLevel::waterTex() const {
	return Assets::Environment::WATER_HALLS;
}

// Java: @Override protected boolean build() (:56-91)
bool DeadEndLevel::build() {
	setSize(7, 7);

	for (int32_t i = 2; i < SIZE; i++) {
		for (int32_t j = 2; j < SIZE; j++) {
			map[static_cast<size_t>(i * width() + j)] = Terrain::EMPTY;
		}
	}

	for (int32_t i = 1; i <= SIZE; i++) {
		const int32_t waterTile = Terrain::WATER;
		map[static_cast<size_t>(width() + i)] = waterTile;
		map[static_cast<size_t>(width() * SIZE + i)] = waterTile;
		map[static_cast<size_t>(width() * i + 1)] = waterTile;
		map[static_cast<size_t>(width() * i + SIZE)] = waterTile;
	}

	const int32_t entranceCell = SIZE * width() + SIZE / 2 + 1;

	// different exit behaviour depending on main branch or side one
	if (Dungeon::branch == 0) {
		transitions.add(spd::makeRef<features::LevelTransition>(
			*this, entranceCell,
			features::LevelTransition::Type::REGULAR_ENTRANCE));
	} else {
		transitions.add(spd::makeRef<features::LevelTransition>(
			*this, entranceCell,
			features::LevelTransition::Type::BRANCH_ENTRANCE,
			Dungeon::depth, 0,
			features::LevelTransition::Type::BRANCH_EXIT));
	}
	map[static_cast<size_t>(entranceCell)] = Terrain::ENTRANCE;

	return true;
}

// Java: @Override public Mob createMob() (:93-96) -- null.
spd::Ref<actors::mobs::Mob> DeadEndLevel::createMob() { return nullptr; }

// Java: @Override protected void createMobs() (:98-101) -- empty.
void DeadEndLevel::createMobs() {}

// Java: public Actor addRespawner() (:102-104) -- null.
spd::Ref<actors::Actor> DeadEndLevel::addRespawner() { return nullptr; }

// Java: @Override protected void createItems() (:106-116)
void DeadEndLevel::createItems() {
	// Java draws one Long from the main generator and pushes it as the
	// generator the Bones work runs on. Replaying push/pop keeps the main
	// generator's state identical even though the payload is unported.
	Random::pushGenerator(Random::Long());
	// unported: Bones.get() -- the remains of a previous run are not ported,
	// so there is nothing to drop at entrance()-width().
	Random::popGenerator();
}

// Java: @Override public int randomRespawnCell( Char ch ) (:118-121)
int DeadEndLevel::randomRespawnCell(actors::Char* ch) {
	(void)ch;
	return entrance() - width();
}

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
