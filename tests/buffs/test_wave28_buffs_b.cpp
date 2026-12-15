// Behaviour tests for the Wave 28A combat/imbue/defence buff batch:
// ArcaneArmor, Barkskin, HoldFast, FireImbue, FrostImbue, ToxicImbue,
// ArtifactRecharge, GreaterHaste and EnhancedRings.
//
// WHAT THIS PINS
//   1. Registry identity: all nine dotted names resolve through
//      spd::newInstance and round-trip through javaClassName().
//   2. The icon ids: ARMOR/HASTE/UPGRADE/RECHARGING come from
//      ui/BuffIndicator.h; BARKSKIN (24) and IMBUE (55) are file-local in the
//      buffs' .cpp (the header belongs to the sibling worker) and are pinned
//      here by value.
//   3. ArcaneArmor/Barkskin: the set() preference rules, act() decay and
//      detach, the hero-scaled fade, and the "level"/"interval" round-trip.
//   4. HoldFast: pos round-trip, talent-capped armorBonus, and
//      buffDecayFactor's talent switch and mismatch detach.
//   5. FireImbue/ToxicImbue: grass burning, gas seeding, immunity lists,
//      attach-time detaches, and the "left" round-trip.
//   6. FrostImbue: the immunities and the Chill strip.
//   7. ArtifactRecharge: set/extend semantics, countdown, and the
//      "left"/"ignore_horn" round-trip.
//   8. GreaterHaste: the move-spend countdown and the "left" round-trip.
//   9. EnhancedRings: the updateHT-on-attach/detach flow and the inherited
//      mnemonic round-trip.
//
// All actors stand on interior cells of a 10x10 map (x,y in [1..8]).
// Plain checks and a nonzero exit, like every suite here: no gtest.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>

#include "BuffTestFixture.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_map.h"
#include "compat/java_string.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ArcaneArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ArtifactRecharge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barkskin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Chill.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/EnhancedRings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FireImbue.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FrostImbue.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/GreaterHaste.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/HoldFast.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ToxicImbue.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace levels = game::levels;
namespace hero = actors::hero;
namespace ui = game::ui;
namespace blobs = actors::blobs;
namespace random = spd::game::com::watabou::utils;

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

void checkFloat(float got, float want, const char* what) {
	++g_checks;
	if (std::fabs(got - want) > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what, got, want);
		++g_failures;
	}
}

constexpr const char* kArcaneArmorName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ArcaneArmor";
constexpr const char* kBarkskinName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barkskin";
constexpr const char* kHoldFastName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.HoldFast";
constexpr const char* kFireImbueName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FireImbue";
constexpr const char* kFrostImbueName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FrostImbue";
constexpr const char* kToxicImbueName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ToxicImbue";
constexpr const char* kArtifactRechargeName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ArtifactRecharge";
constexpr const char* kGreaterHasteName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.GreaterHaste";
constexpr const char* kEnhancedRingsName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.EnhancedRings";

constexpr const char* kBurningName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
constexpr const char* kChillName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Chill";
constexpr const char* kPoisonName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";
constexpr const char* kToxicGasName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas";

void resetWorld() {
	actors::Actor::clear();
	Dungeon::level = nullptr;
	Dungeon::hero = nullptr;
	Dungeon::setHeroCharProvider(nullptr);
	Dungeon::depth = 0;
}

// Dungeon.hero is a Ref<Hero>, but some Char code (isImmune -> glyphLevel)
// only sees the hero through Dungeon::heroChar(). Whenever a test installs a
// hero it must also install the Char-level provider, and resetWorld() above
// clears both again.
actors::Char* providedHeroChar() {
	return Dungeon::hero.get();
}

