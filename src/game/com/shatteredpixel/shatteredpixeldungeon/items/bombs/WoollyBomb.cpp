// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bombs.
// WoollyBomb (SPN v4.0.3), implementation. WoollyBomb.h owns the port's scope
// and the dispatch note; the bodies cite the Java lines.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/WoollyBomb.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "compat/java_math.h"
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
namespace bombs {

namespace {

namespace wutils = spd::game::com::watabou::utils;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.WoollyBomb";

// Never-invoked thunk: Sheep is constructed here, but the class is also a
// registry entry; the thunk keeps its translation unit in the link (the
// FlockTrap.cpp convention). The volatile read in explode() stops the
// optimiser from dropping it.
spd::Ref<actors::mobs::npcs::Sheep> (*volatile const kLinkSheep)() = []() {
	return spd::makeRef<actors::mobs::npcs::Sheep>();
};

// Java dereferences Dungeon.level directly (WoollyBomb.java:52).
levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

}  // namespace

// Java's instance initializer (:40-42) only assigns the sprite image.
WoollyBomb::WoollyBomb() {
	image_ = sprites::ItemSpriteSheet::WOOLY_BOMB;
}

// Java (:45).
int32_t WoollyBomb::explosionRange() {
	return 2;
}

// Java (:50-77).
void WoollyBomb::explode(int32_t cell) {
	// Java: super.explode(cell); (:51)
	Bomb::explode(cell);

	levels::Level& level = requireLevel("WoollyBomb::explode");

	// Linker anchor, not a call: see kLinkSheep.
	(void)kLinkSheep;

	// Java: PathFinder.buildDistanceMap( cell, BArray.not(
	//           Dungeon.level.solid, null ), explosionRange()+2 ); (:53)
	wutils::BoolArray passable = wutils::BArray::not_(level.solid);
	wutils::PathFinder::buildDistanceMap(cell, passable, explosionRange() + 2);

	std::vector<int32_t> spawnPoints;
	const std::vector<int32_t>& distance = wutils::PathFinder::distance;
	for (int i = 0; i < static_cast<int>(distance.size()); i++) {
		if (distance[static_cast<size_t>(i)] < spd::Integer::MAX_VALUE) {
			spawnPoints.push_back(i);
		}
	}

	for (const int32_t i : spawnPoints) {
		// Java: if (Dungeon.level.insideMap(i) && Actor.findChar(i) == null &&
		//           !(Dungeon.level.pit[i])) { (:62-64)
		if (!level.insideMap(i) ||
		    actors::Actor::findChar(i) != nullptr ||
		    level.pit[static_cast<size_t>(i)] != 0) {
			continue;
		}

		// Java: Sheep sheep = new Sheep();
		//       sheep.initialize(Dungeon.bossLevel() ? 20 : 200);
		//       sheep.pos = i; (:65-67)
		const spd::Ref<actors::mobs::npcs::Sheep> sheep =
			spd::makeRef<actors::mobs::npcs::Sheep>();
		sheep->initialize(Dungeon::bossLevel() ? 20.0f : 200.0f);
		sheep->pos = i;

		// Java: GameScene.add(sheep); (:68). GameScene::add(Mob) is not in
		// the M1 scene port, so its body is reproduced here
		// (GameScene.java:1176-1185, the FlockTrap/Ghoul convention):
		//   Dungeon.level.mobs.add(mob);
		//   delay = (float)Math.ceil(Actor.now() + delay) - Actor.now();
		//   if (scene != null) { scene.addMobSprite(mob);
		//                        Actor.addDelayed(mob, delay);
		//                        mob.spendToWhole(); }
		level.mobs.add(sheep);
		const float delay =
			static_cast<float>(std::ceil(
				static_cast<double>(actors::Actor::now()))) -
			actors::Actor::now();
		if (scenes::GameScene::scene != nullptr) {
			// scene.addMobSprite(sheep) -- rendering only; the scheduler
			// half below is what game logic needs.
			actors::Actor::addDelayed(sheep, delay);
			sheep->spendToWhole();
		}

		// Java: Dungeon.level.occupyCell(sheep); (:69)
		level.occupyCell(*sheep);

		// Java: CellEmitter.get(i).burst(Speck.factory(Speck.WOOL), 4);
		// (:70) -- pure VFX.
	}

	// Java: Sample.INSTANCE.play(Assets.Sounds.PUFF/SHEEP); (:74-75)
	// -- audio only.
}

// Java (:80).
int WoollyBomb::value() {
	// Java: quantity * (20 + 30) -- the prices of ingredients.
	return quantity() * (20 + 30);
}

const char* WoollyBomb::javaClassName() const {
	return kName;
}

const messages::MessageClass* WoollyBomb::staticMessageClass() {
	static const messages::MessageClass kWoollyBombClass{
		kName, Bomb::staticMessageClass()};
	return &kWoollyBombClass;
}

const messages::MessageClass* WoollyBomb::messageClass() const {
	return staticMessageClass();
}

bool WoollyBomb::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Bomb::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredWoollyBomb = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.WoollyBomb",
	WoollyBomb);

}  // namespace

}  // namespace bombs
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
