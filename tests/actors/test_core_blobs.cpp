// Unit tests for the core blob ports:
//   com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire
//   com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas
//   com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ParalyticGas
//
// WHAT THIS PINS, and why each section would fail if someone "improved" the
// port:
//
//  1. Identity and the Actor seam: javaClassName()/isInstanceOf() agree with
//     the registry names, the default act priorities are BLOB_PRIO, and
//     ParalyticGas keeps its instance-initializer override MOB_PRIO - 1
//     (it must act AFTER mobs). tileDesc() returns a non-empty message, never
//     Java's null.
//  2. The class registry: every dotted name resolves, the factory constructs
//     the right C++ type, and Blob::seed() uses that factory to create a Fire
//     with the seeded volume.
//  3. Fire::evolve(): decay by one (cur 5 -> off 4), volume accounting, and
//     the re-ignition branch -- a flammable neighbour of a burning cell gets
//     the flat 4 and the area grows under the loop (Java re-reads the bounds).
//  4. Fire::evolve() vs. Freezing: with a Blob installed under the Freezing
//     registry key, the burning cell is extinguished (both cur and off set to
//     0) and the freezing blob loses its volume. Freezing itself is unported;
//     the interaction only uses Blob's base surface, by design.
//  5. ToxicGas::evolve(): 1 + scalingDepth/5 damage on the occupied cell,
//     through the real Char::damage, and the isImmune(this.getClass()) skip.
//  6. ParalyticGas::evolve(): Buff.prolong attaches the real Paralysis buff,
//     increments Char.paralysed, and the immunity skip leaves it alone.
//
// FATAL PATHS (documented, not run in-process -- throwJavaException aborts):
//   * Fire::burn() on a non-immune char: Burning is unported.
//   * Fire::use()/ToxicGas::use()/ParalyticGas::use(): BlobEmitter, Speck and
//     the FlameParticle factories are unported (null emitter keeps Java's
//     NPE; a non-null one refuses).
//   * ToxicGas::onDeath(): Hero.Doom, Badges, Dungeon.fail and GLog are
//     unported.
//   * Fire::evolve() destroying a flammable tile: Level::destroy is wired
//     (it clears the Web blob when present) and Dungeon::observe() is a loud
//     stub.
//   * Any cur/off/flamable access outside the level array:
//     ArrayIndexOutOfBoundsException (Java's exception).
// test_core_blobs_fatal-style subprocess coverage belongs to a later batch;
// the guards are named here so a silent skip cannot creep in.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ParalyticGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ToxicGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Paralysis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

const char* const kBlobName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob";
const char* const kFireName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kToxicGasName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas";
const char* const kParalyticGasName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ParalyticGas";
const char* const kFreezingName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Freezing";
const char* const kParalysisName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";

}  // namespace

// ---------------------------------------------------------------------------
// Test doubles, inside the real namespaces. Every name carries a test-only
// prefix, so nothing can collide with a production class.
// ---------------------------------------------------------------------------

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {

class BlobTestChar : public Char {
public:
	const char* javaClassName() const override {
		return "com.spdtest.blobs.BlobTestChar";
	}
	bool act() override { return false; }

	// Java-protected members a Java test subclass could reach with
	// reflection: Char's immunity set (isImmune consults it).
	using Char::immunities;
};

namespace blobs {

// Test-only subclasses exposing the protected surface a Java test subclass
// could reach with reflection, exactly like test_blob.cpp's TestBlob. The
// production classes keep evolve()/off protected.
class BlobTestFire : public Fire {
public:
	using Fire::evolve;
	using Blob::off;
};

class BlobTestToxicGas : public ToxicGas {
public:
	using ToxicGas::evolve;
};

class BlobTestParalyticGas : public ParalyticGas {
public:
	using ParalyticGas::evolve;
};

}  // namespace blobs

}  // namespace actors

namespace levels {

// The smallest concrete Level: a configurable open grid.
class BlobTestLevel : public Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.blobs.BlobTestLevel";
	}

	void configure(int w, int h) { setSize(w, h); }

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd

