// Wave 64 lane A: combat/effects leftovers.
//
// WHAT THIS PINS
//  1. Char::asMob(): the -fno-rtti `instanceof Mob` + `(Mob)` cast seam -- a
//     level-owned Mob answers itself, the Hero answers null (Level::mobs
//     membership is the exact identity test), and asHero() stays consistent.
//  2. FloatingText's surprise branch (FloatingText.java:323): a Mob that has
//     not seen the hero is a guaranteed HIT_SUPR hit at defRoll == 0; once the
//     mob has seen the hero the branch does not fire.
//  3. GameScene::targetedCell(): the reticle appears in the targetedCells
//     group and in the TargetedCell.cells index, a second call for the same
//     cell reuses and re-arms the live cell, and a faded cell expires out of
//     both.
//  4. HeroSprite's panFollow: place()/move() make Camera.main follow the hero
//     sprite through the owning Ref recovered from its parent Group.
//
// No gtest: plain checks, int main returning nonzero on failure, following
// tests/ui/test_wave60_ui_tails.cpp.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/TargetedCell.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/HeroSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Texture.h"

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace noosa = spd::game::com::watabou::noosa;
namespace hero = spdn::actors::hero;
namespace mobs = spdn::actors::mobs;
namespace effects = spdn::effects;
namespace scenes = spdn::scenes;
namespace sprites = spdn::actors::sprites;

namespace {

int g_failures = 0;
int g_checks = 0;

scenes::GameScene* g_active = nullptr;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkInt(int got, int want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
		++g_failures;
	}
}

void step(const char* what) {
	std::printf("[wave64a] %s\n", what);
	std::fflush(stdout);
}

int finish() {
	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave64 combat effects: all %d checks passed\n", g_checks);
	return 0;
}

// Dungeon.hero as a Char (the provider Dungeon::newGame installs in a live run).
spdn::actors::Char* heroAsChar() {
	return spdn::Dungeon::hero.get();
}

spd::Ref<noosa::Texture> makeTexture(int w, int h) {
	return spd::makeRef<noosa::Texture>(
	    spd::makeRef<noosa::Bitmap>(w, h, 0xFFFFFFFFu));
}

// The smallest concrete Level (Level is abstract), like test_wave60.
class TestLevel : public spdn::levels::Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels.TestLevel";
	}
};

// The smallest concrete Mob: only the Bundlable name is pure.
class TestMob : public mobs::Mob {
public:
	const char* javaClassName() const override {
		return "com.spdtest.wave64.TestMob";
	}
};

// ---------------------------------------------------------------------------
// 1. Char::asMob().
// ---------------------------------------------------------------------------
void testAsMob() {
	step("asMob: the -fno-rtti hierarchy seam");
	const spd::Ref<TestMob> mob = spd::makeRef<TestMob>();
	// The exact identity test is membership in Level::mobs (HashSet<Ref<Mob>>).
	check(spdn::Dungeon::level != nullptr, "the test level exists");
	if (spdn::Dungeon::level != nullptr) {
		spdn::Dungeon::level->mobs.add(mob);
	}
	mobs::Mob* const downcast = mob->asMob();
	check(downcast != nullptr, "a level-owned Mob answers asMob");
	check(downcast == mob.get(), "asMob returns the same object");
	check(mob->asHero() == nullptr, "a Mob is not a Hero");

	check(spdn::Dungeon::hero != nullptr, "the test hero exists");
	if (spdn::Dungeon::hero != nullptr) {
		check(spdn::Dungeon::hero->asHero() == spdn::Dungeon::hero.get(),
		      "the Hero answers asHero");
		check(spdn::Dungeon::hero->asMob() == nullptr,
		      "the Hero is not a Mob");
	}
}

// ---------------------------------------------------------------------------
// 2. FloatingText's Mob surprise branch.
// ---------------------------------------------------------------------------
void testSurpriseBranch() {
	step("FloatingText: the Mob surprise branch");
	check(spdn::Dungeon::hero != nullptr, "the test hero exists");
	if (spdn::Dungeon::hero == nullptr) {
		return;
	}
	spdn::actors::Char& attacker = *spdn::Dungeon::hero;

	const spd::Ref<TestMob> defender = spd::makeRef<TestMob>();
	defender->pos = 46;
	defender->enemySeen = false;
	if (spdn::Dungeon::level != nullptr) {
		spdn::Dungeon::level->mobs.add(defender);
	}
	checkInt(effects::FloatingText::getHitReasonIcon(attacker, 1.0f,
	                                                 *defender, 0.0f),
	         effects::FloatingText::HIT_SUPR,
	         "an unseen mob is a surprise hit at defRoll 0");

	// Once the mob has seen the hero, surprisedBy() is false and the branch
	// falls through to Java's no-icon result.
	defender->enemySeen = true;
	checkInt(effects::FloatingText::getHitReasonIcon(attacker, 1.0f,
	                                                 *defender, 0.0f),
	         -1, "a mob that has seen the hero is not surprised");
}

