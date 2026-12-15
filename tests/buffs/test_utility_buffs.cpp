// Behaviour tests for the utility buff batch: Light and Levitation.
//
// WHAT THIS PINS (Light.java 77 lines, Levitation.java 96 lines, SPN v4.0.3)
//   1. Registry identity: both dotted names resolve through spd::newInstance
//      and round-trip through javaClassName().
//   2. Light: POSITIVE, DURATION 250f / DISTANCE 6, icon LIGHT (22), the
//      view-distance raise on attach (max(level.viewDistance, DISTANCE)) and
//      the restore on detach, each observing once; no level -> neither write
//      happens (Java's `if (Dungeon.level != null)`); weaken() spends the
//      duration both ways; the remaining-time fade.
//   3. Levitation: POSITIVE, DURATION 20f, icon LEVITATION (1), flying on
//      attach, Roots detached by attach, flying cleared on detach, the
//      occupyCell press on landing (observed through a Web blob: it is
//      cleared and re-roots the char), the blue icon tint, the fade, and the
//      inherited empty immunity/resistance sets (v4.0.3 has no override).
//   4. Buff's save fields round-trip for both classes.
//
// The Dungeon::observe() calls go through Dungeon's test-only ObserveHook
// seam (Dungeon.h): observe() itself is still a loud stub in this build.
// All actors stand on interior cells of a 10x10 map (x,y in [1..8]).
// Plain checks and a nonzero exit, like every suite here: no gtest.
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>

#include "BuffTestFixture.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Web.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Light.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Levitation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Roots.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace blobs = actors::blobs;
namespace buffs = actors::buffs;
namespace levels = game::levels;
namespace ui = game::ui;
namespace noosa = spd::game::com::watabou::noosa;

using game::Dungeon;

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
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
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

constexpr const char* kLightName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Light";
constexpr const char* kLevitationName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Levitation";
constexpr const char* kRootsName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Roots";
constexpr const char* kWebName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Web";

// The Dungeon::observe() seam: a counting no-op, since the real observe()
// is a loud stub in this build.
int g_observeCalls = 0;

void countObserve() {
	++g_observeCalls;
}

void resetWorld() {
	actors::Actor::clear();
	Dungeon::level = nullptr;
	Dungeon::hero = nullptr;
	Dungeon::setHeroCharProvider(nullptr);
	Dungeon::setObserveHookForTest(nullptr);
	Dungeon::depth = 0;
	g_observeCalls = 0;
}

// A 10x10 open floor with the flag maps built: interior cells are x,y in
// [1..8].
std::shared_ptr<levels::BuffTestLevel> makeOpenLevel() {
	const auto level = spd::makeRef<levels::BuffTestLevel>();
	level->setSize(10, 10);
	for (size_t i = 0; i < level->map.size(); ++i) {
		level->map[i] = levels::Terrain::EMPTY;
	}
	level->buildFlagMaps();
	return level;
}

int cell10(int x, int y) {
	return y * 10 + x;
}

// -- normal paths ------------------------------------------------------------

void testRegistry() {
	resetWorld();
	const char* const names[] = {kLightName, kLevitationName};
	for (const char* name : names) {
		spd::Bundlable* const b = spd::newInstance(name);
		check(b != nullptr, "registry constructs the utility buff");
		if (b != nullptr) {
			check(std::strcmp(b->javaClassName(), name) == 0,
			      "registry class name round-trips");
			delete b;
		}
	}
}

void testLight() {
	resetWorld();
	Dungeon::setObserveHookForTest(&countObserve);

	const auto level = makeOpenLevel();
	level->viewDistance = 2;  // e.g. the DARKNESS challenge
	Dungeon::level = level;

	const auto ch = std::make_shared<actors::BuffTestChar>();
	ch->pos = cell10(5, 5);
	ch->viewDistance = 8;

	const auto light = std::make_shared<buffs::Light>();
	check(light->attachTo(*ch), "Light attaches");
	check(light->type == buffs::Buff::buffType::POSITIVE,
	      "Light is POSITIVE");
	check(!light->announced, "Light is not announced");
	checkInt(buffs::Light::DISTANCE, 6, "Light.DISTANCE is 6");
	checkBits(buffs::Light::DURATION, 250.0f, "Light.DURATION is 250f");
	checkInt(ch->viewDistance, 6,
	         "attach raises viewDistance to max(level, DISTANCE)");
	checkInt(g_observeCalls, 1, "attach calls Dungeon.observe once");
	checkInt(light->icon(), ui::BuffIndicator::LIGHT,
	         "Light icon is BuffIndicator.LIGHT");
	checkInt(ui::BuffIndicator::LIGHT, 22, "LIGHT keeps Java's id 22");
	checkBits(light->iconFadePercent(), 249.0f / 250.0f,
	          "a fresh Light fades by visualcooldown");

	// weaken(amount) is spend(-amount): both directions.
	light->weaken(-10);
	checkBits(light->cooldown(), 10.0f, "weaken(-10) spends 10 turns");
	light->weaken(4);
	checkBits(light->cooldown(), 6.0f, "weaken(4) gives 4 turns back");

	level->viewDistance = 2;
	light->detach();
	checkInt(ch->viewDistance, 2,
	         "detach restores the level's view distance");
	checkInt(g_observeCalls, 2, "detach calls Dungeon.observe once");
	check(ch->buff(kLightName) == nullptr, "Light is detached");

	// Java's `if (Dungeon.level != null)`: no level, no write, no observe.
	Dungeon::level = nullptr;
	ch->viewDistance = 7;
	const auto light2 = std::make_shared<buffs::Light>();
	check(light2->attachTo(*ch), "Light attaches without a level");
	checkInt(ch->viewDistance, 7,
	         "no level leaves viewDistance untouched");
	checkInt(g_observeCalls, 2, "no level skips Dungeon.observe");

	Dungeon::setObserveHookForTest(nullptr);
}

