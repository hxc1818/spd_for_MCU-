// Wave 62 lane B: Bomb::Fuse virtual dispatch (ignite/snuff/trigger/freeze)
// and Bomb::explode virtual dispatch.
//
// WHAT THIS PINS
//  1. A Bomb::Fuse* to an ArcaneBombFuse pours the goo warning after ignite and
//     stops every emitter after snuff -- the base-pointer calls reach the
//     overrides (ArcaneBomb.java:102-140). Before the fix they bound the base
//     bodies and the warning never poured in the live path.
//  2. A plain Bomb's fuse still explodes through Bomb::Fuse::act(): the bomb
//     leaves its emptied heap and clears Bomb::fuse.
//  3. A Firebomb's fuse explodes through the same base Fuse* and seeds Fire:
//     Bomb::explode dispatches to Firebomb::explode (Firebomb.java:48-62).
//  4. A NoisemakerFuse behind a Bomb::Fuse* arms on the first trigger, refuses
//     freeze while armed, and an untriggered one freezes through the base
//     pointer (Noisemaker.java:123-139).
//
// No gtest: plain checks, int main returning nonzero on failure, following
// tests/items/test_wave28_bombs.cpp.

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/ArcaneBomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Bomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Firebomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Noisemaker.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace noosa = spd::game::com::watabou::noosa;
namespace actors = spdn::actors;
namespace bombs = spdn::items::bombs;
namespace items = spdn::items;
namespace levels = spdn::levels;
namespace scenes = spdn::scenes;
namespace wutils = spd::game::com::watabou::utils;

const char* const kArcaneFuseName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.ArcaneBomb$"
	"ArcaneBombFuse";
const char* const kFireBlob =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkEq(int got, int want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
		++g_failures;
	}
}

// The no-exceptions abort has no stack trace, so a marker before each step
// tells a CI log which call aborted.
void step(const char* name) {
	std::fprintf(stderr, "[step] %s\n", name);
}

// ---------------------------------------------------------------------------
// World fixtures
// ---------------------------------------------------------------------------

// The smallest concrete Level (Level is abstract in Java too).
class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.testwave62.TestLevel";
	}

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

void resetWorld() {
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::level = nullptr;
	spdn::Dungeon::depth = 1;
	actors::Actor::clear();
	wutils::Random::resetGenerators();
}

spd::Ref<TestLevel> installLevel(int w = 9, int h = 9) {
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(w, h);
	for (int32_t& tile : level->map) {
		tile = levels::Terrain::EMPTY;
	}
	level->buildFlagMaps();
	spdn::Dungeon::level = level;
	return level;
}

// The pieces the goo-warning emitters touch: the static GameScene pointer and
// its effects group (test_cell_emitter's fixture).
struct SceneFixture {
	spd::Ref<scenes::GameScene> scene;

	SceneFixture() {
		scene = spd::makeRef<scenes::GameScene>();
		scene->effects = spd::makeRef<noosa::Group>();
		scenes::GameScene::scene = scene.get();
	}

	~SceneFixture() { scenes::GameScene::scene = nullptr; }
};

// Counts the effects-group emitters currently pouring.
int pouringEmitters(const spd::Ref<noosa::Group>& group) {
	int count = 0;
	for (int i = 0; i < group->length; ++i) {
		auto* const emitter =
			static_cast<noosa::particles::Emitter*>(group->get(i).get());
		if (emitter->on) {
			++count;
		}
	}
	return count;
}

// ---------------------------------------------------------------------------
// 1. ArcaneBombFuse through a Bomb::Fuse*
// ---------------------------------------------------------------------------

void testArcaneGooThroughBasePointer() {
	step("arcane bomb: goo pours/stops through Bomb::Fuse*");
	resetWorld();
	const spd::Ref<TestLevel> level = installLevel();
	SceneFixture scene;

	const spd::Ref<bombs::ArcaneBomb> bomb =
		spd::makeRef<bombs::ArcaneBomb>();
	const spd::Ref<items::Heap> heap = level->drop(bomb, 40);
	check(heap != nullptr && heap->pos == 40, "the bomb is in a heap at 40");

	// Hold the fuse as Bomb::Fuse: every call below must dispatch exactly
	// like Bomb::onThrow/doPickUp/explode do.
	const spd::Ref<bombs::Bomb::Fuse> fuse =
		spd::makeRef<bombs::ArcaneBomb::ArcaneBombFuse>();
	check(std::strcmp(fuse->javaClassName(), kArcaneFuseName) == 0,
	      "the base Ref really holds an ArcaneBombFuse");
	bombs::Bomb::Fuse* const base = fuse.get();

	base->ignite(*bomb);
	checkEq(pouringEmitters(scene.scene->effects), 0,
	        "ignite only schedules the warning actor through the base pointer");

	actors::Actor::processOne();
	check(pouringEmitters(scene.scene->effects) > 0,
	      "the goo warning pours through the base pointer");

	base->snuff();
	checkEq(pouringEmitters(scene.scene->effects), 0,
	        "snuff stops every goo emitter through the base pointer");
}

