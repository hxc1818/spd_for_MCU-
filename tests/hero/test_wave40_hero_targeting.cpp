// SPD-MCU -- Wave 40 lane C: hero targeting flow.
//
// WHAT THIS PINS
//  1. ElementalStrike's per-enchantment helpers:
//     * preAttackEffect: Blocking's shield, Vampiric's heal, Sacrificial's
//       self-bleed, Kinetic's stored damage and Directed Power's tracker;
//     * perCellEffect: Blazing/Chilling/Shocking seed their blobs and
//       Blooming grows high grass and counts a furrow use;
//     * perCharEffect: the no-enchantment damage plus Venomous, Blooming,
//       Eldritch, Vorpal, Sacrificial, Projecting and Kinetic.
//     The random-gated branches (Lucky, Dazzling, Annoying, Displacing,
//     Explosive, Friendly, Wayward, Polarized, Wondrous, Grim, Corrupting,
//     Elastic/Pressurized knockback) are not asserted here: their outcomes are
//     random draws, and several depend on unported tails.
//  2. ArmorAbility::use's targeting branch through GameScene::selectCell: the
//     prompt text, the listener install, the selected cell reaching
//     activate(), and the cancel callback when another listener replaces it.
//  3. The form-cast item-type selection (WndItemtypeSelect::buildOptions):
//     Body Form lists discovered enchantments/glyphs, Mind Form lists
//     wands, Spirit Form removes the HolyTome -- plus Body Form's onCast
//     showing the window in a live GameScene.
//  4. MeleeWeapon::buffedLvl's Twin Upgrades branch (the other equipped melee
//     weapon's buffed level), which the Projecting check above depends on.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <optional>
#include <vector>

#include "HeroFixture.h"
#include "TestLevel.h"
#include "compat/compat.h"
#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Electricity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Freezing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bleeding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/CounterBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Roots.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Terror.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/duelist/ElementalStrike.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/BodyForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/MindForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/SpiritForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/WarriorArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Brimstone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfMagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/WornShortsword.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Blazing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Blocking.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Blooming.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Chilling.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Eldritch.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Kinetic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Projecting.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Shocking.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Vampiric.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Venomous.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Vorpal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Sacrificial.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/ConeAOE.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndItemtypeSelect.h"
#include "game/com/watabou/input/KeyEvent.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace hero_ns = actors::hero;
namespace abilities = hero_ns::abilities;
namespace duelist = abilities::duelist;
namespace spells = hero_ns::spells;
namespace buffs = actors::buffs;
namespace mobs = actors::mobs;
namespace items = game::items;
namespace mech = game::mechanics;
namespace blobs = actors::blobs;
namespace windows = game::windows;
namespace scenes = game::scenes;
namespace noosa = spd::game::com::watabou::noosa;
namespace wu = spd::game::com::watabou::utils;

using hero_ns::Hero;
using hero_ns::Talent;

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

// JVM binary names (the port's -fno-rtti identity).
const char* const kFire =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kFreezing =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Freezing";
const char* const kElectricity =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Electricity";
const char* const kBarrier =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barrier";
const char* const kBleeding =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";
const char* const kPoison =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";
const char* const kRoots =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Roots";
const char* const kTerror =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror";
const char* const kDirectedPowerTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist."
	"ElementalStrike$DirectedPowerTracker";
const char* const kFurrowCounter =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist."
	"ElementalStrike$ElementalStrikeFurrowCounter";
const char* const kConservedDamage =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Kinetic$ConservedDamage";
const char* const kBlazing =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Blazing";
const char* const kBrimstone =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Brimstone";
const char* const kWornShortsword =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.WornShortsword";
const char* const kClothArmor =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.ClothArmor";
const char* const kWandOfMagicMissile =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfMagicMissile";
const char* const kHolyTome =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.HolyTome";

spd::Ref<testhero::TestHero> makeHero() {
	testhero::resetWorld();
	const spd::Ref<testhero::TestHero> h = spd::makeRef<testhero::TestHero>();
	game::Dungeon::hero = h;
	testhero::heroSlot() = h.get();
	game::Dungeon::setHeroCharProvider(&testhero::heroProvider);
	return h;
}

void giveTalent(Hero& h, Talent t, int32_t points) {
	if (h.talents.isEmpty()) {
		h.talents.add(spd::LinkedHashMap<Talent, int32_t>());
	}
	h.talents.get(0).put(t, points);
}

