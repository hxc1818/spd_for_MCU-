// Headless test for the Wave 28A bomb family:
//   ArcaneBomb, Firebomb, FlashBangBomb, FrostBomb, HolyBomb, Noisemaker,
//   RegrowthBomb, ShrapnelBomb, SmokeBomb, WoollyBomb.
//
// WHAT THIS PINS
//   * identity: javaClassName()/isInstanceOf()/messageClass() for every bomb
//     and the nested Noisemaker$NoisemakerFuse / ArcaneBomb$ArcaneBombFuse
//     save ids, plus Messages name/desc resolution;
//   * explosionRange() (2, except Regrowth 3 and Shrapnel 8) and value()
//     (50/60/70 per quantity, depending on the bomb);
//   * the special effect of every bomb:
//       - Firebomb seeds Fire (2 in a pit, 10 elsewhere);
//       - FrostBomb seeds Freezing and applies Frost;
//       - SmokeBomb seeds SmokeScreen with the 1000-volume budget;
//       - FlashBangBomb damages and paralyses;
//       - HolyBomb deals extra damage to an UNDEAD target (same RNG seed as a
//         plain Bomb, so the comparison is deterministic);
//       - ArcaneBomb is non-destructive, pierces armor and reaches 2 cells;
//       - ShrapnelBomb is non-destructive and hits through an 8-range FOV;
//       - RegrowthBomb seeds Regrowth, cures/heals an ally (no plant
//         candidates on water);
//       - WoollyBomb spawns Sheep;
//       - Noisemaker's fuse arms on the first trigger, refuses freeze once
//         armed, ticks the alarm and only explodes on a second trigger;
//   * bundle round-trips: Item fields for all ten, plus NoisemakerFuse's
//     "left"/"triggered" and its rebound bomb pointer.
//
// Every map is 9x9 and every actor sits on an interior cell: Level's border is
// solid. No gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "compat/compat.h"
#include "compat/java_string.h"
#include "compat/java_list.h"
#include "compat/java_math.h"
#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Sheep.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/ArcaneBomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Firebomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/FlashBangBomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/FrostBomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/HolyBomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Noisemaker.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/RegrowthBomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/ShrapnelBomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/SmokeBomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/WoollyBomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace bombs = spdn::items::bombs;
namespace items = spdn::items;
namespace levels = spdn::levels;
namespace actors = spdn::actors;
namespace mobs = actors::mobs;
namespace wutils = spd::game::com::watabou::utils;

const char* const kBombName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Bomb";
const char* const kItemName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kArcaneName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.ArcaneBomb";
const char* const kArcaneFuseName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.ArcaneBomb$"
	"ArcaneBombFuse";
const char* const kFirebombName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Firebomb";
const char* const kFlashBangName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.FlashBangBomb";
const char* const kFrostBombName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.FrostBomb";
const char* const kHolyBombName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.HolyBomb";
const char* const kNoisemakerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Noisemaker";
const char* const kNoisemakerFuseName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Noisemaker$"
	"NoisemakerFuse";
const char* const kRegrowthBombName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.RegrowthBomb";
const char* const kShrapnelBombName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.ShrapnelBomb";
const char* const kSmokeBombName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.SmokeBomb";
const char* const kWoollyBombName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.WoollyBomb";

const char* const kFireBlob =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kFreezingBlob =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Freezing";
const char* const kSmokeScreenBlob =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.SmokeScreen";
const char* const kRegrowthBlob =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Regrowth";
const char* const kFrostBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Frost";
const char* const kParalysisBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";
const char* const kHealingBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Healing";
const char* const kSheepName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Sheep";

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const std::string& what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what.c_str());
		++g_failures;
	}
}

void checkEq(long long got, long long want, const std::string& what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n",
		             what.c_str(), got, want);
		++g_failures;
	}
}

void checkStr(const std::string& got, const char* want,
              const std::string& what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n",
		             what.c_str(), got.c_str(), want);
		++g_failures;
	}
}

// ---------------------------------------------------------------------------
// Level/world scaffolding (same shape as test_bomb.cpp)
// ---------------------------------------------------------------------------

