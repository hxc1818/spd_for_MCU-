// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.
// PotionOfStormClouds (SPN v4.0.3), implementation. PotionOfStormClouds.h
// owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/PotionOfStormClouds.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/StormCloud.h"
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
namespace exotic {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfStormClouds";
const char* const kStormCloud =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.StormCloud";

// StormCloud is reached only through the registry (Blob::seed) and this
// template, so the never-invoked thunk keeps its translation unit (and its
// registration) in the link. The volatile read in shatter() stops the
// optimiser from dropping it (see Acidic.cpp's kLinkOoze).
spd::Ref<actors::blobs::StormCloud> (*volatile const kLinkStormCloud)() = []() {
	return spd::makeRef<actors::blobs::StormCloud>();
};

// Java dereferences Dungeon.level directly (PotionOfStormClouds.java:44).
levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes boolean[] unchecked; the port refuses out of range instead of
// reading out of bounds.
bool flagAt(const spd::game::com::watabou::utils::BoolArray& flags,
            int32_t cell, const char* what, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= flags.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: %s cell %d, length %d", where, what, cell,
			static_cast<int>(flags.size()));
	}
	return flags[static_cast<size_t>(cell)] != 0;
}

}  // namespace

// Java (:40-60).
PotionOfStormClouds::PotionOfStormClouds() {
	icon = sprites::ItemSpriteSheet::Icons::POTION_STRMCLOUD;
}

void PotionOfStormClouds::shatter(int32_t cell) {
	splash(cell);
	levels::Level& level = requireLevel("PotionOfStormClouds::shatter");

	if (flagAt(level.heroFOV, cell, "heroFOV",
	           "PotionOfStormClouds::shatter")) {
		// Java (:44): identify() is real.
		identify(true);
		// Java (:48-49): Sample.INSTANCE.play(SHATTER/GAS) -- audio only.
	}

	const spd::Class* const storm = spd::findClass(kStormCloud);
	if (storm == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"PotionOfStormClouds::shatter: no C++ class is registered "
			"under \"%s\"",
			kStormCloud);
	}
	// Linker anchor, not a call: see kLinkStormCloud.
	(void)kLinkStormCloud;

	// Java (:51): int centerVolume = 120;
	int32_t centerVolume = 120;
	for (const int32_t offset :
	     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS8) {
		const int32_t neighbor = cell + offset;
		if (!flagAt(level.solid, neighbor, "solid",
		            "PotionOfStormClouds::shatter")) {
			// Java (:54): GameScene.add( Blob.seed( cell+i, 120,
			// StormCloud.class ) );
			const spd::Ref<actors::blobs::Blob> gas =
				actors::blobs::Blob::seed(neighbor, 120, storm);
			if (!gas) {
				spd::throwJavaException(
					"NullPointerException",
					"PotionOfStormClouds::shatter: Blob.seed returned null");
			}
			scenes::GameScene::add(gas);
		} else {
			// Java (:56): centerVolume += 120;
			centerVolume += 120;
		}
	}

	// Java (:59): GameScene.add( Blob.seed( cell, centerVolume, StormCloud.class ) );
	const spd::Ref<actors::blobs::Blob> center =
		actors::blobs::Blob::seed(cell, centerVolume, storm);
	if (!center) {
		spd::throwJavaException(
			"NullPointerException",
			"PotionOfStormClouds::shatter: Blob.seed returned null");
	}
	scenes::GameScene::add(center);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* PotionOfStormClouds::javaClassName() const {
	return kName;
}

const messages::MessageClass* PotionOfStormClouds::staticMessageClass() {
	static const messages::MessageClass kPotionOfStormCloudsClass{
		kName, ExoticPotion::staticMessageClass()};
	return &kPotionOfStormCloudsClass;
}

const messages::MessageClass* PotionOfStormClouds::messageClass() const {
	return staticMessageClass();
}

bool PotionOfStormClouds::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       ExoticPotion::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPotionOfStormClouds = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfStormClouds",
	PotionOfStormClouds);

}  // namespace

}  // namespace exotic
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
