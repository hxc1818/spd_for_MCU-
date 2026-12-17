// Wave 44 lane A tests: the sprite-dependent Mob/Char tails and the spell
// sprite group.
//
// WHAT THIS PINS
//  1. MobSprite::asMobSprite(), the -fno-rtti stand-in for
//     `sprite instanceof MobSprite`: a RatSprite answers yes, a plain
//     CharSprite answers no, and the scene's HeroSprite answers no too.
//  2. Mob::move()'s stealth shadow (Mob.java:732-780): outside stealth
//     gameplay nothing happens; in stealth, moving with an invisible sprite
//     reveals the destination in the fog of war (visited), spawns a second
//     sprite of the mob's class at the old cell, plays its move animation and
//     starts the alpha fade; a second move reuses the shadow and rewinds the
//     fade; a visible sprite or a target more than 6 tiles from the hero
//     skips it.
//  3. Char::die()'s MobSprite.fall() tail (Char.java:1130-1132): dying on a
//     chasm cell starts the spin/drop, a non-chasm cell does not, and a flying
//     char does not.
//  4. Mob::doAttack() (Mob.java:796-808): with a visible sprite (either side)
//     the attack animation branch returns false without spending time or
//     dealing damage; with no visible sprite the attack resolves, spends
//     attackDelay() and lands.
//  5. SpellSprite::show() through GameScene::spellSprite(): the scene's
//     spells group holds the sprite, a second show recycles the same instance,
//     and without a scene the call is a safe no-op.
//  6. Enchanting::show() headlessly: no sprite or an invisible sprite adds
//     nothing, and the port-only showGlow() half adds a glow that follows its
//     target (the Item::glowing() half is the documented seam).
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>

#include "MobFixture.h"
#include "TestLevel.h"
#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Enchanting.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/SpellSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/HeroSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/RatSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace effects = game::effects;
namespace heroes = actors::hero;
namespace items_ns = game::items;
namespace levels_ns = game::levels;
namespace mobs = actors::mobs;
namespace scenes = game::scenes;
namespace sprites = actors::sprites;
namespace watabou = spd::game::com::watabou::utils;

namespace noosa = spd::game::com::watabou::noosa;

using testmobs::TestLevel;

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

// Every test starts from a blank world: no actors, no level, no hero seam, the
// default RNG stack.
void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	testmobs::heroSlot() = nullptr;
	mobs::Mob::clearHeldAllies();
	watabou::Random::resetGenerators();
}

spd::Ref<TestLevel> openLevel() {
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, 9, 9);
	game::Dungeon::level = level;
	return level;
}

actors::Char* heroProvider() {
	return game::Dungeon::hero.get();
}

spd::Ref<heroes::Hero> installHero(int pos) {
	const auto h = spd::makeRef<heroes::Hero>();
	h->pos = pos;
	game::Dungeon::hero = h;
	game::Dungeon::setHeroCharProvider(&heroProvider);
	return h;
}

spd::Ref<noosa::Texture> makeTexture(int w, int h) {
	return spd::makeRef<noosa::Texture>(
	    spd::makeRef<noosa::Bitmap>(w, h, 0xFFFFFFFFu));
}

// ---------------------------------------------------------------------------
// 1. MobSprite identity stand-in
// ---------------------------------------------------------------------------

void testMobSpriteIdentity() {
	resetWorld();

	const auto ratSprite = spd::makeRef<sprites::RatSprite>();
	check(sprites::MobSprite::asMobSprite(ratSprite.get()) == ratSprite.get(),
	      "a RatSprite answers instanceof MobSprite");

	const auto plain = spd::makeRef<sprites::CharSprite>();
	check(sprites::MobSprite::asMobSprite(plain.get()) == nullptr,
	      "a plain CharSprite is not a MobSprite");
	check(sprites::MobSprite::asMobSprite(nullptr) == nullptr,
	      "null is not a MobSprite");
}

