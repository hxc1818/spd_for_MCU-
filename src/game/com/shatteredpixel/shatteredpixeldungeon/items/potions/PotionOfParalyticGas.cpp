// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// PotionOfParalyticGas (SPN v4.0.3), implementation. PotionOfParalyticGas.h
// owns the port's scope and the stub policy.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfParalyticGas.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ParalyticGas.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.potions."
	"PotionOfParalyticGas";
const char* const kParalyticGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ParalyticGas";

// ParalyticGas is reached only through the registry (Blob::seed) and this
// template, so the never-invoked thunk keeps its translation unit (and its
// registration) in the link. The volatile read in shatter() stops the
// optimiser from dropping it.
spd::Ref<actors::blobs::ParalyticGas> (*volatile const kLinkParalyticGas)() =
	[]() { return spd::makeRef<actors::blobs::ParalyticGas>(); };

// Java dereferences Dungeon.level directly (PotionOfParalyticGas.java:42).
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
PotionOfParalyticGas::PotionOfParalyticGas() {
	icon = sprites::ItemSpriteSheet::Icons::POTION_PARAGAS;
}

void PotionOfParalyticGas::shatter(int32_t cell) {
	splash(cell);
	levels::Level& level = requireLevel("PotionOfParalyticGas::shatter");

	if (heroFovAt(level, cell, "PotionOfParalyticGas::shatter")) {
		// Java (:43): identify() is real.
		identify(true);
		// Java (:45-46): Sample.INSTANCE.play(SHATTER/GAS) -- audio only.
	}

	const spd::Class* const paralyticGas = spd::findClass(kParalyticGas);
	if (paralyticGas == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"PotionOfParalyticGas::shatter: no C++ class is registered under "
			"\"%s\"",
			kParalyticGas);
	}
	// Linker anchor, not a call: see kLinkParalyticGas.
	(void)kLinkParalyticGas;

	// Java: GameScene.add( Blob.seed( cell, 1000, ParalyticGas.class ) ); (:49)
	const spd::Ref<actors::blobs::Blob> gas =
		actors::blobs::Blob::seed(cell, 1000, paralyticGas);
	if (!gas) {
		spd::throwJavaException(
			"NullPointerException",
			"PotionOfParalyticGas::shatter: Blob.seed returned null");
	}
	scenes::GameScene::add(gas);
}

// Java (:53-55).
int PotionOfParalyticGas::value() {
	return isKnown() ? 40 * quantity() : Potion::value();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* PotionOfParalyticGas::javaClassName() const {
	return kName;
}

const messages::MessageClass* PotionOfParalyticGas::staticMessageClass() {
	static const messages::MessageClass kPotionOfParalyticGasClass{
		kName, Potion::staticMessageClass()};
	return &kPotionOfParalyticGasClass;
}

const messages::MessageClass* PotionOfParalyticGas::messageClass() const {
	return staticMessageClass();
}

bool PotionOfParalyticGas::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Potion::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPotionOfParalyticGas = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfParalyticGas",
	PotionOfParalyticGas);

}  // namespace

}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
