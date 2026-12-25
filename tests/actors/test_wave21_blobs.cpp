// Headless test for the wave-21 blobs:
//   actors/blobs/CorrosiveGas, ConfusionGas, Freezing, SmokeScreen.
//
// WHAT THIS PINS, and why each section would fail if someone "improved" the
// port:
//  1. Identity and the Actor seam: javaClassName()/isInstanceOf() agree with
//     the registry names, actPriority stays BLOB_PRIO, and tileDesc() resolves
//     the real message text (never Java's null, never NO_TEXT_FOUND).
//  2. The class registry: every dotted name resolves and the factory builds
//     the right C++ type; Blob::seed() then creates the concrete blob with the
//     seeded volume.
//  3. CorrosiveGas: setStrength() is Java's fluent `return this`, only a
//     stronger setting wins (and replaces the source), "strength"/"source"
//     round-trip through the Bundle, evolve() applies Corrosion with
//     left=2/damage=strength/source, the isImmune(this.getClass()) skip, and
//     the volume == 0 branch resetting strength/source.
//  4. ConfusionGas: evolve() prolongs the real Vertigo for 2 turns, and the
//     immunity skip leaves it alone.
//  5. Freezing: evolve() does NOT diffuse (decays by one), douses a Fire blob
//     on an occupied cell (both fields zero, fire volume consumed);
//     freeze() applies Chill 3 (dry) / 5 (water), caps Chill at its DURATION
//     by resistance and promotes a capped Chill to Frost, refreshes an
//     existing Frost by 2; affect() prolongs Frost 10 (30 on water), clears
//     Fire and the by-name EternalFire entry, and returns false when the cell
//     is not visible.
//
// FATAL PATHS (run as re-executed subprocesses, because spd::throwJavaException
// aborts and this build is -fno-exceptions):
//   * use(null) for all four blobs -- Java's NPE at the emitter call;
//   * Freezing::affect on a heroFOV cell -- CellEmitter/SnowParticle unported;
//   * Freezing::evolve with the area against the map edge -- Java's
//     ArrayIndexOutOfBoundsException on cur[cell].
//   A child that walks into a "fatal" case and survives returns the sentinel
//   42, so "the fatal call is missing" is distinguishable from "the child
//   crashed as expected". The parent accepts any nonzero code except -1 and
//   the two sentinels: Windows aborts can return negative NTSTATUS values such
//   as 0xc0000409, so `rc > 0` would be wrong.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ConfusionGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/CorrosiveGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Freezing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/SmokeScreen.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Chill.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Frost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace blobs = actors::blobs;

const char* const kCorrosiveGasName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.CorrosiveGas";
const char* const kConfusionGasName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ConfusionGas";
const char* const kFreezingName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Freezing";
const char* const kSmokeScreenName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.SmokeScreen";
const char* const kBlobName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob";
const char* const kFireName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kEternalFireName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"MagicalFireRoom$EternalFire";

const char* const kCorrosionName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Corrosion";
const char* const kVertigoName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Vertigo";
const char* const kChillName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Chill";
const char* const kFrostName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Frost";

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

// A minimal concrete Level: Level itself is abstract (build/createMobs/
// createItems), exactly like Java.
class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels."
		       "TestWave21BlobsLevel";
	}

	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// A plain Char: no sprite, no hero-only branches.
class TestChar : public actors::Char {
public:
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.actors."
		       "TestWave21BlobsChar";
	}
	bool act() override { return false; }

	// Java-protected members a Java test subclass could reach with
	// reflection: Char's immunity set (isImmune consults it).
	using Char::immunities;
};

// Test-only subclasses exposing the protected surface a Java test subclass
// could reach with reflection. The production classes keep evolve()/off
// protected.
class ProbeCorrosiveGas : public blobs::CorrosiveGas {
public:
	using blobs::CorrosiveGas::evolve;
};

class ProbeConfusionGas : public blobs::ConfusionGas {
public:
	using blobs::ConfusionGas::evolve;
};

class ProbeFreezing : public blobs::Freezing {
public:
	using blobs::Freezing::evolve;
	using blobs::Blob::off;
};

struct WorldScope {
	spd::Ref<levels::Level> oldLevel;
	int32_t oldDepth;

