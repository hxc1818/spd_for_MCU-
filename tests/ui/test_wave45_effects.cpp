// Tests for wave-45 lane D: effects/ visual completions and the refusal that
// stays.
//
// WHAT THIS PINS
//  1. MagicMissile's particle lifecycle: an arriving missile stops emitting,
//     its callback fires once, every poured particle dies on its lifespan and
//     the dead slots are recycled (length does not grow) on the next flight.
//  2. Surprise::hit recycles a dead Surprise out of the target sprite's group
//     and brings it to the front, carrying Java's angle.
//  3. Pushing::act removes the actor, adds one Effect to the sprite group and
//     the Effect slides the sprite for DELAY, then runs the callback and
//     erases itself.
//  4. Swap's two Effects slide the sprites and exchange the two positions when
//     both finish.
//  5. Transmuting::show adds the animation to the sprite's group and update()
//     positions both icons on the target sprite.
//  6. Enchanting::show still refuses loudly (it needs items/Item.cpp's
//     Item::glowing(), owned by another lane) -- pinned in a child process,
//     because the refusal aborts.
//
// No gtest: plain checks, int main returning nonzero on failure, following
// tests/ui/test_wave34b_effects.cpp and tests/dungeon/test_dungeon_fatal.cpp.

#include <cstdio>
#include <cstdlib>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Enchanting.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/MagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Pushing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Surprise.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Swap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Transmuting.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/utils/Callback.h"
#include "game/com/watabou/utils/PointF.h"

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

// The smallest concrete Level, same shape as test_char_sprite's TestLevel.
class TestLevel : public Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.spdtest.Wave45EffectsLevel";
	}
};

}  // namespace levels

namespace actors {

// Char's javaClassName() is pure; everything else has a base body.
class TestChar : public Char {
public:
	const char* javaClassName() const override {
		return "com.spdtest.Wave45EffectsChar";
	}
};

namespace sprites {

class TestSprite : public CharSprite {};

}  // namespace sprites
}  // namespace actors

