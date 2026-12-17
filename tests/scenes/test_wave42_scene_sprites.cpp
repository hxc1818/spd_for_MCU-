// Wave 42 lane A: GameScene + CharSprite integration.
//
// WHAT THIS PINS
//  1. A live GameScene creates a HeroSprite and one CharSprite per mob, adds
//     them to the mobs group and links them through Char::sprite; the
//     back-reference is cleared again when the sprite is dropped.
//  2. Mob sprites are placed at their mob and are dropped when the mob dies or
//     leaves the level.
//  3. CharSprite::emitter()/centerEmitter()/bottomEmitter() borrow from the
//     scene's bounded emitter pool: the offset windows, reuse of dead
//     emitters, the MAX_EMITTERS cap and the separate floor pool.
//  4. The emitter-backed State tails run (BURNING, ILLUMINATED, SHIELDED,
//     FROZEN, AURA) and are undone by remove().
//  5. GhostSprite::die() starts its two emitters.
//  6. Without an active scene the emitter accessors return nullptr and the
//     state hooks stay safe.
//
// Headless: the stub HAL, a hand-built open level and plain checks. No
// exceptions, no RTTI, no gtest: plain main, non-zero exit on failure.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <vector>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GhostSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/HeroSprite.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/PointF.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::Actor;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::Char;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::hero::Hero;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::mobs::Mob;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::mobs::Rat;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::CharSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::sprites::GhostSprite;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Level;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::levels::Terrain;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::GameScene;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Group;
using spd::game::com::watabou::noosa::particles::Emitter;
using spd::game::com::watabou::utils::PointF;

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

