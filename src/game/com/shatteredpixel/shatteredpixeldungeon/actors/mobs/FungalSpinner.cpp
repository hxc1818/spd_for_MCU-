// SPD-MCU -- port of ...actors.mobs.FungalSpinner. See FungalSpinner.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/FungalSpinner.h"

#include <cstddef>
#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Regrowth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

using spd::game::com::watabou::utils::PathFinder;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.FungalSpinner";

// -fno-rtti: the exact dotted name stands in for Regrowth.class.
const char* const kRegrowth =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Regrowth";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.FungalSpinner",
	FungalSpinner);

// Static-archive anchor: Regrowth is named by a dotted string plus the
// registry, so the linker could drop its TU (RotHeart's kLinkToxicGas
// pattern).
spd::Ref<blobs::Regrowth> (*volatile const kLinkRegrowth)() = []() {
	return spd::makeRef<blobs::Regrowth>();
};

levels::Level& levelOrThrow(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

}  // namespace

// Java's instance initializer (:35-43) plus the immunity block (:70-72).
FungalSpinner::FungalSpinner() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.FungalSpinnerSprite";

	HP = HT = 40;
	defenseSkill_ = 16;

	EXP = 7;
	maxLvl = -2;

	(void)kLinkRegrowth;
	immunities.add(spd::String(kRegrowth));
}

const char* FungalSpinner::javaClassName() const {
	return kName;
}

// Java: @Override protected void applyWebToCell(int cell) (:45-48)
//   GameScene.add(Blob.seed(cell, 40, Regrowth.class));
// C++ SHADOW of the non-virtual Spinner::applyWebToCell (see the header).
void FungalSpinner::applyWebToCell(int32_t cell) {
	const spd::Class* const regrowth = spd::findClass(kRegrowth);
	if (regrowth == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"FungalSpinner::applyWebToCell(): Regrowth is not registered");
	}
	const spd::Ref<blobs::Blob> blob =
		blobs::Blob::seed(cell, 40, regrowth);
	if (!blob) {
		// Java's GameScene.add(null) would NPE at Actor.add; Blob.seed only
		// returns null for a null type, which the check above rules out.
		spd::throwJavaException(
			"NullPointerException",
			"FungalSpinner::applyWebToCell(): Blob.seed returned null");
	}

	// Java: GameScene.add(Blob) is Actor.add(blob) plus the blob sprite.
	Actor::add(blob);
	if (scenes::GameScene::scene != nullptr) {
		// SEAM: scene.addBlobSprite(blob) -- rendering only; the sprite and
		// BlobEmitter are unported (Spinner's precedent).
	}
}

// Java: @Override public void damage(int dmg, Object src) (:50-63)
void FungalSpinner::damage(int32_t dmg, const Char::DamageSource& src) {
	levels::Level& level = levelOrThrow("FungalSpinner::damage()");
	int32_t grassCells = 0;
	for (const int32_t i : PathFinder::NEIGHBOURS9) {
		const int32_t cell = pos + i;
		if (cell < 0 ||
		    static_cast<std::size_t>(cell) >= level.map.size()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"FungalSpinner::damage(): map[%d] outside the %d-cell level "
				"(FungalSpinner.java:54-55)",
				cell, static_cast<int>(level.map.size()));
		}
		if (level.map[static_cast<std::size_t>(cell)] ==
		        levels::Terrain::FURROWED_GRASS ||
		    level.map[static_cast<std::size_t>(cell)] ==
		        levels::Terrain::HIGH_GRASS) {
			grassCells++;
		}
	}
	// first adjacent grass cell reduces damage taken by 30%, each one after
	// reduces by another 10%
	if (grassCells > 0) {
		dmg = spd::Math::round(static_cast<float>(dmg * (8 - grassCells)) /
		                      10.0f);
	}

	Mob::damage(dmg, src);
}

// Java: @Override public int attackProc(Char enemy, int damage) (:65-68) --
// does not apply poison, and does not call super either.
int32_t FungalSpinner::attackProc(Char* enemy, int32_t damage) {
	(void)enemy;
	return damage;
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
