// SPD-MCU -- port of ...items.stones.StoneOfFlock. See StoneOfFlock.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfFlock.h"

#include <cmath>
#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Sheep.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace stones {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfFlock";

// Dungeon.level for Java's direct dereference (a null level is its NPE).
levels::Level& levelOrThrow(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

}  // namespace

// Java (:45-72).
StoneOfFlock::StoneOfFlock() {
	image_ = sprites::ItemSpriteSheet::STONE_FLOCK;
}

void StoneOfFlock::activate(int32_t cell) {
	using spd::game::com::watabou::utils::BArray;
	using spd::game::com::watabou::utils::PathFinder;

	levels::Level& level = levelOrThrow("StoneOfFlock::activate");

	// Java: PathFinder.buildDistanceMap(cell, BArray.not(Dungeon.level.solid,
	//         null), 2); (:47)
	PathFinder::buildDistanceMap(cell, BArray::not_(level.solid), 2);

	// Java: ArrayList<Integer> spawnPoints = new ArrayList<>();
	//       for (...) if (PathFinder.distance[i] < Integer.MAX_VALUE)
	//           spawnPoints.add(i); (:48-53)
	spd::ArrayList<int32_t> spawnPoints;
	for (int i = 0; i < static_cast<int>(PathFinder::distance.size()); i++) {
		if (PathFinder::distance[static_cast<size_t>(i)] < INT32_MAX) {
			spawnPoints.add(i);
		}
	}

	// Java: for (int i : spawnPoints)
	//         if (Dungeon.level.insideMap(i) && Actor.findChar(i) == null
	//             && !(Dungeon.level.pit[i])) { ... } (:55-66)
	for (const int32_t i : spawnPoints) {
		if (!level.insideMap(i) || actors::Actor::findChar(i) != nullptr ||
		    level.pit[static_cast<size_t>(i)] != 0) {
			continue;
		}

		// Java: Sheep sheep = new Sheep(); sheep.initialize(8);
		//       sheep.pos = i; (:59-61)
		const spd::Ref<actors::mobs::npcs::Sheep> sheep =
			spd::makeRef<actors::mobs::npcs::Sheep>();
		sheep->initialize(8.0f);
		sheep->pos = i;

		// Java: GameScene.add(sheep); (:62). GameScene::add(Mob) is not in
		// the M1 GameScene port, so its body is reproduced here
		// (GameScene.java:1176-1185), exactly as FlockTrap.cpp does:
		//   Dungeon.level.mobs.add(mob);
		//   delay = (float)Math.ceil(Actor.now() + delay) - Actor.now();
		//   if (scene != null) {
		//       scene.addMobSprite(mob);
		//       Actor.addDelayed(mob, delay);
		//       mob.spendToWhole();
		//   }
		level.mobs.add(sheep);
		const float delay = static_cast<float>(std::ceil(
			static_cast<double>(actors::Actor::now()))) -
			actors::Actor::now();
		if (scenes::GameScene::scene != nullptr) {
			// scene.addMobSprite(sheep) -- rendering only; the scheduler half
			// below is what game logic needs.
			actors::Actor::addDelayed(sheep, delay);
			sheep->spendToWhole();
		}

		// Java: CellEmitter.get(i).burst(Speck.factory(Speck.WOOL), 4);
		// (:64) -- pure VFX.

		// Java: Dungeon.level.occupyCell(sheep); (:65)
		level.occupyCell(*sheep);
	}

	// Java: CellEmitter.get(cell).burst(...); Sample PUFF/SHEEP
	// (:68-70) -- VFX/audio.
}

// -fno-rtti / Messages seams.

const char* StoneOfFlock::javaClassName() const {
	return kName;
}

const messages::MessageClass* StoneOfFlock::staticMessageClass() {
	static const messages::MessageClass kStoneOfFlockClass{
		kName, Runestone::staticMessageClass()};
	return &kStoneOfFlockClass;
}

const messages::MessageClass* StoneOfFlock::messageClass() const {
	return staticMessageClass();
}

bool StoneOfFlock::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Runestone::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredStoneOfFlock = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfFlock",
	StoneOfFlock);

}  // namespace

}  // namespace stones
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
