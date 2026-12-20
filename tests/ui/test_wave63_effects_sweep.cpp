// Tests for Wave 63 lane C: the effects/noosa refusal sweep.
//
// WHAT THIS PINS
//  1. effects::ShadowBox has Java's no-arg constructor again: it resolves
//     Assets.Interfaces.SHADOW through the texture cache (null headless) and
//     boxRect()/size() keep the patch-unit geometry of the explicit seam.
//  2. effects::Pushing pans Camera.main to the hero's sprite by recovering
//     the owning Ref from the sprite's parent group (the
//     DangerIndicator::onClick pattern); a non-hero char does not pan.
//  3. noosa::Halo's glow texture is filtered LINEAR, like Java's
//     TextureCache.create().
//  4. effects::IceBlock::melt runs the ported Splash (headless: no emitter, so
//     Splash::at returns) and still plays SHATTER.
//  5. The refusal that stays: effects::Enchanting::show still refuses loudly
//     when a visible sprite in a scene has no items sheet
//     (Assets.Sprites.ITEMS / ItemSpriteSheet::initFromAssets), pinned in a
//     child process because the refusal aborts.
//
// No gtest: plain checks, int main returning nonzero on failure, following
// tests/ui/test_wave45_effects.cpp and tests/dungeon/test_dungeon_fatal.cpp.

#include <cstdio>
#include <cstdlib>
#include <string>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Enchanting.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/IceBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Pushing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/ShadowBox.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/Halo.h"
#include "game/com/watabou/noosa/Texture.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace levels {

// The smallest concrete Level, same shape as test_wave45_effects's TestLevel.
class TestLevel : public Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.spdtest.Wave63SweepLevel";
	}
};

}  // namespace levels