// A 9x9 open level, the hero at (4,4) = 40, one Rat at 41 = (5,4) in the
// cone, and the hero's FOV fully assigned so cell lookups never go out of
// bounds.
struct World {
	spd::Ref<Hero> hero;
	spd::Ref<testhero::TestLevel> level;
	spd::Ref<mobs::Rat> rat;
};

World makeWorld() {
	World w;
	w.hero = makeHero();
	w.level = testhero::makeOpenLevel(9, 9);
	w.hero->pos = 40;
	w.hero->HP = w.hero->HT = 20;
	w.level->heroFOV.assign(static_cast<size_t>(w.level->length()), 1);
	w.rat = spd::makeRef<mobs::Rat>();
	w.rat->pos = 41;
	w.rat->HP = w.rat->HT = 100;
	actors::Actor::add(w.rat);
	return w;
}

// The scene test needs a char whose Java identity IS Hero: Char::asHero() is an
// exact-class-name test and TestHero reports com.testhero.TestHero, which
// HeroSprite::update rejects as not a Hero. A plain Hero is what
// tests/scenes/test_game_scene.cpp uses too.
World makeSceneWorld() {
	World w;
	testhero::resetWorld();
	w.hero = spd::makeRef<Hero>();
	game::Dungeon::hero = w.hero;
	testhero::heroSlot() = w.hero.get();
	game::Dungeon::setHeroCharProvider(&testhero::heroProvider);
	w.level = testhero::makeOpenLevel(9, 9);
	w.hero->pos = 40;
	w.hero->HP = w.hero->HT = 20;
	w.level->heroFOV.assign(static_cast<size_t>(w.level->length()), 1);
	return w;
}

// The strike's cone: aim east from the hero, 2 cells, the normal elemental
// cone parameters. Its cells contain 41 and 42.
mech::ConeAOE makeCone(const Hero& hero) {
	const mech::Ballistica aim(hero.pos, 42, mech::Ballistica::WONT_STOP);
	return mech::ConeAOE(
	    aim, 2.0f, 65.0f,
	    mech::Ballistica::STOP_SOLID | mech::Ballistica::STOP_TARGET);
}

// ---------------------------------------------------------------------------
// 1. ElementalStrike::preAttackEffect
// ---------------------------------------------------------------------------

void testPreAttackEffects() {
	World w = makeWorld();
	mech::ConeAOE cone = makeCone(*w.hero);
	duelist::ElementalStrike strike;

	// Blocking: 6 shield per enemy hit, times powerMulti = 1.
	{
		items::weapon::enchantments::Blocking blocking;
		strike.preAttackEffect(cone, *w.hero, &blocking);
		const spd::Ref<buffs::Barrier> barrier =
			std::static_pointer_cast<buffs::Barrier>(w.hero->buff(kBarrier));
		check(barrier != nullptr, "Blocking attaches Barrier");
		checkEq(barrier != nullptr ? barrier->shielding() : -1, 6,
		        "Blocking shields 6 per enemy in the cone");
	}

	// Vampiric: round(2.5) = 3 HP, capped at HT-HP.
	{
		w.hero->HP = 10;
		items::weapon::enchantments::Vampiric vampiric;
		strike.preAttackEffect(cone, *w.hero, &vampiric);
		checkEq(w.hero->HP, 13, "Vampiric heals 2.5 per enemy, rounded");
	}

	// Sacrificial: the hero bleeds, for NormalFloat(5, 10) (Bleeding::set rolls
	// Random.NormalFloat(level/2f, level)).
	{
		items::weapon::curses::Sacrificial sacrificial;
		strike.preAttackEffect(cone, *w.hero, &sacrificial);
		const spd::Ref<buffs::Bleeding> bleed =
			std::static_pointer_cast<buffs::Bleeding>(w.hero->buff(kBleeding));
		check(bleed != nullptr, "Sacrificial bleeds the hero");
		const float lvl = bleed != nullptr ? bleed->level() : -1.0f;
		check(lvl >= 5.0f && lvl <= 10.0f,
		      "Sacrificial hero bleed is NormalFloat(5, 10)");
	}

	// Kinetic: the conserved damage is read into storedKineticDamage.
	{
		const spd::Ref<items::weapon::enchantments::Kinetic::ConservedDamage>
			conserved = buffs::Buff::affect<
				items::weapon::enchantments::Kinetic::ConservedDamage>(
				w.hero->shared_from_this(), kConservedDamage);
		conserved->setBonus(7);
		items::weapon::enchantments::Kinetic kinetic;
		strike.preAttackEffect(cone, *w.hero, &kinetic);
		checkEq(strike.storedKineticDamage, conserved->damageBonus(),
		        "Kinetic stores the conserved damage bonus");
	}

	// Directed Power: 0.30 * targetsHit * points.
	{
		giveTalent(*w.hero, Talent::DIRECTED_POWER, 2);
		strike.preAttackEffect(cone, *w.hero, nullptr);
		const spd::Ref<duelist::DirectedPowerTracker> tracker =
			std::static_pointer_cast<duelist::DirectedPowerTracker>(
				w.hero->buff(kDirectedPowerTracker));
		check(tracker != nullptr, "Directed Power attaches its tracker");
		const float want = 0.30f * 1.0f * 2.0f;
		checkBits(tracker != nullptr ? tracker->enchBoost : -1.0f, want,
		          "Directed Power boosts 30% per enemy per point");
	}
}

