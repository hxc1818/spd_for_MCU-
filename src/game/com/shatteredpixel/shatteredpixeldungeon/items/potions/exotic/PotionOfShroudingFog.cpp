// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.
// PotionOfShroudingFog (SPN v4.0.3), implementation. PotionOfShroudingFog.h
// owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/PotionOfShroudingFog.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/SmokeScreen.h"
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
	"PotionOfShroudingFog";
const char* const kSmokeScreen =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.SmokeScreen";

// SmokeScreen is reached only through the registry (Blob::seed) and this
// template, so the never-invoked thunk keeps its translation unit (and its
// registration) in the link. The volatile read in shatter() stops the
// optimiser from dropping it (see Acidic.cpp's kLinkOoze).
spd::Ref<actors::blobs::SmokeScreen> (*volatile const kLinkSmokeScreen)() =
	[]() { return spd::makeRef<actors::blobs::SmokeScreen>(); };

// Java dereferences Dungeon.level directly (PotionOfShroudingFog.java:44).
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
PotionOfShroudingFog::PotionOfShroudingFog() {
	icon = sprites::ItemSpriteSheet::Icons::POTION_SHROUDFOG;
}

void PotionOfShroudingFog::shatter(int32_t cell) {
	splash(cell);
	levels::Level& level = requireLevel("PotionOfShroudingFog::shatter");

	if (flagAt(level.heroFOV, cell, "heroFOV",
	           "PotionOfShroudingFog::shatter")) {
		// Java (:44): identify() is real.
		identify(true);
		// Java (:48-49): Sample.INSTANCE.play(SHATTER/GAS) -- audio only.
	}

	const spd::Class* const smoke = spd::findClass(kSmokeScreen);
	if (smoke == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"PotionOfShroudingFog::shatter: no C++ class is registered "
			"under \"%s\"",
			kSmokeScreen);
	}
	// Linker anchor, not a call: see kLinkSmokeScreen.
	(void)kLinkSmokeScreen;

	// Java (:51): int centerVolume = 180;
	int32_t centerVolume = 180;
	for (const int32_t offset :
	     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS8) {
		const int32_t neighbor = cell + offset;
		if (!flagAt(level.solid, neighbor, "solid",
		            "PotionOfShroudingFog::shatter")) {
			// Java (:54): GameScene.add( Blob.seed( cell+i, 180,
			// SmokeScreen.class ) );
			const spd::Ref<actors::blobs::Blob> gas =
				actors::blobs::Blob::seed(neighbor, 180, smoke);
			if (!gas) {
				spd::throwJavaException(
					"NullPointerException",
					"PotionOfShroudingFog::shatter: Blob.seed returned null");
			}
			scenes::GameScene::add(gas);
		} else {
			// Java (:56): centerVolume += 180;
			centerVolume += 180;
		}
	}

	// Java (:59): GameScene.add( Blob.seed( cell, centerVolume, SmokeScreen.class ) );
	const spd::Ref<actors::blobs::Blob> center =
		actors::blobs::Blob::seed(cell, centerVolume, smoke);
	if (!center) {
		spd::throwJavaException(
			"NullPointerException",
			"PotionOfShroudingFog::shatter: Blob.seed returned null");
	}
	scenes::GameScene::add(center);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* PotionOfShroudingFog::javaClassName() const {
	return kName;
}

const messages::MessageClass* PotionOfShroudingFog::staticMessageClass() {
	static const messages::MessageClass kPotionOfShroudingFogClass{
		kName, ExoticPotion::staticMessageClass()};
	return &kPotionOfShroudingFogClass;
}

const messages::MessageClass* PotionOfShroudingFog::messageClass() const {
	return staticMessageClass();
}

bool PotionOfShroudingFog::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       ExoticPotion::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPotionOfShroudingFog = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfShroudingFog",
	PotionOfShroudingFog);

}  // namespace

}  // namespace exotic
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
