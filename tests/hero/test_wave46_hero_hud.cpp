// SPD-MCU -- Wave 46 lane C: hero HUD tails (tier, trample, doom).
//
// WHAT THIS PINS
//  1. Hero::tier(): 0 without armor, the armor's own tier for plain armor,
//     6 for class armor (Java's `armor instanceof ClassArmor` branch).
//  2. Hero::canSelfTrample() is public and follows Java's conditions: false
//     until ready() arms the flag, then rooted/flying and the terrain decide
//     (high grass, furrowed grass except for the huntress, a plant).
//  3. Hero::Doom: doomOnDeath is Java's test-and-call, doomOf resolves the
//     ported implementors' damage sources (-fno-rtti), the concrete classes
//     are Dooms, and die()/reallyDie() call the Doom cause's onDeath.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>

#include "HeroFixture.h"
#include "compat/compat.h"
#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GamesInProgress.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ToxicGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Corrosion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hunger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Ankh.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/LeatherArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/WarriorArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/Chasm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Sungrass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndResurrect.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Scene.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/FileUtils.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace hero_ns = actors::hero;
namespace buffs = actors::buffs;
namespace blobs = actors::blobs;
namespace levels = game::levels;
namespace items = game::items;
namespace plants = game::plants;
namespace windows = game::windows;
namespace noosa = spd::game::com::watabou::noosa;
namespace utils = spd::game::com::watabou::utils;

using hero_ns::Hero;
using hero_ns::HeroClass;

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

spd::Ref<game::scenes::PixelScene> g_scene;

spd::Ref<noosa::Scene> sceneFactory() {
	g_scene = spd::makeRef<game::scenes::PixelScene>();
	return g_scene;
}

spd::Ref<Hero> makeHero() {
	const spd::Ref<Hero> h = spd::makeRef<Hero>();
	// Java's Hero always gets its four talent-tier maps from
	// Talent.initClassTalents() during HeroClass.initHero(); the death path
	// reads them. The fixture installs the same invariant (test_wave45).
	hero_ns::talent::initClassTalents(*h);
	game::Dungeon::hero = h;
	return h;
}

// A Doom whose onDeath is observable and complete: the port's interface
// dispatch can be pinned without entering an implementor's unported tail.
class ProbeDoom : public Hero::Doom {
public:
	int calls = 0;
	void onDeath() override { ++calls; }
};

// ---------------------------------------------------------------------------
// 1. Hero::tier() -- Java (:464-473)
// ---------------------------------------------------------------------------
void testTier() {
	testhero::resetWorld();
	const spd::Ref<Hero> h = makeHero();

	checkEq(h->tier(), 0, "no armor is tier 0");

	h->belongings.armor_ = spd::makeRef<items::armor::ClothArmor>();
	checkEq(h->tier(), 1, "cloth armor is tier 1");

	h->belongings.armor_ = spd::makeRef<items::armor::LeatherArmor>();
	checkEq(h->tier(), 2, "leather armor is tier 2");

	// ClassArmor's own Armor tier is 5, but Java returns the fixed 6.
	h->belongings.armor_ = spd::makeRef<items::armor::WarriorArmor>();
	checkEq(h->tier(), 6, "class armor is tier 6");

	h->belongings.armor_ = nullptr;
	checkEq(h->tier(), 0, "removing the armor returns to tier 0");
}