namespace {

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::Actor;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::
	BlobTestChar;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::buffs::
	Buff;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::buffs::
	Paralysis;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::blobs::
	Blob;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::blobs::
	BlobTestFire;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::blobs::
	BlobTestParalyticGas;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::blobs::
	BlobTestToxicGas;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::blobs::
	Fire;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::blobs::
	ParalyticGas;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::blobs::
	ToxicGas;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::
	BlobTestLevel;

// Reset the global world, then install a fresh 5x5 open level.
spd::Ref<BlobTestLevel> makeLevel() {
	Actor::clear();
	Dungeon::level = nullptr;
	Dungeon::depth = 0;

	spd::Ref<BlobTestLevel> level = spd::makeRef<BlobTestLevel>();
	level->configure(5, 5);
	Dungeon::level = level;
	return level;
}

// Schedule a char on `cell`, with the given HP/HT.
spd::Ref<BlobTestChar> makeChar(int32_t cell, int32_t hp) {
	spd::Ref<BlobTestChar> ch = spd::makeRef<BlobTestChar>();
	ch->pos = cell;
	ch->HT = hp;
	ch->HP = hp;
	Actor::add(ch);
	return ch;
}

void testIdentity() {
	Fire fire;
	check(std::strcmp(fire.javaClassName(), kFireName) == 0,
	      "Fire.javaClassName");
	check(fire.isInstanceOf(kFireName), "Fire isInstanceOf(Fire)");
	check(fire.isInstanceOf(kBlobName), "Fire isInstanceOf(Blob)");
	check(!fire.isInstanceOf(kToxicGasName),
	      "Fire is not ToxicGas");
	check(fire.actPriority() == Actor::BLOB_PRIO, "Fire priority BLOB_PRIO");

	ToxicGas toxic;
	check(std::strcmp(toxic.javaClassName(), kToxicGasName) == 0,
	      "ToxicGas.javaClassName");
	check(toxic.isInstanceOf(kToxicGasName), "ToxicGas isInstanceOf");
	check(toxic.isInstanceOf(kBlobName), "ToxicGas isInstanceOf(Blob)");
	check(!toxic.isInstanceOf(kFireName), "ToxicGas is not Fire");
	check(toxic.actPriority() == Actor::BLOB_PRIO,
	      "ToxicGas priority BLOB_PRIO");

	ParalyticGas para;
	check(std::strcmp(para.javaClassName(), kParalyticGasName) == 0,
	      "ParalyticGas.javaClassName");
	check(para.isInstanceOf(kParalyticGasName),
	      "ParalyticGas isInstanceOf");
	check(para.isInstanceOf(kBlobName), "ParalyticGas isInstanceOf(Blob)");
	check(!para.isInstanceOf(kFireName), "ParalyticGas is not Fire");
	check(para.actPriority() == Actor::MOB_PRIO - 1,
	      "ParalyticGas priority is MOB_PRIO - 1 (acts after mobs)");

	// tileDesc() is Messages.get(this, "desc"): a String, never Java null.
	check(!fire.tileDesc().isEmpty(), "Fire.tileDesc is non-empty");
	check(!toxic.tileDesc().isEmpty(), "ToxicGas.tileDesc is non-empty");
	check(!para.tileDesc().isEmpty(), "ParalyticGas.tileDesc is non-empty");
}

void testRegistry() {
	const spd::Ref<BlobTestLevel> level = makeLevel();

	// Forces the generated registry TU into the link (Bundle.cpp's anchor):
	// the Freezing key used below lives there, not in a hand-registered file.
	check(spd::registeredClassCount() > 0, "the class registry is populated");

	const char* const names[] = {kFireName, kToxicGasName, kParalyticGasName};
	for (const char* const name : names) {
		const spd::Class* const type = spd::findClass(name);
		check(type != nullptr, "class registry resolves the blob name");
		if (type == nullptr) {
			continue;
		}
		check(std::strcmp(type->name, name) == 0, "registry name is exact");
		check(type->factory != nullptr, "registry entry has a factory");
		spd::Bundlable* const raw = type->factory();
		check(raw != nullptr, "factory constructs");
		if (raw == nullptr) {
			continue;
		}
		Blob* const made = static_cast<Blob*>(raw);
		check(std::strcmp(made->javaClassName(), name) == 0,
		      "constructed object reports the registry name");
		check(made->isInstanceOf(name), "constructed object isInstanceOf");
		delete made;
	}

	// Blob::seed() uses that factory: the concrete type is Fire and the
	// volume lands in the level's blob map.
	const spd::Class* const fireType = spd::findClass(kFireName);
	check(fireType != nullptr, "Fire is registered");
	if (fireType != nullptr) {
		level->blobs.clear();
		const spd::Ref<Blob> seeded = Blob::seed(12, 5, fireType, *level);
		check(seeded != nullptr, "Blob::seed constructs a Fire");
		if (seeded != nullptr) {
			check(std::strcmp(seeded->javaClassName(), kFireName) == 0,
			      "Blob::seed built the registered concrete type");
			check(seeded->volume == 5, "Blob::seed seeded the volume");
		}
		level->blobs.clear();
	}

	Dungeon::level = nullptr;
}

void testFireEvolve() {
	const spd::Ref<BlobTestLevel> level = makeLevel();

	// Decay by one: cur 5 -> off 4. volume is zeroed first, exactly what
	// Blob::act() does before evolve().
	BlobTestFire fire;
	fire.seed(*level, 12, 5);
	fire.volume = 0;
	fire.evolve();
	check(fire.volume == 4, "Fire.evolve volume is the decayed field");
	check(fire.off[12] == 4, "Fire.evolve decays the burning cell by one");
	check(fire.cur[12] == 5, "Fire.evolve leaves cur untouched");
	check(fire.area.left == 2 && fire.area.top == 2 &&
	          fire.area.right == 3 && fire.area.bottom == 3,
	      "Fire.evolve without spread keeps the seeded area");

	// Re-ignition: a flammable neighbour of a burning cell gets the flat 4
	// and grows the area. The cell's cur is 0, so this is the spread branch.
	level->flamable[11] = 1;
	BlobTestFire spread;
	spread.seed(*level, 12, 5);
	spread.volume = 0;
	spread.evolve();
	check(spread.off[11] == 4, "Fire.evolve ignites a flammable neighbour");
	check(spread.off[12] == 4, "Fire.evolve still decays the source");
	check(spread.volume == 8, "Fire.evolve volume counts both cells");
	check(spread.area.left == 1, "Fire.evolve unions the ignited cell");
	level->flamable[11] = 0;

	Dungeon::level = nullptr;
}

void testFireFreezing() {
	const spd::Ref<BlobTestLevel> level = makeLevel();

	const spd::Class* const freezingType = spd::findClass(kFreezingName);
	check(freezingType != nullptr, "Freezing has a registry entry");
	if (freezingType != nullptr) {
		// Freezing is unported, but the interaction only needs Blob's base
		// surface; a plain Blob stands in for it under the real registry key.
		const spd::Ref<Blob> freeze = spd::makeRef<Blob>();
		freeze->seed(*level, 12, 3);
		level->blobs.put(freezingType, freeze);

		BlobTestFire fire;
		fire.seed(*level, 12, 5);
		fire.volume = 0;
		fire.evolve();

		check(fire.cur[12] == 0, "Fire.evolve extinguishes against Freezing");
		check(fire.off[12] == 0, "Fire.evolve writes 0 to off there");
		check(fire.volume == 0, "extinguished cells add no volume");
		check(freeze->volume == 0, "Freezing::clear consumed its volume");
		level->blobs.clear();
	}

	Dungeon::level = nullptr;
}

void testToxicGasEvolve() {
	const spd::Ref<BlobTestLevel> level = makeLevel();
	Dungeon::depth = 5;  // damage = 1 + 5/5 = 2 (no hero: scalingDepth == depth)
	const spd::Ref<BlobTestChar> ch = makeChar(12, 100);

	BlobTestToxicGas gas;
	gas.seed(*level, 12, 10);
	gas.volume = 0;
	gas.evolve();

	const int32_t damage = 1 + Dungeon::scalingDepth() / 5;
	check(damage == 2, "scalingDepth 5 gives 2 toxic damage");
	check(ch->HP == 100 - damage, "ToxicGas damages the occupied char");

	// isImmune(this.getClass()): an immunity named exactly after the blob
	// stops the damage.
	ch->immunities.add(spd::String(kToxicGasName));
	BlobTestToxicGas immune;
	immune.seed(*level, 12, 10);
	immune.volume = 0;
	immune.evolve();
	check(ch->HP == 100 - damage, "an immune char takes no toxic damage");

	Dungeon::depth = 0;
	Dungeon::level = nullptr;
}

void testParalyticGasEvolve() {
	const spd::Ref<BlobTestLevel> level = makeLevel();
	const spd::Ref<BlobTestChar> ch = makeChar(12, 100);

	// The gas reaches Paralysis through the registry by name, not through a
	// C++ symbol; this keeps Paralysis.cpp (and its registration) in the link.
	const spd::Ref<Paralysis> paralysisAnchor = spd::makeRef<Paralysis>();
	(void)paralysisAnchor;

	BlobTestParalyticGas gas;
	gas.seed(*level, 12, 10);
	gas.volume = 0;
	gas.evolve();

	check(ch->paralysed == 1, "ParalyticGas attaches Paralysis");
	const spd::Ref<Buff> para = ch->buff(kParalysisName);
	check(para != nullptr, "the attached buff is Paralysis");
	check(para == nullptr || para->cooldown() == Paralysis::DURATION,
	      "Paralysis gets its full DURATION");

	// isImmune(this.getClass()): no second attach.
	ch->immunities.add(spd::String(kParalyticGasName));
	BlobTestParalyticGas immune;
	immune.seed(*level, 12, 10);
	immune.volume = 0;
	immune.evolve();
	check(ch->paralysed == 1, "an immune char is not paralysed again");

	Dungeon::level = nullptr;
}

}  // namespace

int main() {
	testIdentity();
	testRegistry();
	testFireEvolve();
	testFireFreezing();
	testToxicGasEvolve();
	testParalyticGasEvolve();

	Dungeon::level = nullptr;
	Dungeon::depth = 0;
	Actor::clear();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d/%d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("OK %d checks\n", g_checks);
	return 0;
}
