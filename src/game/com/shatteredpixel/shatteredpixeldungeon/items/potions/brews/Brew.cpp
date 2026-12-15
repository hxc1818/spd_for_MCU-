// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// brews.Brew (SPN v4.0.3), implementation. Brew.h owns the port's scope and
// the reduction notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/brews/Brew.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.Brew";

// Java dereferences Dungeon.level directly (NPE when null).
levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes boolean[] unchecked; the port refuses out of range instead of
// reading out of bounds.
void checkIndex(const levels::Level& level, int32_t cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.solid.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: cell %d, solid length %d", where, cell,
			static_cast<int>(level.solid.size()));
	}
}

}  // namespace

// Java (:32-37).
spd::ArrayList<spd::String> Brew::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Potion::actions(hero);
	actions.remove(spd::String(AC_DRINK));
	return actions;
}

// Java (:39-42).
spd::String Brew::defaultAction() {
	return spd::String(AC_THROW);
}

// Java (:44-47): GameScene.selectCell(thrower).
void Brew::doThrow(actors::hero::Hero* hero) {
	(void)hero;
	unportedMethod("Brew::doThrow", "GameScene.selectCell and CellSelector");
}

// Java (:52-55). SHADOW of Potion::isKnown (see the header note).
bool Brew::isKnown() const {
	return true;
}

// Java (:57-60).
int Brew::value() {
	return quantity() * 60;
}

// Java (:62-65).
int Brew::energyVal() {
	return quantity() * 12;
}

// The shared half of BlizzardBrew.shatter (:48-57) and InfernalBrew.shatter
// (:49-58): see the declaration. `splash()` and the heroFOV sound branch stay
// in each concrete shatter, next to Java's call sites.
void Brew::seedGasAround(int32_t cell, const char* blobClassName,
                         const char* where) {
	levels::Level& level = requireLevel(where);

	const spd::Class* const blobClass = spd::findClass(blobClassName);
	if (blobClass == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"%s: no C++ class is registered under \"%s\"", where,
			blobClassName);
	}

	int32_t centerVolume = 120;
	for (const int32_t offset :
	     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS8) {
		const int32_t neighbor = cell + offset;
		checkIndex(level, neighbor, where);
		if (!level.solid[static_cast<size_t>(neighbor)]) {
			// Java: GameScene.add( Blob.seed( cell+i, 120, BlobClass.class ) );
			const spd::Ref<actors::blobs::Blob> gas =
				actors::blobs::Blob::seed(neighbor, 120, blobClass);
			if (!gas) {
				// Java's GameScene.add(null) NPE'd at Actor.add(actor.id()).
				spd::throwJavaException(
					"NullPointerException",
					"%s: Blob.seed returned null", where);
			}
			// The blob sprite is VFX and skipped; scheduling is real.
			actors::Actor::add(gas);
		} else {
			centerVolume += 120;
		}
	}

	// Java: GameScene.add( Blob.seed( cell, centerVolume, BlobClass.class ) );
	const spd::Ref<actors::blobs::Blob> center =
		actors::blobs::Blob::seed(cell, centerVolume, blobClass);
	if (!center) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Blob.seed returned null", where);
	}
	actors::Actor::add(center);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Brew::javaClassName() const {
	return kName;
}

const messages::MessageClass* Brew::staticMessageClass() {
	static const messages::MessageClass kBrewClass{
		kName, Potion::staticMessageClass()};
	return &kBrewClass;
}

const messages::MessageClass* Brew::messageClass() const {
	return staticMessageClass();
}

bool Brew::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Potion::isInstanceOf(javaClassName);
}

}  // namespace brews
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