// ---------------------------------------------------------------------------
// 2. Mob::move stealth shadow
// ---------------------------------------------------------------------------

void testStealthMoveShadow() {
	resetWorld();
	const auto level = openLevel();
	const auto h = installHero(10);

	// --- no stealth gameplay: nothing happens -----------------------------
	{
		const auto parent = spd::makeRef<noosa::Group>();
		const auto linked = spd::makeRef<sprites::RatSprite>();
		parent->add(linked);
		const auto rat = spd::makeRef<mobs::Rat>();
		rat->pos = 12;
		level->mobs.add(rat);
		static_cast<actors::Char&>(*rat).sprite = linked.get();
		linked->ch = rat.get();

		rat->move(13, true);
		check(rat->movementShadow() == nullptr,
		      "no shadow outside stealth gameplay");
		check(rat->shadowFade() == nullptr, "no fade outside stealth gameplay");
	}

	// --- stealth move: fog reveal + shadow + fade -------------------------
	{
		const auto parent = spd::makeRef<noosa::Group>();
		const auto linked = spd::makeRef<sprites::RatSprite>();
		parent->add(linked);
		const auto rat = spd::makeRef<mobs::Rat>();
		rat->pos = 12;
		level->mobs.add(rat);
		static_cast<actors::Char&>(*rat).sprite = linked.get();
		linked->ch = rat.get();
		rat->activateSteathGameplayBehaviour();

		level->visited[13] = 0;
		level->mapped[13] = 0;
		rat->move(13, true);

		check(!linked->visible, "the moved sprite is outside the hero FOV");
		check(level->visited[13] != 0,
		      "the destination is revealed in the fog of war");
		check(rat->movementShadow() != nullptr,
		      "the stealth move spawns a movement shadow");
		check(rat->movementShadow()->parent == parent.get(),
		      "the shadow joins the mob sprite's parent group");
		checkEq(parent->length, 4,
		        "parent holds the sprite, the shadow, its motion and the "
		        "fade");
		check(rat->shadowFade() != nullptr, "the shadow fade starts");

		// The shadow sits at the OLD cell, centred.
		const watabou::PointF world =
		    game::tiles::DungeonTilemap::raisedTileCenterToWorld(12);
		checkNear(rat->movementShadow()->x,
		          world.x - rat->movementShadow()->widthScaled() / 2.0f,
		          "the shadow is centred horizontally on the old cell");
		checkNear(rat->movementShadow()->y,
		          world.y - rat->movementShadow()->heightScaled() / 2.0f,
		          "the shadow is centred vertically on the old cell");
		checkNear(rat->movementShadow()->alpha(), linked->alpha(),
		          "the shadow copies the mob sprite's alpha");

		// One frame: the fade follows Java's squared curve.
		noosa::Game::elapsed = 0.5f;
		parent->update();
		checkNear(rat->movementShadow()->am, 0.75f,
		          "the fade runs at progress squared");
		noosa::Game::elapsed = 0.0f;

		// A second move reuses the shadow and rewinds the fade.
		rat->shadowFade()->elapsed = 0.5f;
		sprites::CharSprite* const shadow = rat->movementShadow();
		rat->move(14, true);
		check(rat->movementShadow() == shadow,
		      "the second move reuses the shadow");
		checkNear(rat->shadowFade()->elapsed, 0.0f,
		          "the second move rewinds the fade");
	}

	// --- visible sprite: no shadow ----------------------------------------
	{
		const auto parent = spd::makeRef<noosa::Group>();
		const auto linked = spd::makeRef<sprites::RatSprite>();
		parent->add(linked);
		const auto rat = spd::makeRef<mobs::Rat>();
		rat->pos = 30;
		level->mobs.add(rat);
		static_cast<actors::Char&>(*rat).sprite = linked.get();
		linked->ch = rat.get();
		rat->activateSteathGameplayBehaviour();

		level->heroFOV[31] = 1;  // Char::move makes the sprite visible
		rat->move(31, true);
		check(linked->visible, "the moved sprite is inside the hero FOV");
		check(rat->movementShadow() == nullptr,
		      "a visible sprite gets no movement shadow");
		level->heroFOV[31] = 0;
	}

	// --- too far from the hero: no shadow ---------------------------------
	{
		const auto parent = spd::makeRef<noosa::Group>();
		const auto linked = spd::makeRef<sprites::RatSprite>();
		parent->add(linked);
		const auto rat = spd::makeRef<mobs::Rat>();
		rat->pos = 70;
		level->mobs.add(rat);
		static_cast<actors::Char&>(*rat).sprite = linked.get();
		linked->ch = rat.get();
		rat->activateSteathGameplayBehaviour();

		level->visited[80] = 0;
		rat->move(80, true);  // distance(80, 10) is far beyond 6
		check(rat->movementShadow() == nullptr,
		      "a target beyond 6 tiles gets no shadow");
		check(level->visited[80] == 0,
		      "a target beyond 6 tiles is not revealed");
	}

	(void)h;
}