class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.levels."
		       "TestWave28BombLevel";
	}

	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// Saves/restores the Dungeon statics every case touches. Actor::clear() also
// makes findChar()/the scheduler deterministic per case.
struct WorldScope {
	spd::Ref<levels::Level> oldLevel;
	spd::Ref<spdn::actors::hero::Hero> oldHero;
	int32_t oldDepth;

	WorldScope()
	    : oldLevel(spdn::Dungeon::level),
	      oldHero(spdn::Dungeon::hero),
	      oldDepth(spdn::Dungeon::depth) {
		actors::Actor::clear();
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::depth = 1;
		spdn::Dungeon::setHeroCharProvider(nullptr);
	}

	~WorldScope() {
		actors::Actor::clear();
		spdn::Dungeon::level = oldLevel;
		spdn::Dungeon::hero = oldHero;
		spdn::Dungeon::depth = oldDepth;
		spdn::Dungeon::setHeroCharProvider(nullptr);
	}
};

spd::Ref<TestLevel> installLevel(int w = 9, int h = 9) {
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(w, h);
	for (int32_t& tile : level->map) {
		tile = levels::Terrain::EMPTY;
	}
	level->buildFlagMaps();
	spdn::Dungeon::level = level;
	return level;
}

// Fills every non-border cell with terrain and rebuilds the flag maps.
void fillInterior(levels::Level& level, int32_t terrain) {
	for (int y = 1; y < level.height() - 1; y++) {
		for (int x = 1; x < level.width() - 1; x++) {
			level.map[static_cast<size_t>(y * level.width() + x)] = terrain;
		}
	}
	level.buildFlagMaps();
}

template <class T>
spd::Ref<T> addMob(int pos, int hp) {
	const spd::Ref<T> mob = spd::makeRef<T>();
	mob->pos = pos;
	mob->HP = hp;
	mob->HT = hp;
	actors::Actor::add(mob);
	return mob;
}

// Installs Dungeon.hero together with the heroChar() provider: Mob::onAdd()
// asks Dungeon::heroChar(), and a set hero with no provider is refused.
spd::Ref<spdn::actors::hero::Hero> installHero() {
	const spd::Ref<spdn::actors::hero::Hero> hero =
		spd::makeRef<spdn::actors::hero::Hero>();
	spdn::Dungeon::hero = hero;
	spdn::Dungeon::setHeroCharProvider([]() -> actors::Char* {
		return spdn::Dungeon::hero.get();
	});
	return hero;
}

// A mob that ignores armor: proves ArcaneBomb does not subtract drRoll.
class ToughRat : public mobs::Rat {
public:
	int32_t drRoll() override { return 1000; }
};

// A mob carrying Char.Property.UNDEAD: HolyBomb's extra-damage branch.
class UndeadRat : public mobs::Rat {
public:
	UndeadRat() { properties_.add(actors::Char::Property::UNDEAD); }
};

// ---------------------------------------------------------------------------
// Probes: expose the protected Java surface
// ---------------------------------------------------------------------------

class ArcaneProbe : public bombs::ArcaneBomb {
public:
	using ArcaneBomb::createFuse;
};

class NoisemakerProbe : public bombs::Noisemaker {
public:
	using Noisemaker::createFuse;
};

// ---------------------------------------------------------------------------
// Shared assertions
// ---------------------------------------------------------------------------

void checkIdentity(bombs::Bomb& bomb, const char* expectedName,
                   const char* label) {
	const std::string tag(label);
	checkStr(bomb.javaClassName(), expectedName, tag + " javaClassName");
	check(bomb.isInstanceOf(expectedName), tag + " isInstanceOf itself");
	check(bomb.isInstanceOf(kBombName), tag + " isInstanceOf Bomb");
	check(bomb.isInstanceOf(kItemName), tag + " isInstanceOf Item");

	const spdn::messages::MessageClass* const chain = bomb.messageClass();
	check(chain != nullptr && std::strcmp(chain->name, expectedName) == 0,
	      tag + " messageClass starts at itself");
	check(chain != nullptr && chain->superclass ==
	                              bombs::Bomb::staticMessageClass(),
	      tag + " messageClass links onto Bomb");

	check(bomb.name().str().find(spdn::messages::Messages::NO_TEXT_FOUND) ==
	          std::string::npos,
	      tag + " name resolves");
	check(bomb.desc().str().find(spdn::messages::Messages::NO_TEXT_FOUND) ==
	          std::string::npos,
	      tag + " desc resolves");
}

