// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// PotionOfFrost (SPN v4.0.3), implementation. PotionOfFrost.h owns the port's
// scope and the stub policy.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfFrost.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Freezing.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfFrost";
const char* const kFreezing =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Freezing";

// Freezing is reached only through the registry (Blob::seed) and this
// template, so the never-invoked thunk keeps its translation unit (and its
// registration) in the link. The volatile read in shatter() stops the
// optimiser from dropping it.
spd::Ref<actors::blobs::Freezing> (*volatile const kLinkFreezing)() = []() {
	return spd::makeRef<actors::blobs::Freezing>();
};

// Java dereferences Dungeon.level directly (PotionOfFrost.java:43).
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
PotionOfFrost::PotionOfFrost() {
	icon = sprites::ItemSpriteSheet::Icons::POTION_FROST;
}

void PotionOfFrost::shatter(int32_t cell) {
	splash(cell);

	levels::Level& level = requireLevel("PotionOfFrost::shatter");

	if (heroFovAt(level, cell, "PotionOfFrost::shatter")) {
		// Java (:44): identify() is real.
		identify(true);
		// Java (:46): Sample.INSTANCE.play( Assets.Sounds.SHATTER ) -- audio
		// only, and Sample is unported.
	}

	const spd::Class* const freezing = spd::findClass(kFreezing);
	if (freezing == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"PotionOfFrost::shatter: no C++ class is registered under \"%s\"",
			kFreezing);
	}
	// Linker anchor, not a call: see kLinkFreezing.
	(void)kLinkFreezing;

	// Java: for (int offset : PathFinder.NEIGHBOURS9) { ... } (:49-55)
	for (const int32_t offset :
	     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS9) {
		const int32_t neighbor = cell + offset;
		if (neighbor < 0 ||
		    static_cast<size_t>(neighbor) >= level.solid.size()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"PotionOfFrost::shatter: cell %d, solid length %d", neighbor,
				static_cast<int>(level.solid.size()));
		}
		if (level.solid[static_cast<size_t>(neighbor)] != 0) {
			continue;
		}

		// Java: GameScene.add( Blob.seed( cell + offset, 10, Freezing.class ) );
		const spd::Ref<actors::blobs::Blob> gas =
			actors::blobs::Blob::seed(neighbor, 10, freezing);
		if (!gas) {
			// Java's GameScene.add(null) NPE'd at Actor.add(actor.id()).
			spd::throwJavaException(
				"NullPointerException",
				"PotionOfFrost::shatter: Blob.seed returned null");
		}
		scenes::GameScene::add(gas);
	}
}

// Java (:60-62).
int PotionOfFrost::value() {
	return isKnown() ? 30 * quantity() : Potion::value();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* PotionOfFrost::javaClassName() const {
	return kName;
}

const messages::MessageClass* PotionOfFrost::staticMessageClass() {
	static const messages::MessageClass kPotionOfFrostClass{
		kName, Potion::staticMessageClass()};
	return &kPotionOfFrostClass;
}

const messages::MessageClass* PotionOfFrost::messageClass() const {
	return staticMessageClass();
}

bool PotionOfFrost::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Potion::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPotionOfFrost = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfFrost",
	PotionOfFrost);

}  // namespace

}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
