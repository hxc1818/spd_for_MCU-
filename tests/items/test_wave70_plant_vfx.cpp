// SPD-MCU -- Wave 70 lane A test for the plant VFX tails.
//
// WHAT THIS PINS
//  1. No active GameScene: CellEmitter returns null, so every plant's
//     activate()/wither() skips its burst instead of crashing, while the
//     gameplay effects still run (Blindweed's Blindness on the hero).
//  2. With a GameScene and its effects group installed, each plant arms a real
//     emitter and the ported factory spawns exactly Java's quantity:
//       Blindweed  Speck.LIGHT          4  (Blindweed.java:62-64)
//       Fadeleaf   Speck.LIGHT          3  (Fadeleaf.java:73-75)
//       Earthroot  EarthParticle        8  (Earthroot.java:56-59)
//       Firebloom  FlameParticle        5  (Firebloom.java:59-61)
//       Rotberry   LeafParticle.GENERAL 6  (Rotberry.java:57-59)
//       Sorrowmoss PoisonParticle       3  (Sorrowmoss.java:57-59)
//       Sungrass   ShaftParticle        3  (Sungrass.java:57-59)
//  3. Starflower's sprite effects (Starflower.java:47-53): the Flare joins the
//     sprite's parent group and the charge SpellSprite joins the scene's spells
//     group. A null sprite skips both, like every other headless effect.
//  4. Sungrass$Health::act reports the heal through
//     sprite.showStatusWithIcon(POSITIVE, "1", FloatingText.HEALING)
//     (Sungrass.java:102).
//  5. Swiftthistle$TimeBubble::fx (Swiftthistle.java:177-190): Emitter.
//     freezeEmitters follows `on`, every mob sprite gets PARALYSED added and
//     removed (a paralysed mob keeps it), and a non-hero target bails out.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Blindweed.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Earthroot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Fadeleaf.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Firebloom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Rotberry.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Sorrowmoss.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Starflower.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Sungrass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Swiftthistle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace effects = spdn::effects;
namespace hero_ns = actors::hero;
namespace levels = spdn::levels;
namespace mobs = actors::mobs;
namespace plants = spdn::plants;
namespace scenes = spdn::scenes;
namespace sprites = actors::sprites;
namespace noosa = spd::game::com::watabou::noosa;
namespace wutils = spd::game::com::watabou::utils;

constexpr int kWidth = 9;
constexpr int kHeight = 9;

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
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got,
		             want);
		++g_failures;
	}
}

int cell(int x, int y) { return x + y * kWidth; }

// ---------------------------------------------------------------------------
// Fixtures
// ---------------------------------------------------------------------------

// The smallest concrete Level: Level is abstract in Java too.
class PlantVfxLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.plants.Wave70PlantVfxLevel";
	}

	void open(int w, int h) {
		setSize(w, h);
		for (int32_t& tile : map) {
			tile = levels::Terrain::EMPTY;
		}
		buildFlagMaps();
		// heroFOV/visited drive the Java guards every plant reads.
		heroFOV.assign(static_cast<size_t>(w) * static_cast<size_t>(h), 0);
		visited.assign(static_cast<size_t>(w) * static_cast<size_t>(h), 0);
	}

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// The smallest concrete Mob (CharSprite state is driven through its sprite).
class Wave70TestMob : public mobs::Mob {
public:
	const char* javaClassName() const override {
		return "com.spdtest.plants.Wave70TestMob";
	}
};

// Records the sprite calls this wave's plants make. PARALYSED is an instant
// state (CharSprite::add/remove flip MovieClip::paused), so the flag is read
// through the public `paused` member; the heal line goes through the virtual
// showStatusWithIcon.
class RecordingCharSprite : public sprites::CharSprite {
public:
	struct StatusCall {
		int color;
		std::string text;
		int icon;
	};

	std::vector<StatusCall> statuses;

	void showStatusWithIcon(int color, const spd::String& text,
	                        int icon) override {
		statuses.push_back(
			StatusCall{color, std::string(text.c_str()), icon});
	}
};