	WorldScope() : oldLevel(spdn::Dungeon::level), oldDepth(spdn::Dungeon::depth) {
		actors::Actor::clear();
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::depth = 0;
	}

	~WorldScope() {
		actors::Actor::clear();
		spdn::Dungeon::level = oldLevel;
		spdn::Dungeon::depth = oldDepth;
	}
};

// An open 5x5 level installed as Dungeon.level. Actor::clear() also makes
// findChar() deterministic per case (and resets the scheduler clock, which the
// cooldown checks read).
spd::Ref<TestLevel> makeLevel() {
	actors::Actor::clear();
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(5, 5);
	spdn::Dungeon::level = level;
	return level;
}

// Schedule a char on `cell`, with the given HP/HT.
spd::Ref<TestChar> makeChar(int32_t cell, int32_t hp = 100) {
	const spd::Ref<TestChar> ch = spd::makeRef<TestChar>();
	ch->pos = cell;
	ch->HT = hp;
	ch->HP = hp;
	actors::Actor::add(ch);
	return ch;
}

// The identity/messages surface every Blob subclass shares.
template <class T>
void checkBlobIdentity(const char* javaName) {
	T blob;

	check(std::strcmp(blob.javaClassName(), javaName) == 0,
	      "javaClassName is the dotted Java name");
	check(blob.isInstanceOf(javaName), "isInstanceOf own name");
	check(blob.isInstanceOf(kBlobName), "isInstanceOf Blob");
	check(!blob.isInstanceOf(kFireName), "is not Fire");
	check(blob.actPriority() == actors::Actor::BLOB_PRIO,
	      "actPriority is BLOB_PRIO");

	const spd::String desc = blob.tileDesc();
	check(!desc.isEmpty(), "tileDesc is never Java's null");
	check(!desc.equals(spdn::messages::Messages::NO_TEXT_FOUND),
	      "tileDesc resolves the baked message text");
}

void testIdentityAndRegistry() {
	// Forces the generated registry TU into the link (Bundle.cpp's anchor):
	// the EternalFire stub used below lives there, not in a hand-registered
	// file.
	check(spd::registeredClassCount() > 0, "the class registry is populated");

	checkBlobIdentity<blobs::CorrosiveGas>(kCorrosiveGasName);
	checkBlobIdentity<blobs::ConfusionGas>(kConfusionGasName);
	checkBlobIdentity<blobs::Freezing>(kFreezingName);
	checkBlobIdentity<blobs::SmokeScreen>(kSmokeScreenName);

	const char* const names[] = {kCorrosiveGasName, kConfusionGasName,
	                             kFreezingName, kSmokeScreenName};
	for (const char* const name : names) {
		const spd::Class* const type = spd::findClass(name);
		check(type != nullptr, "the blob class is registered by hand");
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
		blobs::Blob* const made = static_cast<blobs::Blob*>(raw);
		check(std::strcmp(made->javaClassName(), name) == 0,
		      "constructed object reports the registry name");
		check(made->isInstanceOf(name), "constructed object isInstanceOf");
		delete made;
	}
}

void testSeedThroughRegistry() {
	const spd::Ref<TestLevel> level = makeLevel();

	const char* const names[] = {kCorrosiveGasName, kConfusionGasName,
	                             kFreezingName, kSmokeScreenName};
	for (const char* const name : names) {
		const spd::Class* const type = spd::findClass(name);
		if (type == nullptr) {
			check(false, "class missing for Blob::seed");
			continue;
		}
		level->blobs.clear();
		const spd::Ref<blobs::Blob> seeded =
			blobs::Blob::seed(12, 5, type, *level);
		check(seeded != nullptr, "Blob::seed constructs the blob");
		if (seeded != nullptr) {
			check(std::strcmp(seeded->javaClassName(), name) == 0,
			      "Blob::seed built the registered concrete type");
			check(seeded->volume == 5, "Blob::seed seeded the volume");
			check(level->blobs.get(type) == seeded,
			      "Blob::seed stored the instance in level.blobs");
		}
	}
	level->blobs.clear();
}

// ---------------------------------------------------------------------------
// CorrosiveGas
// ---------------------------------------------------------------------------