namespace effects {

// Pushing::act and Swap::act are protected in Actor; expose them.
class TestPushing : public Pushing {
public:
	using Pushing::Pushing;
	using Pushing::act;
};

class TestSwap : public Swap {
public:
	using Swap::Swap;
	using Swap::act;
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace effects = game::effects;
namespace noosa = spd::game::com::watabou::noosa;
namespace utils = spd::game::com::watabou::utils;

using TestSprite = game::actors::sprites::TestSprite;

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

// A callback that only counts calls.
class CountingCallback : public utils::Callback {
public:
	explicit CountingCallback(int& count) : count_(&count) {}
	void call() override { ++(*count_); }

private:
	int* count_;
};

spd::Ref<game::levels::TestLevel> installLevel(int width, int height) {
	spd::Ref<game::levels::TestLevel> level =
	    spd::makeRef<game::levels::TestLevel>();
	level->setSize(width, height);
	game::Dungeon::level = level;
	return level;
}

// A linked sprite inside its owning group: the sprite-path tests' world.
spd::Ref<TestSprite> installSprite(
    const spd::Ref<game::actors::TestChar>& ch,
    const spd::Ref<noosa::Group>& group) {
	spd::Ref<TestSprite> sprite =
	    spd::makeRef<TestSprite>();
	group->add(sprite);
	sprite->link(*ch);
	return sprite;
}

// ------------------------------------------------ 1: MagicMissile lifecycle
void testMagicMissileLifecycle() {
	using effects::MagicMissile;

	noosa::Game::elapsed = 0.05f;
	noosa::Game::timeTotal = 0.0f;

	int calls = 0;
	MagicMissile missile;
	missile.reset(MagicMissile::MAGIC_MISSILE, utils::PointF(0, 0),
	              utils::PointF(10, 0),
	              spd::makeRef<CountingCallback>(calls));
	const int emptyLength = missile.length;
	check(missile.on, "MagicMissile starts emitting");

	missile.update();  // arrives (time = 10/200 = 0.05) and pours particles
	check(calls == 1, "the missile callback fires once on arrival");
	check(!missile.on, "the emitter stops at arrival");
	check(missile.length > emptyLength, "the flight poured particles");
	const int pouredLength = missile.length;

	noosa::Game::elapsed = 1.0f;
	missile.update();  // every particle's lifespan (0.4s) runs out
	check(missile.countLiving() == 0, "every poured particle dies");

	noosa::Game::elapsed = 0.05f;
	missile.reset(MagicMissile::MAGIC_MISSILE, utils::PointF(0, 0),
	              utils::PointF(10, 0), nullptr);
	missile.update();
	check(missile.length == pouredLength,
	      "the next flight recycles the dead particle slots");

	noosa::Game::elapsed = 0.0f;
}

// ------------------------------------------------------- 2: Surprise::hit
void testSurpriseHit() {
	installLevel(5, 5);

	spd::Ref<game::actors::TestChar> ch = spd::makeRef<game::actors::TestChar>();
	ch->pos = 12;
	spd::Ref<noosa::Group> group = spd::makeRef<noosa::Group>();
	spd::Ref<TestSprite> sprite = installSprite(ch, group);

	effects::Surprise::hit(*ch, 45.0f);
	check(group->length == 2, "Surprise::hit adds the exclamation to the group");

	const spd::Ref<noosa::Gizmo> first = group->get(1);
	check(first != nullptr && first->exists, "the Surprise is alive");

	// A second hit creates a second one (Java's recycle only reuses dead).
	effects::Surprise::hit(*ch);
	check(group->length == 3, "a live Surprise is not recycled");

	// Kill the first, then the next hit recycles exactly that slot.
	first->kill();
	effects::Surprise::hit(*ch, 90.0f);
	check(group->length == 3, "a dead Surprise is recycled in place");
	// bringToFront moved the recycled member to the end of the group.
	effects::Surprise* recycled = static_cast<effects::Surprise*>(
	    group->get(group->length - 1).get());
	check(recycled == first.get(),
	      "the recycled Surprise is the killed member");
	checkNear(recycled->angle, 90.0f, "the recycled Surprise carries the angle");
	check(recycled->exists, "the recycled Surprise was revived");

	(void)sprite;
	game::Dungeon::level = nullptr;
}

// ------------------------------------------------------ 3: Pushing::Effect
void testPushingEffect() {
	spd::Ref<game::levels::TestLevel> level = installLevel(5, 5);
	level->heroFOV.assign(25, 1);

	spd::Ref<game::actors::TestChar> ch = spd::makeRef<game::actors::TestChar>();
	ch->pos = 0;
	spd::Ref<noosa::Group> group = spd::makeRef<noosa::Group>();
	spd::Ref<TestSprite> sprite = installSprite(ch, group);

	game::actors::Actor::clear();

	int calls = 0;
	spd::Ref<effects::TestPushing> push =
	    spd::makeRef<effects::TestPushing>(
	        ch, 0, 1, spd::makeRef<CountingCallback>(calls));
	check(effects::Pushing::pushingExistsForChar(*ch) == false,
	      "nothing is scheduled before Actor::add");
	game::actors::Actor::add(push);
	check(effects::Pushing::pushingExistsForChar(*ch),
	      "Actor::add schedules the push");

	const bool again = push->act();
	check(!again, "the only Pushing ends its act()");
	check(group->length == 2, "act() adds one Effect to the sprite group");
	check(!effects::Pushing::pushingExistsForChar(*ch),
	      "act() removes the Pushing from the scheduler");

	noosa::Game::elapsed = 0.05f;
	group->update();
	const spd::Ref<noosa::Visual> sliding =
	    std::static_pointer_cast<noosa::Visual>(group->get(1));
	checkNear(sprite->x, sliding->x, "the Effect drives the sprite x while sliding");
	checkNear(sprite->y, sliding->y, "the Effect drives the sprite y while sliding");
	check(calls == 0, "the callback waits for DELAY");

	noosa::Game::elapsed = 0.2f;
	group->update();
	check(calls == 1, "the Effect runs the callback after DELAY");
	check(group->get(1) == nullptr, "the Effect erases itself");

	noosa::Game::elapsed = 0.0f;
	game::actors::Actor::clear();
	game::Dungeon::level = nullptr;
}

// -------------------------------------------------------- 4: Swap::Effect
void testSwapEffects() {
	installLevel(5, 5);

	spd::Ref<game::actors::TestChar> ch1 =
	    spd::makeRef<game::actors::TestChar>();
	ch1->pos = 0;
	spd::Ref<game::actors::TestChar> ch2 =
	    spd::makeRef<game::actors::TestChar>();
	ch2->pos = 1;

	spd::Ref<noosa::Group> group1 = spd::makeRef<noosa::Group>();
	spd::Ref<noosa::Group> group2 = spd::makeRef<noosa::Group>();
	installSprite(ch1, group1);
	installSprite(ch2, group2);

	game::actors::Actor::clear();

	spd::Ref<effects::TestSwap> swap = spd::makeRef<effects::TestSwap>(ch1, ch2);
	game::actors::Actor::add(swap);
	check(group1->length == 2 && group2->length == 2,
	      "Swap creates one Effect per sprite");
	check(!swap->act(), "Swap::act returns false");

	noosa::Game::elapsed = 0.05f;
	for (int i = 0; i < 10 && ch1->pos == 0; i++) {
		group1->update();
		group2->update();
	}
	check(ch1->pos == 1 && ch2->pos == 0,
	      "the two Effects exchange the positions");

	noosa::Game::elapsed = 0.0f;
	game::actors::Actor::clear();
	game::Dungeon::level = nullptr;
}

// ------------------------------------------------- 5: Transmuting::show
void testTransmutingShow() {
	installLevel(5, 5);

	spd::Ref<game::actors::TestChar> ch = spd::makeRef<game::actors::TestChar>();
	ch->pos = 12;
	spd::Ref<noosa::Group> group = spd::makeRef<noosa::Group>();
	spd::Ref<TestSprite> sprite = installSprite(ch, group);

	spd::Ref<game::items::Gold> oldItem = spd::makeRef<game::items::Gold>();
	spd::Ref<game::items::Gold> newItem = spd::makeRef<game::items::Gold>();

	effects::Transmuting::show(*ch, *oldItem, *newItem);
	check(group->length == 2, "Transmuting::show adds the animation");

	const spd::Ref<noosa::Gizmo> member = group->get(1);
	spd::Ref<effects::Transmuting> transmuting =
	    std::static_pointer_cast<effects::Transmuting>(member);
	check(transmuting->length == 2, "the animation holds the two icons");

	noosa::Game::elapsed = 0.1f;
	transmuting->update();

	const spd::Ref<noosa::Visual> oldIcon =
	    std::static_pointer_cast<noosa::Visual>(transmuting->get(0));
	checkNear(oldIcon->x, sprite->center().x - oldIcon->widthScaled() / 2,
	          "the old icon is centred on the sprite");
	checkNear(oldIcon->y, sprite->y - oldIcon->heightScaled(),
	          "the old icon sits above the sprite");

	const spd::Ref<noosa::Visual> newIcon =
	    std::static_pointer_cast<noosa::Visual>(transmuting->get(1));
	checkNear(newIcon->x, sprite->center().x - newIcon->widthScaled() / 2,
	          "the new icon is centred on the sprite");
	checkNear(newIcon->y, sprite->y - newIcon->heightScaled(),
	          "the new icon sits above the sprite");

	noosa::Game::elapsed = 0.0f;
	game::Dungeon::level = nullptr;
}

// --------------------------------------- 6: the refusal that stays (child)
void caseEnchantingShow() {
	installLevel(5, 5);

	spd::Ref<game::actors::TestChar> ch = spd::makeRef<game::actors::TestChar>();
	spd::Ref<noosa::Group> group = spd::makeRef<noosa::Group>();
	installSprite(ch, group);

	spd::Ref<game::items::Gold> item = spd::makeRef<game::items::Gold>();
	// A visible sprite reaches Enchanting::show's refusal: it needs
	// items/Item.cpp's Item::glowing(), which is still not ported.
	effects::Enchanting::show(*ch, *item);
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

	testMagicMissileLifecycle();
	testSurpriseHit();
	testPushingEffect();
	testSwapEffects();
	testTransmutingShow();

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
	std::printf("wave45 effects: all %d checks passed\n", g_checks);
	return 0;
}
