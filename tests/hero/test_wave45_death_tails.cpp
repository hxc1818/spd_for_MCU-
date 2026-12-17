// SPD-MCU -- Wave 45 lane A: hero death and combat sound tails.
//
// WHAT THIS PINS
//  1. Char::hitSound plays HIT through the HAL; the base blockSound is false.
//  2. KindOfWeapon::hitSound plays the weapon's sound at pitch * hitSoundPitch
//     (the empty field means Java's HIT default, never a silent no-op).
//  3. Hero::hitSound's unarmed branch and Hero::blockSound's parry branch
//     (a defenseFactor >= 4 weapon plays HIT_PARRY and answers true).
//  4. Hero::die with an unblessed ankh installs the WndResurrect marker (so
//     Dungeon::saveAll keeps the run), keeps the ankh and leaves the hero dead.
//  5. Hero::reallyDie plays the DEATH sample and runs Dungeon::deleteGame's
//     run-end path (game.dat overwritten, depth files removed, slot cleared).
//  6. Hero::preview fills GamesInProgress.Info from a saved hero bundle.
//  7. Weapon::name / Armor::name: the HolyWeapon/HolyWard rename branches
//     (the scene tests' "name(Hero) is not implemented yet" aborts).
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>

#include "HeroFixture.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GamesInProgress.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/HolyWard.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/HolyWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Ankh.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindOfWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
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
namespace items = game::items;
namespace windows = game::windows;
namespace noosa = spd::game::com::watabou::noosa;
namespace utils = spd::game::com::watabou::utils;

using hero_ns::Hero;
using hero_ns::HeroClass;
using hero_ns::HeroSubClass;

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

// A concrete weapon: KindOfWeapon leaves min(int)/max(int) abstract.
class ProbeWeapon : public items::KindOfWeapon {
public:
	int min(int32_t lvl) override {
		(void)lvl;
		return 1;
	}
	int max(int32_t lvl) override {
		(void)lvl;
		return 3;
	}
	const char* javaClassName() const override {
		return "com.testhero.ProbeWeapon";
	}
};

// defenseFactor >= 4 makes Hero::blockSound take the parry branch.
class ParryWeapon : public ProbeWeapon {
public:
	int defenseFactor(actors::Char* owner) override {
		(void)owner;
		return 4;
	}
};

// A concrete Weapon (STRReq(int) is the one abstract member).
class ProbeBaseWeapon : public items::weapon::Weapon {
public:
	int min(int32_t lvl) override {
		(void)lvl;
		return 1;
	}
	int max(int32_t lvl) override {
		(void)lvl;
		return 3;
	}
	int STRReq(int32_t lvl) override {
		(void)lvl;
		return 10;
	}
	const char* javaClassName() const override {
		return "com.testhero.ProbeBaseWeapon";
	}
};

// A bare Hero has four empty talent-tier maps; Java's Hero always gets them
// from Talent.initClassTalents() during HeroClass.initHero() (HeroClass.java:
// 211), and Hero::storeInBundle reads talents.get(0..3) unconditionally. The
// fixture installs the same invariant (the test_hero.cpp pattern).
spd::Ref<Hero> makeHero() {
	const spd::Ref<Hero> h = spd::makeRef<Hero>();
	hero_ns::talent::initClassTalents(*h);
	game::Dungeon::hero = h;
	return h;
}