template <class T>
void checkBundleRoundTrip(const char* label) {
	const std::string tag(label);
	WorldScope world;
	installLevel();

	const spd::Ref<T> item = spd::makeRef<T>();
	item->quantity(3);

	spd::Bundle saved;
	item->storeInBundle(saved);
	check(!saved.contains("fuse"), tag + " unlit bomb writes no fuse key");

	const spd::Ref<T> restored = spd::makeRef<T>();
	restored->restoreFromBundle(saved);
	checkEq(restored->quantity(), 3, tag + " quantity round-trips");
	check(restored->fuse == nullptr, tag + " no fuse is restored");
}

// ---------------------------------------------------------------------------
// Identity, range and value for every bomb
// ---------------------------------------------------------------------------

void testIdentities() {
	{
		WorldScope world;
		installLevel();
		checkIdentity(*spd::makeRef<bombs::ArcaneBomb>(), kArcaneName,
		              "ArcaneBomb");
		checkIdentity(*spd::makeRef<bombs::Firebomb>(), kFirebombName,
		              "Firebomb");
		checkIdentity(*spd::makeRef<bombs::FlashBangBomb>(), kFlashBangName,
		              "FlashBangBomb");
		checkIdentity(*spd::makeRef<bombs::FrostBomb>(), kFrostBombName,
		              "FrostBomb");
		checkIdentity(*spd::makeRef<bombs::HolyBomb>(), kHolyBombName,
		              "HolyBomb");
		checkIdentity(*spd::makeRef<bombs::Noisemaker>(), kNoisemakerName,
		              "Noisemaker");
		checkIdentity(*spd::makeRef<bombs::RegrowthBomb>(), kRegrowthBombName,
		              "RegrowthBomb");
		checkIdentity(*spd::makeRef<bombs::ShrapnelBomb>(), kShrapnelBombName,
		              "ShrapnelBomb");
		checkIdentity(*spd::makeRef<bombs::SmokeBomb>(), kSmokeBombName,
		              "SmokeBomb");
		checkIdentity(*spd::makeRef<bombs::WoollyBomb>(), kWoollyBombName,
		              "WoollyBomb");
	}
}

