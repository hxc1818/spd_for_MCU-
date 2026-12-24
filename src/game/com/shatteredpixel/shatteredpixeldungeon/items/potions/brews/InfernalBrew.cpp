// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// brews.InfernalBrew (SPN v4.0.3), implementation. InfernalBrew.h owns the
// port's scope and the reduction notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/brews/InfernalBrew.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Inferno.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.InfernalBrew";
const char* const kInferno =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Inferno";

// Inferno is reached only through the registry (Blob::seed) and a template,
// so this never-invoked thunk keeps its translation unit (and registration) in
// the link. The volatile read in shatter() stops the optimiser from dropping
// it (the PotionOfFrost precedent).
spd::Ref<actors::blobs::Inferno> (*volatile const kLinkInferno)() = []() {
	return spd::makeRef<actors::blobs::Inferno>();
};

// Java dereferences Dungeon.level directly (InfernalBrew.java:44).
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

// Java (:40-59).
InfernalBrew::InfernalBrew() {
	image_ = sprites::ItemSpriteSheet::BREW_INFERNAL;
}

void InfernalBrew::shatter(int32_t cell) {
	splash(cell);
	levels::Level& level = requireLevel("InfernalBrew::shatter");

	if (heroFovAt(level, cell, "InfernalBrew::shatter")) {
		// Java (:45-46): Sample.INSTANCE.play( Assets.Sounds.SHATTER/GAS ) --
		// audio only, and Sample is unported.
	}

	// Linker anchor, not a call: see kLinkInferno.
	(void)kLinkInferno;

	Brew::seedGasAround(cell, kInferno, "InfernalBrew::shatter");
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* InfernalBrew::javaClassName() const {
	return kName;
}

const messages::MessageClass* InfernalBrew::staticMessageClass() {
	static const messages::MessageClass kInfernalBrewClass{
		kName, Brew::staticMessageClass()};
	return &kInfernalBrewClass;
}

const messages::MessageClass* InfernalBrew::messageClass() const {
	return staticMessageClass();
}

bool InfernalBrew::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Brew::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredInfernalBrew = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.InfernalBrew",
	InfernalBrew);

}  // namespace

}  // namespace brews
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