// ---------------------------------------------------------------------------
// 1-3. The sound methods
// ---------------------------------------------------------------------------
void testCombatSounds() {
	testhero::resetWorld();
	windows::WndResurrect::instance = nullptr;
	const spd::Ref<Hero> h = makeHero();

	check(noosa::Sample::idFor(game::Assets::Sounds::HIT) >= 0,
	      "HIT is part of Assets.Sounds.all");

	// Char::hitSound -- the unarmed hero forwards to it with pitch * 1.1f.
	int samples = hal_stub_sample_count();
	h->hitSound(1.0f);
	checkEq(hal_stub_sample_count(), samples + 1,
	        "Hero::hitSound(unarmed) plays HIT through Char::hitSound");

	// Char::blockSound is the base false.
	check(!static_cast<actors::Char*>(h.get())->blockSound(1.0f),
	      "Char::blockSound is false with no weapon");

	// KindOfWeapon::hitSound plays the field's sound; an unset field is HIT.
	const spd::Ref<ProbeWeapon> plain = spd::makeRef<ProbeWeapon>();
	check(plain->hitSound_.empty(), "an unset weapon hitSound_ is empty");
	samples = hal_stub_sample_count();
	plain->hitSound(1.0f);
	checkEq(hal_stub_sample_count(), samples + 1,
	        "KindOfWeapon::hitSound plays HIT for the default field");

	// A subclass-set sound is the one played.
	plain->hitSound_ = spd::String(game::Assets::Sounds::MISS);
	samples = hal_stub_sample_count();
	plain->hitSound(1.0f);
	checkEq(hal_stub_sample_count(), samples + 1,
	        "KindOfWeapon::hitSound plays the assigned sound");

	// The parry branch: defenseFactor >= 4 -> HIT_PARRY and true.
	const spd::Ref<ParryWeapon> parry = spd::makeRef<ParryWeapon>();
	h->belongings.weapon_ = parry;
	samples = hal_stub_sample_count();
	check(h->blockSound(1.0f), "Hero::blockSound parries with a defensive weapon");
	checkEq(hal_stub_sample_count(), samples + 1,
	        "the parry plays HIT_PARRY");

	// weapon hitSound delegates through attackingWeapon().
	samples = hal_stub_sample_count();
	h->hitSound(1.0f);
	checkEq(hal_stub_sample_count(), samples + 1,
	        "Hero::hitSound(armed) delegates to the weapon");

	h->belongings.weapon_ = nullptr;
}

// ---------------------------------------------------------------------------
// 4. Hero::die() -- the unblessed ankh window
// ---------------------------------------------------------------------------
void testAnkhWindow() {
	testhero::resetWorld();
	windows::WndResurrect::instance = nullptr;
	testhero::makeOpenLevel(8, 8);
	const spd::Ref<Hero> h = makeHero();
	h->pos = 27;
	h->HT = 20;
	h->HP = 0;

	const spd::Ref<items::Ankh> plain = spd::makeRef<items::Ankh>();
	h->belongings.backpack.items.add(plain);

	h->die();

	// Java pre-declares WndResurrect.instance before the window exists so
	// Dungeon.saveAll does not delete the run; the port installs the real
	// window synchronously.
	check(windows::WndResurrect::instance != nullptr,
	      "the unblessed ankh opens WndResurrect");
	check(!h->isAlive(),
	      "the unblessed branch does not revive (saveAll's dead-hero gate)");
	checkEq(h->HP, 0, "the unblessed branch leaves HP alone");
	check(h->belongings.backpack.items.contains(plain),
	      "the ankh stays until the window's Continue");
	check(h->curAction == nullptr, "die clears curAction");

	windows::WndResurrect::instance = nullptr;
}

// ---------------------------------------------------------------------------
// 5. Hero::reallyDie -- game over tail + run deletion
// ---------------------------------------------------------------------------
void testReallyDie() {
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

	const int samples = hal_stub_sample_count();
	Hero::reallyDie(nullptr);

	checkEq(hal_stub_sample_count(), samples + 1,
	        "reallyDie plays the DEATH sample");
	checkEq(utils::FileUtils::fileLength(game::GamesInProgress::gameFile(0)), 1,
	        "deleteGame overwrites game.dat with one byte");
	check(!utils::FileUtils::fileExists(
	          game::GamesInProgress::depthFile(0, 1, 0)),
	      "deleteGame removes the depth files");
	check(game::GamesInProgress::slotStates.get(0) == nullptr,
	      "deleteGame clears the cached slot info");
	game::Dungeon::daily = false;
}

