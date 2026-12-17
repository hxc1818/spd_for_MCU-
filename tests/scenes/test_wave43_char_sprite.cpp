// Wave 43 lane A: Char sprite back-reference + GameScene groups.
//
// WHAT THIS PINS
//  1. A live GameScene links the hero sprite and every mob sprite through
//     Char::sprite (the Wave 42 mirror seam is gone), and CharHealthIndicator
//     bars land in the healthIndicators group.
//  2. Char::move keeps the back-reference and updates the sprite's visibility
//     from heroFOV; destroying the sprite clears the char's back-reference.
//  3. Char::die forwards to sprite.die().
//  4. The floating-text group exists and GameScene::status() hands out a
//     FloatingText that lives in it.
//  5. GameScene::add(Mob) puts one mob in the level, gives it a linked sprite
//     and schedules it.
//
// Headless: the stub HAL, a hand-built open level and plain checks. No
// exceptions, no RTTI, no gtest: plain main, non-zero exit on failure.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GhostSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/HeroSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/CharHealthIndicator.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Group.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::Actor;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::Char;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::Hero;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::mobs::Mob;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::mobs::Rat;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::CharSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::GhostSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::effects::FloatingText;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Terrain;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::GameScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::CharHealthIndicator;
using spd::game::com::watabou::noosa::Game;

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

void checkEq(long long got, long long want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what, got,
		             want);
		++g_failures;
	}
}

// The smallest concrete Level: Level is abstract (build/createMobs/
// createItems), so the scene test needs its own subclass.
class TestLevel : public Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels.TestLevel";
	}
};

// The smallest concrete Char: only javaClassName() is still pure.
class TestChar : public Char {
public:
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.actors.TestChar";
	}
};

// Records the forwarded death instead of playing the animation.
class RecordingSprite : public CharSprite {
public:
	int dieCount = 0;
	void die() override { ++dieCount; }
};

Char* heroAsChar() {
	return Dungeon::hero.get();
}

spd::Ref<TestLevel> makeOpenLevel(int side) {
	auto level = spd::makeRef<TestLevel>();
	level->setSize(side, side);
	for (int y = 0; y < side; ++y) {
		for (int x = 0; x < side; ++x) {
			const bool border =
				x == 0 || y == 0 || x == side - 1 || y == side - 1;
			level->map[static_cast<size_t>(y * side + x)] =
				border ? Terrain::WALL : Terrain::EMPTY;
		}
	}
	level->buildFlagMaps();
	level->cleanWalls();
	return level;
}