// ---------------------------------------------------------------------------
// 2. A plain bomb's fuse still explodes
// ---------------------------------------------------------------------------

void testPlainFuseExplodes() {
	step("plain bomb: the fuse still explodes");
	resetWorld();
	const spd::Ref<TestLevel> level = installLevel();

	const spd::Ref<bombs::Bomb> bomb = spd::makeRef<bombs::Bomb>();
	level->drop(bomb, 40);

	const spd::Ref<bombs::Bomb::Fuse> fuse =
		spd::makeRef<bombs::Bomb::Fuse>();
	bomb->fuse = fuse;
	fuse->ignite(*bomb);
	actors::Actor::add(fuse);
	actors::Actor::processOne();

	check(bomb->fuse == nullptr, "the exploded bomb cleared Bomb::fuse");
	check(!level->heaps.containsKey(40), "the emptied heap is destroyed");
}

// ---------------------------------------------------------------------------
// 3. Bomb::explode dispatches through the fuse's Bomb*
// ---------------------------------------------------------------------------

void testFirebombFuseDispatch() {
	step("firebomb: the fuse's Bomb* reaches Firebomb::explode");
	resetWorld();
	installLevel();

	const spd::Ref<bombs::Firebomb> bomb =
		spd::makeRef<bombs::Firebomb>();
	spdn::Dungeon::level->drop(bomb, 40);

	const spd::Ref<bombs::Bomb::Fuse> fuse =
		spd::makeRef<bombs::Bomb::Fuse>();
	bomb->fuse = fuse;
	fuse->ignite(*bomb);
	actors::Actor::add(fuse);
	actors::Actor::processOne();

	const spd::Class* const fire = spd::findClass(kFireBlob);
	check(fire != nullptr, "Fire is registered");
	check(actors::blobs::Blob::volumeAt(40, fire) > 0,
	      "the fuse seeded Fire through the virtual explode()");
}

// ---------------------------------------------------------------------------
// 4. NoisemakerFuse's trigger/freeze through a Bomb::Fuse*
// ---------------------------------------------------------------------------

void testNoisemakerOverridesThroughBasePointer() {
	step("noisemaker: trigger/freeze through Bomb::Fuse*");
	resetWorld();
	const spd::Ref<TestLevel> level = installLevel();

	const spd::Ref<bombs::Noisemaker> bomb =
		spd::makeRef<bombs::Noisemaker>();
	const spd::Ref<items::Heap> heap = level->drop(bomb, 40);

	const spd::Ref<bombs::Bomb::Fuse> fuse =
		spd::makeRef<bombs::Noisemaker::NoisemakerFuse>();
	bomb->fuse = fuse;
	fuse->ignite(*bomb);
	actors::Actor::add(fuse);
	actors::Actor::processOne();

	auto* const noisemaker =
		static_cast<bombs::Noisemaker::NoisemakerFuse*>(fuse.get());
	check(noisemaker->triggered,
	      "the first trigger armed the alarm through the base pointer");
	check(!heap->isEmpty(), "the armed noisemaker stays in its heap");
	check(!fuse->freeze(),
	      "freeze refuses while armed through the base pointer");

	const spd::Ref<bombs::Noisemaker> fresh =
		spd::makeRef<bombs::Noisemaker>();
	const spd::Ref<bombs::Bomb::Fuse> freshFuse =
		spd::makeRef<bombs::Noisemaker::NoisemakerFuse>();
	fresh->fuse = freshFuse;
	freshFuse->ignite(*fresh);
	check(freshFuse->freeze(),
	      "an untriggered noisemaker freezes through the base pointer");
	check(fresh->fuse == nullptr, "the base-pointer freeze snuffed the fuse");
}

// ---------------------------------------------------------------------------
// 5. ArcaneBombFuse on a plain Bomb (the explosionRange forwarder)
// ---------------------------------------------------------------------------

void testArcaneFuseOnPlainBomb() {
	step("plain bomb: ArcaneBombFuse pours the warning through the forwarder");
	resetWorld();
	const spd::Ref<TestLevel> level = installLevel();
	SceneFixture scene;

	const spd::Ref<bombs::Bomb> bomb = spd::makeRef<bombs::Bomb>();
	level->drop(bomb, 40);

	const spd::Ref<bombs::Bomb::Fuse> fuse =
		spd::makeRef<bombs::ArcaneBomb::ArcaneBombFuse>();
	fuse->ignite(*bomb);
	actors::Actor::processOne();

	check(pouringEmitters(scene.scene->effects) > 0,
	      "a plain Bomb's goo warning pours (no ArcaneBomb downcast)");
	fuse->snuff();
}

}  // namespace

int main() {
	testArcaneGooThroughBasePointer();
	testPlainFuseExplodes();
	testFirebombFuseDispatch();
	testNoisemakerOverridesThroughBasePointer();
	testArcaneFuseOnPlainBomb();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave62 bombs: all %d checks passed\n", g_checks);
	return 0;
}