// ---------------------------------------------------------------------------
// 2. ElementalStrike::perCellEffect
// ---------------------------------------------------------------------------

void testPerCellEffects() {
	World w = makeWorld();
	mech::ConeAOE cone = makeCone(*w.hero);
	duelist::ElementalStrike strike;

	{
		items::weapon::enchantments::Blazing blazing;
		strike.perCellEffect(cone, &blazing);
		const spd::Class* const fire = spd::findClass(kFire);
		check(fire != nullptr, "Fire is registered");
		check(fire != nullptr && blobs::Blob::volumeAt(41, fire) > 0,
		      "Blazing seeds Fire in the cone");
	}
	{
		items::weapon::enchantments::Chilling chilling;
		strike.perCellEffect(cone, &chilling);
		const spd::Class* const freezing = spd::findClass(kFreezing);
		check(freezing != nullptr, "Freezing is registered");
		check(freezing != nullptr && blobs::Blob::volumeAt(41, freezing) > 0,
		      "Chilling seeds Freezing in the cone");
	}
	{
		items::weapon::enchantments::Shocking shocking;
		strike.perCellEffect(cone, &shocking);
		const spd::Class* const electricity = spd::findClass(kElectricity);
		check(electricity != nullptr, "Electricity is registered");
		check(electricity != nullptr &&
		          blobs::Blob::volumeAt(41, electricity) > 0,
		      "Shocking seeds Electricity in the cone");
	}
	{
		items::weapon::enchantments::Blooming blooming;
		strike.perCellEffect(cone, &blooming);
		const spd::Ref<buffs::CounterBuff> counter =
			std::static_pointer_cast<buffs::CounterBuff>(
				w.hero->buff(kFurrowCounter));
		check(counter != nullptr, "Blooming attaches the furrow counter");
		checkBits(counter != nullptr ? counter->count() : -1.0f, 1.0f,
		          "Blooming counts one use with an enemy present");
		// grassToPlace = round(8 * powerMulti) = 8; cells beyond that get
		// plain grass. The shuffle makes which cell gets which random, so the
		// counts are the deterministic assertion.
		int32_t highGrass = 0;
		int32_t grass = 0;
		for (const int32_t cell : cone.cells) {
			const int32_t terr = w.level->map[static_cast<size_t>(cell)];
			if (terr == game::levels::Terrain::HIGH_GRASS) {
				++highGrass;
			} else if (terr == game::levels::Terrain::GRASS) {
				++grass;
			}
		}
		const int32_t expectedHigh =
			cone.cells.size() < 8 ? static_cast<int32_t>(cone.cells.size())
			                     : 8;
		checkEq(highGrass, expectedHigh,
		        "Blooming grows 8 cells of high grass");
		checkEq(highGrass + grass,
		        static_cast<int32_t>(cone.cells.size()),
		        "every cone cell becomes grass");
	}
}

// ---------------------------------------------------------------------------
// 3. ElementalStrike::perCharEffect
// ---------------------------------------------------------------------------

