// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// PotionOfLiquidFlame (SPN v4.0.3), implementation. PotionOfLiquidFlame.h owns
// the port's scope and the stub policy.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfLiquidFlame.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfLiquidFlame";
const char* const kFire =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";

// Fire is reached only through the registry (Blob::seed) and this template, so
// the never-invoked thunk keeps its translation unit (and its registration) in
// the link. The volatile read in shatter() stops the optimiser from dropping
// it.
spd::Ref<actors::blobs::Fire> (*volatile const kLinkFire)() = []() {
	return spd::makeRef<actors::blobs::Fire>();
};

// Java dereferences Dungeon.level directly (PotionOfLiquidFlame.java:43).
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

// Java (:40-57).
PotionOfLiquidFlame::PotionOfLiquidFlame() {
	icon = sprites::ItemSpriteSheet::Icons::POTION_LIQFLAME;
}

void PotionOfLiquidFlame::shatter(int32_t cell) {
	splash(cell);
	levels::Level& level = requireLevel("PotionOfLiquidFlame::shatter");

	if (heroFovAt(level, cell, "PotionOfLiquidFlame::shatter")) {
		// Java (:44): identify() is real.
		identify(true);
		// Java (:46-47): Sample.INSTANCE.play(SHATTER/BURNING) -- audio only.
	}

	const spd::Class* const fire = spd::findClass(kFire);
	if (fire == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"PotionOfLiquidFlame::shatter: no C++ class is registered under "
			"\"%s\"",
			kFire);
	}
	// Linker anchor, not a call: see kLinkFire.
	(void)kLinkFire;

	// Java: for (int offset : PathFinder.NEIGHBOURS9) { ... } (:50-56)
	for (const int32_t offset :
	     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS9) {
		const int32_t neighbor = cell + offset;
		if (neighbor < 0 ||
		    static_cast<size_t>(neighbor) >= level.solid.size()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"PotionOfLiquidFlame::shatter: cell %d, solid length %d",
				neighbor, static_cast<int>(level.solid.size()));
		}
		if (level.solid[static_cast<size_t>(neighbor)] != 0) {
			continue;
		}

		// Java: GameScene.add( Blob.seed( cell + offset, 2, Fire.class ) );
		const spd::Ref<actors::blobs::Blob> gas =
			actors::blobs::Blob::seed(neighbor, 2, fire);
		if (!gas) {
			spd::throwJavaException(
				"NullPointerException",
				"PotionOfLiquidFlame::shatter: Blob.seed returned null");
		}
		scenes::GameScene::add(gas);
	}
}

// Java (:60-62).
int PotionOfLiquidFlame::value() {
	return isKnown() ? 30 * quantity() : Potion::value();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* PotionOfLiquidFlame::javaClassName() const {
	return kName;
}

const messages::MessageClass* PotionOfLiquidFlame::staticMessageClass() {
	static const messages::MessageClass kPotionOfLiquidFlameClass{
		kName, Potion::staticMessageClass()};
	return &kPotionOfLiquidFlameClass;
}

const messages::MessageClass* PotionOfLiquidFlame::messageClass() const {
	return staticMessageClass();
}

bool PotionOfLiquidFlame::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Potion::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPotionOfLiquidFlame = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfLiquidFlame",
	PotionOfLiquidFlame);

}  // namespace

}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