// ---------------------------------------------------------------------------
// 3. Char::die MobSprite fall
// ---------------------------------------------------------------------------

void testDieFall() {
	resetWorld();
	const auto level = openLevel();
	const int chasmCell = 27;
	level->map[static_cast<size_t>(chasmCell)] = levels_ns::Terrain::CHASM;

	// --- on a chasm: fall ------------------------------------------------
	{
		const auto parent = spd::makeRef<noosa::Group>();
		const auto sprite = spd::makeRef<sprites::RatSprite>();
		parent->add(sprite);
		const auto mob = spd::makeRef<testmobs::MobTestMob>();
		mob->pos = chasmCell;
		mob->alignment = actors::Char::Alignment::ALLY;
		static_cast<actors::Char&>(*mob).sprite = sprite.get();
		sprite->ch = mob.get();

		const int before = parent->length;
		mob->die();
		check(std::fabs(sprite->angularSpeed) == 720.0f,
		      "dying over a chasm starts the fall spin");
		checkNear(sprite->am, 1.0f, "the fall resets alpha to 1");
		checkEq(parent->length, before + 1,
		        "the fall tweener joins the parent group");

		const float y0 = sprite->y;
		noosa::Game::elapsed = 0.1f;
		parent->update();
		checkNear(sprite->y, y0 + 1.2f,
		          "the fall tweener drops the sprite by 12*elapsed");
		check(sprite->am < 1.0f, "the fall tweener fades the sprite");
		noosa::Game::elapsed = 0.0f;
	}

	// --- not on a chasm: no fall -------------------------------------------
	{
		const auto parent = spd::makeRef<noosa::Group>();
		const auto sprite = spd::makeRef<sprites::RatSprite>();
		parent->add(sprite);
		const auto mob = spd::makeRef<testmobs::MobTestMob>();
		mob->pos = 26;
		mob->alignment = actors::Char::Alignment::ALLY;
		static_cast<actors::Char&>(*mob).sprite = sprite.get();
		sprite->ch = mob.get();

		const int before = parent->length;
		mob->die();
		check(sprite->angularSpeed == 0.0f,
		      "dying off a chasm does not spin");
		checkEq(parent->length, before, "no fall tweener off a chasm");
	}

	// --- flying over a chasm: no fall --------------------------------------
	{
		const auto parent = spd::makeRef<noosa::Group>();
		const auto sprite = spd::makeRef<sprites::RatSprite>();
		parent->add(sprite);
		const auto mob = spd::makeRef<testmobs::MobTestMob>();
		mob->pos = chasmCell;
		mob->flying = true;
		mob->alignment = actors::Char::Alignment::ALLY;
		static_cast<actors::Char&>(*mob).sprite = sprite.get();
		sprite->ch = mob.get();

		const int before = parent->length;
		mob->die();
		check(sprite->angularSpeed == 0.0f,
		      "a flying char does not fall into the chasm");
		checkEq(parent->length, before, "no fall tweener while flying");
	}
}