void testPerCharEffects() {
	World w = makeWorld();
	mech::ConeAOE cone = makeCone(*w.hero);
	duelist::ElementalStrike strike;

	// no enchantment: flat hero damage
	{
		const int32_t before = w.rat->HP;
		strike.perCharEffect(cone, *w.hero, nullptr, nullptr);
		check(w.rat->HP < before,
		      "no enchantment damages the chars in the cone");
	}

	// Venomous: poison on the non-primary target
	{
		items::weapon::enchantments::Venomous venomous;
		strike.perCharEffect(cone, *w.hero, nullptr, &venomous);
		check(w.rat->buff(kPoison) != nullptr, "Venomous poisons the rat");
	}

	// Blooming: roots
	{
		items::weapon::enchantments::Blooming blooming;
		strike.perCharEffect(cone, *w.hero, nullptr, &blooming);
		check(w.rat->buff(kRoots) != nullptr, "Blooming roots the rat");
	}

	// Eldritch: terror pointing at the hero
	{
		items::weapon::enchantments::Eldritch eldritch;
		strike.perCharEffect(cone, *w.hero, nullptr, &eldritch);
		const spd::Ref<buffs::Terror> terror =
			std::static_pointer_cast<buffs::Terror>(w.rat->buff(kTerror));
		check(terror != nullptr, "Eldritch terrifies the rat");
		checkEq(terror != nullptr ? terror->object : -1, w.hero->id(),
		        "Eldritch terror points at the hero");
	}

	// Projecting: extra damage (a weapon is equipped so Hero::damageRoll takes
	// its real armed path).
	{
		w.hero->belongings.weapon_ =
			spd::makeRef<items::weapon::melee::WornShortsword>();
		const int32_t before = w.rat->HP;
		items::weapon::enchantments::Projecting projecting;
		strike.perCharEffect(cone, *w.hero, nullptr, &projecting);
		check(w.rat->HP < before, "Projecting damages the rat");
	}

	// Vorpal then Sacrificial: Bleeding::set rolls NormalFloat(level/2, level)
	// and only raises the level, so the ranges are the contract.
	{
		items::weapon::enchantments::Vorpal vorpal;
		strike.perCharEffect(cone, *w.hero, nullptr, &vorpal);
		spd::Ref<buffs::Bleeding> bleed =
			std::static_pointer_cast<buffs::Bleeding>(w.rat->buff(kBleeding));
		check(bleed != nullptr, "Vorpal bleeds the rat");
		const float vorpalLvl = bleed != nullptr ? bleed->level() : -1.0f;
		check(vorpalLvl >= 5.0f && vorpalLvl <= 10.0f,
		      "Vorpal bleed is NormalFloat(5, 10)");

		items::weapon::curses::Sacrificial sacrificial;
		strike.perCharEffect(cone, *w.hero, nullptr, &sacrificial);
		bleed = std::static_pointer_cast<buffs::Bleeding>(
			w.rat->buff(kBleeding));
		const float sacLvl = bleed != nullptr ? bleed->level() : -1.0f;
		check(sacLvl >= 6.0f && sacLvl <= 12.0f,
		      "Sacrificial bleed is NormalFloat(6, 12)");
		check(sacLvl >= vorpalLvl, "Sacrificial never lowers the bleed level");
	}

	// Kinetic: the stored damage splashes and is cleared, and the conserved
	// damage detaches when there is no primary target.
	{
		buffs::Buff::affect<items::weapon::enchantments::Kinetic::ConservedDamage>(
			w.hero->shared_from_this(), kConservedDamage);
		strike.storedKineticDamage = 10;
		const int32_t before = w.rat->HP;
		items::weapon::enchantments::Kinetic kinetic;
		strike.perCharEffect(cone, *w.hero, nullptr, &kinetic);
		checkEq(strike.storedKineticDamage, 0,
		        "Kinetic clears the stored damage");
		check(w.rat->HP < before, "Kinetic splashes the stored damage");
		check(w.hero->buff(kConservedDamage) == nullptr,
		      "Kinetic detaches the conserved damage without a target");
	}
}

// ---------------------------------------------------------------------------
// 4. MeleeWeapon::buffedLvl (the Twin Upgrades branch)
// ---------------------------------------------------------------------------

void testMeleeWeaponBuffedLvl() {
	World w = makeWorld();

	const spd::Ref<items::weapon::melee::WornShortsword> main =
		spd::makeRef<items::weapon::melee::WornShortsword>();
	const spd::Ref<items::weapon::melee::WornShortsword> off =
		spd::makeRef<items::weapon::melee::WornShortsword>();
	off->level(4);
	w.hero->belongings.weapon_ = main;
	w.hero->belongings.secondWep_ = off;

	checkEq(main->buffedLvl(), 0,
	        "buffedLvl without Twin Upgrades is the item level");

	giveTalent(*w.hero, Talent::TWIN_UPGRADES, 3);
	// tier 1 + (3 - 3) <= off's tier 1 and off's level 4 > main's 0.
	checkEq(main->buffedLvl(), 4,
	        "Twin Upgrades reads the other equipped melee weapon");
}

