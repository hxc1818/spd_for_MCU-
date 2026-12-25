// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.blobs.
// Foliage (SPN v4.0.3), implementation. Foliage.h owns the scope and guards.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Foliage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BlobEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ShaftParticle.h"

#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Shadows.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace blobs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Foliage";

// Fire and Shadows are named only as a registry string / template argument,
// so the thunks below keep their SPD_REGISTER_CLASS initializers alive in a
// static archive (StormCloud.cpp's kLinkFire).
const char* const kFireName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kShadowsName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Shadows";

spd::Ref<Fire> (*volatile const kLinkFire)() = []() {
	return spd::makeRef<Fire>();
};

spd::Ref<buffs::Shadows> (*volatile const kLinkShadows)() = []() {
	return spd::makeRef<buffs::Shadows>();
};

// Java dereferences Dungeon.level directly (NPE when null); keep it loud.
levels::Level& currentLevel(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java array access throws ArrayIndexOutOfBoundsException; the port cannot
// index out of bounds silently (undefined behaviour), so every access Java
// performed unchecked goes through these helpers, Blob.cpp style.
int32_t javaGet(const std::vector<int32_t>& a, int32_t i, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)];
}

int32_t javaSet(std::vector<int32_t>& a, int32_t i, int32_t value,
                const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	a[static_cast<size_t>(i)] = value;
	return value;
}

// Messages class chain: Foliage -> Blob -> Actor -> java.lang.Object.
// Blob.h has no messageClass() seam and is not edited by this batch.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kActorClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObjectClass};
const messages::MessageClass kBlobClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob",
	&kActorClass};
const messages::MessageClass kFoliageClass{kName, &kBlobClass};

}  // namespace

// Java: @Override public Notes.Landmark landmark() (:39-42)
//   return Notes.Landmark.GARDEN;
// Notes is unported; the dotted enum constant is the Mob::landmark()
// convention (DemonSpawner.cpp).
const char* Foliage::landmark() {
	return "com.shatteredpixel.shatteredpixeldungeon.journal.Notes$Landmark"
	       ".GARDEN";
}

// Java: @Override protected void evolve() (:44-93).
void Foliage::evolve() {
	levels::Level& level = currentLevel("Foliage::evolve");

	// Java: boolean seen = false; -- assigned in the loop below and never read
	// again in this Java version; kept for a faithful diff.
	bool seen = false;

	// Java: Fire fire = (Fire)Dungeon.level.blobs.get( Fire.class );
	spd::Ref<Blob> fire;
	if (const spd::Class* const fireClass = spd::findClass(kFireName)) {
		fire = level.blobs.get(fireClass);
	}

	// Linker anchors, not calls: see kLinkFire / kLinkShadows.
	(void)kLinkFire;
	(void)kLinkShadows;

	const int32_t width = level.width();

	int32_t cell;
	for (int32_t i = area.left; i < area.right; i++) {
		for (int32_t j = area.top; j < area.bottom; j++) {
			cell = i + j * width;
			if (javaGet(cur, cell, "Foliage::evolve") > 0) {
				volume += javaSet(off, cell,
				                  javaGet(cur, cell, "Foliage::evolve"),
				                  "Foliage::evolve");

				if (javaGet(level.map, cell, "Foliage::evolve") ==
				    levels::Terrain::EMBERS) {
					// only turn terrain into grass if no fire is adjacent
					bool valid = true;
					if (fire != nullptr && fire->volume > 0) {
						for (int32_t k :
						     spd::game::com::watabou::utils::PathFinder::
						         NEIGHBOURS9) {
							if (javaGet(fire->cur, cell + k,
							            "Foliage::evolve(fire)") > 0) {
								valid = false;
							}
						}
					}
					if (valid) {
						levels::Level::set(cell, levels::Terrain::GRASS);
						scenes::GameScene::updateMap(cell);
					}
				}

				// Java: seen = seen || Dungeon.level.visited[cell];
				if (cell < 0 ||
				    static_cast<size_t>(cell) >= level.visited.size()) {
					spd::throwJavaException(
						"ArrayIndexOutOfBoundsException",
						"Foliage::evolve: visited index %d, length %d", cell,
						static_cast<int>(level.visited.size()));
				}
				seen = seen ||
				       level.visited[static_cast<size_t>(cell)] != 0;
			} else {
				javaSet(off, cell, 0, "Foliage::evolve");
			}
		}
	}
	(void)seen;

	// Java: Hero hero = Dungeon.hero;
	if (Dungeon::hero == nullptr) {
		// Java NPEs at hero.isAlive() (Foliage.java:87).
		spd::throwJavaException(
			"NullPointerException",
			"Foliage::evolve(): Dungeon.hero is null (Foliage.java:87)");
	}
	const spd::Ref<Char> hero = Dungeon::hero;
	if (hero->isAlive() && javaGet(cur, hero->pos, "Foliage::evolve") > 0) {
		// Java: Shadows s = Buff.affect( hero, Shadows.class );
		const spd::Ref<buffs::Shadows> s =
			buffs::Buff::affect<buffs::Shadows>(hero, kShadowsName);
		if (s != nullptr) {
			s->prolong();
		}
	}
}

// Java: @Override public void use( BlobEmitter emitter ) (:95-99).
void Foliage::use(effects::BlobEmitter* emitter) {
	Blob::use(emitter);
	if (emitter == nullptr) {
		// Java: emitter.start(...) on null -- NPE.
		spd::throwJavaException(
			"NullPointerException",
			"Foliage::use: emitter is null (Java NPE'd at emitter.start, "
			"Foliage.java:98)");
	}
	// Java: emitter.start( ShaftParticle.FACTORY, 0.9f, 0 );
	emitter->start(effects::particles::ShaftParticle::FACTORY, 0.9f, 0);
}

// Java: @Override public String tileDesc() (:101-104).
spd::String Foliage::tileDesc() {
	return messages::Messages::get(&kFoliageClass, "desc");
}

const char* Foliage::javaClassName() const {
	return kName;
}

bool Foliage::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Blob::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Foliage", Foliage);

}  // namespace

}  // namespace blobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