void testRangesAndValues() {
	{
		WorldScope world;
		installLevel();

		const spd::Ref<bombs::ArcaneBomb> arcane =
			spd::makeRef<bombs::ArcaneBomb>();
		checkEq(arcane->explosionRange(), 2, "ArcaneBomb range 2");
		check(!arcane->explodesDestructively(),
		      "ArcaneBomb is non-destructive");

		const spd::Ref<bombs::Firebomb> fire = spd::makeRef<bombs::Firebomb>();
		checkEq(fire->explosionRange(), 2, "Firebomb range 2");

		const spd::Ref<bombs::FlashBangBomb> flash =
			spd::makeRef<bombs::FlashBangBomb>();
		checkEq(flash->explosionRange(), 2, "FlashBangBomb range 2");

		const spd::Ref<bombs::FrostBomb> frost =
			spd::makeRef<bombs::FrostBomb>();
		checkEq(frost->explosionRange(), 2, "FrostBomb range 2");

		const spd::Ref<bombs::HolyBomb> holy =
			spd::makeRef<bombs::HolyBomb>();
		checkEq(holy->explosionRange(), 2, "HolyBomb range 2");

		const spd::Ref<bombs::Noisemaker> noise =
			spd::makeRef<bombs::Noisemaker>();
		checkEq(noise->explosionRange(), 2, "Noisemaker range 2");

		const spd::Ref<bombs::RegrowthBomb> regrowth =
			spd::makeRef<bombs::RegrowthBomb>();
		checkEq(regrowth->explosionRange(), 3, "RegrowthBomb range 3");
		check(!regrowth->explodesDestructively(),
		      "RegrowthBomb is non-destructive");

		const spd::Ref<bombs::ShrapnelBomb> shrapnel =
			spd::makeRef<bombs::ShrapnelBomb>();
		checkEq(shrapnel->explosionRange(), 8, "ShrapnelBomb range 8");
		check(!shrapnel->explodesDestructively(),
		      "ShrapnelBomb is non-destructive");

		const spd::Ref<bombs::SmokeBomb> smoke =
			spd::makeRef<bombs::SmokeBomb>();
		checkEq(smoke->explosionRange(), 2, "SmokeBomb range 2");

		const spd::Ref<bombs::WoollyBomb> woolly =
			spd::makeRef<bombs::WoollyBomb>();
		checkEq(woolly->explosionRange(), 2, "WoollyBomb range 2");

		// value() = quantity * (20 + ingredient price).
		arcane->quantity(2);
		fire->quantity(2);
		flash->quantity(2);
		frost->quantity(2);
		holy->quantity(2);
		noise->quantity(2);
		regrowth->quantity(2);
		shrapnel->quantity(2);
		smoke->quantity(2);
		woolly->quantity(2);
		checkEq(arcane->value(), 100, "ArcaneBomb value");
		checkEq(fire->value(), 100, "Firebomb value");
		checkEq(flash->value(), 100, "FlashBangBomb value");
		checkEq(frost->value(), 100, "FrostBomb value");
		checkEq(holy->value(), 100, "HolyBomb value");
		checkEq(noise->value(), 120, "Noisemaker value");
		checkEq(regrowth->value(), 100, "RegrowthBomb value");
		checkEq(shrapnel->value(), 140, "ShrapnelBomb value");
		checkEq(smoke->value(), 120, "SmokeBomb value");
		checkEq(woolly->value(), 100, "WoollyBomb value");
	}
}

// ---------------------------------------------------------------------------
// Nested fuse identity
// ---------------------------------------------------------------------------

void testNestedFuses() {
	WorldScope world;
	installLevel();

	ArcaneProbe arcane;
	const spd::Ref<bombs::Bomb::Fuse> arcaneFuse = arcane.createFuse();
	checkStr(arcaneFuse->javaClassName(), kArcaneFuseName,
	         "ArcaneBombFuse save id");

	NoisemakerProbe noise;
	const spd::Ref<bombs::Bomb::Fuse> noiseFuse = noise.createFuse();
	checkStr(noiseFuse->javaClassName(), kNoisemakerFuseName,
	         "NoisemakerFuse save id");
}

// ---------------------------------------------------------------------------
// Blob-seeding bombs
// ---------------------------------------------------------------------------

void testFirebomb() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	level->pit[40] = 1;

	const spd::Ref<bombs::Firebomb> bomb =
		spd::makeRef<bombs::Firebomb>();
	bomb->explode(40);

	const spd::Class* const fire = spd::findClass(kFireBlob);
	check(fire != nullptr, "Fire is registered");
	checkEq(actors::blobs::Blob::volumeAt(40, fire), 2,
	        "Firebomb seeds 2 Fire in a pit");
	checkEq(actors::blobs::Blob::volumeAt(41, fire), 10,
	        "Firebomb seeds 10 Fire on normal terrain");
}

void testFrostBomb() {
	WorldScope world;
	installLevel();

	const spd::Ref<mobs::Rat> rat = addMob<mobs::Rat>(40, 1000);
	const spd::Ref<bombs::FrostBomb> bomb =
		spd::makeRef<bombs::FrostBomb>();
	bomb->explode(40);

	const spd::Class* const freezing = spd::findClass(kFreezingBlob);
	check(freezing != nullptr, "Freezing is registered");
	checkEq(actors::blobs::Blob::volumeAt(40, freezing), 10,
	        "FrostBomb seeds 10 Freezing");
	check(rat->buff(kFrostBuff) != nullptr,
	      "FrostBomb applies Frost to a Char on the cell");
}