// ---------------------------------------------------------------------------
// 5. WndItemtypeSelect option lists
// ---------------------------------------------------------------------------

void testItemtypeOptions() {
	makeHero();
	game::Statistics::itemTypesDiscovered.clear();

	// Keep these TUs linked: they self-register at static-init time and
	// nothing else in this binary references their constructors, so a static
	// library would drop them and findClass() would return null (the
	// linker-anchor pattern MeleeWeapon.cpp documents).
	{
		const spd::Ref<items::armor::glyphs::Brimstone> brimstoneAnchor =
			spd::makeRef<items::armor::glyphs::Brimstone>();
		const spd::Ref<items::wands::WandOfMagicMissile> wandAnchor =
			spd::makeRef<items::wands::WandOfMagicMissile>();
		(void)brimstoneAnchor;
		(void)wandAnchor;
	}

	// Body Form: one enchantment and one glyph become a WornShortsword and a
	// ClothArmor carrying them.
	{
		const spd::Class* const blazing = spd::findClass(kBlazing);
		const spd::Class* const brimstone = spd::findClass(kBrimstone);
		check(blazing != nullptr, "Blazing is registered");
		check(brimstone != nullptr, "Brimstone is registered");
		game::Statistics::itemTypesDiscovered.add(blazing);
		game::Statistics::itemTypesDiscovered.add(brimstone);

		const spd::ArrayList<spd::Ref<items::Item>> options =
			windows::WndItemtypeSelect::buildOptions(spells::BodyForm::INSTANCE);
		checkEq(options.size(), 2,
		        "Body Form lists the discovered enchantment and glyph");
		if (options.size() == 2) {
			check(options.get(0)->isInstanceOf(kWornShortsword),
			      "the enchantment option is a WornShortsword");
			check(options.get(1)->isInstanceOf(kClothArmor),
			      "the glyph option is a ClothArmor");
			const spd::Ref<items::weapon::melee::MeleeWeapon> w =
				std::static_pointer_cast<items::weapon::melee::MeleeWeapon>(
					options.get(0));
			check(w->enchantment != nullptr &&
			          std::strcmp(w->enchantment->javaClassName(),
			                      blazing->name) == 0,
			      "the WornShortsword carries Blazing");
		}
		game::Statistics::itemTypesDiscovered.clear();
	}

	// Mind Form: a discovered wand is returned as-is.
	{
		const spd::Class* const wand = spd::findClass(kWandOfMagicMissile);
		check(wand != nullptr, "WandOfMagicMissile is registered");
		game::Statistics::itemTypesDiscovered.add(wand);
		const spd::ArrayList<spd::Ref<items::Item>> options =
			windows::WndItemtypeSelect::buildOptions(spells::MindForm::INSTANCE);
		checkEq(options.size(), 1, "Mind Form lists the discovered wand");
		if (options.size() == 1) {
			check(options.get(0)->isInstanceOf(kWandOfMagicMissile),
			      "the Mind Form option is the WandOfMagicMissile");
		}
		game::Statistics::itemTypesDiscovered.clear();
	}

	// Spirit Form: HolyTome is filtered out of the artifact list.
	{
		const spd::Class* const tome = spd::findClass(kHolyTome);
		check(tome != nullptr, "HolyTome is registered");
		game::Statistics::itemTypesDiscovered.add(tome);
		const spd::ArrayList<spd::Ref<items::Item>> options =
			windows::WndItemtypeSelect::buildOptions(
				spells::SpiritForm::INSTANCE);
		checkEq(options.size(), 0,
		        "Spirit Form removes the HolyTome from the artifacts");
		game::Statistics::itemTypesDiscovered.clear();
	}
}

// ---------------------------------------------------------------------------
// 6. ArmorAbility::use through GameScene::selectCell, and the form-cast window
// ---------------------------------------------------------------------------