// ---------------------------------------------------------------------------
// 3. GameScene::targetedCell(): appear, reuse, expire.
// ---------------------------------------------------------------------------
void testTargetedCell() {
	step("GameScene: targetedCell appear/reuse/expire");
	effects::TargetedCell::setTexture(makeTexture(16, 16));
	effects::TargetedCell::cells.clear();

	check(g_active != nullptr, "the GameScene is active");
	if (g_active == nullptr) {
		return;
	}

	const int pos = 45;
	effects::TargetedCell* const cell =
	    scenes::GameScene::targetedCell(pos, 2.0f);
	check(cell != nullptr, "a reticle is created");
	if (cell == nullptr) {
		return;
	}
	check(effects::TargetedCell::cells.get(pos) == cell,
	      "the cells index holds the reticle");
	check(g_active->targetedCells != nullptr &&
	          g_active->targetedCells->indexOf(cell) >= 0,
	      "the targetedCells group owns the reticle");
	check(cell->time == spdn::actors::Actor::now() + 2.0f,
	      "the reticle is armed for now + delay");

	// A second call for the same cell reuses the live reticle (Java's
	// containsKey branch) and re-arms its time.
	effects::TargetedCell* const again =
	    scenes::GameScene::targetedCell(pos, 5.0f);
	check(again == cell, "a second call reuses the live reticle");
	check(cell->time == spdn::actors::Actor::now() + 5.0f,
	      "the reuse re-arms the reticle");

	// Pull the time into the past, then let one frame fade it out: alpha hits
	// 0 and update() removes it from the cells index and the group.
	effects::TargetedCell::fixTime(100.0f);
	noosa::Game::elapsed = 1.0f;
	cell->update();
	noosa::Game::elapsed = 0.0f;
	check(!effects::TargetedCell::cells.containsKey(pos),
	      "the expired reticle leaves the cells index");
	check(g_active->targetedCells->countLiving() == 0,
	      "the expired reticle leaves the targetedCells group");
}

// ---------------------------------------------------------------------------
// 4. HeroSprite's panFollow through the owning Ref.
// ---------------------------------------------------------------------------
void testHeroPanFollow() {
	step("HeroSprite: panFollow through the owning Ref");
	check(noosa::Camera::main != nullptr, "the test camera exists");
	if (noosa::Camera::main == nullptr || g_active == nullptr) {
		return;
	}
	sprites::HeroSprite* const heroSprite = g_active->heroSprite();
	check(heroSprite != nullptr, "the scene owns a HeroSprite");
	if (heroSprite == nullptr || spdn::Dungeon::hero == nullptr) {
		return;
	}

	noosa::Camera::main->snapTo(0.0f, 0.0f);
	check(noosa::Camera::main->followTarget() == nullptr,
	      "snapTo releases the follow target");

	// place() is Java's GameScene-gated panFollow(this, 5f).
	heroSprite->place(spdn::Dungeon::hero->pos);
	check(noosa::Camera::main->followTarget() == heroSprite,
	      "place() makes the camera follow the hero sprite");

	// move() pans unconditionally, with the stronger intensity.
	noosa::Camera::main->snapTo(0.0f, 0.0f);
	check(noosa::Camera::main->followTarget() == nullptr,
	      "the camera released the target");
	heroSprite->move(spdn::Dungeon::hero->pos, spdn::Dungeon::hero->pos + 1);
	check(noosa::Camera::main->followTarget() == heroSprite,
	      "move() pans the camera too");
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	if (hal_display_init(480, 320) != HAL_OK) {
		std::fprintf(stderr, "display init failed\n");
		return 1;
	}

	// ItemSprite/IconTitle frames: placeholder sheets of the real dimensions.
	spdn::sprites::ItemSpriteSheet::init(
	    spd::makeRef<noosa::Texture>(spd::makeRef<noosa::Bitmap>(256, 512, 0u)),
	    spd::makeRef<noosa::Texture>(spd::makeRef<noosa::Bitmap>(128, 64, 0u)));

	// A 10x10 level with a hero at (5,4) = cell 45.
	auto level = spd::makeRef<TestLevel>();
	level->setSize(10, 10);
	for (int y = 0; y < 10; ++y) {
		for (int x = 0; x < 10; ++x) {
			const bool border = x == 0 || y == 0 || x == 9 || y == 9;
			level->map[static_cast<std::size_t>(y * 10 + x)] =
				border ? spdn::levels::Terrain::WALL
				       : spdn::levels::Terrain::EMPTY;
		}
	}
	level->buildFlagMaps();

	spdn::Dungeon::level = level;
	spdn::Dungeon::hero = spd::makeRef<spdn::actors::hero::Hero>();
	spdn::Dungeon::hero->pos = 4 * 10 + 5;
	spdn::Dungeon::hero->heroClass = hero::HeroClass::WARRIOR;
	spdn::Dungeon::setHeroCharProvider(&heroAsChar);
	spdn::Dungeon::depth = 1;
	spdn::journal::Notes::reset();
	spdn::Dungeon::observe();
	hero::talent::initClassTalents(*spdn::Dungeon::hero);

	noosa::Game game(&scenes::GameScene::createScene, 480, 320);
	game.create();
	game.setFrameDelta(1.0f / 60.0f);
	for (int frame = 0; frame < 40; ++frame) {
		game.render();
	}

	g_active = scenes::GameScene::scene;
	check(g_active != nullptr, "the GameScene is active");
	if (g_active != nullptr) {
		testAsMob();
		testSurpriseBranch();
		testTargetedCell();
		testHeroPanFollow();
	}

	step("cleanup: destroy");
	game.destroy();
	check(scenes::GameScene::targetedCell(1, 1.0f) == nullptr,
	      "targetedCell is null without a scene");

	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	spdn::Dungeon::level = nullptr;

	return finish();
}
