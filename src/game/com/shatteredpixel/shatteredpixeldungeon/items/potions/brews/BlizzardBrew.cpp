// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// brews.BlizzardBrew (SPN v4.0.3), implementation. BlizzardBrew.h owns the
// port's scope and the reduction notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/brews/BlizzardBrew.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blizzard.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.BlizzardBrew";
const char* const kBlizzard =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blizzard";

// Blizzard is reached only through the registry (Blob::seed) and a template,
// so this never-invoked thunk keeps its translation unit (and registration) in
// the link. The volatile read in shatter() stops the optimiser from dropping
// it (the PotionOfFrost precedent).
spd::Ref<actors::blobs::Blizzard> (*volatile const kLinkBlizzard)() = []() {
	return spd::makeRef<actors::blobs::Blizzard>();
};

// Java dereferences Dungeon.level directly (BlizzardBrew.java:43).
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

// Java (:40-58).
BlizzardBrew::BlizzardBrew() {
	image_ = sprites::ItemSpriteSheet::BREW_BLIZZARD;
}

void BlizzardBrew::shatter(int32_t cell) {
	splash(cell);
	levels::Level& level = requireLevel("BlizzardBrew::shatter");

	if (heroFovAt(level, cell, "BlizzardBrew::shatter")) {
		// Java (:44-45): Sample.INSTANCE.play( Assets.Sounds.SHATTER/GAS ) --
		// audio only, and Sample is unported.
	}

	// Linker anchor, not a call: see kLinkBlizzard.
	(void)kLinkBlizzard;

	Brew::seedGasAround(cell, kBlizzard, "BlizzardBrew::shatter");
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* BlizzardBrew::javaClassName() const {
	return kName;
}

const messages::MessageClass* BlizzardBrew::staticMessageClass() {
	static const messages::MessageClass kBlizzardBrewClass{
		kName, Brew::staticMessageClass()};
	return &kBlizzardBrewClass;
}

const messages::MessageClass* BlizzardBrew::messageClass() const {
	return staticMessageClass();
}

bool BlizzardBrew::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Brew::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredBlizzardBrew = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.BlizzardBrew",
	BlizzardBrew);

}  // namespace

}  // namespace brews
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