// ---------------------------------------------------------------------------
// 4. Mob::doAttack
// ---------------------------------------------------------------------------

void testDoAttack() {
	resetWorld();
	const auto level = openLevel();

	const auto parent = spd::makeRef<noosa::Group>();
	const auto sprite = spd::makeRef<sprites::RatSprite>();
	parent->add(sprite);

	const auto mob = spd::makeRef<testmobs::MobTestMob>();
	mob->pos = 12;
	level->mobs.add(mob);
	static_cast<actors::Char&>(*mob).sprite = sprite.get();
	sprite->ch = mob.get();

	const auto enemy = spd::makeRef<testmobs::MobTestMob>();
	enemy->pos = 13;
	enemy->HP = 10;
	enemy->HT = 10;

	// --- visible mob sprite: the animation branch -------------------------
	sprite->visible = true;
	const float cdBefore = mob->cooldown();
	check(!mob->doAttack(enemy.get()),
	      "a visible sprite makes doAttack wait for the animation");
	checkNear(mob->cooldown(), cdBefore,
	          "the animation branch spends no time");
	checkEq(enemy->HP, 10, "the animation branch deals no damage yet");

	// --- invisible mob, visible enemy sprite: still the animation branch --
	const auto enemyParent = spd::makeRef<noosa::Group>();
	const auto enemySprite = spd::makeRef<sprites::RatSprite>();
	enemyParent->add(enemySprite);
	static_cast<actors::Char&>(*enemy).sprite = enemySprite.get();
	enemySprite->ch = enemy.get();
	enemySprite->visible = true;
	sprite->visible = false;
	check(!mob->doAttack(enemy.get()),
	      "a visible enemy sprite also takes the animation branch");
	checkNear(mob->cooldown(), cdBefore,
	          "the enemy-sprite branch spends no time either");

	// --- neither visible: the immediate branch ---------------------------
	enemySprite->visible = false;
	const bool resolved = mob->doAttack(enemy.get());
	check(resolved, "no visible sprite: doAttack resolves immediately");
	check(mob->cooldown() > cdBefore,
	      "the immediate branch spends the attack delay");
	checkEq(enemy->HP, 9,
	        "the immediate attack lands (0 accuracy/evasion always hits)");
}

// ---------------------------------------------------------------------------
// 5. SpellSprite through GameScene
// ---------------------------------------------------------------------------

void testSpellSpriteProvider() {
	resetWorld();

	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, 10, 10);
	game::Dungeon::level = level;

	const auto h = spd::makeRef<heroes::Hero>();
	h->pos = 44;
	game::Dungeon::hero = h;
	game::Dungeon::setHeroCharProvider(&heroProvider);
	game::Dungeon::observe();

	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

	noosa::Game noosaGame(&scenes::GameScene::createScene, 480, 320);
	noosaGame.create();
	noosaGame.setFrameDelta(1.0f / 60.0f);
	for (int frame = 0; frame < 40; ++frame) {
		noosaGame.render();
	}

	check(scenes::GameScene::scene != nullptr,
	      "the game scene is active for the spell sprite");
	if (scenes::GameScene::scene == nullptr) {
		noosaGame.destroy();
		return;
	}

	scenes::GameScene* const scene = scenes::GameScene::scene;
	check(sprites::MobSprite::asMobSprite(scene->heroSprite()) == nullptr,
	      "the scene's HeroSprite is not a MobSprite");

	// The spell-icon sheet is the asset seam: inject a synthetic one big
	// enough for every index.
	effects::SpellSprite::setTexture(makeTexture(128, 16));

	actors::Char* const hero = h.get();
	check(hero->sprite != nullptr, "the hero sprite is linked");
	hero->sprite->visible = true;

	effects::SpellSprite::show(*hero, effects::SpellSprite::FOOD);
	checkEq(scene->spells->length, 1,
	        "show() adds one spell sprite to the spells group");
	noosa::Gizmo* const first = scene->spells->get(0).get();
	check(first != nullptr && first->exists,
	      "the spell sprite is alive in the group");

	effects::SpellSprite::show(*hero, effects::SpellSprite::MAP);
	checkEq(scene->spells->length, 1,
	        "a second show recycles instead of adding");
	check(scene->spells->get(0).get() == first,
	      "the recycled instance is the same object");
	check(first->exists, "the recycled spell sprite was revived");

	noosaGame.destroy();
	check(scenes::GameScene::spellSprite() == nullptr,
	      "spellSprite() is null without a scene");

	// The weak entry no longer dangles: show is a safe no-op after the
	// scene (and its spells group) is gone.
	const auto orphanParent = spd::makeRef<noosa::Group>();
	const auto orphanSprite = spd::makeRef<sprites::RatSprite>();
	orphanParent->add(orphanSprite);
	const auto orphan = spd::makeRef<testmobs::MobTestMob>();
	static_cast<actors::Char&>(*orphan).sprite = orphanSprite.get();
	orphanSprite->ch = orphan.get();
	orphanSprite->visible = true;
	effects::SpellSprite::show(*orphan, effects::SpellSprite::ANKH);

	h->sprite = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
}

