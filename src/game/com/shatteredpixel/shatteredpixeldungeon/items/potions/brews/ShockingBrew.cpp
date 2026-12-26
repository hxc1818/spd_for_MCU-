// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// brews.ShockingBrew (SPN v4.0.3), implementation. ShockingBrew.h owns the
// port's scope and the reduction notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/brews/ShockingBrew.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Electricity.h"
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
namespace potions {
namespace brews {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.ShockingBrew";
const char* const kElectricity =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Electricity";

// Electricity is reached only through the registry (Blob::seed) and a
// template, so this never-invoked thunk keeps its translation unit (and
// registration) in the link. The volatile read in shatter() stops the
// optimiser from dropping it (the PotionOfFrost precedent).
spd::Ref<actors::blobs::Electricity> (*volatile const kLinkElectricity)() =
	[]() { return spd::makeRef<actors::blobs::Electricity>(); };

// Java dereferences Dungeon.level directly (ShockingBrew.java:44).
levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes boolean[] unchecked; the port refuses out of range instead of
// reading out of bounds.
bool heroFovAt(levels::Level& level, int32_t cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: cell %d, heroFOV length %d", where, cell,
			static_cast<int>(level.heroFOV.size()));
	}
	return level.heroFOV[static_cast<size_t>(cell)] != 0;
}

}  // namespace

// Java (:41-54).
ShockingBrew::ShockingBrew() {
	image_ = sprites::ItemSpriteSheet::BREW_SHOCKING;
}

void ShockingBrew::shatter(int32_t cell) {
	splash(cell);
	levels::Level& level = requireLevel("ShockingBrew::shatter");

	if (heroFovAt(level, cell, "ShockingBrew::shatter")) {
		// Java (:45-46): Sample.INSTANCE.play( Assets.Sounds.SHATTER/
		// LIGHTNING ) -- audio only, and Sample is unported.
	}

	const spd::Class* const electricity = spd::findClass(kElectricity);
	if (electricity == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"ShockingBrew::shatter: no C++ class is registered under \"%s\"",
			kElectricity);
	}
	// Linker anchor, not a call: see kLinkElectricity.
	(void)kLinkElectricity;

	// Java: PathFinder.buildDistanceMap( cell, BArray.not(
	//     Dungeon.level.solid, null ), 3 ); (:48)
	spd::game::com::watabou::utils::PathFinder::buildDistanceMap(
		cell, spd::game::com::watabou::utils::BArray::not_(level.solid), 3);

	// Java: for (int i = 0; i < PathFinder.distance.length; i++)
	//           if (PathFinder.distance[i] < Integer.MAX_VALUE)
	//               GameScene.add( Blob.seed( i, 20, Electricity.class ) );
	// (:49-53)
	const std::vector<int32_t>& distance =
		spd::game::com::watabou::utils::PathFinder::distance;
	for (int i = 0; i < static_cast<int>(distance.size()); i++) {
		if (distance[static_cast<size_t>(i)] < INT32_MAX) {
			const spd::Ref<actors::blobs::Blob> gas =
				actors::blobs::Blob::seed(i, 20, electricity);
			if (!gas) {
				spd::throwJavaException(
					"NullPointerException",
					"ShockingBrew::shatter: Blob.seed returned null");
			}
			scenes::GameScene::add(gas);
		}
	}
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ShockingBrew::javaClassName() const {
	return kName;
}

const messages::MessageClass* ShockingBrew::staticMessageClass() {
	static const messages::MessageClass kShockingBrewClass{
		kName, Brew::staticMessageClass()};
	return &kShockingBrewClass;
}

const messages::MessageClass* ShockingBrew::messageClass() const {
	return staticMessageClass();
}

bool ShockingBrew::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Brew::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredShockingBrew = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.ShockingBrew",
	ShockingBrew);

}  // namespace

}  // namespace brews
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
