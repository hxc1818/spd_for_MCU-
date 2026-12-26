// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bombs.
// SmokeBomb (SPN v4.0.3), implementation. SmokeBomb.h owns the port's scope
// and the dispatch note; the bodies cite the Java lines.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/SmokeBomb.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/SmokeScreen.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.SmokeBomb";
const char* const kSmokeScreen =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.SmokeScreen";

// SmokeScreen is named only through the registry: this never-invoked thunk
// keeps its translation unit (and registration) in the link. The volatile read
// in explode() stops the optimiser from dropping it.
spd::Ref<actors::blobs::SmokeScreen> (*volatile const kLinkSmokeScreen)() =
	[]() { return spd::makeRef<actors::blobs::SmokeScreen>(); };

// Java dereferences Dungeon.level directly (SmokeBomb.java:53).
levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

}  // namespace

// Java's instance initializer (:34-36) only assigns the sprite image.
SmokeBomb::SmokeBomb() {
	image_ = sprites::ItemSpriteSheet::SMOKE_BOMB;
}

// Java (:39).
int32_t SmokeBomb::explosionRange() {
	return 2;
}

// Java (:44).
void SmokeBomb::explode(int32_t cell) {
	// Java: super.explode(cell); (:45)
	Bomb::explode(cell);

	levels::Level& level = requireLevel("SmokeBomb::explode");

	const spd::Class* const smoke = spd::findClass(kSmokeScreen);
	if (smoke == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"SmokeBomb::explode: no C++ class is registered under \"%s\"",
			kSmokeScreen);
	}
	// Linker anchor, not a call: see kLinkSmokeScreen.
	(void)kLinkSmokeScreen;

	// Java: int centerVolume = 1000; //40*25 (:47)
	int32_t centerVolume = 1000;

	// Java: PathFinder.buildDistanceMap( cell, BArray.not(
	//           Dungeon.level.solid, null ), explosionRange() ); (:48)
	wutils::BoolArray passable = wutils::BArray::not_(level.solid);
	wutils::PathFinder::buildDistanceMap(cell, passable, explosionRange());

	const std::vector<int32_t>& distance = wutils::PathFinder::distance;
	for (int i = 0; i < static_cast<int>(distance.size()); i++) {
		if (distance[static_cast<size_t>(i)] >= spd::Integer::MAX_VALUE) {
			continue;
		}
		// Java: GameScene.add( Blob.seed( i, 40, SmokeScreen.class ) );
		//       centerVolume -= 40; (:50-53)
		const spd::Ref<actors::blobs::Blob> gas =
			actors::blobs::Blob::seed(i, 40, smoke);
		if (!gas) {
			spd::throwJavaException(
				"NullPointerException",
				"SmokeBomb::explode: Blob.seed returned null");
		}
		scenes::GameScene::add(gas);
		centerVolume -= 40;
	}

	// Java: if (centerVolume > 0) GameScene.add( Blob.seed( cell,
	//       centerVolume, SmokeScreen.class ) ); (:57-59)
	if (centerVolume > 0) {
		const spd::Ref<actors::blobs::Blob> gas =
			actors::blobs::Blob::seed(cell, centerVolume, smoke);
		if (!gas) {
			spd::throwJavaException(
				"NullPointerException",
				"SmokeBomb::explode: Blob.seed returned null");
		}
		scenes::GameScene::add(gas);
	}
}

// Java (:64).
int SmokeBomb::value() {
	// Java: quantity * (20 + 40) -- the prices of ingredients.
	return quantity() * (20 + 40);
}

const char* SmokeBomb::javaClassName() const {
	return kName;
}

const messages::MessageClass* SmokeBomb::staticMessageClass() {
	static const messages::MessageClass kSmokeBombClass{
		kName, Bomb::staticMessageClass()};
	return &kSmokeBombClass;
}

const messages::MessageClass* SmokeBomb::messageClass() const {
	return staticMessageClass();
}

bool SmokeBomb::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Bomb::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredSmokeBomb = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.SmokeBomb",
	SmokeBomb);

}  // namespace

}  // namespace bombs
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
