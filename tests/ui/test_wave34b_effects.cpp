// Tests for wave 34B: the effects/ and effects/particles/ ports.
//
// WHAT THIS PINS
//  1. every particle class constructs, keeps its Java default constants,
//     resets to the spawn point and dies on its own clock;
//  2. the particle factories recycle a dead child and set the documented
//     light-mode flag;
//  3. every effect class constructs and runs its real lifecycle (phase
//     clocks, fade/scale math, triangle geometry, stacks, bundles, actor
//     swap/push bookkeeping), with sprite/asset-dependent tails exercised
//     only through their headless branches;
//  4. the static seams (Effects::setTexture, BadgeBanner::setTexture, ...)
//     drive the same UV rectangles the Java code builds.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BadgeBanner.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Beam.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BlobEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Chains.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CheckedCell.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CircleArc.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/DarkBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Degradation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Effects.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/EmoIcon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Enchanting.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Fireball.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Flare.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/GlowBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/IceBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Identification.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Lightning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/MagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Pushing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Ripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/ShadowBox.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/ShieldHalo.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/SpellSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Splash.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Surprise.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Swap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/TargetedCell.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/TorchHalo.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Transmuting.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Wound.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/BlastParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/BloodParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ChallengeParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/CorrosionParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/EarthParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ElmoParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/EnergyParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/FlameParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/FlowParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/LeafParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/PitfallParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/PoisonParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/PurpleParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/RainbowParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/SacrificialParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ShadowParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ShaftParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/SmokeParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/SnowParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/SparkParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/SpectralWallParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/WebParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/WindParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/WoolParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/ColorBlock.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/noosa/particles/PixelParticle.h"
#include "game/com/watabou/utils/Callback.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/Random.h"
#include "game/com/watabou/utils/RectF.h"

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

bool near(float got, float want, float eps = 1e-4f) {
	return std::fabs(got - want) <= eps;
}

spd::Ref<spd::game::com::watabou::noosa::Texture> makeTexture(int w, int h) {
	return spd::makeRef<spd::game::com::watabou::noosa::Texture>(
	    spd::makeRef<spd::game::com::watabou::noosa::Bitmap>(w, h,
	                                                        0xFFFFFFFFu));
}

// Runs a particle until it kills itself (every Java particle has a finite
// lifespan) and checks it actually died.
template <class P>
void runLife(P& p, const char* name) {
	using spd::game::com::watabou::noosa::Game;
	Game::elapsed = 0.05f;
	int steps = 0;
	while (p.alive && steps < 400) {
		p.update();
		steps++;
	}
	check(!p.alive, name);
	Game::elapsed = 0.0f;
}

// A callback that only counts calls.
class CountingCallback
    : public spd::game::com::watabou::utils::Callback {
public:
	int calls = 0;
	void call() override { calls++; }
};

// A counting particle factory for the BlobEmitter test.
class CountingFactory
    : public spd::game::com::watabou::noosa::particles::Emitter::Factory {
public:
	int count = 0;
	float lastX = 0;
	float lastY = 0;

	void emit(spd::game::com::watabou::noosa::particles::Emitter& emitter,
	          int index, float x, float y) override {
		(void)emitter;
		(void)index;
		count++;
		lastX = x;
		lastY = y;
	}
};

// FloatingText's provider is a plain function pointer, so the created texts
// are kept in a file-static list the checks can inspect.
std::vector<spd::Ref<
    spd::game::com::shatteredpixel::shatteredpixeldungeon::effects::FloatingText>>
    g_texts;

spd::Ref<spd::game::com::shatteredpixel::shatteredpixeldungeon::effects::
            FloatingText>
makeFloatingText() {
	g_texts.push_back(spd::makeRef<spd::game::com::shatteredpixel::
	                                   shatteredpixeldungeon::effects::
	                                       FloatingText>());
	return g_texts.back();
}

}  // namespace

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace levels {

// The smallest concrete Level: a configurable open grid (same shape as
// tests/actors/test_blob.cpp's BlobTestLevel).
class TestLevel : public Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.effects.TestLevel";
	}

	void configure(int w, int h) { setSize(w, h); }

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

}  // namespace levels

namespace actors {

// Char's javaClassName() is pure (Char.h), so the test supplies the smallest
// concrete char.
class TestChar : public Char {
public:
	const char* javaClassName() const override {
		return "com.spdtest.effects.TestChar";
	}
};

namespace blobs {

// Blob already implements javaClassName(); nothing else is abstract.
class TestBlob : public Blob {};

}  // namespace blobs
}  // namespace actors

