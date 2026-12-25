// Tests for the elemental buff batch: Blindness, Burning and Frost.
//
// WHAT THIS PINS
//   1. Identity/registry: the three dotted names resolve through spd::newInstance
//      and round-trip through javaClassName().
//   2. Blindness: attach, BuffIndicator.BLINDNESS, the remaining-time fade and
//      the Actor bundle keys.
//   3. Burning: attach removes Chill, reignite/extend drive `left`, act()
//      damages by the pre-rolled 1..3+depth/4 hit, water washes it away, a
//      flammable cell seeds a Fire blob (volume 4), the DOT seam feeds
//      Char::incomingDOT() and the four save keys round-trip.
//   4. Frost: attach increments Char.paralysed and removes Chill, Chill cannot
//      attach while frozen (the immunity), detach releases the count, on water
//      it re-applies Chill at half duration, and tintIcon hardlights the icon.
//
// FATAL PATHS (documented, run as subprocesses -- throwJavaException aborts):
//   * Blindness::detach without a hero: Dungeon.observe() needs Hero.
//   * Burning burning a hero's scroll: Item::detachAll, GLog, collect/drop and
//     Heap.burnFX are unported.
//   * Frost freezing a hero's potion: the same item tail plus
//     Potion::shatter.
// Burning::fx and Frost::fx are wired to CharSprite now and tested directly in
// testElementalFx().
//
// The parent accepts a child only when it died with a code that is none of
// 0, -1 (system() failure), kSurvived or kBadCase. Never `rc > 0`: on Windows
// an abort can surface as a negative NTSTATUS such as 0xc0000409.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>

#include "BuffTestFixture.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Chill.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Frost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/Scroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#endif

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

void checkInt(int32_t got, int32_t want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got,
		             want);
		++g_failures;
	}
}

int32_t bits(float f) {
	int32_t b;
	std::memcpy(&b, &f, sizeof(b));
	return b;
}

void checkBits(float got, float want, const char* what) {
	++g_checks;
	if (bits(got) != bits(want)) {
		std::fprintf(stderr, "FAIL: %s (got %#010x, want %#010x)\n", what,
		             static_cast<unsigned>(bits(got)),
		             static_cast<unsigned>(bits(want)));
		++g_failures;
	}
}

}  // namespace