void checkNear(float got, float want, const char* what) {
	++g_checks;
	const float diff = got - want;
	const float dist = diff < 0.0f ? -diff : diff;
	if (dist > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

// The smallest concrete Level: Level is abstract (build/createMobs/
// createItems), so the scene tests need their own subclass.
class TestLevel : public Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels.TestLevel";
	}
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

// A live world: open level + hero, observed like Dungeon::switchLevel does.
struct World {
	spd::Ref<TestLevel> level;
	spd::Ref<Hero> hero;

	World() {
		Dungeon::resetRun();
		Dungeon::depth = 1;
		Dungeon::branch = 0;
		level = makeOpenLevel(10);
		Dungeon::level = level;

		hero = spd::makeRef<Hero>();
		hero->pos = 5 * 10 + 5;
		hero->viewDistance = level->viewDistance;
		Dungeon::hero = hero;
		Dungeon::setHeroCharProvider(&heroAsChar);
		Dungeon::observe();
	}

	~World() {
		Dungeon::hero = nullptr;
		Dungeon::setHeroCharProvider(nullptr);
		Dungeon::level = nullptr;
	}
};

// GameScene with just the pieces the sprite/emitter layer touches: the static
// scene pointer, the mobs/effects groups and a 10x10 level.
struct Fixture {
	spd::Ref<TestLevel> level;
	spd::Ref<GameScene> scene;

	Fixture() {
		level = makeOpenLevel(10);
		Dungeon::level = level;

		scene = spd::makeRef<GameScene>();
		scene->mobs = spd::makeRef<Group>();
		scene->effects = spd::makeRef<Group>();
		GameScene::scene = scene.get();
	}

	~Fixture() {
		GameScene::scene = nullptr;
		Dungeon::level = nullptr;
	}
};

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

	// ------------------------------------------ 1: live scene sprite layer
	{
		World world;

		auto rat = spd::makeRef<Rat>();
		rat->pos = world.hero->pos + 2;
		Dungeon::level->mobs.add(rat);

		auto rat2 = spd::makeRef<Rat>();
		rat2->pos = world.hero->pos - 2;
		Dungeon::level->mobs.add(rat2);

		Game game(&GameScene::createScene, 480, 320);
		game.create();
		game.setFrameDelta(1.0f / 60.0f);
		// Game::create() only builds the renderer/input; the scene itself is
		// created by the first frame (Game::step -> switchSceneNow ->
		// GameScene::create). Render that frame with the hero at 0 HP:
		// update() then skips the actor pump, and Hero::act (which still
		// refuses on QuickSlotButton::autoAim when a mob is visible) never
		// runs.
		const int bootHeroHP = Dungeon::hero->HP;
		Dungeon::hero->HP = 0;
		game.render();
		Dungeon::hero->HP = bootHeroHP;
		if (GameScene::scene != nullptr &&
		    GameScene::scene->heroSprite() != nullptr) {
			// The dead-hero boot played the death animation; restore idle now
			// that the HP is back.
			GameScene::scene->heroSprite()->idle();
		}

		check(GameScene::scene != nullptr, "GameScene boots with mobs");
		GameScene* const scene = GameScene::scene;
		if (scene != nullptr) {
			check(scene->heroSprite() != nullptr,
			      "the scene creates the HeroSprite");
			checkEq(scene->mobSpriteCount(), 2,
			        "one tracked sprite per mob");
			check(scene->charSprite(rat.get()) != nullptr,
			      "the first mob has a sprite");
			check(scene->charSprite(rat2.get()) != nullptr,
			      "the second mob has a sprite");
			check(scene->mobs->length >= 4,
			      "mobs group holds marker + hero + two mob sprites");

			CharSprite* const ratSprite = scene->charSprite(rat.get());
			check(ratSprite != nullptr && ratSprite->ch == rat.get(),
			      "the mob sprite knows its mob");
			check(static_cast<Char&>(*rat).sprite == ratSprite,
			      "the mob back-reference points at its sprite while alive");
			check(Dungeon::hero->sprite == scene->heroSprite(),
			      "the hero back-reference points at the scene HeroSprite");

			// link() placed it on the mob's cell.
			if (ratSprite != nullptr) {
				const PointF expected = ratSprite->worldToCamera(rat->pos);
				checkNear(ratSprite->x, expected.x, "mob sprite x follows pos");
				checkNear(ratSprite->y, expected.y, "mob sprite y follows pos");
			}

			// --- removal on death: zero the hero's HP so update() skips the
			// actor pump, kill the rat and reconcile.
			const int heroHP = Dungeon::hero->HP;
			Dungeon::hero->HP = 0;
			rat->HP = 0;
			scene->update();
			Dungeon::hero->HP = heroHP;

			check(ratSprite != nullptr && ratSprite->ch == nullptr,
			      "a dead mob's sprite is detached from the raw char");
			check(static_cast<Char&>(*rat).sprite == nullptr,
			      "a dead mob's back-reference is cleared");
			checkEq(scene->mobSpriteCount(), 1,
			        "a dead mob's sprite stops being tracked");

			// --- removal when the mob leaves the level while alive.
			Dungeon::level->mobs.remove(rat2);
			const int heroHP2 = Dungeon::hero->HP;
			Dungeon::hero->HP = 0;
			scene->update();
			Dungeon::hero->HP = heroHP2;
			check(static_cast<Char&>(*rat2).sprite == nullptr,
			      "a departed mob's back-reference is cleared");
			checkEq(scene->mobSpriteCount(), 0,
			        "a departed mob's sprite stops being tracked");
		}

		game.destroy();
		check(GameScene::scene == nullptr, "destroy clears the scene");
		check(Dungeon::hero->sprite == nullptr,
		      "destroy clears the hero's back-reference");
		Actor::clear();
	}

	// --------------------------- 2: emitter pool, offsets, bounds and reuse
	{
		Fixture f;

		auto sprite = spd::makeRef<GhostSprite>();
		sprite->x = 10;
		sprite->y = 20;
		sprite->width = 14;
		sprite->height = 15;

		Emitter* const plain = sprite->emitter();
		check(plain != nullptr, "emitter() borrows from the scene pool");
		if (plain != nullptr) {
			check(f.scene->effects->indexOf(plain) >= 0,
			      "the borrowed emitter lives in the effects group");
		}

		Emitter* const centered = sprite->centerEmitter();
		check(centered != nullptr, "centerEmitter() borrows too");
		if (centered != nullptr) {
			checkNear(centered->x, 10 + 14 / 2.0f, "centerEmitter x");
			checkNear(centered->y, 20 + 15 / 2.0f, "centerEmitter y");
			checkNear(centered->width, 0.0f, "centerEmitter width");
			checkNear(centered->height, 0.0f, "centerEmitter height");
		}

		Emitter* const bottom = sprite->bottomEmitter();
		check(bottom != nullptr, "bottomEmitter() borrows too");
		if (bottom != nullptr) {
			checkNear(bottom->x, 10.0f, "bottomEmitter x");
			checkNear(bottom->y, 20 + 15.0f, "bottomEmitter y");
			checkNear(bottom->width, 14.0f, "bottomEmitter width");
			checkNear(bottom->height, 0.0f, "bottomEmitter height");
		}

		// Reuse: a dead emitter is revived by the next request.
		plain->kill();
		check(!plain->exists, "the killed emitter is dead");
		check(sprite->emitter() == plain, "the dead emitter is reused");

		// Bounds: the pool never exceeds MAX_EMITTERS live emitters.
		Fixture bound;
		std::vector<Emitter*> kept;
		Emitter* next = nullptr;
		while ((next = GameScene::emitter()) != nullptr) {
			kept.push_back(next);
		}
		checkEq(static_cast<long long>(kept.size()),
		        static_cast<long long>(GameScene::MAX_EMITTERS),
		        "the emitter pool stops at MAX_EMITTERS");
		check(GameScene::emitter() == nullptr,
		      "the capped pool hands out nullptr");
		kept.front()->kill();
		check(GameScene::emitter() == kept.front(),
		      "a freed slot below the cap is reused");

		// The floor pool is separate.
		check(GameScene::floorEmitter() != nullptr,
		      "floorEmitter() has its own pool");
	}

	// ------------------------------- 3: emitter-backed State tails
	{
		Fixture f;

		// BURNING: one emitter borrowed and poured.
		{
			auto sprite = spd::makeRef<GhostSprite>();
			f.scene->mobs->add(sprite);
			const int before = f.scene->effects->length;
			sprite->add(CharSprite::State::BURNING);
			sprite->update();
			checkEq(f.scene->effects->length, before + 1,
			        "BURNING borrows an emitter");
			spd::Ref<spd::game::com::watabou::noosa::Gizmo> const borrowed =
				f.scene->effects->get(f.scene->effects->length - 1);
			check(borrowed != nullptr && borrowed->exists,
			      "the borrowed emitter is live");
			sprite->remove(CharSprite::State::BURNING);
			sprite->update();
			check(borrowed == nullptr || !static_cast<Emitter*>(borrowed.get())->on,
			      "BURNING removal stops the emitter");
		}

		// ILLUMINATED / SHIELDED: halos go through GameScene::effect.
		{
			auto sprite = spd::makeRef<GhostSprite>();
			f.scene->mobs->add(sprite);
			const int before = f.scene->effects->length;
			sprite->add(CharSprite::State::ILLUMINATED);
			sprite->update();
			checkEq(f.scene->effects->length, before + 1,
			        "ILLUMINATED adds a TorchHalo to effects");
			sprite->remove(CharSprite::State::ILLUMINATED);
			sprite->update();

			const int beforeShield = f.scene->effects->length;
			sprite->add(CharSprite::State::SHIELDED);
			sprite->update();
			checkEq(f.scene->effects->length, beforeShield + 1,
			        "SHIELDED adds a ShieldHalo to effects");
			sprite->remove(CharSprite::State::SHIELDED);
			sprite->update();
		}

		// FROZEN: IceBlock attaches to the sprite's parent group.
		{
			auto sprite = spd::makeRef<GhostSprite>();
			f.scene->mobs->add(sprite);
			const int before = f.scene->mobs->length;
			sprite->add(CharSprite::State::FROZEN);
			sprite->update();
			checkEq(f.scene->mobs->length, before + 1,
			        "FROZEN attaches an IceBlock to the parent");
			spd::Ref<spd::game::com::watabou::noosa::Gizmo> const block =
				f.scene->mobs->get(f.scene->mobs->length - 1);
			sprite->remove(CharSprite::State::FROZEN);
			sprite->update();
			check(block == nullptr || !block->exists,
			      "FROZEN removal melts the IceBlock");
		}

		// AURA: a Flare is shown in the parent group.
		{
			auto sprite = spd::makeRef<GhostSprite>();
			f.scene->mobs->add(sprite);
			const int before = f.scene->mobs->length;
			sprite->aura(0xFF0000, 12);
			sprite->update();
			checkEq(f.scene->mobs->length, before + 1,
			        "AURA shows a Flare in the parent");
			// Flare::show() uses parent.addToBack(), so the Flare is member 0.
			spd::Ref<spd::game::com::watabou::noosa::Gizmo> const flare =
				f.scene->mobs->get(0);
			sprite->clearAura();
			sprite->update();
			check(flare == nullptr || !flare->exists,
			      "AURA removal kills the Flare");
			check(flare == nullptr ||
			          f.scene->mobs->indexOf(flare.get()) < 0,
			      "AURA removal erases the Flare from the parent");
		}
	}

	// --------------------------------------- 4: GhostSprite die emitters
	{
		Fixture f;

		auto ghost = spd::makeRef<GhostSprite>();
		const int before = f.scene->effects->length;
		ghost->die();
		checkEq(f.scene->effects->length, before + 2,
		        "GhostSprite::die starts the shaft and light emitters");
	}

	// ------------------------------------------- 5: headless (no scene)
	{
		GameScene::scene = nullptr;

		auto ghost = spd::makeRef<GhostSprite>();
		check(ghost->emitter() == nullptr, "emitter() is null without a scene");
		check(ghost->centerEmitter() == nullptr,
		      "centerEmitter() is null without a scene");
		check(ghost->bottomEmitter() == nullptr,
		      "bottomEmitter() is null without a scene");

		ghost->add(CharSprite::State::BURNING);
		ghost->update();
		check(true, "a state without a scene stays safe");
		ghost->die();
		check(true, "GhostSprite::die without a scene stays safe");
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave42_scene_sprites: all %d checks passed\n", g_checks);
	return 0;
}