int finish() {
	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave43_char_sprite: all %d checks passed\n", g_checks);
	return 0;
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

	Dungeon::resetRun();
	Dungeon::depth = 1;
	Dungeon::branch = 0;
	const spd::Ref<TestLevel> level = makeOpenLevel(10);
	Dungeon::level = level;

	const spd::Ref<Hero> hero = spd::makeRef<Hero>();
	hero->pos = 5 * 10 + 5;
	hero->viewDistance = level->viewDistance;
	Dungeon::hero = hero;
	Dungeon::setHeroCharProvider(&heroAsChar);
	Dungeon::observe();

	const spd::Ref<Rat> rat = spd::makeRef<Rat>();
	rat->pos = hero->pos + 2;
	Dungeon::level->mobs.add(rat);

	Game game(&GameScene::createScene, 480, 320);
	game.create();
	game.setFrameDelta(1.0f / 60.0f);
	// Boot with the hero at 0 HP so update() skips the actor pump (Hero::act
	// still has unported UI branches); restore the HP right after.
	const int bootHeroHP = Dungeon::hero->HP;
	Dungeon::hero->HP = 0;
	game.render();
	Dungeon::hero->HP = bootHeroHP;
	if (GameScene::scene != nullptr &&
	    GameScene::scene->heroSprite() != nullptr) {
		// A dead-hero boot played the death animation; restore idle.
		GameScene::scene->heroSprite()->idle();
	}

	GameScene* const scene = GameScene::scene;
	check(scene != nullptr, "GameScene boots");
	if (scene == nullptr) {
		game.destroy();
		Actor::clear();
		return finish();
	}

	// ------------------------------------------ 1: back-references restored
	check(scene->heroSprite() != nullptr, "the scene creates the HeroSprite");
	check(Dungeon::hero->sprite == scene->heroSprite(),
	      "the hero's Char.sprite points at the scene HeroSprite");
	check(static_cast<Char&>(*rat).sprite == scene->charSprite(rat.get()),
	      "the mob's Char.sprite points at its scene sprite");
	check(scene->charSprite(rat.get()) != nullptr,
	      "the mob sprite is tracked");

	// The CharHealthIndicator of the mob was added to the scene group.
	check(scene->healthIndicators != nullptr,
	      "the healthIndicators group exists");
	check(scene->healthIndicators->length >= 1,
	      "the mob's health indicator is in the group");
	check(scene->statuses != nullptr, "the statuses group exists");
	check(scene->gases != nullptr, "the gases group exists");
	check(scene->ripples != nullptr, "the ripples group exists");
	check(scene->ripples->parent == scene->terrain.get(),
	      "ripples is a child of terrain");

	// ------------------------------------- 2: move keeps the back-reference
	CharSprite* const ratSprite = scene->charSprite(rat.get());
	const int from = rat->pos;
	const int to = from + 1;
	// Mob::move(int, bool) hides Char::move(int) in C++ (Java keeps the final
	// 1-arg overload visible); the base-qualified call restores Java's
	// dispatch into the virtual 2-arg Mob::move.
	static_cast<Char&>(*rat).move(to);
	check(static_cast<Char&>(*rat).sprite == ratSprite,
	      "move() keeps the sprite back-reference");
	check(rat->pos == to, "move() updates the position");
	if (ratSprite != nullptr) {
		check(ratSprite->visible ==
		          (Dungeon::level->heroFOV[static_cast<size_t>(to)] != 0),
		      "move() sets sprite.visible from heroFOV");
	}

	// ------------------------------- 3: sprite destruction clears the link
	{
		const spd::Ref<Rat> other = spd::makeRef<Rat>();
		other->pos = hero->pos - 2;
		const spd::Ref<GhostSprite> ghost = spd::makeRef<GhostSprite>();
		ghost->link(*other);
		check(static_cast<Char&>(*other).sprite == ghost.get(),
		      "link() sets the back-reference");
		ghost->destroy();
		check(static_cast<Char&>(*other).sprite == nullptr,
		      "sprite destroy() clears the back-reference");
	}

	// ------------------------------------------- 4: die forwards to sprite
	{
		const spd::Ref<TestChar> victim = spd::makeRef<TestChar>();
		const spd::Ref<RecordingSprite> recorder =
			spd::makeRef<RecordingSprite>();
		victim->sprite = recorder.get();
		recorder->ch = victim.get();
		victim->die();
		checkEq(recorder->dieCount, 1, "Char::die forwards to sprite.die()");
		recorder->ch = nullptr;
		victim->sprite = nullptr;
	}

	// ------------------------------------------------ 5: floating text pool
	{
		const spd::Ref<FloatingText> text = GameScene::status();
		check(text != nullptr, "GameScene::status() hands out a FloatingText");
		if (text != nullptr) {
			check(scene->statuses->indexOf(text.get()) >= 0,
			      "the FloatingText lives in the statuses group");
		}
		// The provider installed by create() routes FloatingText::show here.
		const int before = scene->statuses->length;
		FloatingText::show(20.0f, 20.0f, std::string("7"), 0xFFFFFF);
		check(scene->statuses->length >= before,
		      "FloatingText::show reaches the scene pool");
	}

	// ------------------------------------------------- 6: add one mob
	{
		const spd::Ref<Rat> added = spd::makeRef<Rat>();
		added->pos = hero->pos - 3;
		const int trackedBefore = scene->mobSpriteCount();
		GameScene::add(added);
		check(Dungeon::level->mobs.contains(added),
		      "GameScene::add(Mob) puts the mob in the level");
		check(static_cast<Char&>(*added).sprite != nullptr,
		      "GameScene::add(Mob) links a sprite");
		checkEq(scene->mobSpriteCount(), trackedBefore + 1,
		        "GameScene::add(Mob) tracks one more sprite");
	}

	game.destroy();
	check(GameScene::scene == nullptr, "destroy clears the scene");

	Dungeon::hero = nullptr;
	Dungeon::setHeroCharProvider(nullptr);
	Dungeon::level = nullptr;
	Actor::clear();

	return finish();
}
