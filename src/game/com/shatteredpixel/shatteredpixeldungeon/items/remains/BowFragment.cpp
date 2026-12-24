// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.remains.
// BowFragment (SPN v4.0.3), implementation. BowFragment.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/remains/BowFragment.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace remains {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.remains.BowFragment";

namespace wutils = spd::game::com::watabou::utils;

}  // namespace

// Java's instance initialiser (:41-43): image = ItemSpriteSheet.BOW_FRAGMENT,
// an unported asset id (see the header).
BowFragment::BowFragment() {
	image_ = sprites::ItemSpriteSheet::BOW_FRAGMENT;
}

// Java (:45-77).
void BowFragment::doEffect(actors::hero::Hero* hero) {
	using levels::Level;
	using levels::Terrain;

	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"BowFragment::doEffect: hero is null (Java NPE'd at hero.pos, "
			"BowFragment.java:49)");
	}
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"BowFragment::doEffect: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.map, BowFragment.java:53)");
	}

	// Java (:47-51).
	std::vector<int32_t> grassCells;
	for (int32_t i : wutils::PathFinder::NEIGHBOURS9) {
		grassCells.push_back(hero->pos + i);
	}
	wutils::Random::shuffle(grassCells);

	// Java (:52-60).
	for (int32_t grassCell : grassCells) {
		const int32_t terrain =
			Dungeon::level->map[static_cast<std::size_t>(grassCell)];
		if (terrain == Terrain::EMPTY || terrain == Terrain::EMBERS ||
		    terrain == Terrain::EMPTY_DECO) {
			Level::set(grassCell, Terrain::GRASS);
			scenes::GameScene::updateMap(grassCell);
		}
		// Java (:59): CellEmitter.get(grassCell).burst(
		//     LeafParticle.LEVEL_SPECIFIC, 4); -- pure particles.
	}

	// Java (:61-65): keep the last 5 cells.
	const int32_t totalGrassCells = 5;
	while (static_cast<int32_t>(grassCells.size()) > totalGrassCells) {
		grassCells.erase(grassCells.begin());
	}

	// Java (:66-74).
	for (int32_t grassCell : grassCells) {
		const int32_t terrain =
			Dungeon::level->map[static_cast<std::size_t>(grassCell)];
		if ((terrain == Terrain::EMPTY || terrain == Terrain::EMPTY_DECO ||
		     terrain == Terrain::EMBERS || terrain == Terrain::GRASS ||
		     terrain == Terrain::FURROWED_GRASS) &&
		    Dungeon::level->plants.get(grassCell) == nullptr) {
			Level::set(grassCell, Terrain::HIGH_GRASS);
			scenes::GameScene::updateMap(grassCell);
		}
	}

	// Java (:75). Loud stub until the Hero/FARSIGHT work lands; the test seam
	// in Dungeon.h is how a caller can observe without a hero.
	Dungeon::observe();

	// Java (:76): Sample.INSTANCE.play(Assets.Sounds.PLANT) -- audio only;
	// the sound id is an unported Assets constant.
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* BowFragment::javaClassName() const {
	return kName;
}

const messages::MessageClass* BowFragment::staticMessageClass() {
	static const messages::MessageClass kBowFragmentClass{
		kName, RemainsItem::staticMessageClass()};
	return &kBowFragmentClass;
}

const messages::MessageClass* BowFragment::messageClass() const {
	return staticMessageClass();
}

bool BowFragment::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       RemainsItem::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredBowFragment = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.remains.BowFragment",
	BowFragment);

}  // namespace

}  // namespace remains
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