void testSmokeBomb() {
	WorldScope world;
	installLevel();

	const spd::Ref<bombs::SmokeBomb> bomb =
		spd::makeRef<bombs::SmokeBomb>();
	bomb->explode(40);

	const spd::Class* const smoke = spd::findClass(kSmokeScreenBlob);
	check(smoke != nullptr, "SmokeScreen is registered");
	// 25 reachable cells consume the whole 1000 budget, so the centre keeps
	// its 40 and no excess is added.
	checkEq(actors::blobs::Blob::volumeAt(40, smoke), 40,
	        "SmokeBomb seeds 40 SmokeScreen on an open 5x5");
	checkEq(actors::blobs::Blob::volumeAt(38, smoke), 40,
	        "SmokeBomb seeds every reachable cell");
}

void testRegrowthBomb() {
	{
		// Water is non-solid but not plantable, so no Generator draw happens.
		WorldScope world;
		const spd::Ref<TestLevel> level = installLevel();
		fillInterior(*level, levels::Terrain::WATER);

		const spd::Ref<bombs::RegrowthBomb> bomb =
			spd::makeRef<bombs::RegrowthBomb>();
		bomb->explode(40);

		const spd::Class* const regrowth = spd::findClass(kRegrowthBlob);
		check(regrowth != nullptr, "Regrowth is registered");
		checkEq(actors::blobs::Blob::volumeAt(40, regrowth), 10,
		        "RegrowthBomb seeds 10 Regrowth");
	}
	{
		// An ally of the hero is cured and healed like a healing potion.
		WorldScope world;
		const spd::Ref<TestLevel> level = installLevel();
		fillInterior(*level, levels::Terrain::WATER);
		installHero();

		const spd::Ref<mobs::Rat> rat = addMob<mobs::Rat>(40, 20);
		rat->alignment = actors::Char::Alignment::ALLY;

		const spd::Ref<bombs::RegrowthBomb> bomb =
			spd::makeRef<bombs::RegrowthBomb>();
		bomb->explode(40);

		check(rat->buff(kHealingBuff) != nullptr,
		      "RegrowthBomb heals an ally of the hero");
	}
}

// ---------------------------------------------------------------------------
// Damaging bombs
// ---------------------------------------------------------------------------

void testFlashBangBomb() {
	WorldScope world;
	installLevel();

	const spd::Ref<mobs::Rat> rat = addMob<mobs::Rat>(40, 1000);
	const spd::Ref<bombs::FlashBangBomb> bomb =
		spd::makeRef<bombs::FlashBangBomb>();
	bomb->explode(40);

	check(rat->HP < 1000, "FlashBangBomb damages a Char in range");
	check(rat->buff(kParalysisBuff) != nullptr,
	      "FlashBangBomb paralyses a surviving Char");
}

// Runs a plain Bomb or a HolyBomb on a fresh UNDEAD rat with the same RNG seed
// and returns the rat's remaining HP.
int32_t holyBlastHp(bool holy) {
	WorldScope world;
	installLevel();
	spdn::Dungeon::depth = 1;

	wutils::Random::pushGenerator(777);
	const spd::Ref<UndeadRat> rat = addMob<UndeadRat>(40, 1000);
	if (holy) {
		const spd::Ref<bombs::HolyBomb> bomb =
			spd::makeRef<bombs::HolyBomb>();
		bomb->explode(40);
	} else {
		const spd::Ref<bombs::Bomb> bomb = spd::makeRef<bombs::Bomb>();
		bomb->explode(40);
	}
	wutils::Random::popGenerator();
	return rat->HP;
}

void testHolyBomb() {
	const int32_t plainHp = holyBlastHp(false);
	const int32_t holyHp = holyBlastHp(true);
	check(holyHp < plainHp,
	      "HolyBomb deals extra damage to an UNDEAD target");
}