namespace actors {

// Char's javaClassName() is pure; everything else has a base body.
class TestChar : public Char {
public:
	const char* javaClassName() const override {
		return "com.spdtest.Wave63SweepChar";
	}
};

namespace sprites {

class TestSprite : public CharSprite {};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace noosa = spd::game::com::watabou::noosa;

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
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

spd::Ref<game::levels::TestLevel> installLevel(int width, int height) {
	spd::Ref<game::levels::TestLevel> level =
	    spd::makeRef<game::levels::TestLevel>();
	level->setSize(width, height);
	game::Dungeon::level = level;
	return level;
}

// Dungeon::hero as a Char for CharSprite::link's health-indicator branch;
// without a provider heroChar() refuses loudly.
game::actors::Char* heroAsChar() {
	return game::Dungeon::hero.get();
}

// A linked sprite inside its owning group: the sprite-path tests' world.
spd::Ref<game::actors::sprites::TestSprite> installSprite(
    game::actors::Char& ch, const spd::Ref<noosa::Group>& group) {
	spd::Ref<game::actors::sprites::TestSprite> sprite =
	    spd::makeRef<game::actors::sprites::TestSprite>();
	group->add(sprite);
	sprite->link(ch);
	return sprite;
}

// ------------------------------------ 1: ShadowBox's Java no-arg constructor
void testShadowBoxDefaultCtor() {
	game::effects::ShadowBox box;
	check(box.texture() == nullptr,
	      "ShadowBox resolves the asset through Texture::get (null headless)");
	checkNear(box.scale.x, game::effects::ShadowBox::SIZE,
	          "ShadowBox scale is SIZE");

	box.boxRect(10, 20, 32, 48);
	checkNear(box.x, 10.0f - game::effects::ShadowBox::SIZE,
	          "boxRect offsets x by SIZE");
	checkNear(box.y, 20.0f - game::effects::ShadowBox::SIZE,
	          "boxRect offsets y by SIZE");
	// size() divides by SIZE: (32+2*16)/16 = 4, (48+2*16)/16 = 5.
	checkNear(box.width, 4.0f, "boxRect width is in patch units");
	checkNear(box.height, 5.0f, "boxRect height is in patch units");
}

// ----------------------------------------------- 2: Pushing pans the camera
void testPushingPansCamera() {
	installLevel(5, 5);

	spd::Ref<noosa::Camera> camera =
	    spd::makeRef<noosa::Camera>(0, 0, 480, 320, 1.0f);
	noosa::Camera::main = camera;

	spd::Ref<game::actors::hero::Hero> hero =
	    spd::makeRef<game::actors::hero::Hero>();
	hero->pos = 0;
	game::Dungeon::hero = hero;
	game::Dungeon::setHeroCharProvider(&heroAsChar);

	spd::Ref<noosa::Group> group = spd::makeRef<noosa::Group>();
	spd::Ref<game::actors::sprites::TestSprite> sprite =
	    installSprite(*hero, group);
	check(hero->sprite == sprite.get(), "the hero sprite is linked");

	spd::Ref<game::actors::Char> heroChar = hero;
	spd::Ref<game::effects::Pushing> pushing =
	    spd::makeRef<game::effects::Pushing>(heroChar, 0, 1);
	check(camera->followTarget() == sprite.get(),
	      "Pushing pans Camera.main to the hero sprite");

	// snapTo is Java's followTarget = null.
	camera->snapTo(0, 0);
	check(camera->followTarget() == nullptr, "snapTo clears the follow target");

	spd::Ref<game::actors::TestChar> other =
	    spd::makeRef<game::actors::TestChar>();
	other->pos = 1;
	installSprite(*other, group);
	spd::Ref<game::actors::Char> otherChar = other;
	spd::Ref<game::effects::Pushing> notHero =
	    spd::makeRef<game::effects::Pushing>(otherChar, 0, 1);
	check(camera->followTarget() == nullptr,
	      "Pushing does not pan for a non-hero char");

	noosa::Camera::main = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	game::Dungeon::level = nullptr;
}

// ----------------------------- 3: Halo's glow texture filters like Java
void testHaloLinearFilter() {
	noosa::Halo halo;
	check(halo.texture != nullptr, "Halo builds its glow texture");
	check(halo.texture->filter() == noosa::Texture::Filter::LINEAR,
	      "Halo filters LINEAR like Java's TextureCache.create()");
	checkNear(halo.width, 257.0f, "Halo is 2*RADIUS+1 wide");
	halo.radius(64.0f);
	checkNear(halo.scale.x, 0.5f, "radius scales by RADIUS");
}

// ---------------------------- 4: IceBlock::melt runs Splash and the sample
void testIceBlockMelt() {
	installLevel(5, 5);

	spd::Ref<game::actors::TestChar> ch =
	    spd::makeRef<game::actors::TestChar>();
	ch->pos = 0;
	spd::Ref<noosa::Group> group = spd::makeRef<noosa::Group>();
	spd::Ref<game::actors::sprites::TestSprite> sprite =
	    installSprite(*ch, group);

	game::effects::IceBlock ice(sprite.get());
	const int before = hal_stub_sample_count();
	ice.melt();  // Splash::at has no emitter here; the sound still plays
	check(!ice.exists, "IceBlock::melt removes the block");
	check(hal_stub_sample_count() == before + 1,
	      "IceBlock::melt plays SHATTER after the Splash call");

	game::Dungeon::level = nullptr;
}

// --------------------------------------- 5: the refusal that stays (child)
void caseEnchantingShow() {
	installLevel(5, 5);

	spd::Ref<game::actors::TestChar> ch =
	    spd::makeRef<game::actors::TestChar>();
	spd::Ref<noosa::Group> group = spd::makeRef<noosa::Group>();
	installSprite(*ch, group);

	spd::Ref<game::items::Gold> item = spd::makeRef<game::items::Gold>();
	// STAYS: a visible sprite in a scene reaches Enchanting::show's loud
	// refusal because Assets.Sprites.ITEMS / ItemSpriteSheet is not
	// initialized in this headless binary.
	game::effects::Enchanting::show(*ch, *item);
}

// -- re-exec plumbing (tests/dungeon/test_dungeon_fatal.cpp) -----------------

struct Case {
	const char* name;
	void (*fn)();
};

const Case kCases[] = {
	{"enchanting-show", caseEnchantingShow},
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
	for (const Case& c : kCases) {
		if (std::string(c.name) == name) {
			std::fprintf(stderr, "fatal-case %s: entering\n", name);
			c.fn();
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
	for (const Case& c : kCases) {
		std::string cmd = "\"" + exe + "\" " + c.name;
		int rc = std::system(cmd.c_str());
		bool died = rc != 0 && rc != kSurvived && rc != kBadCase;
		std::printf("  %-20s -> child exit %d (%s)\n", c.name, rc,
		            died ? "aborted as expected" : "DID NOT ABORT");
		if (!died) ++failures;
	}
	return failures == 0 ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
	if (argc > 1) {
		return runChild(argv[1]);
	}

	hal_stub_reset_display();
	hal_stub_reset_input();

	testShadowBoxDefaultCtor();
	testPushingPansCamera();
	testHaloLinearFilter();
	testIceBlockMelt();

	const std::string exe = selfExePath();
	if (exe.empty()) {
		std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
		++g_failures;
	} else if (runParent(exe) != 0) {
		++g_failures;
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave63 effects sweep: all %d checks passed\n", g_checks);
	return 0;
}
