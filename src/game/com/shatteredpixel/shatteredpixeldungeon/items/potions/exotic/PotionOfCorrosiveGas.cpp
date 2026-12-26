// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.
// PotionOfCorrosiveGas (SPN v4.0.3), implementation. PotionOfCorrosiveGas.h
// owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/PotionOfCorrosiveGas.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/CorrosiveGas.h"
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
	"PotionOfCorrosiveGas";
const char* const kCorrosiveGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.CorrosiveGas";

// CorrosiveGas is reached only through the registry (Blob::seed) and this
// template, so the never-invoked thunk keeps its translation unit (and its
// registration) in the link. The volatile read in shatter() stops the
// optimiser from dropping it (see Acidic.cpp's kLinkOoze).
spd::Ref<actors::blobs::CorrosiveGas> (*volatile const kLinkCorrosiveGas)() =
	[]() { return spd::makeRef<actors::blobs::CorrosiveGas>(); };

// Java dereferences Dungeon.level directly (PotionOfCorrosiveGas.java:44).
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
PotionOfCorrosiveGas::PotionOfCorrosiveGas() {
	icon = sprites::ItemSpriteSheet::Icons::POTION_CORROGAS;
}

void PotionOfCorrosiveGas::shatter(int32_t cell) {
	splash(cell);
	levels::Level& level = requireLevel("PotionOfCorrosiveGas::shatter");

	if (flagAt(level.heroFOV, cell, "heroFOV",
	           "PotionOfCorrosiveGas::shatter")) {
		// Java (:44): identify() is real.
		identify(true);
		// Java (:48-49): Sample.INSTANCE.play(SHATTER/GAS) -- audio only.
	}

	const spd::Class* const corrosiveGas = spd::findClass(kCorrosiveGas);
	if (corrosiveGas == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"PotionOfCorrosiveGas::shatter: no C++ class is registered "
			"under \"%s\"",
			kCorrosiveGas);
	}
	// Linker anchor, not a call: see kLinkCorrosiveGas.
	(void)kLinkCorrosiveGas;

	// Java (:51): int centerVolume = 25;
	int32_t centerVolume = 25;
	for (const int32_t offset :
	     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS8) {
		const int32_t neighbor = cell + offset;
		if (!flagAt(level.solid, neighbor, "solid",
		            "PotionOfCorrosiveGas::shatter")) {
			// Java (:54): GameScene.add(
			//   Blob.seed(cell+i, 25, CorrosiveGas.class)
			//     .setStrength(2 + Dungeon.scalingDepth()/5));
			const spd::Ref<actors::blobs::Blob> gas =
				actors::blobs::Blob::seed(neighbor, 25, corrosiveGas);
			if (!gas) {
				spd::throwJavaException(
					"NullPointerException",
					"PotionOfCorrosiveGas::shatter: Blob.seed returned null");
			}
			static_cast<actors::blobs::CorrosiveGas*>(gas.get())
				->setStrength(2 + Dungeon::scalingDepth() / 5);
			scenes::GameScene::add(gas);
		} else {
			// Java (:56): centerVolume += 25;
			centerVolume += 25;
		}
	}

	// Java (:59): GameScene.add( Blob.seed( cell, centerVolume,
	// CorrosiveGas.class ).setStrength( 2 + Dungeon.scalingDepth()/5) );
	const spd::Ref<actors::blobs::Blob> center =
		actors::blobs::Blob::seed(cell, centerVolume, corrosiveGas);
	if (!center) {
		spd::throwJavaException(
			"NullPointerException",
			"PotionOfCorrosiveGas::shatter: Blob.seed returned null");
	}
	static_cast<actors::blobs::CorrosiveGas*>(center.get())
		->setStrength(2 + Dungeon::scalingDepth() / 5);
	scenes::GameScene::add(center);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* PotionOfCorrosiveGas::javaClassName() const {
	return kName;
}

const messages::MessageClass* PotionOfCorrosiveGas::staticMessageClass() {
	static const messages::MessageClass kPotionOfCorrosiveGasClass{
		kName, ExoticPotion::staticMessageClass()};
	return &kPotionOfCorrosiveGasClass;
}

const messages::MessageClass* PotionOfCorrosiveGas::messageClass() const {
	return staticMessageClass();
}

bool PotionOfCorrosiveGas::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       ExoticPotion::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPotionOfCorrosiveGas = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfCorrosiveGas",
	PotionOfCorrosiveGas);

}  // namespace

}  // namespace exotic
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