// ---------------------------------------------------------------------------
// 2. Hero::canSelfTrample() -- Java (:1015-1023), now public
// ---------------------------------------------------------------------------
void testCanSelfTrample() {
	testhero::resetWorld();
	const spd::Ref<testhero::TestLevel> level = testhero::makeOpenLevel(8, 8);
	const spd::Ref<Hero> h = makeHero();
	h->pos = 27;
	level->heroFOV.assign(static_cast<size_t>(level->length()), 1);

	// The flag starts false and is only armed by ready().
	check(!h->canSelfTrample(), "a fresh hero cannot self-trample");

	level->map[27] = levels::Terrain::HIGH_GRASS;
	h->act();  // no curAction -> ready() arms canSelfTrample
	check(h->canSelfTrample(), "high grass tramples once ready() armed it");

	h->rooted = true;
	check(!h->canSelfTrample(), "rooted blocks the trample");
	h->rooted = false;

	h->flying = true;
	check(!h->canSelfTrample(), "flying blocks the trample");
	h->flying = false;

	level->map[27] = levels::Terrain::EMPTY;
	check(!h->canSelfTrample(), "bare floor is not trample-able");

	level->map[27] = levels::Terrain::FURROWED_GRASS;
	check(h->canSelfTrample(), "furrowed grass tramples for a non-huntress");

	h->heroClass = HeroClass::HUNTRESS;
	check(!h->canSelfTrample(),
	      "the huntress does not trample furrowed grass");
	h->heroClass = HeroClass::ROGUE;

	level->map[27] = levels::Terrain::EMPTY;
	level->plants.put(27, spd::makeRef<plants::Sungrass>());
	check(h->canSelfTrample(), "standing on a plant tramples");
	level->plants.remove(27);
}

// ---------------------------------------------------------------------------
// 3. Hero::Doom -- the interface and its dispatch
// ---------------------------------------------------------------------------
void testDoomDispatch() {
	ProbeDoom probe;

	Hero::doomOnDeath(&probe);
	checkEq(probe.calls, 1, "doomOnDeath calls onDeath");

	// Java's `cause instanceof Hero.Doom` is false for a null cause.
	Hero::doomOnDeath(nullptr);
	checkEq(probe.calls, 1, "a null cause is a no-op");

	// The concrete implementors derive from the interface.
	const spd::Ref<buffs::Burning> burning = spd::makeRef<buffs::Burning>();
	const spd::Ref<buffs::Poison> poison = spd::makeRef<buffs::Poison>();
	const spd::Ref<buffs::Corrosion> corrosion =
		spd::makeRef<buffs::Corrosion>();
	const spd::Ref<buffs::Hunger> hunger = spd::makeRef<buffs::Hunger>();
	const spd::Ref<blobs::ToxicGas> gas = spd::makeRef<blobs::ToxicGas>();
	check(static_cast<Hero::Doom*>(burning.get()) != nullptr,
	      "Burning is a Hero.Doom");
	check(static_cast<Hero::Doom*>(poison.get()) != nullptr,
	      "Poison is a Hero.Doom");
	check(static_cast<Hero::Doom*>(corrosion.get()) != nullptr,
	      "Corrosion is a Hero.Doom");
	check(static_cast<Hero::Doom*>(hunger.get()) != nullptr,
	      "Hunger is a Hero.Doom");
	check(static_cast<Hero::Doom*>(gas.get()) != nullptr,
	      "ToxicGas is a Hero.Doom");
	check(static_cast<Hero::Doom*>(&levels::features::Chasm::doomCause()) !=
	          nullptr,
	      "Chasm is a Hero.Doom");
}

