// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// Regrowth (SPN v4.0.3), implementation. Regrowth.h owns the scope and the
// guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Regrowth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BlobEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/LeafParticle.h"

#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Roots.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace blobs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Regrowth";
// Roots IS ported; this is its registry/message identity.
const char* const kRootsName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Roots";

// Java dereferences Dungeon.level directly (NPE when null); keep it loud.
levels::Level& currentLevel(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java array access throws ArrayIndexOutOfBoundsException; guard it.
int32_t javaGet(const std::vector<int32_t>& a, int32_t i, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)];
}

// Buff::prolong<Roots>() reaches Roots through the registry, and the blob only
// names it as a string plus the template argument. A static library would drop
// Roots.cpp.obj (and its SPD_REGISTER_CLASS initializer) unless some TU
// references one of its symbols; this never-called thunk supplies the missing
// reference: constructing a Roots names Roots::Roots(). The volatile read in
// evolve() stops the optimiser from discarding it -- GrippingTrap's
// kLinkCripple pattern.
spd::Ref<buffs::Roots> (*volatile const kLinkRoots)() = []() {
	return spd::makeRef<buffs::Roots>();
};

}  // namespace

// Java: @Override protected void evolve() (:37-73).
void Regrowth::evolve() {
	Blob::evolve();

	// Linker anchor, not a call: see kLinkRoots.
	(void)kLinkRoots;

	if (volume > 0) {
		levels::Level& level = currentLevel("Regrowth::evolve");
		const int32_t width = level.width();

		int32_t cell;

		for (int32_t i = area.left; i < area.right; i++) {
			for (int32_t j = area.top; j < area.bottom; j++) {
				cell = i + j * width;
				if (javaGet(off, cell, "Regrowth::evolve") > 0) {
					const int32_t c = javaGet(level.map, cell,
					                          "Regrowth::evolve");
					int32_t c1 = c;
					if (c == levels::Terrain::EMPTY ||
					    c == levels::Terrain::EMBERS ||
					    c == levels::Terrain::EMPTY_DECO) {
						c1 = (javaGet(cur, cell, "Regrowth::evolve") > 9 &&
						      Actor::findChar(cell) == nullptr)
						         ? levels::Terrain::HIGH_GRASS
						         : levels::Terrain::GRASS;
					} else if ((c == levels::Terrain::GRASS ||
					            c == levels::Terrain::FURROWED_GRASS) &&
					           javaGet(cur, cell, "Regrowth::evolve") > 9 &&
					           level.plants.get(cell) == nullptr &&
					           Actor::findChar(cell) == nullptr) {
						c1 = levels::Terrain::HIGH_GRASS;
					}

					if (c1 != c) {
						levels::Level::set(cell, c1);
						scenes::GameScene::updateMap(cell);
					}

					Char* const ch = Actor::findChar(cell);
					if (ch != nullptr &&
					    !ch->isImmune(Char::DamageSource(kName)) &&
					    javaGet(off, cell, "Regrowth::evolve") > 1) {
						// Java: Buff.prolong(ch, Roots.class, TICK);
						buffs::Buff::prolong<buffs::Roots>(
							ch->shared_from_this(), kRootsName,
							Actor::TICK);
					}
				}
			}
		}
		Dungeon::observe();
	}
}

// Java: @Override public void use( BlobEmitter emitter ) (:75-80).
void Regrowth::use(effects::BlobEmitter* emitter) {
	Blob::use(emitter);
	if (emitter == nullptr) {
		// Java: emitter.start(...) on null -- NPE.
		spd::throwJavaException(
			"NullPointerException",
			"Regrowth::use: emitter is null (Java NPE'd at emitter.start, "
			"Regrowth.java:79)");
	}
	// Java: emitter.start( LeafParticle.LEVEL_SPECIFIC, 0.2f, 0 );
	emitter->start(effects::particles::LeafParticle::LEVEL_SPECIFIC, 0.2f, 0);
}

const char* Regrowth::javaClassName() const {
	return kName;
}

bool Regrowth::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Blob::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Regrowth", Regrowth);

}  // namespace

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