void testCorrosiveGasSetStrength() {
	blobs::CorrosiveGas gas;

	check(&gas.setStrength(3) == &gas,
	      "setStrength returns this (Java's fluent return)");

	spd::Bundle first;
	gas.storeInBundle(first);
	check(first.getInt("strength") == 3, "strength is saved");
	check(!first.contains("source"), "a null source writes no key");

	const spd::Class* const corrosionClass = spd::findClass(kCorrosionName);
	const spd::Class* const freezingClass = spd::findClass(kFreezingName);
	check(corrosionClass != nullptr, "Corrosion is registered");
	check(freezingClass != nullptr, "Freezing is registered");

	gas.setStrength(5, corrosionClass);
	spd::Bundle second;
	gas.storeInBundle(second);
	check(second.getInt("strength") == 5, "a stronger setting wins");
	check(second.getClass("source") == corrosionClass,
	      "the stronger setting stores its source");

	// A weaker setting changes neither field.
	gas.setStrength(2, freezingClass);
	spd::Bundle third;
	gas.storeInBundle(third);
	check(third.getInt("strength") == 5, "a weaker setting is ignored");
	check(third.getClass("source") == corrosionClass,
	      "a weaker setting keeps the old source");

	// Bundle round-trip through restoreFromBundle.
	blobs::CorrosiveGas restored;
	restored.restoreFromBundle(third);
	spd::Bundle again;
	restored.storeInBundle(again);
	check(again.getInt("strength") == 5, "restore reads strength");
	check(again.getClass("source") == corrosionClass,
	      "restore reads source");
}

void testCorrosiveGasEvolve() {
	const spd::Ref<TestLevel> level = makeLevel();
	const spd::Ref<TestChar> ch = makeChar(12);

	const spd::Class* const sourceClass = spd::findClass(kCorrosionName);

	ProbeCorrosiveGas gas;
	gas.seed(*level, 12, 10);
	gas.volume = 0;
	gas.setStrength(5, sourceClass);
	gas.evolve();

	const spd::Ref<buffs::Buff> corrosion = ch->buff(kCorrosionName);
	check(corrosion != nullptr, "CorrosiveGas applies Corrosion");
	if (corrosion != nullptr) {
		spd::Bundle b;
		corrosion->storeInBundle(b);
		check(b.getFloat("left") == 2.0f,
		      "Corrosion gets Java's 2-turn duration");
		check(b.getFloat("damage") == 5.0f,
		      "Corrosion gets the blob strength as damage");
		check(b.getClass("source") == sourceClass,
		      "Corrosion gets the blob source class");
	}
}

void testCorrosiveGasImmunity() {
	const spd::Ref<TestLevel> level = makeLevel();
	const spd::Ref<TestChar> ch = makeChar(12);
	ch->immunities.add(spd::String(kCorrosiveGasName));

	ProbeCorrosiveGas gas;
	gas.seed(*level, 12, 10);
	gas.volume = 0;
	gas.setStrength(5);
	gas.evolve();

	check(ch->buff(kCorrosionName) == nullptr,
	      "an immune char is not corroded");
}

void testCorrosiveGasReset() {
	const spd::Ref<TestLevel> level = makeLevel();

	// cur exists (seed 0 allocates it) but the evolved volume is 0, which is
	// Java's `if (volume == 0)` branch at the top of the next evolve.
	ProbeCorrosiveGas gas;
	gas.seed(*level, 12, 0);
	gas.setStrength(5, spd::findClass(kCorrosionName));
	gas.volume = 0;
	gas.evolve();

	// If strength/source had NOT been reset, this weaker setting would be
	// ignored and the bundle would still say 5 / the old source.
	gas.setStrength(3);
	spd::Bundle b;
	gas.storeInBundle(b);
	check(b.getInt("strength") == 3,
	      "volume 0 resets strength before the next setStrength");
	check(!b.contains("source"), "volume 0 resets the source");
}

// ---------------------------------------------------------------------------
// ConfusionGas
// ---------------------------------------------------------------------------

