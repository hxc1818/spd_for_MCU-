// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bombs.
// Firebomb (SPN v4.0.3), implementation. Firebomb.h owns the port's scope,
// the dispatch note and the VFX omissions; the bodies cite the Java lines.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Firebomb.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Firebomb";
const char* const kFire =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";

// See the header of BurningTrap.cpp: Fire is named only through the registry,
// so this never-invoked thunk keeps Fire.cpp.obj (and its registration) in the
// link. The volatile read in explode() stops the optimiser from dropping it.
spd::Ref<actors::blobs::Fire> (*volatile const kLinkFire)() = []() {
	return spd::makeRef<actors::blobs::Fire>();
};

// Java dereferences Dungeon.level directly (Firebomb.java:58): a null level is
// its NullPointerException.
levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

}  // namespace

// Java's instance initializer (:38-40) only assigns the sprite image.
Firebomb::Firebomb() {
	image_ = sprites::ItemSpriteSheet::FIRE_BOMB;
}

// Java (:43).
int32_t Firebomb::explosionRange() {
	return 2;
}

// Java (:48).
void Firebomb::explode(int32_t cell) {
	// Java: super.explode(cell); (:49)
	Bomb::explode(cell);

	levels::Level& level = requireLevel("Firebomb::explode");

	const spd::Class* const fire = spd::findClass(kFire);
	if (fire == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"Firebomb::explode: no C++ class is registered under \"%s\"",
			kFire);
	}
	// Linker anchor, not a call: see kLinkFire.
	(void)kLinkFire;

	// Java: PathFinder.buildDistanceMap( cell, BArray.not(
	//           Dungeon.level.solid, null ), explosionRange() ); (:51)
	wutils::BoolArray passable = wutils::BArray::not_(level.solid);
	wutils::PathFinder::buildDistanceMap(cell, passable, explosionRange());

	// Java: for (int i = 0; i < PathFinder.distance.length; i++)
	//           if (PathFinder.distance[i] < Integer.MAX_VALUE) { ... }
	//       (:52-61)
	const std::vector<int32_t>& distance = wutils::PathFinder::distance;
	for (int i = 0; i < static_cast<int>(distance.size()); i++) {
		if (distance[static_cast<size_t>(i)] >= spd::Integer::MAX_VALUE) {
			continue;
		}

		// Java: if (Dungeon.level.pit[i]) GameScene.add(Blob.seed(i, 2,
		//           Fire.class)); else GameScene.add(Blob.seed(i, 10,
		//           Fire.class));
		const int32_t amount =
			level.pit[static_cast<size_t>(i)] != 0 ? 2 : 10;
		const spd::Ref<actors::blobs::Blob> gas =
			actors::blobs::Blob::seed(i, amount, fire);
		if (!gas) {
			// Java's GameScene.add(null) NPE'd at Actor.add(actor.id()).
			spd::throwJavaException(
				"NullPointerException",
				"Firebomb::explode: Blob.seed returned null");
		}
		// Java: GameScene.add(gas) -> Actor.add(gas) plus a blob sprite.
		// The sprite is VFX and skipped; scheduling the blob is real state.
		actors::Actor::add(gas);

		// Java: CellEmitter.get(i).burst(FlameParticle.FACTORY, 5); (:59)
		// -- pure VFX, the effects package is unported.
	}

	// Java: Sample.INSTANCE.play(Assets.Sounds.BURNING); (:62) -- audio only.
}

// Java (:66).
int Firebomb::value() {
	// Java: quantity * (20 + 30) -- the prices of ingredients.
	return quantity() * (20 + 30);
}

const char* Firebomb::javaClassName() const {
	return kName;
}

const messages::MessageClass* Firebomb::staticMessageClass() {
	static const messages::MessageClass kFirebombClass{
		kName, Bomb::staticMessageClass()};
	return &kFirebombClass;
}

const messages::MessageClass* Firebomb::messageClass() const {
	return staticMessageClass();
}

bool Firebomb::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Bomb::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredFirebomb = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Firebomb",
	Firebomb);

}  // namespace

}  // namespace bombs
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