void testArcaneBomb() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	level->map[41] = levels::Terrain::GRASS;
	level->buildFlagMaps();

	const spd::Ref<ToughRat> rat = addMob<ToughRat>(42, 1000);
	const spd::Ref<bombs::ArcaneBomb> bomb =
		spd::makeRef<bombs::ArcaneBomb>();
	bomb->explode(40);

	check(rat->HP < 1000,
	      "ArcaneBomb pierces armor (no drRoll) at range 2");
	check(level->map[41] == levels::Terrain::GRASS,
	      "ArcaneBomb does not destroy terrain");
}

void testShrapnelBomb() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();
	level->map[43] = levels::Terrain::GRASS;
	level->buildFlagMaps();

	const spd::Ref<mobs::Rat> rat = addMob<mobs::Rat>(67, 1000);
	const spd::Ref<bombs::ShrapnelBomb> bomb =
		spd::makeRef<bombs::ShrapnelBomb>();
	bomb->explode(40);

	check(rat->HP < 1000,
	      "ShrapnelBomb hits a Char 3 cells away through its FOV");
	check(level->map[43] == levels::Terrain::GRASS,
	      "ShrapnelBomb does not destroy terrain");
}

// ---------------------------------------------------------------------------
// Sheep
// ---------------------------------------------------------------------------

void testWoollyBomb() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();

	const spd::Ref<bombs::WoollyBomb> bomb =
		spd::makeRef<bombs::WoollyBomb>();
	bomb->explode(40);

	// GameScene.add(Mob) only schedules through Actor when a scene exists;
	// headless, the sheep is in the level's mob set (and the cell occupied).
	bool sheepAtCenter = false;
	int sheepCount = 0;
	for (const spd::Ref<mobs::Mob>& mob : level->mobs) {
		if (std::strcmp(mob->javaClassName(), kSheepName) == 0) {
			++sheepCount;
			if (mob->pos == 40) {
				sheepAtCenter = true;
			}
		}
	}
	check(sheepAtCenter, "WoollyBomb spawns a Sheep on the centre cell");
	check(sheepCount > 1, "WoollyBomb fills the surrounding cells too");
}

// ---------------------------------------------------------------------------
// Noisemaker fuse
// ---------------------------------------------------------------------------

void testNoisemakerFuse() {
	WorldScope world;
	const spd::Ref<TestLevel> level = installLevel();

	const spd::Ref<NoisemakerProbe> bomb = spd::makeRef<NoisemakerProbe>();
	const spd::Ref<items::Heap> heap = spd::makeRef<items::Heap>();
	heap->pos = 40;
	level->heaps.put(40, heap);
	heap->drop(bomb);

	const spd::Ref<bombs::Bomb::Fuse> base = bomb->createFuse();
	// Keep the owning Ref; the fuse is also owned by bomb->fuse. A second
	// shared_ptr built from the raw pointer would double-free.
	bombs::Noisemaker::NoisemakerFuse* const fuse =
		static_cast<bombs::Noisemaker::NoisemakerFuse*>(base.get());
	bomb->fuse = base;
	fuse->ignite(*bomb);

	// First trigger arms the alarm instead of exploding.
	check(fuse->act(), "the first trigger returns true");
	check(fuse->triggered, "the first trigger sets triggered");
	check(level->heaps.containsKey(40) && !heap->isEmpty(),
	      "the armed noisemaker stays in its heap");

	// With no char on the heap the alarm ticks down from 0 to a fresh 6.
	check(fuse->act(), "the alarm tick returns true");
	checkEq(fuse->left, 6, "the alarm resets to 6 turns");

	// A char on the heap triggers the explosion.
	addMob<mobs::Rat>(40, 1000);
	check(fuse->act(), "the second trigger returns true");
	check(bomb->fuse == nullptr, "the exploded noisemaker clears its fuse");
	check(!level->heaps.containsKey(40),
	      "the bomb's now-empty heap is destroyed");
}