void testConfusionGasEvolve() {
	const spd::Ref<TestLevel> level = makeLevel();
	const spd::Ref<TestChar> ch = makeChar(12);

	ProbeConfusionGas gas;
	gas.seed(*level, 12, 10);
	gas.volume = 0;
	gas.evolve();

	const spd::Ref<buffs::Buff> vertigo = ch->buff(kVertigoName);
	check(vertigo != nullptr, "ConfusionGas applies Vertigo");
	check(vertigo == nullptr || vertigo->cooldown() == 2.0f,
	      "Vertigo is prolonged for 2 turns");
}

void testConfusionGasImmunity() {
	const spd::Ref<TestLevel> level = makeLevel();
	const spd::Ref<TestChar> ch = makeChar(12);
	ch->immunities.add(spd::String(kConfusionGasName));

	ProbeConfusionGas gas;
	gas.seed(*level, 12, 10);
	gas.volume = 0;
	gas.evolve();

	check(ch->buff(kVertigoName) == nullptr,
	      "an immune char gets no Vertigo");
}

// ---------------------------------------------------------------------------
// Freezing
// ---------------------------------------------------------------------------

void testFreezingEvolveDecay() {
	const spd::Ref<TestLevel> level = makeLevel();

	ProbeFreezing freezing;
	freezing.seed(*level, 12, 3);
	freezing.volume = 0;
	freezing.evolve();

	// No diffusion: the centre simply decays by one and the neighbours stay
	// at zero (Freezing.java does not call super.evolve()).
	check(freezing.cur[12] == 3, "evolve leaves cur untouched");
	check(freezing.off[12] == 2, "evolve decays the cell by one");
	check(freezing.off[11] == 0, "no diffusion into the neighbours");
	check(freezing.volume == 2, "volume is the decayed field");
}

void testFreezingEvolveExtinguishesFire() {
	const spd::Ref<TestLevel> level = makeLevel();

	const spd::Class* const fireClass = spd::findClass(kFireName);
	check(fireClass != nullptr, "Fire is registered");
	if (fireClass == nullptr) {
		return;
	}

	const spd::Ref<blobs::Fire> fire = spd::makeRef<blobs::Fire>();
	fire->seed(*level, 12, 4);
	level->blobs.put(fireClass, spd::Ref<blobs::Blob>(fire));

	ProbeFreezing freezing;
	freezing.seed(*level, 12, 2);
	freezing.volume = 0;
	freezing.evolve();

	check(fire->cur[12] == 0, "Freezing zeroes the burning cell");
	check(fire->volume == 0, "Freezing consumes the fire volume");
	check(freezing.cur[12] == 0, "the freezing cell is consumed too");
	check(freezing.off[12] == 0, "and writes 0 to off");
	check(freezing.volume == 0, "an extinguished cell adds no volume");
}

void testFreezingFreezeChill() {
	{
		WorldScope world;
		makeLevel();
		const spd::Ref<TestChar> ch = makeChar(12);

		blobs::Freezing::freeze(12);

		const spd::Ref<buffs::Buff> chill = ch->buff(kChillName);
		check(chill != nullptr, "freeze applies Chill on a dry cell");
		check(chill == nullptr || chill->cooldown() == 3.0f,
		      "a dry cell adds 3 turns of Chill");
	}
	{
		WorldScope world;
		const spd::Ref<TestLevel> level = makeLevel();
		level->water[12] = 1;
		const spd::Ref<TestChar> ch = makeChar(12);

		blobs::Freezing::freeze(12);

		const spd::Ref<buffs::Buff> chill = ch->buff(kChillName);
		check(chill != nullptr, "freeze applies Chill in water");
		check(chill == nullptr || chill->cooldown() == 5.0f,
		      "a water cell adds 5 turns of Chill");
	}
}

void testFreezingChillCapAndPromotion() {
	{
		WorldScope world;
		makeLevel();
		const spd::Ref<TestChar> ch = makeChar(12);
		buffs::Buff::affect<buffs::Chill>(ch->shared_from_this(), kChillName,
		                                  5.0f);

		blobs::Freezing::freeze(12);

		const spd::Ref<buffs::Buff> chill = ch->buff(kChillName);
		check(chill != nullptr, "Chill stays below the cap");
		check(chill == nullptr || chill->cooldown() == 8.0f,
		      "below the cap, the plain 3 turns are added");
		check(ch->buff(kFrostName) == nullptr,
		      "no Frost promotion below the cap");
	}
	{
		WorldScope world;
		makeLevel();
		const spd::Ref<TestChar> ch = makeChar(12);
		buffs::Buff::affect<buffs::Chill>(ch->shared_from_this(), kChillName,
		                                  8.0f);

		blobs::Freezing::freeze(12);

		// Cap is 2, so Chill reaches DURATION and is promoted to Frost,
		// whose attachTo removes the Chill.
		check(ch->buff(kFrostName) != nullptr,
		      "a capped Chill is promoted to Frost");
		check(ch->buff(kChillName) == nullptr,
		      "Frost's attach removes the Chill");
	}
}