// ---------------------------------------------------------------------------
// 4. Hero::doomOf -- `cause instanceof Hero.Doom` for the port's token
// ---------------------------------------------------------------------------
void testDoomResolution() {
	testhero::resetWorld();

	const spd::Ref<buffs::Burning> burning = spd::makeRef<buffs::Burning>();
	check(Hero::doomOf(actors::Char::DamageSource(*burning)) ==
	          static_cast<Hero::Doom*>(burning.get()),
	      "a Burning damage source resolves to its Doom");

	const spd::Ref<buffs::Hunger> hunger = spd::makeRef<buffs::Hunger>();
	check(Hero::doomOf(actors::Char::DamageSource(*hunger)) ==
	          static_cast<Hero::Doom*>(hunger.get()),
	      "a Hunger damage source resolves to its Doom");

	check(Hero::doomOf(actors::Char::DamageSource(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Haste")) ==
	          nullptr,
	      "a non-Doom buff class is no cause");

	check(Hero::doomOf(actors::Char::DamageSource(
	          levels::features::Chasm::JAVA_CLASS_NAME)) ==
	          &levels::features::Chasm::doomCause(),
	      "a Chasm source resolves to the shared Chasm cause");

	// ToxicGas is carried only by name; the live blob in the level is the
	// object Java passed.
	const spd::Ref<testhero::TestLevel> level = testhero::makeOpenLevel(8, 8);
	const spd::Ref<blobs::ToxicGas> gas = spd::makeRef<blobs::ToxicGas>();
	spd::Class* const toxicGasClass = spd::findClass(
		"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas");
	check(toxicGasClass != nullptr, "ToxicGas is registered");
	if (toxicGasClass != nullptr) {
		level->blobs.put(toxicGasClass, gas);
	}
	check(Hero::doomOf(actors::Char::DamageSource(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.blobs."
	          "ToxicGas")) == static_cast<Hero::Doom*>(gas.get()),
	      "a ToxicGas source resolves to the live blob");
	level->blobs.clear();
}

// ---------------------------------------------------------------------------
// 5. Hero::die(Doom*) -- the unblessed-ankh branch calls onDeath
// ---------------------------------------------------------------------------
void testDieDoom() {
	testhero::resetWorld();
	windows::WndResurrect::instance = nullptr;
	testhero::makeOpenLevel(8, 8);
	const spd::Ref<Hero> h = makeHero();
	h->pos = 27;
	h->HT = 20;
	h->HP = 0;
	h->belongings.backpack.items.add(spd::makeRef<items::Ankh>());

	ProbeDoom probe;
	h->die(&probe);

	checkEq(probe.calls, 1,
	        "the unblessed-ankh branch calls the Doom cause's onDeath");
	check(windows::WndResurrect::instance != nullptr,
	      "the ankh window is installed before onDeath");

	windows::WndResurrect::instance = nullptr;
}

// ---------------------------------------------------------------------------
// 6. Hero::reallyDie -- the Doom cause's onDeath
// ---------------------------------------------------------------------------
void testReallyDieDoom() {
	testhero::resetWorld();
	windows::WndResurrect::instance = nullptr;
	const spd::Ref<testhero::TestLevel> level = testhero::makeOpenLevel(8, 8);
	level->cleanWalls();  // sizes `discoverable` for the reveal loop
	const spd::Ref<Hero> h = makeHero();
	h->pos = 27;
	h->HT = 20;
	h->HP = 0;
	// Bones::leave() returns before touching the filesystem on a daily run.
	game::Dungeon::daily = true;
	game::GamesInProgress::curSlot = 0;

	// Seed the slot so deleteGame's run-end path is observable.
	const spd::String folder = game::GamesInProgress::gameFolder(0);
	hal_files_mkdirs(folder.c_str());
	utils::FileUtils::overwriteFile(game::GamesInProgress::gameFile(0), 10);
	utils::FileUtils::overwriteFile(
		game::GamesInProgress::depthFile(0, 1, 0), 10);
	game::GamesInProgress::slotStates.put(
		0, spd::makeRef<game::GamesInProgress::Info>());

	ProbeDoom probe;
	Hero::reallyDie(nullptr, &probe);

	checkEq(probe.calls, 1, "reallyDie calls the Doom cause's onDeath");
	checkEq(utils::FileUtils::fileLength(game::GamesInProgress::gameFile(0)),
	        1, "reallyDie still ends the run after onDeath");
	game::Dungeon::daily = false;
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	if (hal_display_init(480, 320) != HAL_OK) {
		std::fprintf(stderr, "display init failed\n");
		return 1;
	}
	hal_stub_files_reset("spd_wave46_hero_hud");
	utils::FileUtils::setDefaultFileProperties(
		utils::FileUtils::FileType::Local, spd::String(""));

	// A headless Game so the Window/Button widgets of WndResurrect have a
	// camera and a screen size (the tests/ui convention).
	noosa::Game game(sceneFactory, 480, 320);
	game.create();
	game.setFrameDelta(1.0f / 60.0f);
	game.render();

	// After the Game is up: enable the SFX facade and the HAL so the DEATH
	// sample in reallyDie is accounted for.
	hal_audio_set_enabled(1);
	noosa::Sample::instance().enable(true);

	testTier();
	testCanSelfTrample();
	testDoomDispatch();
	testDoomResolution();
	testDieDoom();
	testReallyDieDoom();

	windows::WndResurrect::instance = nullptr;
	game.destroy();

	std::printf("%d checks, %d failures\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