class RecordingAbility : public abilities::ArmorAbility {
public:
	const char* javaClassName() const override {
		return "com.testwave40.RecordingAbility";
	}
	std::vector<Talent> talents() override { return {}; }
	spd::String targetingPrompt() override {
		return spd::String("Pick a cell");
	}

	int32_t lastCell = -2;
	int32_t lastNonNull = -2;
	int32_t cancelCount = 0;

protected:
	void activate(items::armor::ClassArmor& armor, Hero& target,
	              int32_t cell) override {
		(void)armor;
		(void)target;
		lastCell = cell;
		if (cell == -1) {
			++cancelCount;
		} else {
			lastNonNull = cell;
		}
	}
};

void sendKey(int code, bool pressed) {
	spd::game::com::watabou::input::KeyEvent::addKeyEvent(code, pressed);
	spd::game::com::watabou::input::KeyEvent::processKeyEvents();
}

void testTargetedAbilityUseAndFormCast() {
	// Boot a real GameScene exactly like tests/scenes/test_game_scene.cpp.
	// A plain Hero: HeroSprite::update() casts its linked char to Hero by
	// exact class name (Char::asHero()).
	World w = makeSceneWorld();
	w.hero->ready_ = true;
	game::Dungeon::observe();

	scenes::GameScene::setFallbackSceneFactory(nullptr);

	noosa::Game game(&scenes::GameScene::createScene, 480, 320);
	game.create();
	game.setFrameDelta(1.0f / 60.0f);
	for (int frame = 0; frame < 40; ++frame) {
		game.render();
	}

	check(scenes::GameScene::scene != nullptr, "the GameScene boots");
	if (scenes::GameScene::scene == nullptr) {
		game.destroy();
		return;
	}

	const spd::Ref<items::armor::WarriorArmor> armor =
		spd::makeRef<items::armor::WarriorArmor>();
	const spd::Ref<RecordingAbility> first =
		spd::makeRef<RecordingAbility>();

	// The hero has to be ready for CellSelector::select to accept a cell.
	w.hero->ready_ = true;

	first->use(*armor, *w.hero);
	check(scenes::GameScene::cellSelector() != nullptr,
	      "selectCell needs the scene's selector");
	check(scenes::GameScene::cellSelectorPrompt().equals(
	          spd::String("Pick a cell")),
	      "selectCell records the ability's targeting prompt");
	check(scenes::GameScene::cellSelector() != nullptr &&
	          scenes::GameScene::cellSelector()->listener != nullptr,
	      "selectCell installs the ability's listener");

	// A fake selected cell: CellSelector::select runs the listener, then
	// GameScene::ready() cancels it with onSelect(null) (Java's flow).
	const spd::Ref<scenes::CellSelector> selector =
		scenes::GameScene::cellSelector();
	selector->select(42, spd::game::com::watabou::input::PointerEvent::LEFT);
	checkEq(first->lastNonNull, 42,
	        "the selected cell reaches activate()");
	checkEq(first->cancelCount, 1,
	        "ready() cancels the listener after the selection");

	// Replacing a pending listener cancels it first.
	const spd::Ref<RecordingAbility> second =
		spd::makeRef<RecordingAbility>();
	first->use(*armor, *w.hero);
	second->use(*armor, *w.hero);
	checkEq(first->cancelCount, 2,
	        "a new selectCell cancels the previous listener");

	// ready() restores the default listener; the prompt is cleared.
	scenes::GameScene::ready();
	check(scenes::GameScene::cellSelectorPrompt().isEmpty(),
	      "ready() clears the targeting prompt");

	// Form cast: Body Form shows WndItemtypeSelect on the live scene.
	const spd::Ref<items::artifacts::HolyTome> tome =
		spd::makeRef<items::artifacts::HolyTome>();
	spells::BodyForm::INSTANCE.onCast(*tome, *w.hero);
	check(scenes::GameScene::showingWindow(),
	      "Body Form's onCast shows the item-type window");

	sendKey(HAL_ACT_BACK, true);
	check(!scenes::GameScene::showingWindow(),
	      "the back key closes the item-type window");

	game.destroy();
	check(scenes::GameScene::scene == nullptr,
	      "destroy() clears the active scene");
	testhero::resetWorld();
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	hal_display_init(480, 320);

	testPreAttackEffects();
	testPerCellEffects();
	testPerCharEffects();
	testMeleeWeaponBuffedLvl();
	testItemtypeOptions();
	testTargetedAbilityUseAndFormCast();

	std::printf("%d checks, %d failures\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