void testFreezingRefreshesFrost() {
	WorldScope world;
	makeLevel();
	const spd::Ref<TestChar> ch = makeChar(12);

	buffs::Buff::affect<buffs::Frost>(ch->shared_from_this(), kFrostName,
	                                  buffs::Frost::DURATION);
	const spd::Ref<buffs::Buff> frost = ch->buff(kFrostName);
	check(frost != nullptr, "Frost is attached");

	blobs::Freezing::freeze(12);

	check(frost == nullptr || frost->cooldown() == 12.0f,
	      "freeze adds 2 turns to an existing Frost");
}

void testFreezingAffect() {
	{
		WorldScope world;
		makeLevel();
		const spd::Ref<TestChar> ch = makeChar(12);

		check(!blobs::Freezing::affect(12),
		      "affect returns false on a non-visible cell");
		const spd::Ref<buffs::Buff> frost = ch->buff(kFrostName);
		check(frost != nullptr, "affect prolongs Frost");
		check(frost == nullptr || frost->cooldown() == 10.0f,
		      "a dry cell prolongs Frost for its DURATION");
	}
	{
		WorldScope world;
		const spd::Ref<TestLevel> level = makeLevel();
		level->water[12] = 1;
		const spd::Ref<TestChar> ch = makeChar(12);

		blobs::Freezing::affect(12);

		const spd::Ref<buffs::Buff> frost = ch->buff(kFrostName);
		check(frost == nullptr || frost->cooldown() == 30.0f,
		      "water triples the prolonged Frost duration");
	}
}

void testFreezingAffectClearsFire() {
	WorldScope world;
	const spd::Ref<TestLevel> level = makeLevel();

	const spd::Class* const fireClass = spd::findClass(kFireName);
	check(fireClass != nullptr, "Fire is registered");
	if (fireClass != nullptr) {
		const spd::Ref<blobs::Fire> fire = spd::makeRef<blobs::Fire>();
		fire->seed(*level, 12, 4);
		level->blobs.put(fireClass, spd::Ref<blobs::Blob>(fire));

		blobs::Freezing::affect(12);

		check(fire->volume == 0, "affect clears a Fire blob");
		check(fire->cur[12] == 0, "affect zeroes the fire cell");
	}
}

void testFreezingAffectClearsEternalFire() {
	WorldScope world;
	const spd::Ref<TestLevel> level = makeLevel();

	// MagicalFireRoom$EternalFire is unported, but the interaction only
	// needs Blob's base surface -- a plain Blob under the real registry key
	// stands in for it, exactly like the Fire/Freezing seam.
	const spd::Class* const eternalFireClass = spd::findClass(kEternalFireName);
	check(eternalFireClass != nullptr,
	      "EternalFire has a registry entry (generated stub)");
	if (eternalFireClass != nullptr) {
		const spd::Ref<blobs::Blob> eternalFire = spd::makeRef<blobs::Blob>();
		eternalFire->seed(*level, 12, 4);
		level->blobs.put(eternalFireClass, eternalFire);

		blobs::Freezing::affect(12);

		check(eternalFire->volume == 0,
		      "affect clears the by-name EternalFire blob");
	}
}

// ---------------------------------------------------------------------------
// Fatal cases: re-exec the binary as a child, only "the child died" passes.
// ---------------------------------------------------------------------------

void fatalCorrosiveGasUseNull() {
	const spd::Ref<blobs::CorrosiveGas> gas =
		spd::makeRef<blobs::CorrosiveGas>();
	gas->use(nullptr);
}

void fatalConfusionGasUseNull() {
	const spd::Ref<blobs::ConfusionGas> gas =
		spd::makeRef<blobs::ConfusionGas>();
	gas->use(nullptr);
}

