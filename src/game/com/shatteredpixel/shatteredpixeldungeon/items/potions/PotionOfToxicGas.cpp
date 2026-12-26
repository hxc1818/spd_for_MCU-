// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// PotionOfToxicGas (SPN v4.0.3), implementation. PotionOfToxicGas.h owns the
// port's scope and the stub policy.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfToxicGas.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ToxicGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfToxicGas";
const char* const kToxicGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas";

// ToxicGas is reached only through the registry (Blob::seed) and this
// template, so the never-invoked thunk keeps its translation unit (and its
// registration) in the link. The volatile read in shatter() stops the
// optimiser from dropping it.
spd::Ref<actors::blobs::ToxicGas> (*volatile const kLinkToxicGas)() = []() {
	return spd::makeRef<actors::blobs::ToxicGas>();
};

// Java dereferences Dungeon.level directly (PotionOfToxicGas.java:42).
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

// Java (:39-50).
PotionOfToxicGas::PotionOfToxicGas() {
	icon = sprites::ItemSpriteSheet::Icons::POTION_TOXICGAS;
}

void PotionOfToxicGas::shatter(int32_t cell) {
	splash(cell);
	levels::Level& level = requireLevel("PotionOfToxicGas::shatter");

	if (heroFovAt(level, cell, "PotionOfToxicGas::shatter")) {
		// Java (:43): identify() is real.
		identify(true);
		// Java (:45-46): Sample.INSTANCE.play(SHATTER/GAS) -- audio only.
	}

	const spd::Class* const toxicGas = spd::findClass(kToxicGas);
	if (toxicGas == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"PotionOfToxicGas::shatter: no C++ class is registered under "
			"\"%s\"",
			kToxicGas);
	}
	// Linker anchor, not a call: see kLinkToxicGas.
	(void)kLinkToxicGas;

	// Java: GameScene.add( Blob.seed( cell, 1000, ToxicGas.class ) ); (:49)
	const spd::Ref<actors::blobs::Blob> gas =
		actors::blobs::Blob::seed(cell, 1000, toxicGas);
	if (!gas) {
		spd::throwJavaException(
			"NullPointerException",
			"PotionOfToxicGas::shatter: Blob.seed returned null");
	}
	scenes::GameScene::add(gas);
}

// Java (:53-55).
int PotionOfToxicGas::value() {
	return isKnown() ? 30 * quantity() : Potion::value();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* PotionOfToxicGas::javaClassName() const {
	return kName;
}

const messages::MessageClass* PotionOfToxicGas::staticMessageClass() {
	static const messages::MessageClass kPotionOfToxicGasClass{
		kName, Potion::staticMessageClass()};
	return &kPotionOfToxicGasClass;
}

const messages::MessageClass* PotionOfToxicGas::messageClass() const {
	return staticMessageClass();
}

bool PotionOfToxicGas::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Potion::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPotionOfToxicGas = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfToxicGas",
	PotionOfToxicGas);

}  // namespace

}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