// ---------------------------------------------------------------------------
// 6. Enchanting
// ---------------------------------------------------------------------------

void testEnchanting() {
	resetWorld();

	const auto ch = spd::makeRef<testmobs::MobTestMob>();
	const auto item = spd::makeRef<items_ns::Gold>();

	// No sprite: no-op (Java NPEs).
	effects::Enchanting::show(*ch, *item);

	const auto parent = spd::makeRef<noosa::Group>();
	const auto sprite = spd::makeRef<sprites::RatSprite>();
	parent->add(sprite);
	static_cast<actors::Char&>(*ch).sprite = sprite.get();
	sprite->ch = ch.get();

	// Invisible sprite: Java's early return.
	sprite->visible = false;
	effects::Enchanting::show(*ch, *item);
	checkEq(parent->length, 1, "an invisible target adds no glow");

	// Detached sprite: headless no-op instead of Java's NPE at parent.add.
	sprite->visible = true;
	static_cast<actors::Char&>(*ch).sprite = sprite.get();
	check(parent->indexOf(sprite.get()) == 0, "the sprite starts in the group");
	spd::Ref<noosa::Gizmo> detached = parent->remove(sprite.get());
	effects::Enchanting::showGlow(*ch, makeTexture(16, 16), 0x00FF00);
	checkEq(parent->length, 0, "a detached sprite gets no glow");
	parent->add(detached);
	detached = nullptr;

	// The port-only half: the glow is added and follows its target.
	effects::Enchanting::showGlow(*ch, makeTexture(16, 16), 0x00FF00);
	checkEq(parent->length, 2, "showGlow adds the glow to the parent");
	noosa::Gizmo* const member = parent->get(1).get();
	check(member != nullptr, "the glow is the second member");
	auto* const glow = static_cast<effects::Enchanting*>(member);

	// Five tenth-of-a-second frames: the fade-in ends after the third (the
	// position is computed before scale is written, so one STATIC frame is
	// needed for x/y to match the final scale 1), and STATIC holds ALPHA.
	noosa::Game::elapsed = 0.1f;
	for (int i = 0; i < 5; ++i) {
		parent->update();
	}
	checkNear(glow->x, sprite->center().x - glow->widthScaled() / 2.0f,
	          "the glow follows the target horizontally");
	checkNear(glow->y,
	          sprite->y - 8.0f - glow->heightScaled() / 2.0f,
	          "the glow follows the target vertically");
	checkNear(glow->am, 0.6f, "the glow reaches the fade-in alpha");
	noosa::Game::elapsed = 0.0f;
}

}  // namespace

int main() {
	testMobSpriteIdentity();
	testStealthMoveShadow();
	testDieFall();
	testDoAttack();
	testSpellSpriteProvider();
	testEnchanting();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