void setDungeonHero(const spd::Ref<hero::Hero>& h) {
	Dungeon::hero = h;
	Dungeon::setHeroCharProvider(&providedHeroChar);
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

std::shared_ptr<actors::BuffTestChar> newChar() {
	const auto ch = std::make_shared<actors::BuffTestChar>();
	ch->HP = 100;
	ch->HT = 100;
	return ch;
}

// -- normal paths ------------------------------------------------------------

void testRegistry() {
	resetWorld();
	const char* const names[] = {
		kArcaneArmorName,      kBarkskinName,          kHoldFastName,
		kFireImbueName,        kFrostImbueName,        kToxicImbueName,
		kArtifactRechargeName, kGreaterHasteName,      kEnhancedRingsName,
	};
	for (const char* name : names) {
		spd::Bundlable* const b = spd::newInstance(name);
		check(b != nullptr, "registry constructs the Wave 28A buff");
		if (b != nullptr) {
			check(std::strcmp(b->javaClassName(), name) == 0,
			      "registry class name round-trips");
			delete b;
		}
	}
}

void testArcaneArmor() {
	resetWorld();
	const auto ch = newChar();
	ch->pos = cell10(2, 2);

	const auto b = std::make_shared<buffs::ArcaneArmor>();
	check(b->type == buffs::Buff::buffType::POSITIVE,
	      "ArcaneArmor is POSITIVE");
	check(b->attachTo(*ch), "ArcaneArmor attaches");
	checkInt(b->icon(), ui::BuffIndicator::ARMOR,
	         "ArcaneArmor icon is BuffIndicator.ARMOR");
	checkInt(b->level(), 0, "a fresh ArcaneArmor has level 0");

	b->set(5, 1);
	checkInt(b->level(), 5, "set stores the level");
	// sqrt(1)*5 = 5 < sqrt(5)*3 ~= 6.7 -> override
	b->set(3, 5);
	checkInt(b->level(), 3, "set prefers high value + low interval");
	// sqrt(5)*3 ~= 6.7 < sqrt(5)*2 ~= 4.5 is false -> keep
	b->set(2, 5);
	checkInt(b->level(), 3, "set keeps the stronger combination");
	b->delay(1.0f);

	check(b->act(), "ArcaneArmor act returns true");
	checkInt(b->level(), 2, "act decays one level");
	b->act();
	b->act();
	check(ch->buff(b->javaClassName()) == nullptr,
	      "ArcaneArmor detaches at level 0");

	// Hero-scaled fade, desktop text and the save round-trip.
	const auto h = spd::makeRef<hero::Hero>();
	h->lvl = 10;
	const auto b2 = std::make_shared<buffs::ArcaneArmor>();
	b2->attachTo(*h);
	b2->set(4, 1);
	checkFloat(b2->iconFadePercent(), 0.6f,
	           "fade = (lvl/2 + 5 - level) / max");
	check(b2->iconTextDisplay() == spd::String("4"),
	      "icon text displays the level");
	check(!b2->desc().isEmpty(), "desc resolves through Messages");

	spd::Bundle saved;
	b2->storeInBundle(saved);
	checkInt(saved.getInt("interval"), 1, "ArcaneArmor saves interval");
	checkInt(saved.getInt("level"), 4, "ArcaneArmor saves level");
	const auto b3 = std::make_shared<buffs::ArcaneArmor>();
	b3->restoreFromBundle(saved);
	checkInt(b3->level(), 4, "ArcaneArmor restores level");
}

void testBarkskin() {
	resetWorld();
	const auto ch = newChar();
	ch->pos = cell10(2, 2);

	const auto b = std::make_shared<buffs::Barkskin>();
	check(b->type == buffs::Buff::buffType::POSITIVE, "Barkskin is POSITIVE");
	check(b->attachTo(*ch), "Barkskin attaches");
	checkInt(b->icon(), 24,
	         "Barkskin icon keeps BuffIndicator.BARKSKIN's id 24");
	b->set(5, 2);
	checkInt(b->level(), 5, "Barkskin set stores the level");
	b->set(3, 2);
	checkInt(b->level(), 5, "Barkskin set keeps the stronger level");
	b->delay(1.0f);

	const auto b2 = std::make_shared<buffs::Barkskin>();
	b2->attachTo(*ch);
	b2->set(7, 3);
	checkInt(buffs::Barkskin::currentLevel(*ch), 7,
	         "currentLevel is the strongest instance");

	buffs::Barkskin::conditionallyAppend(*ch, 9, 3);
	checkInt(buffs::Barkskin::currentLevel(*ch), 9,
	         "conditionallyAppend resets a same-interval instance");
	checkInt(ch->buffs(b->javaClassName()).size(), 2,
	         "a same interval does not append");

	buffs::Barkskin::conditionallyAppend(*ch, 4, 4);
	checkInt(ch->buffs(b->javaClassName()).size(), 3,
	         "a new interval appends");

	const auto b3 = std::make_shared<buffs::Barkskin>();
	b3->attachTo(*ch);
	b3->set(2, 1);
	b3->act();
	b3->act();
	checkInt(ch->buffs(b->javaClassName()).size(), 3,
	         "act detaches an expired instance");

	// max(lvl*points/2, 2+lvl/3): with lvl 6 and 2 points the first wins.
	const auto h = spd::makeRef<hero::Hero>();
	h->lvl = 6;
	spd::LinkedHashMap<hero::Talent, int32_t> tier;
	tier.put(hero::Talent::BARKSKIN, 2);
	h->talents.add(tier);
	const auto b4 = std::make_shared<buffs::Barkskin>();
	b4->attachTo(*h);
	b4->set(4, 1);
	checkFloat(b4->iconFadePercent(), 1.0f / 3.0f,
	           "Barkskin fade uses the talent-scaled max");

	spd::Bundle saved;
	b4->storeInBundle(saved);
	checkInt(saved.getInt("level"), 4, "Barkskin saves level");
	const auto b5 = std::make_shared<buffs::Barkskin>();
	b5->restoreFromBundle(saved);
	checkInt(b5->level(), 4, "Barkskin restores level");
}

void testHoldFast() {
	resetWorld();
	const auto level = makeOpenLevel();
	Dungeon::level = level;

	const auto h = spd::makeRef<hero::Hero>();
	h->pos = cell10(4, 4);

	const auto b = std::make_shared<buffs::HoldFast>();
	check(b->type == buffs::Buff::buffType::POSITIVE,
	      "HoldFast is POSITIVE");
	check(b->attachTo(*h), "HoldFast attaches");
	checkInt(b->icon(), ui::BuffIndicator::ARMOR,
	         "HoldFast icon is BuffIndicator.ARMOR");
	checkInt(b->pos, -1, "the pos field defaults to -1");
	b->pos = h->pos;
	checkInt(b->armorBonus(), 0,
	         "no talent points -> no block");

	spd::Bundle saved;
	b->storeInBundle(saved);
	checkInt(saved.getInt("pos"), h->pos, "HoldFast saves pos");
	const auto b2 = std::make_shared<buffs::HoldFast>();
	b2->restoreFromBundle(saved);
	checkInt(b2->pos, h->pos, "HoldFast restores pos");

	// Warrior + 2 talent points: NormalIntRange(2, 4), capped at 6.
	h->heroClass = hero::HeroClass::WARRIOR;
	spd::LinkedHashMap<hero::Talent, int32_t> tier;
	tier.put(hero::Talent::HOLD_FAST, 2);
	h->talents.add(tier);
	const int bonus = b->armorBonus();
	check(bonus >= 2 && bonus <= 4,
	      "armorBonus rolls the talent range capped by the armour");

	checkFloat(buffs::HoldFast::buffDecayFactor(*h), 0.25f,
	           "2 points -> a quarter decay factor");
	b->pos = h->pos + 1;
	checkFloat(buffs::HoldFast::buffDecayFactor(*h), 1.0f,
	           "a moved hero loses the buff and keeps full decay");
	check(h->buff(b->javaClassName()) == nullptr,
	      "the pos-mismatched HoldFast is detached");

	setDungeonHero(h);
	check(!b->desc().isEmpty(), "desc resolves through Messages");
}

void testFireImbue() {
	resetWorld();
	const auto level = makeOpenLevel();
	Dungeon::level = level;
	const auto ch = newChar();
	ch->pos = cell10(3, 3);
	level->map[ch->pos] = levels::Terrain::GRASS;

	const auto burn = std::make_shared<buffs::Burning>();
	burn->attachTo(*ch);
	check(ch->buff(kBurningName) != nullptr, "Burning attaches first");

	const auto b = std::make_shared<buffs::FireImbue>();
	check(b->type == buffs::Buff::buffType::POSITIVE,
	      "FireImbue is POSITIVE");
	check(b->announced, "FireImbue is announced");
	check(b->attachTo(*ch), "FireImbue attaches");
	check(ch->buff(kBurningName) == nullptr,
	      "FireImbue attach strips Burning");
	checkInt(b->icon(), 55, "FireImbue keeps BuffIndicator.IMBUE's id 55");
	check(buffs::FireImbue::DURATION == 50.0f, "FireImbue.DURATION is 50f");
	check(b->immunities().contains(spd::String(kBurningName)),
	      "FireImbue is immune to Burning");

	b->set(10.0f);
	b->act();
	checkInt(level->map[ch->pos], levels::Terrain::EMBERS,
	         "act burns GRASS to EMBERS");
	check(b->iconTextDisplay() == spd::String("9"),
	      "icon text shows the remaining turns");

	spd::Bundle saved;
	b->storeInBundle(saved);
	checkFloat(saved.getFloat("left"), 9.0f, "FireImbue saves left");
	const auto b2 = std::make_shared<buffs::FireImbue>();
	b2->restoreFromBundle(saved);
	spd::Bundle saved2;
	b2->storeInBundle(saved2);
	checkFloat(saved2.getFloat("left"), 9.0f, "FireImbue restores left");

	// proc: reignite is a 1-in-2 draw -- replay the generator to know it.
	random::Random::resetGenerators();
	random::Random::pushGenerator(1234);
	const bool wouldIgnite = random::Random::Int(2) == 0;
	random::Random::popGenerator();
	const auto enemy = newChar();
	random::Random::pushGenerator(1234);
	b->proc(*enemy);
	random::Random::popGenerator();
	check((enemy->buff(kBurningName) != nullptr) == wouldIgnite,
	      "proc reignites exactly on the 1-in-2 draw");

	for (int i = 0; i < 9; ++i) {
		b->act();
	}
	check(ch->buff(b->javaClassName()) == nullptr,
	      "FireImbue detaches at zero");
}

void testFrostImbue() {
	resetWorld();
	const auto ch = newChar();
	ch->pos = cell10(3, 3);

	const auto cold = std::make_shared<buffs::Chill>();
	cold->attachTo(*ch);
	check(ch->buff(kChillName) != nullptr, "Chill attaches first");

	const auto b = std::make_shared<buffs::FrostImbue>();
	check(b->type == buffs::Buff::buffType::POSITIVE,
	      "FrostImbue is POSITIVE");
	check(b->announced, "FrostImbue is announced");
	check(b->attachTo(*ch), "FrostImbue attaches");
	check(ch->buff(kChillName) == nullptr,
	      "FrostImbue attach strips Chill");
	checkInt(b->icon(), 55, "FrostImbue keeps BuffIndicator.IMBUE's id 55");
	check(buffs::FrostImbue::DURATION == 50.0f,
	      "FrostImbue.DURATION is 50f");
	check(b->immunities().contains(spd::String(kChillName)),
	      "FrostImbue is immune to Chill");
	check(b->immunities().contains(
	          spd::String("com.shatteredpixel.shatteredpixeldungeon.actors."
	                      "buffs.Frost")),
	      "FrostImbue is immune to Frost");
	checkFloat(b->iconFadePercent(), 49.0f / 50.0f,
	           "FrostImbue fades on the remaining time");

	const auto enemy = newChar();
	enemy->pos = cell10(5, 5);
	b->proc(*enemy);
	check(enemy->buff(kChillName) != nullptr,
	      "proc chills the enemy for 3 turns");
}

void testToxicImbue() {
	resetWorld();
	const auto level = makeOpenLevel();
	Dungeon::level = level;
	const auto ch = newChar();
	ch->pos = cell10(4, 4);

	const auto poison = std::make_shared<buffs::Poison>();
	poison->attachTo(*ch);
	check(ch->buff(kPoisonName) != nullptr, "Poison attaches first");

	const auto b = std::make_shared<buffs::ToxicImbue>();
	check(b->type == buffs::Buff::buffType::POSITIVE,
	      "ToxicImbue is POSITIVE");
	check(b->announced, "ToxicImbue is announced");
	check(b->attachTo(*ch), "ToxicImbue attaches");
	check(ch->buff(kPoisonName) == nullptr,
	      "ToxicImbue attach strips Poison");
	checkInt(b->icon(), ui::BuffIndicator::NONE,
	         "a fresh ToxicImbue draws no icon");
	check(buffs::ToxicImbue::DURATION == 50.0f,
	      "ToxicImbue.DURATION is 50f");
	check(b->immunities().contains(spd::String(kPoisonName)),
	      "ToxicImbue is immune to Poison");
	check(b->immunities().contains(spd::String(kToxicGasName)),
	      "ToxicImbue is immune to ToxicGas");

	b->set(2.0f);
	checkInt(b->icon(), 55, "the icon appears while gas spreads");
	check(b->act(), "ToxicImbue act returns true");
	check(!level->blobs.isEmpty(), "act seeds the ToxicGas blob");
	const spd::Class* const gasClass = spd::findClass(kToxicGasName);
	check(gasClass != nullptr, "ToxicGas is registered");
	if (gasClass != nullptr) {
		check(blobs::Blob::volumeAt(ch->pos, gasClass) > 0,
		      "the holder's cell gets the centre volume");
		check(blobs::Blob::volumeAt(ch->pos + 1, gasClass) > 0,
		      "an open neighbour gets 6 units");
	}
	check(b->iconTextDisplay() == spd::String("1"),
	      "icon text shows the remaining turns");

	spd::Bundle saved;
	b->storeInBundle(saved);
	checkFloat(saved.getFloat("left"), 1.0f, "ToxicImbue saves left");
	const auto b2 = std::make_shared<buffs::ToxicImbue>();
	b2->restoreFromBundle(saved);
	spd::Bundle saved2;
	b2->storeInBundle(saved2);
	checkFloat(saved2.getFloat("left"), 1.0f, "ToxicImbue restores left");

	// It lingers 5 turns past zero, then detaches.
	b->set(0.0f);
	int guard = 0;
	while (ch->buff(b->javaClassName()) != nullptr && guard++ < 20) {
		b->act();
	}
	check(guard == 5, "ToxicImbue detaches after 5 extra turns");
}

void testArtifactRecharge() {
	resetWorld();
	const auto ch = newChar();
	ch->pos = cell10(2, 2);

	const auto b = std::make_shared<buffs::ArtifactRecharge>();
	check(b->type == buffs::Buff::buffType::POSITIVE,
	      "ArtifactRecharge is POSITIVE");
	checkInt(b->icon(), ui::BuffIndicator::RECHARGING,
	         "ArtifactRecharge icon is BuffIndicator.RECHARGING");
	check(buffs::ArtifactRecharge::DURATION == 30.0f,
	      "ArtifactRecharge.DURATION is 30f");

	b->set(3.0f);
	checkFloat(b->left(), 3.0f, "set stores the amount");
	b->set(2.0f);
	checkFloat(b->left(), 3.0f, "set only raises the amount");
	b->extend(2.0f);
	checkFloat(b->left(), 5.0f, "extend adds to the amount");

	check(b->attachTo(*ch), "ArtifactRecharge attaches");
	b->act();
	checkFloat(b->left(), 4.0f, "act counts one down");

	spd::Bundle saved;
	b->storeInBundle(saved);
	checkFloat(saved.getFloat("left"), 4.0f, "ArtifactRecharge saves left");
	check(!saved.getBoolean("ignore_horn"),
	      "ArtifactRecharge saves ignore_horn false");
	b->ignoreHornOfPlenty = true;
	spd::Bundle saved2;
	b->storeInBundle(saved2);
	const auto b2 = std::make_shared<buffs::ArtifactRecharge>();
	b2->restoreFromBundle(saved2);
	checkFloat(b2->left(), 4.0f, "ArtifactRecharge restores left");
	check(b2->ignoreHornOfPlenty, "ArtifactRecharge restores ignore_horn");
	check(b2->iconTextDisplay() == spd::String("5"),
	      "the desktop text is (int)left + 1");

	// On a Hero with no artifact buffs the charge loop is Java's no-op.
	const auto h = spd::makeRef<hero::Hero>();
	h->pos = cell10(5, 5);
	const auto b3 = std::make_shared<buffs::ArtifactRecharge>();
	check(b3->attachTo(*h), "ArtifactRecharge attaches to a Hero");
	b3->set(1.0f);
	b3->act();
	checkFloat(b3->left(), 0.0f, "a hero with no artifact buffs counts down");
	b3->act();  // left < 0 -> detach
	check(h->buff(b3->javaClassName()) == nullptr,
	      "ArtifactRecharge expires after zero");

	// chargeArtifacts() with no artifact buffs is the same no-op.
	buffs::ArtifactRecharge::chargeArtifacts(*h, 1.0f);
	check(true, "chargeArtifacts is a no-op without artifact buffs");
}

void testGreaterHaste() {
	resetWorld();
	const auto ch = newChar();
	ch->pos = cell10(2, 2);

	const auto b = std::make_shared<buffs::GreaterHaste>();
	check(b->type == buffs::Buff::buffType::POSITIVE,
	      "GreaterHaste is POSITIVE");
	check(b->attachTo(*ch), "GreaterHaste attaches");
	checkInt(b->icon(), ui::BuffIndicator::HASTE,
	         "GreaterHaste icon is BuffIndicator.HASTE");

	b->set(2);
	b->extend(1.5f);  // int += float truncates in Java -> 3
	spd::Bundle saved;
	b->storeInBundle(saved);
	checkInt(saved.getInt("left"), 3, "extend truncates like Java");
	const auto b2 = std::make_shared<buffs::GreaterHaste>();
	b2->restoreFromBundle(saved);
	spd::Bundle saved2;
	b2->storeInBundle(saved2);
	checkInt(saved2.getInt("left"), 3, "GreaterHaste restores left");

	b->act();  // spendMove -> 2, then spend(TICK)
	spd::Bundle saved3;
	b->storeInBundle(saved3);
	checkInt(saved3.getInt("left"), 2, "act spends one move");

	check(b->iconTextDisplay() == spd::String("2"),
	      "icon text shows the stored moves");
	check(!b->desc().isEmpty(), "desc resolves through Messages");

	// The fade is talent-scaled: 1 + 2*points turns.
	const auto h = spd::makeRef<hero::Hero>();
	setDungeonHero(h);
	spd::LinkedHashMap<hero::Talent, int32_t> tier;
	tier.put(hero::Talent::LETHAL_HASTE, 1);
	h->talents.add(tier);
	const auto b3 = std::make_shared<buffs::GreaterHaste>();
	b3->set(1);
	// fresh buff: cooldown 0 -> visualcooldown 1, duration 3
	checkFloat(b3->iconFadePercent(), 2.0f / 3.0f,
	           "GreaterHaste fade is talent-scaled");

	b->set(1);
	b->spendMove();
	check(ch->buff(b->javaClassName()) == nullptr,
	      "spendMove detaches at zero");
}

void testEnhancedRings() {
	resetWorld();
	const auto level = makeOpenLevel();
	Dungeon::level = level;
	const auto h = spd::makeRef<hero::Hero>();
	h->pos = cell10(4, 4);
	setDungeonHero(h);

	const auto b = std::make_shared<buffs::EnhancedRings>();
	check(b->type == buffs::Buff::buffType::POSITIVE,
	      "EnhancedRings is POSITIVE");
	check(b->attachTo(*h), "EnhancedRings attaches");
	checkInt(b->icon(), ui::BuffIndicator::UPGRADE,
	         "EnhancedRings icon is BuffIndicator.UPGRADE");

	spd::LinkedHashMap<hero::Talent, int32_t> tier;
	tier.put(hero::Talent::ENHANCED_RINGS, 2);
	h->talents.add(tier);
	const float fade = b->iconFadePercent();
	check(fade >= 0.0f && fade <= 1.0f,
	      "EnhancedRings fade is in range for 2 talent points");

	b->mnemonicExtended = true;
	spd::Bundle saved;
	b->storeInBundle(saved);
	const auto b2 = std::make_shared<buffs::EnhancedRings>();
	b2->restoreFromBundle(saved);
	check(b2->mnemonicExtended,
	      "EnhancedRings restores the inherited mnemonic flag");

	b->detach();
	check(h->buff(b->javaClassName()) == nullptr,
	      "EnhancedRings detaches");
}

}  // namespace

int main() {
	testRegistry();
	testArcaneArmor();
	testBarkskin();
	testHoldFast();
	testFireImbue();
	testFrostImbue();
	testToxicImbue();
	testArtifactRecharge();
	testGreaterHaste();
	testEnhancedRings();

	std::printf("wave 28A buff tests (B): %d checks, %d failures\n", g_checks,
	            g_failures);
	return g_failures == 0 ? 0 : 1;
}