actors::Char* heroAsChar() {
	return spdn::Dungeon::hero.get();
}

// The level, the hero and the Dungeon globals the plants read.
struct TestEnv {
	spd::Ref<PlantVfxLevel> level;
	spd::Ref<hero_ns::Hero> hero;

	TestEnv() {
		actors::Actor::clear();
		wutils::Random::resetGenerators();
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::depth = 1;

		level = spd::makeRef<PlantVfxLevel>();
		level->open(kWidth, kHeight);
		spdn::Dungeon::level = level;

		hero = spd::makeRef<hero_ns::Hero>();
		hero->pos = cell(4, 4);
		spdn::Dungeon::hero = hero;
		spdn::Dungeon::setHeroCharProvider(&heroAsChar);
	}

	~TestEnv() {
		actors::Actor::clear();
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::depth = 0;
		spdn::Dungeon::setHeroCharProvider(nullptr);
		noosa::particles::Emitter::freezeEmitters = false;
		wutils::Random::resetGenerators();
	}

	TestEnv(const TestEnv&) = delete;
	TestEnv& operator=(const TestEnv&) = delete;

	void reveal(int pos) { level->heroFOV[static_cast<size_t>(pos)] = 1; }
};

// The pieces CellEmitter and SpellSprite touch: the static GameScene pointer
// and its pools (the fixture test_wave62_bombs/test_cell_emitter uses).
struct SceneFixture {
	spd::Ref<scenes::GameScene> scene;

	SceneFixture() {
		scene = spd::makeRef<scenes::GameScene>();
		scene->effects = spd::makeRef<noosa::Group>();
		scene->spells = spd::makeRef<noosa::Group>();
		scenes::GameScene::scene = scene.get();
	}

	~SceneFixture() { scenes::GameScene::scene = nullptr; }

	SceneFixture(const SceneFixture&) = delete;
	SceneFixture& operator=(const SceneFixture&) = delete;
};

// Runs `fn` with a fresh scene, ticks the armed emitter once and returns how
// many particles it spawned in total (Java's `quantity`; dead particles stay
// members). -1 means no emitter was armed at all.
template <class Fn>
int spawnedAfterTick(Fn fn) {
	SceneFixture scene;
	fn();

	noosa::particles::Emitter* emitter = nullptr;
	for (int i = 0; i < scene.scene->effects->length; ++i) {
		auto* const candidate = static_cast<noosa::particles::Emitter*>(
			scene.scene->effects->get(i).get());
		if (candidate->on) {
			emitter = candidate;
			break;
		}
	}
	if (emitter == nullptr) {
		return -1;
	}

	noosa::Game::elapsed = 1.0f;
	emitter->update();
	noosa::Game::elapsed = 0.0f;
	return emitter->length;
}

// ---------------------------------------------------------------------------
// 1. No GameScene: the emitter tail is skipped, the gameplay is not
// ---------------------------------------------------------------------------