void testLevitation() {
	resetWorld();
	const auto level = makeOpenLevel();
	Dungeon::level = level;

	const auto ch = std::make_shared<actors::BuffTestChar>();
	ch->pos = cell10(4, 4);
	ch->HP = 10;
	ch->HT = 10;

	// Roots first: Levitation's attach must detach them.
	const auto roots = std::make_shared<buffs::Roots>();
	check(roots->attachTo(*ch), "Roots attaches first");
	check(ch->rooted, "Roots sets Char.rooted");

	const auto lev = std::make_shared<buffs::Levitation>();
	check(lev->attachTo(*ch), "Levitation attaches");
	check(lev->type == buffs::Buff::buffType::POSITIVE,
	      "Levitation is POSITIVE");
	check(!lev->announced, "Levitation is not announced");
	checkBits(buffs::Levitation::DURATION, 20.0f,
	          "Levitation.DURATION is 20f");
	check(ch->flying, "attach sets flying");
	check(ch->buff(kRootsName) == nullptr, "attach detaches Roots");
	check(!ch->rooted, "the Roots detach clears rooted");
	checkInt(lev->icon(), ui::BuffIndicator::LEVITATION,
	         "Levitation icon is BuffIndicator.LEVITATION");
	checkInt(ui::BuffIndicator::LEVITATION, 1,
	         "LEVITATION keeps Java's id 1");
	checkBits(lev->iconFadePercent(), 19.0f / 20.0f,
	          "a fresh Levitation fades by visualcooldown");

	// v4.0.3's Levitation has no immunities()/resistances() override.
	check(lev->immunities().isEmpty(),
	      "Levitation adds no immunity in v4.0.3");
	check(lev->resistances().isEmpty(),
	      "Levitation adds no resistance in v4.0.3");

	// The blue icon tint: icon.hardlight(1f, 2.1f, 2.5f).
	noosa::Image icon;
	lev->tintIcon(icon);
	check(icon.rm == 1.0f && icon.gm == 2.1f && icon.bm == 2.5f,
	      "Levitation hardlights the icon blue");

	// Landing: a Web on the cell is pressed by occupyCell -- cleared, then
	// Web.affectChar re-roots the now-grounded char.
	const spd::Class* const webType = spd::findClass(kWebName);
	check(webType != nullptr, "Web is registered");
	if (webType == nullptr) return;
	const spd::Ref<blobs::Blob> web =
		blobs::Blob::seed(ch->pos, 5, webType);
	checkInt(web->volume, 5, "the landing cell is webbed");

	lev->detach();
	check(!ch->flying, "detach clears flying");
	check(ch->buff(kLevitationName) == nullptr, "Levitation is detached");
	checkInt(web->volume, 0, "landing pressed the cell and cleared the Web");
	check(ch->rooted, "the Web re-rooted the landed char");

	// fx(false) with the headless null sprite is a no-op.
	lev->fx(false);
}

void testBundleRoundTrip() {
	resetWorld();

	const auto light = std::make_shared<buffs::Light>();
	light->mnemonicExtended = true;
	spd::Bundle savedLight;
	light->storeInBundle(savedLight);
	check(savedLight.contains("mnemonic_extended"),
	      "Light saves Buff's mnemonic flag");
	const auto light2 = std::make_shared<buffs::Light>();
	light2->restoreFromBundle(savedLight);
	check(light2->mnemonicExtended, "Light restores the mnemonic flag");

	const auto lev = std::make_shared<buffs::Levitation>();
	lev->mnemonicExtended = true;
	spd::Bundle savedLev;
	lev->storeInBundle(savedLev);
	const auto lev2 = std::make_shared<buffs::Levitation>();
	lev2->restoreFromBundle(savedLev);
	check(lev2->mnemonicExtended, "Levitation restores the mnemonic flag");
}

}  // namespace

int main() {
	testRegistry();
	testLight();
	testLevitation();
	testBundleRoundTrip();

	std::printf("utility buff tests: %d checks, %d failures\n", g_checks,
	            g_failures);
	return g_failures == 0 ? 0 : 1;
}