// ---------------------------------------------------------------------------
// 6. Hero::preview(GamesInProgress::Info&, Bundle&)
// ---------------------------------------------------------------------------
void testPreview() {
	testhero::resetWorld();
	const spd::Ref<Hero> h = makeHero();
	h->lvl = 7;
	h->exp = 1234;
	h->STR_ = 13;
	h->HT = 40;
	h->HP = 30;
	h->heroClass = HeroClass::MAGE;
	h->subClass = HeroSubClass::BATTLEMAGE;

	spd::Bundle bundle;
	h->storeInBundle(bundle);

	game::GamesInProgress::Info info;
	Hero::preview(info, bundle);

	checkEq(info.level, 7, "preview reads the level");
	checkEq(info.exp, 1234, "preview reads the experience");
	checkEq(info.str, 13, "preview reads the strength");
	checkEq(info.strBonus, 0, "preview reads the stored strength bonus");
	checkEq(info.hp, 30, "preview reads HP");
	checkEq(info.ht, 40, "preview reads HT");
	checkEq(info.shld, 0, "preview reads the missing shield as 0");
	check(info.heroClass.has_value() && *info.heroClass == HeroClass::MAGE,
	      "preview reads the hero class");
	check(info.subClass.has_value() &&
	          *info.subClass == HeroSubClass::BATTLEMAGE,
	      "preview reads the subclass");
	checkEq(info.armorTier, 0, "preview has no armor to read");
}

// ---------------------------------------------------------------------------
// 7. Weapon::name -- the holy-weapon rename (the scene tests' abort)
// ---------------------------------------------------------------------------
void testWeaponName() {
	testhero::resetWorld();
	const spd::Ref<Hero> h = makeHero();
	const spd::Ref<ProbeBaseWeapon> w = spd::makeRef<ProbeBaseWeapon>();
	h->belongings.weapon_ = w;

	const std::string plain = w->Item::name().str();
	check(w->name().str() == plain,
	      "an equipped weapon with no holy buff keeps the plain name");

	// HolyWeapon.HolyWepBuff attached: name() prefixes the HolyWeapon text.
	// Direct construction, not Buff::affect: the generated registry still
	// lists HolyWeapon$HolyWepBuff as an unported stub, but the C++ class is
	// complete (the MagicImmune precedent in test_wave44_hero_item_tails).
	spd::makeRef<hero_ns::spells::HolyWeapon::HolyWepBuff>()->attachTo(*h);
	const std::string named = w->name().str();
	check(named != plain, "a holy weapon is renamed");
	check(named.rfind("holy ", 0) == 0, "the holy name keeps HolyWeapon's text");
	check(named.find(plain) != std::string::npos,
	      "the holy name wraps the weapon's own name");

	h->belongings.weapon_ = nullptr;
}

// ---------------------------------------------------------------------------
// 8. Armor::name -- the holy-ward rename (the scene tests' second abort)
// ---------------------------------------------------------------------------
void testArmorName() {
	testhero::resetWorld();
	const spd::Ref<Hero> h = makeHero();
	const spd::Ref<items::armor::ClothArmor> a =
		spd::makeRef<items::armor::ClothArmor>();
	h->belongings.armor_ = a;

	const std::string plain = a->Item::name().str();
	check(a->name().str() == plain,
	      "equipped armor with no holy ward keeps the plain name");

	// HolyWard.HolyArmBuff attached: name() wraps the armor name in
	// HolyWard's "glyph_name" text ("%s of light"). Direct construction, not
	// Buff::affect: the registry still lists the buff as an unported stub.
	spd::makeRef<hero_ns::spells::HolyWard::HolyArmBuff>()->attachTo(*h);
	const std::string named = a->name().str();
	check(named != plain, "holy ward renames the armor");
	check(named.rfind(plain, 0) == 0,
	      "the holy name keeps the armor's own name as its prefix");

	h->belongings.armor_ = nullptr;
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	if (hal_display_init(480, 320) != HAL_OK) {
		std::fprintf(stderr, "display init failed\n");
		return 1;
	}
	hal_stub_files_reset("spd_wave45_death_tails");
	utils::FileUtils::setDefaultFileProperties(
		utils::FileUtils::FileType::Local, spd::String(""));

	// A headless Game so the Window/Button widgets of WndResurrect have a
	// camera and a screen size (the tests/ui convention).
	noosa::Game game(sceneFactory, 480, 320);
	game.create();
	game.setFrameDelta(1.0f / 60.0f);
	game.render();

	// After the Game is up: enable the SFX facade and the HAL so
	// hal_stub_sample_count() sees every play().
	hal_audio_set_enabled(1);
	noosa::Sample::instance().enable(true);

	testCombatSounds();
	testAnkhWindow();
	testReallyDie();
	testPreview();
	testWeaponName();
	testArmorName();

	windows::WndResurrect::instance = nullptr;
	game.destroy();

	std::printf("%d checks, %d failures\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