void testNoisemakerFuseRefusals() {
	WorldScope world;
	installLevel();

	// doPickUp refuses a triggered fuse before touching the hero.
	const spd::Ref<bombs::Noisemaker> bomb =
		spd::makeRef<bombs::Noisemaker>();
	const spd::Ref<bombs::Noisemaker::NoisemakerFuse> fuse =
		spd::makeRef<bombs::Noisemaker::NoisemakerFuse>();
	bomb->fuse = fuse;
	fuse->bomb = bomb.get();
	fuse->triggered = true;
	check(!bomb->doPickUp(nullptr, 0),
	      "a triggered noisemaker cannot be picked up");

	// freeze() refuses once triggered, and snuffs the fuse before that.
	check(!fuse->freeze(), "a triggered noisemaker cannot be frozen");
	check(bomb->fuse != nullptr,
	      "the refused freeze leaves the fuse attached");

	const spd::Ref<bombs::Noisemaker> fresh =
		spd::makeRef<bombs::Noisemaker>();
	const spd::Ref<bombs::Noisemaker::NoisemakerFuse> freshFuse =
		spd::makeRef<bombs::Noisemaker::NoisemakerFuse>();
	fresh->fuse = freshFuse;
	freshFuse->bomb = fresh.get();
	freshFuse->ignite(*fresh);
	check(freshFuse->freeze(), "an untriggered noisemaker can be frozen");
	check(fresh->fuse == nullptr, "freezing snuffs the untriggered fuse");
}

void testNoisemakerBundle() {
	WorldScope world;
	installLevel();

	const spd::Ref<bombs::Noisemaker> bomb =
		spd::makeRef<bombs::Noisemaker>();
	const spd::Ref<bombs::Noisemaker::NoisemakerFuse> fuse =
		spd::makeRef<bombs::Noisemaker::NoisemakerFuse>();
	bomb->fuse = fuse;
	fuse->bomb = bomb.get();
	fuse->triggered = true;
	fuse->left = 42;

	spd::Bundle saved;
	bomb->storeInBundle(saved);

	const spd::Ref<bombs::Noisemaker> restored =
		spd::makeRef<bombs::Noisemaker>();
	restored->restoreFromBundle(saved);

	check(restored->fuse != nullptr, "the noisemaker fuse is restored");
	checkStr(restored->fuse->javaClassName(), kNoisemakerFuseName,
	         "the restored fuse keeps its class");
	const bombs::Noisemaker::NoisemakerFuse* const restoredFuse =
		static_cast<bombs::Noisemaker::NoisemakerFuse*>(
			restored->fuse.get());
	check(restoredFuse->triggered, "the triggered flag round-trips");
	checkEq(restoredFuse->left, 42, "the alarm counter round-trips");
	check(restoredFuse->bomb == restored.get(),
	      "the restored fuse is rebound to its bomb");
}

// ---------------------------------------------------------------------------
// Bundle round-trips
// ---------------------------------------------------------------------------

void testBundleRoundTrips() {
	checkBundleRoundTrip<bombs::ArcaneBomb>("ArcaneBomb");
	checkBundleRoundTrip<bombs::Firebomb>("Firebomb");
	checkBundleRoundTrip<bombs::FlashBangBomb>("FlashBangBomb");
	checkBundleRoundTrip<bombs::FrostBomb>("FrostBomb");
	checkBundleRoundTrip<bombs::HolyBomb>("HolyBomb");
	checkBundleRoundTrip<bombs::Noisemaker>("Noisemaker");
	checkBundleRoundTrip<bombs::RegrowthBomb>("RegrowthBomb");
	checkBundleRoundTrip<bombs::ShrapnelBomb>("ShrapnelBomb");
	checkBundleRoundTrip<bombs::SmokeBomb>("SmokeBomb");
	checkBundleRoundTrip<bombs::WoollyBomb>("WoollyBomb");
}

}  // namespace

int main() {
	testIdentities();
	testRangesAndValues();
	testNestedFuses();
	testFirebomb();
	testFrostBomb();
	testSmokeBomb();
	testRegrowthBomb();
	testFlashBangBomb();
	testHolyBomb();
	testArcaneBomb();
	testShrapnelBomb();
	testWoollyBomb();
	testNoisemakerFuse();
	testNoisemakerFuseRefusals();
	testNoisemakerBundle();
	testBundleRoundTrips();

	if (g_failures == 0) {
		std::printf("test_wave28_bombs: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave28_bombs: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