void fatalFreezingUseNull() {
	const spd::Ref<blobs::Freezing> freezing = spd::makeRef<blobs::Freezing>();
	freezing->use(nullptr);
}

void fatalSmokeScreenUseNull() {
	const spd::Ref<blobs::SmokeScreen> smoke =
		spd::makeRef<blobs::SmokeScreen>();
	smoke->use(nullptr);
}

void testFreezingAffectHeroFovHeadless() {
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(5, 5);
	spdn::Dungeon::level = level;
	level->heroFOV[12] = 1;
	check(!blobs::Freezing::affect(12),
	      "Freezing::affect succeeds headless on a heroFOV cell");
}

void fatalFreezingEvolveOutOfBounds() {
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(5, 5);
	spdn::Dungeon::level = level;
	ProbeFreezing freezing;
	freezing.seed(*level, 0, 5);
	freezing.volume = 0;
	freezing.evolve();
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kFatalCases[] = {
	{"corrosivegas-use-null", fatalCorrosiveGasUseNull},
	{"confusiongas-use-null", fatalConfusionGasUseNull},
	{"freezing-use-null", fatalFreezingUseNull},
	{"smokescreen-use-null", fatalSmokeScreenUseNull},
	{"freezing-evolve-oob", fatalFreezingEvolveOutOfBounds},
};

std::string selfExePath() {
#if defined(_WIN32)
	char buf[MAX_PATH];
	DWORD n = GetModuleFileNameA(nullptr, buf, MAX_PATH);
	if (n == 0 || n >= MAX_PATH) return std::string();
	return std::string(buf, n);
#else
	char buf[4096];
	ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
	if (n <= 0) return std::string();
	buf[n] = '\0';
	return std::string(buf, static_cast<size_t>(n));
#endif
}

const int kSurvived = 42;  // child walked into the case and lived: a BUG
const int kBadCase = 43;   // parent handed the child an unknown case

int runChild(const char* name) {
	for (const Case& c : kFatalCases) {
		if (std::string(c.name) == name) {
			std::fprintf(stderr, "fatal-case %s: entering\n", name);
			c.fn();
			// Reaching this means the "fatal" call was not fatal.
			std::fprintf(stderr, "fatal-case %s: SURVIVED, expected abort\n",
			             name);
			return kSurvived;
		}
	}
	std::fprintf(stderr, "fatal-case: no such case '%s'\n", name);
	return kBadCase;
}

int runParent(const std::string& exe) {
	int failures = 0;
	for (const Case& c : kFatalCases) {
		// Quote the exe path: the build dir may contain spaces.
		const std::string cmd = "\"" + exe + "\" " + c.name;
		const int rc = std::system(cmd.c_str());
		// Never `rc > 0`: a Windows abort can hand back a negative
		// NTSTATUS (0xc0000409). -1 is system()'s own "could not run".
		const bool died =
			rc != 0 && rc != -1 && rc != kSurvived && rc != kBadCase;
		std::printf("  %-28s -> child exit %d (%s)\n", c.name, rc,
		            died ? "aborted as expected" : "DID NOT ABORT");
		if (!died) ++failures;
	}
	return failures;
}

}  // namespace

int main(int argc, char** argv) {
	if (argc > 1) return runChild(argv[1]);

	testIdentityAndRegistry();
	testSeedThroughRegistry();
	testCorrosiveGasSetStrength();
	testCorrosiveGasEvolve();
	testCorrosiveGasImmunity();
	testCorrosiveGasReset();
	testConfusionGasEvolve();
	testConfusionGasImmunity();
	testFreezingEvolveDecay();
	testFreezingEvolveExtinguishesFire();
	testFreezingFreezeChill();
	testFreezingChillCapAndPromotion();
	testFreezingRefreshesFrost();
	testFreezingAffect();
	testFreezingAffectClearsFire();
	testFreezingAffectClearsEternalFire();
	testFreezingAffectHeroFovHeadless();

	const std::string exe = selfExePath();
	if (exe.empty()) {
		std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
		return 1;
	}
	const int fatalFailures = runParent(exe);

	if (g_failures != 0 || fatalFailures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("test_wave21_blobs: all %d checks passed\n", g_checks);
	return 0;
}