namespace {

namespace actors = spd::game::com::shatteredpixel::shatteredpixeldungeon::
	actors;
namespace buffs = spd::game::com::shatteredpixel::shatteredpixeldungeon::
	actors::buffs;
namespace levels = spd::game::com::shatteredpixel::shatteredpixeldungeon::
	levels;
namespace items = spd::game::com::shatteredpixel::shatteredpixeldungeon::
	items;
namespace ui = spd::game::com::shatteredpixel::shatteredpixeldungeon::ui;

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;

constexpr const char* kBlindnessName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
constexpr const char* kBurningName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
constexpr const char* kFrostName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Frost";
constexpr const char* kChillName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Chill";
constexpr const char* kFireName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";

void resetWorld() {
	actors::Actor::clear();
	Dungeon::level = nullptr;
	Dungeon::hero = nullptr;
	Dungeon::depth = 0;
}

std::shared_ptr<actors::BuffTestChar> newChar() {
	const auto ch = std::make_shared<actors::BuffTestChar>();
	ch->HP = 100;
	ch->HT = 100;
	ch->pos = 0;
	return ch;
}

std::shared_ptr<levels::BuffTestLevel> makeLevel() {
	const auto level = spd::makeRef<levels::BuffTestLevel>();
	level->setSize(5, 5);
	return level;
}

// -- normal paths ------------------------------------------------------------

void testRegistry() {
	resetWorld();
	const char* const names[] = {kBlindnessName, kBurningName, kFrostName};
	for (const char* name : names) {
		spd::Bundlable* const b = spd::newInstance(name);
		check(b != nullptr, "registry constructs the elemental buff");
		if (b != nullptr) {
			check(std::strcmp(b->javaClassName(), name) == 0,
			      "registry class name round-trips");
			delete b;
		}
	}
}

void testBlindness() {
	resetWorld();
	const auto ch = newChar();
	const auto b = std::make_shared<buffs::Blindness>();

	check(b->attachTo(*ch), "Blindness attaches");
	check(ch->buff(kBlindnessName) == b, "Blindness is attached by name");
	check(b->type == buffs::Buff::buffType::NEGATIVE,
	      "Blindness is NEGATIVE");
	check(b->announced, "Blindness is announced");
	checkInt(b->icon(), ui::BuffIndicator::BLINDNESS,
	         "Blindness icon is BuffIndicator.BLINDNESS");
	checkInt(ui::BuffIndicator::BLINDNESS, 16,
	         "BLINDNESS keeps BuffIndicator.java's id 16");
	checkBits(b->iconFadePercent(), 0.9f,
	          "fresh Blindness fades at (10-1)/10");

	actors::Actor::delayChar(b, 4.0f);
	checkBits(b->iconFadePercent(), 0.5f,
	          "after 4 turns Blindness fades at (10-5)/10");

	spd::Bundle saved;
	b->storeInBundle(saved);
	check(saved.contains("time") && saved.contains("id"),
	      "Blindness keeps Actor's time/id keys");
	checkBits(saved.getFloat("time"), 4.0f,
	          "Blindness saves the delayed time");
}

void testBurning() {
	resetWorld();
	Dungeon::depth = 3;
	const auto level = makeLevel();
	Dungeon::level = level;
	const auto ch = newChar();

	// attachTo removes Chill first (:89-94).
	const auto chill = std::make_shared<buffs::Chill>();
	check(chill->attachTo(*ch), "Chill attaches before Burning");
	const auto burn = std::make_shared<buffs::Burning>();
	check(burn->attachTo(*ch), "Burning attaches");
	check(ch->buff(kChillName) == nullptr,
	      "Burning removes Chill on attach");
	check(burn->type == buffs::Buff::buffType::NEGATIVE,
	      "Burning is NEGATIVE");
	check(burn->announced, "Burning is announced");
	checkInt(burn->icon(), ui::BuffIndicator::FIRE,
	         "Burning icon is BuffIndicator.FIRE");

	// reignite/extend drive the remaining duration.
	burn->reignite(*ch);
	checkBits(burn->iconFadePercent(), 0.0f,
	          "reignite fills the 8-turn duration");
	burn->extend(-4.0f);
	checkBits(burn->iconFadePercent(), 0.5f, "half the duration is half faded");
	check(burn->iconTextDisplay().equals("4"),
	      "icon text prints (int)left");

	// act(): the pre-rolled hit damages, then burns one turn.
	const int32_t before = ch->HP;
	check(burn->act(), "Burning act returns true");
	check(ch->HP < before, "Burning damages its target");
	check(ch->buff(kBurningName) != nullptr,
	      "Burning survives a dry turn");
	checkInt(ch->incomingDOT(), burn->totalIncomingDMG(),
	         "Burning is the DOT source Char::incomingDOT sums");
	check(burn->asDOTbuff() == burn.get(),
	      "Burning answers the DOT seam with itself");

	// The four save keys round-trip.
	spd::Bundle saved;
	burn->storeInBundle(saved);
	check(saved.contains("left") && saved.contains("acted") &&
	          saved.contains("burnIncrement") &&
	          saved.contains("next_dmg"),
	      "Burning saves Java's four keys");
	const auto burn2 = std::make_shared<buffs::Burning>();
	burn2->restoreFromBundle(saved);
	checkBits(burn2->iconFadePercent(), burn->iconFadePercent(),
	          "Burning restores left");

	// Water washes it away once it has acted.
	level->water[0] = 1;
	burn->act();
	check(ch->buff(kBurningName) == nullptr, "water washes Burning away");
}

void testBurningSeedsFire() {
	resetWorld();
	const auto level = makeLevel();
	Dungeon::level = level;
	level->flamable[0] = 1;

	const auto ch = newChar();
	const auto burn = std::make_shared<buffs::Burning>();
	check(burn->attachTo(*ch), "Burning attaches for the fire seed");
	burn->reignite(*ch);

	const spd::Class* const fire = spd::findClass(kFireName);
	check(fire != nullptr, "Fire is registered");
	burn->act();
	const spd::Ref<actors::blobs::Blob> gas = level->blobs.get(fire);
	check(gas != nullptr, "a flammable cell seeds a Fire blob");
	if (gas != nullptr) {
		checkInt(gas->volume, 4, "the seeded Fire has Java's volume 4");
	}
}

void testFrost() {
	resetWorld();
	const auto level = makeLevel();
	Dungeon::level = level;
	const auto ch = newChar();

	const auto chill = std::make_shared<buffs::Chill>();
	check(chill->attachTo(*ch), "Chill attaches before Frost");
	const auto frost = std::make_shared<buffs::Frost>();
	check(frost->attachTo(*ch), "Frost attaches");
	checkInt(ch->paralysed, 1, "Frost attach increments Char.paralysed");
	check(ch->buff(kChillName) == nullptr, "Frost removes Chill");
	checkInt(frost->icon(), ui::BuffIndicator::FROST,
	         "Frost icon is BuffIndicator.FROST");
	checkBits(frost->iconFadePercent(), 0.9f,
	          "fresh Frost fades at (10-1)/10");

	// can't chill what's frozen!
	const auto chill2 = std::make_shared<buffs::Chill>();
	check(!chill2->attachTo(*ch),
	      "Chill is refused while Frost is attached");

	// tintIcon is a real port: noosa Image/Visual exist.
	spd::game::com::watabou::noosa::Image icon;
	frost->tintIcon(icon);
	checkBits(icon.rm, 0.0f, "tintIcon hardlights red to 0");
	checkBits(icon.gm, 0.75f, "tintIcon hardlights green to 0.75");
	checkBits(icon.bm, 1.0f, "tintIcon hardlights blue to 1");

	// Dry detach only releases the paralysis count.
	frost->detach();
	checkInt(ch->paralysed, 0, "Frost detach releases Char.paralysed");
	check(ch->buff(kFrostName) == nullptr, "Frost is detached");
	check(ch->buff(kChillName) == nullptr, "dry detach adds no Chill");

	// On water, detach re-applies Chill for half its duration.
	level->water[0] = 1;
	const auto frost2 = std::make_shared<buffs::Frost>();
	check(frost2->attachTo(*ch), "Frost attaches on water");
	frost2->detach();
	checkInt(ch->paralysed, 0, "the water detach releases the count too");
	const spd::Ref<buffs::Buff> prolonged = ch->buff(kChillName);
	check(prolonged != nullptr, "water detach applies Chill");
	if (prolonged != nullptr) {
		checkBits(prolonged->cooldown(), buffs::Chill::DURATION / 2.0f,
		          "Chill is applied for half its duration");
	}
}

// -- positive sprite-fx parity check ----------------------------------------

class RecordingCharSprite : public actors::sprites::CharSprite {
public:
	bool burningAdded = false;
	bool burningRemoved = false;
	bool frozenAdded = false;
	bool frozenRemoved = false;

protected:
	void processStateAddition(State state) override {
		if (state == State::BURNING) burningAdded = true;
		if (state == State::FROZEN) frozenAdded = true;
		CharSprite::processStateAddition(state);
	}
	void processStateRemoval(State state) override {
		if (state == State::BURNING) burningRemoved = true;
		if (state == State::FROZEN) frozenRemoved = true;
		CharSprite::processStateRemoval(state);
	}
};

void testElementalFx() {
	// Burning::fx
	{
		resetWorld();
		const auto ch = newChar();
		const spd::Ref<RecordingCharSprite> sprite =
			spd::makeRef<RecordingCharSprite>();
		const auto b = std::make_shared<buffs::Burning>();
		b->attachTo(*ch);
		ch->sprite = sprite.get();

		b->fx(true);
		sprite->update();
		check(sprite->burningAdded, "Burning::fx(true) adds State.BURNING");
		b->fx(false);
		sprite->update();
		check(sprite->burningRemoved,
		      "Burning::fx(false) removes State.BURNING");
	}

	// Frost::fx
	{
		resetWorld();
		const auto ch = newChar();
		const spd::Ref<RecordingCharSprite> sprite =
			spd::makeRef<RecordingCharSprite>();
		const auto b = std::make_shared<buffs::Frost>();
		b->attachTo(*ch);  // paralysed == 1
		ch->sprite = sprite.get();

		b->fx(true);
		sprite->update();
		check(sprite->frozenAdded, "Frost::fx(true) adds State.FROZEN");
		check(sprite->paused, "Frost::fx(true) adds State.PARALYSED");

		ch->paralysed = 2;
		b->fx(false);
		sprite->update();
		check(sprite->frozenRemoved, "Frost::fx(false) removes State.FROZEN");
		check(sprite->paused,
		      "Frost::fx(false) keeps PARALYSED when paralysed > 1");

		ch->paralysed = 1;
		b->fx(false);
		sprite->update();
		check(!sprite->paused,
		      "Frost::fx(false) removes PARALYSED when paralysed <= 1");
	}
}

// -- fatal paths -------------------------------------------------------------

void caseBlindnessDetach() {
	resetWorld();
	const auto ch = newChar();
	const auto b = std::make_shared<buffs::Blindness>();
	b->attachTo(*ch);
	b->detach();  // Dungeon.hero is null -> NPE, then observe() is a stub
}

void testHeroItemEffects() {
	// Burning::act() burns a scroll in the hero's backpack.
	{
		resetWorld();
		const auto level = makeLevel();
		Dungeon::level = level;

		const auto hero = spd::makeRef<actors::hero::Hero>();
		hero->HP = 1000;
		hero->HT = 1000;
		hero->pos = 0;
		hero->damageInterrupt = false;
		hero->belongings.backpack.items.add(
			spd::makeRef<items::scrolls::Scroll>());

		const auto b = std::make_shared<buffs::Burning>();
		b->attachTo(*hero);

		for (int i = 0; i < 6 && !hero->belongings.backpack.items.isEmpty();
		     ++i) {
			b->reignite(*hero);
			b->act();
		}
		check(hero->belongings.backpack.items.isEmpty(),
		      "Burning::act() burns a scroll from hero backpack");
	}

	// Frost::attachTo() shatters a potion in the hero's backpack.
	{
		resetWorld();
		const auto level = makeLevel();
		Dungeon::level = level;

		const auto hero = spd::makeRef<actors::hero::Hero>();
		hero->pos = 0;
		hero->belongings.backpack.items.add(
			spd::makeRef<items::potions::Potion>());

		const auto b = std::make_shared<buffs::Frost>();
		b->attachTo(*hero);
		check(hero->belongings.backpack.items.isEmpty(),
		      "Frost::attachTo() shatters a potion from hero backpack");
	}
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kCases[] = {
	{"blindness-detach", caseBlindnessDetach},
};

// -- re-exec plumbing --------------------------------------------------------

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

const int kSurvived = 42;
const int kBadCase = 43;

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
		// Never rc > 0: an abort on Windows can return a negative NTSTATUS.
		bool died = rc != 0 && rc != -1 && rc != kSurvived && rc != kBadCase;
		std::printf("  %-28s -> child exit %d (%s)\n", c.name, rc,
		            died ? "aborted as expected" : "DID NOT ABORT");
		if (!died) ++failures;
	}
	return failures;
}

}  // namespace

int main(int argc, char** argv) {
	if (argc > 1) return runChild(argv[1]);

	testRegistry();
	testBlindness();
	testBurning();
	testBurningSeedsFire();
	testFrost();
	testElementalFx();
	testHeroItemEffects();

	const std::string exe = selfExePath();
	if (exe.empty()) {
		std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
		return 1;
	}
	g_failures += runParent(exe);

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("all %d elemental-buff checks passed\n", g_checks);
	return 0;
}