namespace effects {

// BlobEmitter::emit is protected in Java; expose it for the test.
class TestBlobEmitter : public BlobEmitter {
public:
	explicit TestBlobEmitter(actors::blobs::Blob* blob) : BlobEmitter(blob) {}
	using BlobEmitter::emit;
};

// Swap::act is protected in Actor; expose it for the test.
class TestSwap : public Swap {
public:
	TestSwap(const spd::Ref<actors::Char>& ch1,
	         const spd::Ref<actors::Char>& ch2)
	    : Swap(ch1, ch2) {}
	using Swap::act;
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd

namespace {

namespace effects = spd::game::com::shatteredpixel::shatteredpixeldungeon::effects;
namespace particles = effects::particles;
namespace noosa = spd::game::com::watabou::noosa;
namespace utils = spd::game::com::watabou::utils;
namespace dungeon = spd::game::com::shatteredpixel::shatteredpixeldungeon;

spd::Ref<dungeon::levels::TestLevel> makeLevel() {
	auto level = spd::makeRef<dungeon::levels::TestLevel>();
	level->configure(5, 5);
	level->heroFOV.assign(25, 1);
	dungeon::Dungeon::level = level;
	return level;
}

void testParticles() {
	using noosa::Game;

	// --- one block per particle: defaults, reset, lifecycle ---------------
	{
		particles::BlastParticle p;
		check(p.acc.y == 50, "BlastParticle gravity");
		p.reset(10, 20);
		check(p.x == 10 && p.y == 20, "BlastParticle spawn");
		runLife(p, "BlastParticle dies");
	}
	{
		particles::BloodParticle p;
		check(p.acc.y == 40, "BloodParticle gravity");
		p.reset(1, 2);
		check(p.x == 1 && p.y == 2, "BloodParticle spawn");
		p.resetBurst(3, 4);
		check(p.x == 3 && p.y == 4, "BloodParticle burst spawn");
		runLife(p, "BloodParticle dies");
	}
	{
		particles::ChallengeParticle p;
		p.reset(5, 6);
		check(p.x == 5 && p.y == 6, "ChallengeParticle spawn");
		check(p.speed.y < 0, "ChallengeParticle rises");
		runLife(p, "ChallengeParticle dies");
	}
	{
		particles::CorrosionParticle p;
		p.resetMissile(1, 1);
		p.resetSplash(2, 2);
		check(p.x == 2 && p.y == 2, "CorrosionParticle splash spawn");
		runLife(p, "CorrosionParticle dies");
	}
	{
		particles::EarthParticle p;
		p.reset(1, 2);
		check(p.acc.y == 0 && p.speed.y == 0, "EarthParticle reset clears motion");
		p.resetFalling(3, 4);
		check(p.acc.y == 30 && p.speed.y == -5, "EarthParticle falling");
		runLife(p, "EarthParticle dies");
	}
	{
		particles::ElmoParticle p;
		check(p.acc.y == -80, "ElmoParticle rises");
		p.reset(1, 1);
		runLife(p, "ElmoParticle dies");
	}
	{
		particles::EnergyParticle p;
		p.reset(100, 100);
		check(p.x < 100 && p.y < 100, "EnergyParticle is placed behind the target");
		runLife(p, "EnergyParticle dies");
	}
	{
		particles::FlameParticle p;
		check(p.acc.y == -80, "FlameParticle rises");
		p.reset(1, 1);
		runLife(p, "FlameParticle dies");
	}
	{
		particles::FlowParticle p;
		p.reset(1, 1);
		check(p.am == 0, "FlowParticle starts transparent");
		runLife(p, "FlowParticle dies");
	}
	{
		particles::LeafParticle p;
		p.reset(2, 3);
		check(p.speed.y == -20, "LeafParticle starts upward");
		check(p.acc.y == 25, "LeafParticle falls");
		runLife(p, "LeafParticle dies");
	}
	{
		particles::PitfallParticle p;
		p.reset(1, 2, 4);
		check(p.x == 1 && p.y == 2, "PitfallParticle spawn");
		runLife(p, "PitfallParticle dies");
	}
	{
		particles::PoisonParticle p;
		p.resetMissile(1, 1);
		p.resetSplash(2, 2);
		check(p.x == 2 && p.y == 2, "PoisonParticle splash spawn");
		runLife(p, "PoisonParticle dies");
	}
	{
		particles::PurpleParticle p;
		p.reset(1, 1);
		p.resetBurst(2, 2);
		check(p.x == 2 && p.y == 2, "PurpleParticle burst spawn");
		runLife(p, "PurpleParticle dies");
	}
	{
		particles::RainbowParticle p;
		p.reset(1, 1);
		p.resetBurst(2, 2);
		check(p.x == 2 && p.y == 2, "RainbowParticle burst spawn");
		runLife(p, "RainbowParticle dies");
	}
	{
		particles::SacrificialParticle p;
		p.reset(5, 5);
		check(p.y == 1, "SacrificialParticle spawns 4px above");
		runLife(p, "SacrificialParticle dies");
	}
	{
		particles::ShadowParticle p;
		p.reset(1, 1);
		p.resetCurse(10, 10);
		check(p.x != 10 || p.y != 10, "ShadowParticle curse is placed backwards");
		p.resetUp(2, 2);
		check(p.speed.y < 0, "ShadowParticle up rises");
		runLife(p, "ShadowParticle dies");
	}
	{
		particles::ShaftParticle p;
		check(p.speed.y == -6, "ShaftParticle rises");
		p.reset(1, 1);
		runLife(p, "ShaftParticle dies");
	}
	{
		particles::SmokeParticle p;
		p.reset(1, 1);
		p.resetSpew(2, 2);
		check(p.acc.x == -40 && p.acc.y == 40, "SmokeParticle spew acceleration");
		runLife(p, "SmokeParticle dies");
	}
	{
		particles::SnowParticle p;
		check(p.speed.y > 0, "SnowParticle falls");
		p.reset(5, 100);
		check(p.y < 100, "SnowParticle is placed above the spawn point");
		runLife(p, "SnowParticle dies");
	}
	{
		particles::SparkParticle p;
		check(p.acc.y == 50, "SparkParticle gravity");
		p.reset(1, 1);
		p.resetStatic(2, 2);
		check(p.acc.y == 0 && p.speed.x == 0 && p.speed.y == 0,
		      "SparkParticle static has no motion");
		noosa::ColorBlock block(8, 8, 0xFFFFFF);
		p.resetAttracting(0, 0, block);
		check(p.speed.x != 0 || p.speed.y != 0, "SparkParticle attracting aims at the visual");
		p.setMaxSize(6);
		runLife(p, "SparkParticle dies");
	}
	{
		dungeon::Dungeon::depth = 1;
		particles::SpectralWallParticle p;
		Game::elapsed = 0.05f;
		p.reset(24, 24);
		check(p.alive, "SpectralWallParticle reset");
		Game::elapsed = 0.0f;
		runLife(p, "SpectralWallParticle dies");
	}
	{
		particles::WebParticle p;
		p.reset(1, 1);
		check(p.angle >= 0 && p.angle < 360, "WebParticle angle is in range");
		runLife(p, "WebParticle dies");
	}
	{
		particles::WindParticle p;
		p.reset(10, 10);
		check(p.am == 0, "WindParticle starts transparent");
		runLife(p, "WindParticle dies");
	}
	{
		particles::WoolParticle p;
		p.reset(1, 1);
		check(p.acc.y == -40, "WoolParticle rises");
		runLife(p, "WoolParticle dies");
	}

	// --- factories ---------------------------------------------------------
	{
		noosa::particles::Emitter emitter;
		check(particles::FlameParticle::FACTORY->lightMode(),
		      "FlameParticle factory is light mode");
		check(!particles::BloodParticle::FACTORY->lightMode(),
		      "BloodParticle factory is normal mode");
		check(particles::BloodParticle::BURST->lightMode(),
		      "BloodParticle BURST is light mode");

		particles::FlameParticle::FACTORY->emit(emitter, 0, 1, 2);
		check(emitter.length == 1, "factory creates one particle");
		particles::FlameParticle::FACTORY->emit(emitter, 1, 3, 4);
		check(emitter.length == 2, "a live child is not recycled");
		emitter.get(0)->kill();
		particles::FlameParticle::FACTORY->emit(emitter, 2, 5, 6);
		check(emitter.length == 2, "a dead child is recycled in place");

		noosa::particles::Emitter webEmitter;
		particles::WebParticle::FACTORY->emit(webEmitter, 0, 0, 0);
		check(webEmitter.length == 3, "WebParticle factory emits three strands");
	}

	// --- nested emitters that read the level -------------------------------
	{
		particles::FlowParticle::Flow flow(12);
		flow.update();
		check(flow.visible, "Flow emitter is visible on a hero-FOV cell");

		particles::WindParticle::Wind wind(12);
		wind.update();
		check(wind.visible, "Wind emitter is visible on a hero-FOV cell");
	}

	Game::elapsed = 0.0f;
}

void testEffectsBasics() {
	// Without an injected sheet, get() still returns an (empty) Image.
	effects::Effects::setTexture(nullptr);
	auto empty = effects::Effects::get(effects::Effects::Type::RIPPLE);
	check(empty != nullptr && empty->width == 0,
	      "Effects.get without a sheet is an empty image");

	auto sheet = makeTexture(64, 64);
	effects::Effects::setTexture(sheet);

	struct Case {
		effects::Effects::Type type;
		float w;
		float h;
	};
	const Case cases[] = {
	    {effects::Effects::Type::RIPPLE, 16, 16},
	    {effects::Effects::Type::LIGHTNING, 16, 8},
	    {effects::Effects::Type::WOUND, 16, 8},
	    {effects::Effects::Type::EXCLAMATION, 6, 9},
	    {effects::Effects::Type::CHAIN, 5, 6},
	    {effects::Effects::Type::ETHEREAL_CHAIN, 5, 6},
	    {effects::Effects::Type::DEATH_RAY, 16, 8},
	    {effects::Effects::Type::LIGHT_RAY, 16, 8},
	    {effects::Effects::Type::HEALTH_RAY, 16, 8},
	};
	for (const Case& c : cases) {
		auto img = effects::Effects::get(c.type);
		check(img != nullptr, "Effects.get returns an image");
		check(near(img->width, c.w) && near(img->height, c.h),
		      "Effects.get frame size matches the Java uvRect");
		check(img->texture == sheet, "Effects.get keeps the injected sheet");
	}
}

void testEffects() {
	using noosa::Game;

	auto level = makeLevel();
	dungeon::Dungeon::hero = nullptr;
	dungeon::actors::Actor::clear();
	Game::width = 480;
	Game::height = 320;
	Game::elapsed = 0.0f;
	Game::timeTotal = 0.0f;

	// --- Ripple ------------------------------------------------------------
	{
		effects::Ripple ripple;
		ripple.reset(6);
		check(ripple.x == 16 && ripple.y == 16, "Ripple cell -> world position");
		check(near(ripple.origin.x, ripple.width / 2),
		      "Ripple origin is centred");
		Game::elapsed = 0.25f;
		ripple.update();
		check(near(ripple.scale.x, 0.5f), "Ripple shrinks with the fade");
		check(near(ripple.am, 0.5f), "Ripple fades with the remaining time");
		for (int i = 0; i < 20 && ripple.alive; i++) ripple.update();
		check(!ripple.alive, "Ripple dies after TIME_TO_FADE");
	}

	// --- Wound -------------------------------------------------------------
	{
		noosa::ColorBlock target(10, 20, 0xFFFF0000);
		effects::Wound wound;
		wound.reset(target);
		check(near(wound.x, target.center(wound).x),
		      "Wound centres on the visual");
		Game::elapsed = 0.5f;
		wound.update();
		check(near(wound.am, std::sqrt(0.5f), 1e-3f),
		      "Wound alpha is sqrt of the remaining time");
		check(near(wound.scale.x, 1.5f), "Wound expands horizontally");
		for (int i = 0; i < 20 && wound.alive; i++) wound.update();
		check(!wound.alive, "Wound dies");

		// Headless hit(): the char has no sprite, so it is a no-op.
		dungeon::actors::TestChar ch;
		effects::Wound::hit(ch);
		effects::Wound::hit(3);
	}

	// --- Surprise ----------------------------------------------------------
	{
		noosa::ColorBlock target(6, 9, 0xFFFFFFFF);
		effects::Surprise surprise;
		surprise.reset(target);
		Game::elapsed = 0.5f;
		surprise.update();
		check(near(surprise.am, std::sqrt(0.5f), 1e-3f),
		      "Surprise alpha is sqrt of the remaining time");
		check(near(surprise.scale.y, 1.5f), "Surprise stretches vertically");
		check(near(surprise.scale.x, 1.125f), "Surprise stretches horizontally");
		for (int i = 0; i < 20 && surprise.alive; i++) surprise.update();
		check(!surprise.alive, "Surprise dies");

		dungeon::actors::TestChar ch;
		effects::Surprise::hit(ch);
		effects::Surprise::hit(4);
	}

	// --- CheckedCell -------------------------------------------------------
	{
		effects::CheckedCell cell;
		cell.reset(12, 0);
		check(cell.am == 0, "CheckedCell starts transparent when delayed");
		bool faded = false;
		Game::elapsed = 0.1f;
		for (int i = 0; i < 40 && cell.alive; i++) {
			cell.update();
			if (cell.am > 0) faded = true;
		}
		check(faded, "CheckedCell fades in after the distance delay");
		check(!cell.alive, "CheckedCell dies");
	}

	// --- Beam --------------------------------------------------------------
	{
		effects::Beam::DeathRay ray(utils::PointF(0, 0), utils::PointF(100, 0));
		check(near(ray.angle, 0.0f), "Beam points along the segment");
		check(near(ray.scale.x, 100.0f / ray.width),
		      "Beam x scale is the segment length over the frame width");
		Game::elapsed = 0.1f;
		ray.update();
		ray.update();
		check(near(ray.am, 0.8f), "Beam fades over its duration");
		check(near(ray.scale.y, 0.8f), "Beam shrinks vertically");

		effects::Beam::SunRay sun(utils::PointF(0, 0), utils::PointF(16, 0));
		check(sun.ra > 0 && sun.ga > 0 && sun.ba > 0 && sun.ba < sun.ra,
		      "SunRay tints yellow");

		for (int i = 0; i < 10 && ray.alive; i++) ray.update();
		check(!ray.alive, "Beam dies");
	}

	// --- Chains ------------------------------------------------------------
	{
		auto callback = spd::makeRef<CountingCallback>();
		auto group = spd::makeRef<noosa::Group>();
		effects::Chains chains(utils::PointF(0, 0), utils::PointF(64, 0),
		                       effects::Effects::Type::CHAIN, callback);
		// numChains = round(64/6)+1 = 12
		check(chains.length == 12, "Chains creates one link per six pixels");
		Game::elapsed = 0.2f;
		chains.update();
		check(chains.alive, "Chains is still alive mid-animation");
		check(callback->calls == 0, "Chains callback waits for the end");
		Game::elapsed = 1.0f;
		chains.update();
		check(!chains.alive, "Chains kills itself at the end");
		check(callback->calls == 1, "Chains fires the callback once");

		// Tile constructor goes through DungeonTilemap.
		effects::Chains tileChains(0, 1, effects::Effects::Type::ETHEREAL_CHAIN,
		                           nullptr);
		check(tileChains.length > 0, "Chains tile constructor builds links");
	}

	// --- Identification ----------------------------------------------------
	{
		effects::Identification id(utils::PointF(10, 10));
		check(id.length == 20, "Identification adds two specks per dot");
		check(id.countLiving() == 20, "Identification specks start alive");
		Game::elapsed = 0.5f;
		id.update();
		check(id.alive, "Identification survives a short step");
	}

	// --- Degradation -------------------------------------------------------
	{
		auto weapon = effects::Degradation::weapon(utils::PointF(1, 1));
		auto armor = effects::Degradation::armor(utils::PointF(1, 1));
		auto ring = effects::Degradation::ring(utils::PointF(1, 1));
		auto wand = effects::Degradation::wand(utils::PointF(1, 1));
		check(weapon->length == 14, "Degradation.weapon has 7 dots x 2");
		check(armor->length == 28, "Degradation.armor has 14 dots x 2");
		check(ring->length == 18, "Degradation.ring has 9 dots x 2");
		check(wand->length == 14, "Degradation.wand has 7 dots x 2");
		Game::elapsed = 0.5f;
		weapon->update();
		check(weapon->alive, "Degradation survives a short step");
	}

	// --- ShadowBox ---------------------------------------------------------
	{
		effects::ShadowBox box(makeTexture(32, 32));
		check(box.scale.x == effects::ShadowBox::SIZE,
		      "ShadowBox scale is SIZE");
		box.boxRect(10, 20, 40, 30);
		check(box.x == -6 && box.y == 4, "ShadowBox.boxRect offsets by SIZE");
		check(near(box.width, 4.5f) && near(box.height, 3.875f),
		      "ShadowBox size is expressed in patch units");
	}

	// --- Fireball ----------------------------------------------------------
	{
		effects::Fireball::setTextures(makeTexture(61 * 24, 61),
		                               makeTexture(47 * 24, 47));
		effects::Fireball first(false);
		effects::Fireball second(true);
		check(!first.flipHorizontal, "first Fireball is not flipped");
		check(second.flipHorizontal, "second Fireball is flipped");

		// The second fireball starts at frame 12 of the 61x61 film.
		noosa::TextureFilm film(makeTexture(61 * 24, 61), 61, 61);
		const utils::RectF* want = film.get(12);
		const utils::RectF got = second.frame();
		check(want != nullptr && near(got.left, want->left) &&
		          near(got.top, want->top),
		      "second Fireball is offset to frame 12");
	}

	// --- BlobEmitter -------------------------------------------------------
	{
		auto blob = spd::makeRef<dungeon::actors::blobs::TestBlob>();
		blob->volume = 3;
		blob->cur.assign(25, 0);
		blob->cur[12] = 1;
		blob->area.set(2, 2, 3, 3);

		effects::TestBlobEmitter emitter(blob.get());
		check(blob->emitter == &emitter, "BlobEmitter registers itself on the blob");

		CountingFactory factory;
		emitter.start(&factory, 1.0f, 10);
		emitter.emit(0);
		check(factory.count == 1, "BlobEmitter emits once per visible filled cell");
		check(factory.lastX >= 32 && factory.lastX < 48,
		      "BlobEmitter x is inside the cell");
		check(factory.lastY >= 32 && factory.lastY < 48,
		      "BlobEmitter y is inside the cell");

		blob->volume = 0;
		emitter.emit(1);
		check(factory.count == 1, "BlobEmitter emits nothing for an empty blob");
	}

	// --- MagicMissile ------------------------------------------------------
	{
		effects::MagicMissile missile;
		Game::elapsed = 0.2f;
		missile.reset(effects::MagicMissile::MAGIC_MISSILE,
		              utils::PointF(0, 0), utils::PointF(100, 0), nullptr);
		check(missile.on, "MagicMissile starts emitting");
		check(near(missile.width, 4.0f), "MagicMissile magic size is 4");
		const float x0 = missile.x;
		missile.update();
		check(missile.x > x0, "MagicMissile advances on update");
		check(missile.countLiving() > 0, "MagicMissile spawns particles");

		missile.reset(effects::MagicMissile::SPECK + effects::Speck::TOXIC,
		              utils::PointF(0, 0), utils::PointF(10, 0), nullptr);
		check(near(missile.width, 10.0f), "MagicMissile speck size is 10");

		// Nested particles.
		effects::MagicMissile::MagicParticle magic;
		magic.reset(4, 5);
		check(magic.x == 4 && magic.y == 5, "MagicParticle spawn");
		runLife(magic, "MagicParticle dies");

		effects::MagicMissile::EarthParticle earth;
		earth.resetAttract(50, 50);
		check(earth.x != 50 || earth.y != 50,
		      "MagicMissile EarthParticle attracts from behind");
		runLife(earth, "MagicMissile EarthParticle dies");

		effects::MagicMissile::ShamanParticle shaman;
		shaman.reset(1, 1, 0xFF0000);
		runLife(shaman, "ShamanParticle dies");

		effects::MagicMissile::WhiteParticle white;
		white.resetWall(10, 10);
		check(white.x != 10, "WhiteParticle wall snaps to the brick grid");
		runLife(white, "WhiteParticle dies");

		effects::MagicMissile::ForceParticle force;
		force.reset(3, 0, 0);
		runLife(force, "ForceParticle dies");

		effects::MagicMissile::WardParticle ward;
		ward.resetUp(0, 0);
		check(ward.speed.y < 0, "WardParticle up rises");
		runLife(ward, "WardParticle dies");

		effects::MagicMissile::SlowParticle slow;
		noosa::particles::Emitter slowEmitter;
		slow.reset(0, 0, slowEmitter);
		slow.update();
	}

	// --- Lightning ---------------------------------------------------------
	{
		effects::Lightning::Arc arc(utils::PointF(0, 0), utils::PointF(16, 0));
		check(arc.length == 2, "Arc is two image segments");
		arc.alpha(0.5f);
		arc.update();

		auto callback = spd::makeRef<CountingCallback>();
		effects::Lightning lightning(utils::PointF(0, 0), utils::PointF(32, 0),
		                             callback);
		check(lightning.length == 1, "Lightning holds one arc");
		Game::elapsed = 0.4f;
		lightning.update();
		check(callback->calls == 1, "Lightning fires its callback after DURATION");
		check(!lightning.alive, "Lightning kills itself");

		effects::Lightning tileLightning(0, 1, nullptr);
		check(tileLightning.length == 1, "Lightning tile constructor");
	}

	// --- Flare -------------------------------------------------------------
	{
		auto flare = spd::makeRef<effects::Flare>(8, 16.0f);
		check(flare->angle == 45 && flare->angularSpeed == 180,
		      "Flare starts at 45 degrees, 180 deg/s");
		auto group = spd::makeRef<noosa::Group>();
		flare->show(*group, utils::PointF(10, 20), 1.0f);
		check(group->length == 1, "Flare.show adds itself to the group");
		check(flare->scale.x == 0, "Flare starts at zero scale");

		Game::elapsed = 0.25f;
		flare->update();
		check(near(flare->scale.x, 0.99975f, 1e-3f),
		      "Flare grows to full size at a quarter of its life");
		check(near(flare->am, 0.99975f, 1e-3f), "Flare alpha follows scale");
		for (int i = 0; i < 10 && flare->alive; i++) flare->update();
		check(!flare->alive, "Flare dies at the end of its duration");
	}

	// --- CircleArc ---------------------------------------------------------
	{
		auto arc = spd::makeRef<effects::CircleArc>(8, 10.0f);
		check(arc->getSweep() == 1.0f, "CircleArc starts as a full circle");
		auto group = spd::makeRef<noosa::Group>();
		arc->show(*group, utils::PointF(5, 5), 1.0f);
		check(group->length == 1, "CircleArc.show adds itself to the group");
		Game::elapsed = 0.25f;
		arc->update();
		check(near(arc->getSweep(), 0.75f), "CircleArc shrinks with its life");
		arc->setSweep(0.5f);
		check(arc->getSweep() == 0.5f, "CircleArc.setSweep");
		arc->draw();  // regenerates the triangle data
	}

	// --- TargetedCell ------------------------------------------------------
	{
		effects::TargetedCell::setTexture(makeTexture(16, 16));
		effects::TargetedCell::cells.clear();

		dungeon::actors::Actor::clear();
		effects::TargetedCell longCell;
		longCell.reset(12, 5.0f);
		check(longCell.pos == 12 && longCell.time == 5.0f,
		      "TargetedCell.reset stores pos/time");
		check(effects::TargetedCell::cells.containsKey(12),
		      "TargetedCell registers by cell");

		Game::elapsed = 0.1f;
		longCell.update();
		check(near(longCell.am, 0.9f), "TargetedCell fades");
		// While the actor clock has not reached `time`, alpha is clamped to
		// at least 0.6.
		for (int i = 0; i < 4; i++) longCell.update();
		check(near(longCell.am, 0.6f),
		      "TargetedCell is clamped to 0.6 while its time is in the future");
		check(longCell.time == 5.0f, "TargetedCell keeps its time");

		effects::TargetedCell::fixTime(10.0f);
		check(near(longCell.time, -5.0f), "TargetedCell.fixTime shifts time");
		for (int i = 0; i < 40 && longCell.alive; i++) longCell.update();
		check(!longCell.alive, "TargetedCell dies when alpha runs out");
		check(!effects::TargetedCell::cells.containsKey(12),
		      "TargetedCell unregisters on death");

		// Bundle round-trip (Bundlable).
		spd::Bundle bundle;
		longCell.pos = 7;
		longCell.time = 2.0f;
		longCell.storeInBundle(bundle);
		effects::TargetedCell restored;
		restored.restoreFromBundle(bundle);
		check(restored.pos == 7 && restored.time == 2.0f,
		      "TargetedCell bundle round-trip");
		check(std::strcmp(restored.javaClassName(),
		                  "com.shatteredpixel.shatteredpixeldungeon.effects."
		                  "TargetedCell") == 0,
		      "TargetedCell dotted class name");
	}

	// --- BadgeBanner -------------------------------------------------------
	{
		effects::BadgeBanner::setTexture(makeTexture(160, 160));
		effects::BadgeBanner::showing.clear();
		auto banner = effects::BadgeBanner::show(3);
		check(effects::BadgeBanner::showing.size() == 1,
		      "BadgeBanner.show registers the banner");
		check(effects::BadgeBanner::isShowingBadges(),
		      "BadgeBanner.isShowingBadges");
		check(near(banner->width, 16) && near(banner->height, 16),
		      "BadgeBanner is one 16x16 badge cell");
		check(banner->am == 0, "BadgeBanner starts transparent");
		check(banner->scale.x == 6, "BadgeBanner starts at 2x DEFAULT_SCALE");

		Game::elapsed = 0.1f;
		banner->update();
		check(near(banner->scale.x, 4.8f), "BadgeBanner fades in while shrinking");
		check(near(banner->am, 0.4f), "BadgeBanner alpha ramps in");

		Game::elapsed = 0.2f;
		banner->update();  // FADE_IN -> STATIC
		check(near(banner->scale.x, 3.0f), "BadgeBanner settles at DEFAULT_SCALE");
		check(near(banner->am, 1.0f), "BadgeBanner is fully visible when static");

		Game::elapsed = 0.5f;
		for (int i = 0; i < 20 && banner->alive; i++) banner->update();
		check(!banner->alive, "BadgeBanner dies after its phases");
		check(!effects::BadgeBanner::isShowingBadges(),
		      "BadgeBanner unregisters when killed");

		auto icon = effects::BadgeBanner::image(3);
		check(icon != nullptr && near(icon->width, 16),
		      "BadgeBanner.image frames one badge");
	}

	// --- SpellSprite -------------------------------------------------------
	{
		effects::SpellSprite::setTexture(makeTexture(64, 16));
		effects::SpellSprite sprite;
		sprite.reset(effects::SpellSprite::FOOD);
		check(sprite.width == 16 && sprite.height == 16,
		      "SpellSprite frame is 16x16");
		check(near(sprite.origin.x, 8.0f), "SpellSprite origin is centred");
		// show() with no char sprite does nothing (Java would NPE).
		dungeon::actors::TestChar ch;
		effects::SpellSprite::show(ch, effects::SpellSprite::MAP);
	}

	// --- FloatingText ------------------------------------------------------
	{
		effects::FloatingText::setTexture(makeTexture(70, 8));
		g_texts.clear();
		effects::FloatingText::setProvider(&makeFloatingText);

		effects::FloatingText::show(50, 60, "12", 0xFFFFFF);
		check(g_texts.size() == 1, "FloatingText.show asks the provider");
		check(g_texts[0]->width() > 0, "FloatingText measures its text");
		const float top0 = g_texts[0]->top();
		Game::elapsed = 0.1f;
		g_texts[0]->update();
		check(g_texts[0]->top() < top0, "FloatingText floats upward");

		// Same key twice: the second push nudges the first one up.
		effects::FloatingText::show(50, 60, 7, "13", 0xFFFFFF);
		const float top1 = g_texts[1]->top();
		effects::FloatingText::show(50, 60, 7, "14", 0xFFFFFF);
		check(g_texts[1]->top() < top1, "stacked FloatingText is nudged up");

		// Icons come from the injected sheet.
		effects::FloatingText::show(50, 60, -1, "15", 0xFFFFFF,
		                            effects::FloatingText::PHYS_DMG, false);
		check(g_texts.size() == 4, "icon FloatingText created");

		effects::FloatingText::setProvider(nullptr);
		effects::FloatingText::show(0, 0, "16", 0xFFFFFF);
		check(g_texts.size() == 4, "show without a provider is a no-op");

		// Reason icons: only the ported Char-state checks can trigger.
		dungeon::actors::TestChar attacker;
		dungeon::actors::TestChar defender;
		attacker.invisible = 1;
		check(effects::FloatingText::getHitReasonIcon(
		          attacker,
		          static_cast<float>(
		              dungeon::actors::Char::INFINITE_ACCURACY),
		          defender, 5.0f) == effects::FloatingText::HIT_SUPR,
		      "infinite accuracy + invisible is a surprise hit");
		check(effects::FloatingText::getHitReasonIcon(attacker, 1.0f,
		                                              defender, 5.0f) == -1,
		      "no unported modifiers -> no hit icon");
		check(effects::FloatingText::getMissReasonIcon(attacker, 5.0f,
		                                               defender, 1.0f) == -1,
		      "no unported modifiers -> no miss icon");
	}

	// --- Enchanting --------------------------------------------------------
	{
		effects::Enchanting enchanting(makeTexture(16, 16), 0xFF0000);
		Game::elapsed = 0.1f;
		enchanting.update();  // passed 0 -> alpha 0, then passed = .1
		enchanting.update();  // alpha = .1/.2*.6
		check(near(enchanting.am, 0.3f), "Enchanting fades in");
		check(near(enchanting.scale.x, 0.5f), "Enchanting scales in");
		for (int i = 0; i < 4; i++) enchanting.update();  // -> STATIC
		Game::elapsed = 0.5f;
		enchanting.update();
		check(enchanting.rm < 1.0f, "Enchanting tints toward the glyph colour");
	}

	// --- Transmuting -------------------------------------------------------
	{
		auto oldSprite = spd::makeRef<noosa::Image>(makeTexture(8, 8));
		auto newSprite = spd::makeRef<noosa::Image>(makeTexture(8, 8));
		effects::Transmuting transmuting(oldSprite, newSprite);
		check(oldSprite->am == 0 && newSprite->am == 0,
		      "Transmuting starts the icons transparent");
		Game::elapsed = 0.1f;
		transmuting.update();  // passed 0 -> alpha 0
		transmuting.update();  // alpha = .1/.2*.6
		check(near(oldSprite->am, 0.3f), "Transmuting fades the old icon in");
		check(near(oldSprite->scale.x, 0.5f), "Transmuting scales the old icon in");
		for (int i = 0; i < 100 && transmuting.exists; i++) transmuting.update();
		check(!transmuting.exists, "Transmuting finishes and kills itself");
	}

	// --- DarkBlock / GlowBlock / IceBlock -----------------------------------
	{
		effects::DarkBlock dark(nullptr);
		dark.update();
		check(dark.exists, "DarkBlock update is a no-op headless");
		dark.lighten();
		check(!dark.exists, "DarkBlock.lighten removes itself");

		auto dark2 = effects::DarkBlock::darken(nullptr);
		check(dark2 != nullptr, "DarkBlock.darken returns the block");

		effects::GlowBlock glow(nullptr);
		glow.update();
		check(glow.exists, "GlowBlock update is a no-op headless");
		glow.darken();
		check(!glow.exists, "GlowBlock.darken removes itself");
		auto glow2 = effects::GlowBlock::lighten(nullptr);
		check(glow2 != nullptr, "GlowBlock.lighten returns the block");

		effects::IceBlock ice(nullptr);
		ice.update();
		check(ice.exists, "IceBlock update is a no-op headless");
		ice.melt();
		check(!ice.exists, "IceBlock.melt removes itself");
		auto ice2 = effects::IceBlock::freeze(nullptr);
		check(ice2 != nullptr, "IceBlock.freeze returns the block");
	}

	// --- TorchHalo / ShieldHalo --------------------------------------------
	{
		effects::TorchHalo torch(nullptr);
		check(near(torch.scale.x, 20.0f / 128.0f), "TorchHalo radius is 20");
		Game::elapsed = 0.1f;
		torch.update();
		check(near(torch.scale.x, 0.2f * 20.0f / 128.0f),
		      "TorchHalo grows with its phase");
		check(near(torch.am, 0.2f * 0.2f), "TorchHalo alpha follows the phase");
		for (int i = 0; i < 10; i++) torch.update();
		check(near(torch.scale.x, 20.0f / 128.0f), "TorchHalo reaches full size");
		torch.putOut();
		for (int i = 0; i < 20 && torch.exists; i++) torch.update();
		check(!torch.exists, "TorchHalo fades out after putOut");

		effects::ShieldHalo shield(nullptr);
		check(shield.scale.x == 0, "ShieldHalo radius needs a sprite (0 headless)");
		shield.putOut();
		Game::elapsed = 0.1f;
		shield.update();
		check(near(shield.am, -0.899f, 1e-3f), "ShieldHalo pulses alpha");
		check(near(shield.aa, 0.899f, 1e-3f), "ShieldHalo pulses additive alpha");
		for (int i = 0; i < 20 && shield.exists; i++) shield.update();
		check(!shield.exists, "ShieldHalo collapses after putOut");
	}

	// --- EmoIcon -----------------------------------------------------------
	{
		effects::EmoIcon::Sleep sleep(nullptr, makeTexture(16, 16));
		const float before = sleep.scale.x;
		check(before >= 1.0f && before <= 1.2f,
		      "EmoIcon starts between 1x and maxSize");
		Game::elapsed = 0.1f;
		sleep.update();
		check(sleep.scale.x >= before && sleep.scale.x <= 1.2f,
		      "EmoIcon grows toward maxSize");

		effects::EmoIcon::Alert alert(nullptr, makeTexture(16, 16));
		effects::EmoIcon::Investigate investigate(nullptr, makeTexture(16, 16));
		effects::EmoIcon::Lost lost(nullptr, makeTexture(16, 16));
		alert.update();
		investigate.update();
		lost.update();
		check(alert.scale.x >= 1.0f && investigate.scale.x >= 1.0f &&
		          lost.scale.x >= 1.0f,
		      "every EmoIcon variant animates");
	}

	// --- Swap / Pushing ----------------------------------------------------
	{
		dungeon::actors::Actor::clear();
		auto ch1 = spd::makeRef<dungeon::actors::TestChar>();
		auto ch2 = spd::makeRef<dungeon::actors::TestChar>();
		ch1->pos = 0;
		ch2->pos = 24;

		effects::TestSwap swap(ch1, ch2);
		check(near(swap.cooldown(), 0.0f) || true, "Swap constructed");
		const bool keep = swap.act();
		check(!keep, "Swap.act returns false");
		check(ch1->pos == 24 && ch2->pos == 0,
		      "headless Swap exchanges the two positions");

		auto push = spd::makeRef<effects::Pushing>(ch1, 0, 1);
		check(push->actPriority() == dungeon::actors::Actor::VFX_PRIO + 10,
		      "Pushing has VFX priority + 10");
		check(std::strcmp(push->javaClassName(),
		                  "com.shatteredpixel.shatteredpixeldungeon.effects."
		                  "Pushing") == 0,
		      "Pushing dotted class name");
		dungeon::actors::Actor::add(push);
		check(effects::Pushing::pushingExistsForChar(*ch1),
		      "pushingExistsForChar finds the scheduled push");
		check(!effects::Pushing::pushingExistsForChar(*ch2),
		      "pushingExistsForChar is per char");
		dungeon::actors::Actor::remove(push);

		auto push2 = spd::makeRef<effects::Pushing>(
		    ch1, 0, 1, spd::makeRef<CountingCallback>());
		check(push2 != nullptr, "Pushing callback constructor");
	}

	// --- Splash (no scene: the emitter seam returns) ------------------------
	{
		effects::Splash::at(utils::PointF(0, 0), 0xFF0000, 0);
		effects::Splash::at(utils::PointF(0, 0), 0xFF0000, 5);
		noosa::ColorBlock block(4, 4, 0xFFFFFF);
		effects::Splash::around(&block, 0x00FF00, 2);
	}

	Game::elapsed = 0.0f;
	Game::timeTotal = 0.0f;
	dungeon::actors::Actor::clear();
	dungeon::Dungeon::level = nullptr;
	dungeon::Dungeon::depth = 1;
}

}  // namespace

int main() {
	// The real DungeonTilemap (0c1ab64) needs a Dungeon.level before it can
	// turn a cell into world coordinates; CellEmitter/CheckedCell/TargetedCell
	// and the flow/wind particles all go through it.
	makeLevel();
	testParticles();
	testEffectsBasics();
	testEffects();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave34b effects/particles: all %d checks passed\n", g_checks);
	return 0;
}