void testNoSceneSkipsEmitter() {
	TestEnv env;
	const int pos = cell(4, 4);
	env.reveal(pos);

	check(effects::CellEmitter::get(pos) == nullptr,
	      "CellEmitter is null without a GameScene");

	// Every activate() below reaches its heroFOV branch with no scene: the
	// null emitter guard is the only thing that runs.
	{
		plants::Blindweed plant;
		plant.pos = pos;
		plant.activate(nullptr);
	}
	{
		plants::Fadeleaf plant;
		plant.pos = pos;
		plant.activate(nullptr);
	}
	{
		plants::Earthroot plant;
		plant.pos = pos;
		plant.activate(nullptr);
	}
	{
		plants::Sorrowmoss plant;
		plant.pos = pos;
		plant.activate(nullptr);
	}
	{
		plants::Sungrass plant;
		plant.pos = pos;
		plant.activate(nullptr);
	}

	// The gameplay half still runs: a hero on a revealed cell is blinded.
	{
		plants::Blindweed plant;
		plant.pos = pos;
		plant.activate(env.hero.get());
	}
	check(env.hero->buff(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness") !=
	          nullptr,
	      "Blindweed still blinds the hero without a scene");
}

// ---------------------------------------------------------------------------
// 2. With a scene: each plant arms the real factory
// ---------------------------------------------------------------------------

void testEmitterTails() {
	TestEnv env;
	const int pos = cell(4, 4);
	env.reveal(pos);

	checkEq(spawnedAfterTick([&] {
		        plants::Blindweed plant;
		        plant.pos = pos;
		        plant.activate(nullptr);
	        }),
	        4, "Blindweed bursts 4 Speck.LIGHT (Blindweed.java:63)");

	checkEq(spawnedAfterTick([&] {
		        plants::Fadeleaf plant;
		        plant.pos = pos;
		        plant.activate(nullptr);
	        }),
	        3, "Fadeleaf starts 3 Speck.LIGHT (Fadeleaf.java:74)");

	checkEq(spawnedAfterTick([&] {
		        plants::Earthroot plant;
		        plant.pos = pos;
		        plant.activate(nullptr);
	        }),
	        8, "Earthroot starts 8 EarthParticles (Earthroot.java:57)");

	checkEq(spawnedAfterTick([&] {
		        plants::Firebloom plant;
		        plant.pos = pos;
		        plant.activate(nullptr);
	        }),
	        5, "Firebloom bursts 5 FlameParticles (Firebloom.java:60)");

	checkEq(spawnedAfterTick([&] {
		        plants::Rotberry plant;
		        plant.pos = pos;
		        plant.wither();
	        }),
	        6, "Rotberry withers with 6 LeafParticles (Rotberry.java:58)");

	checkEq(spawnedAfterTick([&] {
		        plants::Sorrowmoss plant;
		        plant.pos = pos;
		        plant.activate(nullptr);
	        }),
	        3, "Sorrowmoss bursts 3 PoisonParticles (Sorrowmoss.java:58)");

	checkEq(spawnedAfterTick([&] {
		        plants::Sungrass plant;
		        plant.pos = pos;
		        plant.activate(nullptr);
	        }),
	        3, "Sungrass starts 3 ShaftParticles (Sungrass.java:58)");
}

// ---------------------------------------------------------------------------
// 3. Starflower: Flare on the sprite's parent, SpellSprite in the spells group
// ---------------------------------------------------------------------------

void testStarflowerSpriteEffects() {
	TestEnv env;
	const int pos = cell(4, 4);
	env.hero->pos = pos;
	env.hero->subClass = hero_ns::HeroSubClass::WARDEN;
	env.reveal(pos);

	SceneFixture scene;

	const spd::Ref<noosa::Group> parent = spd::makeRef<noosa::Group>();
	const spd::Ref<RecordingCharSprite> sprite =
		spd::makeRef<RecordingCharSprite>();
	sprite->visible = true;
	parent->add(sprite);
	env.hero->sprite = sprite.get();

	plants::Starflower plant;
	plant.pos = pos;
	plant.activate(env.hero.get());

	// Java (Starflower.java:48): new Flare(6, 32).color(0xFFFF00, true)
	// .show(ch.sprite, 2f) -- Flare::show adds itself to sprite.parent.
	checkEq(parent->countLiving(), 2,
	        "the Flare joins the sprite's parent group");
	// Java (Starflower.java:52): SpellSprite.show(ch, SpellSprite.CHARGE).
	checkEq(scene.scene->spells->countLiving(), 1,
	        "the charge SpellSprite joins the spells group");

	env.hero->sprite = nullptr;
}

void testStarflowerWithoutSprite() {
	TestEnv env;
	const int pos = cell(4, 4);
	env.hero->pos = pos;
	env.hero->subClass = hero_ns::HeroSubClass::WARDEN;
	env.reveal(pos);

	SceneFixture scene;

	plants::Starflower plant;
	plant.pos = pos;
	plant.activate(env.hero.get());

	checkEq(scene.scene->spells->countLiving(), 0,
	        "a sprite-less hero shows no charge SpellSprite");
}

// ---------------------------------------------------------------------------
// 4. Sungrass$Health::act sprite status
// ---------------------------------------------------------------------------

void testSungrassHealthStatus() {
	TestEnv env;
	env.hero->pos = cell(4, 4);
	env.hero->HP = 1;

	const spd::Ref<plants::Sungrass::Health> health =
		spd::makeRef<plants::Sungrass::Health>();
	health->attachTo(*env.hero);
	health->boost(env.hero->HT);

	const spd::Ref<RecordingCharSprite> sprite =
		spd::makeRef<RecordingCharSprite>();
	env.hero->sprite = sprite.get();

	// (40 + HT)/150 accumulates per turn; a few turns cross one whole point.
	for (int turn = 0; turn < 6 && sprite->statuses.empty(); ++turn) {
		health->act();
	}

	check(!sprite->statuses.empty(),
	      "Health::act reports the heal on the sprite");
	if (!sprite->statuses.empty()) {
		const RecordingCharSprite::StatusCall& call =
			sprite->statuses.back();
		checkEq(call.color, sprites::CharSprite::POSITIVE,
		        "the heal line is POSITIVE");
		checkEq(call.icon, effects::FloatingText::HEALING,
		        "the heal line carries FloatingText.HEALING");
		check(call.text == "1", "the heal line shows the healed amount");
	}

	env.hero->sprite = nullptr;
}

// ---------------------------------------------------------------------------
// 5. Swiftthistle$TimeBubble::fx
// ---------------------------------------------------------------------------

void testSwiftthistleFreeze() {
	TestEnv env;

	const spd::Ref<Wave70TestMob> mob = spd::makeRef<Wave70TestMob>();
	mob->pos = cell(2, 2);
	mob->paralysed = 0;
	const spd::Ref<RecordingCharSprite> mobSprite =
		spd::makeRef<RecordingCharSprite>();
	static_cast<actors::Char&>(*mob).sprite = mobSprite.get();
	env.level->mobs.add(mob);

	const spd::Ref<plants::Swiftthistle::TimeBubble> bubble =
		spd::makeRef<plants::Swiftthistle::TimeBubble>();
	bubble->attachTo(*env.hero);

	noosa::particles::Emitter::freezeEmitters = false;
	bubble->fx(true);
	check(noosa::particles::Emitter::freezeEmitters,
	      "fx(true) freezes the emitters");
	check(mobSprite->paused, "fx(true) paralyses every mob sprite");

	bubble->fx(false);
	check(!noosa::particles::Emitter::freezeEmitters,
	      "fx(false) unfreezes the emitters");
	check(!mobSprite->paused, "fx(false) releases the mob sprite");

	// A mob that is still paralysed keeps its sprite state.
	mob->paralysed = 3;
	bubble->fx(true);
	bubble->fx(false);
	check(mobSprite->paused, "a paralysed mob stays paralysed");
	mob->paralysed = 0;
	mobSprite->paused = false;

	// Java: if (!(target instanceof Hero)) return; -- nothing is touched.
	const spd::Ref<Wave70TestMob> other = spd::makeRef<Wave70TestMob>();
	const spd::Ref<plants::Swiftthistle::TimeBubble> otherBubble =
		spd::makeRef<plants::Swiftthistle::TimeBubble>();
	otherBubble->attachTo(*other);
	noosa::particles::Emitter::freezeEmitters = false;
	otherBubble->fx(true);
	check(!noosa::particles::Emitter::freezeEmitters,
	      "a non-hero target leaves the emitters alone");

	static_cast<actors::Char&>(*mob).sprite = nullptr;
}

}  // namespace

int main() {
	testNoSceneSkipsEmitter();
	testEmitterTails();
	testStarflowerSpriteEffects();
	testStarflowerWithoutSprite();
	testSungrassHealthStatus();
	testSwiftthistleFreeze();

	if (g_failures == 0) {
		std::printf("test_wave70_plant_vfx: all %d checks passed\n",
		            g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave70_plant_vfx: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
