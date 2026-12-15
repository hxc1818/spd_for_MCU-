// Behaviour + registry tests for the Wave 29A weapon enchantments batch B:
// Blocking, Blooming, Corrupting, Crystal, Kinetic and Unstable
// (items/weapon/enchantments/).
//
// WHAT THIS PINS:
//   1. Identity: every concrete enchantment and every concrete nested buff
//      (Blocking$BlockBuff, Corrupting$CorruptingTracker, Crystal$CrystalRepair,
//      Kinetic$KineticTracker, Kinetic$ConservedDamage) answers with its JVM
//      binary name, chains isInstanceOf to Weapon$Enchantment/Buff, and is
//      resolvable through the class registry.
//   2. The headless proc-chance multiplier: no multiplier source is ported, so
//      it is exactly 1f.
//   3. proc()/helpers for all 6: the BlockBuff shield + timer, grass planting
//      and the terrain gate, the corrupting tracker converting a dead Mob,
//      Crystal durability wear/repair/shatter, Kinetic conservation and decay,
//      and Unstable's random dispatch consuming ConservedDamage.
//   4. Save round-trips for the enchantments and their nested buffs.
//
// DETERMINISTIC PROCS: every proc starts with a Random.Float() draw, so the
// test searches a seed whose first draw falls on the wanted side of the
// chance, then re-seeds before calling proc.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "compat/java_list.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Blocking.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Blooming.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Corrupting.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Crystal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/EnchantmentProc.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Kinetic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Unstable.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/WornShortsword.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ThrowingKnife.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace items = spdn::items;
namespace weapon = items::weapon;
namespace enchantments = weapon::enchantments;
namespace melee = weapon::melee;
namespace missiles = weapon::missiles;
namespace mobs = actors::mobs;
namespace levels = spdn::levels;
namespace utils = spd::game::com::watabou::utils;

const char* const kEnchantmentBase =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon$"
	"Enchantment";
const char* const kBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff";
const char* const kBlocking =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Blocking";
const char* const kBlockBuff =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Blocking$BlockBuff";
const char* const kBlooming =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Blooming";
const char* const kCorrupting =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Corrupting";
const char* const kCorruptingTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Corrupting$CorruptingTracker";
const char* const kCrystal =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Crystal";
const char* const kCrystalRepair =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Crystal$CrystalRepair";
const char* const kKinetic =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Kinetic";
const char* const kKineticTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Kinetic$KineticTracker";
const char* const kConservedDamage =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Kinetic$ConservedDamage";
const char* const kUnstable =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Unstable";
const char* const kCorruption =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Corruption";
const char* const kAdrenaline =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Adrenaline";

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkStr(const std::string& got, const char* want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
		             got.c_str(), want);
		++g_failures;
	}
}

void checkInt(long long got, long long want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what, got,
		             want);
		++g_failures;
	}
}

void checkNear(float got, float want, const char* what) {
	++g_checks;
	const float diff = got > want ? got - want : want - got;
	if (diff > 1e-3f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what, got, want);
		++g_failures;
	}
}

// ---------------------------------------------------------------------------
// Fixtures.
// ---------------------------------------------------------------------------

class EnchTestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.enchb.EnchTestLevel";
	}

	void open(int w, int h) {
		setSize(w, h);
		for (int i = 0; i < w * h; i++) {
			map[static_cast<size_t>(i)] = levels::Terrain::EMPTY;
		}
		buildFlagMaps();
	}

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

class EnchTestChar : public actors::Char {
public:
	const char* javaClassName() const override {
		return "com.spdtest.enchb.EnchTestChar";
	}
	bool act() override { return false; }

	int32_t attackSkill(Char* target) override {
		(void)target;
		return 10;
	}
	int32_t defenseSkill(Char* enemy) override {
		(void)enemy;
		return 0;
	}
	int32_t damageRoll() override { return 5; }
	int32_t drRoll() override { return 0; }
};

// A real melee weapon whose level reads avoid Item::buffedLvl's hero refusal
// (the port's documented Probe-subclass seam) and whose delay is flat, so the
// Crystal hero-wear path can run in a test with Dungeon.hero installed.
class ProbeSword : public melee::WornShortsword {
public:
	int buffedLvl() override { return level(); }
	float delayFactor(actors::Char* owner) override {
		(void)owner;
		return 1.0f;
	}
};

// ---------------------------------------------------------------------------
// World setup.
// ---------------------------------------------------------------------------

actors::Char* g_heroChar = nullptr;

actors::Char* heroProvider() {
	return g_heroChar;
}

void resetWorld() {
	actors::Actor::clear();
	spdn::Dungeon::level = nullptr;
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	g_heroChar = nullptr;
	spdn::Dungeon::depth = 1;
	spdn::Dungeon::branch = 0;
	utils::Random::resetGenerators();
}

spd::Ref<EnchTestLevel> openLevel(int w, int h) {
	resetWorld();
	const spd::Ref<EnchTestLevel> level = spd::makeRef<EnchTestLevel>();
	level->open(w, h);
	spdn::Dungeon::level = level;
	return level;
}

spd::Ref<actors::hero::Hero> installHero() {
	const spd::Ref<actors::hero::Hero> h = spd::makeRef<actors::hero::Hero>();
	g_heroChar = h.get();
	spdn::Dungeon::hero = h;
	spdn::Dungeon::setHeroCharProvider(&heroProvider);
	return h;
}

void seedRandom(int64_t seed) {
	utils::Random::resetGenerators();
	utils::Random::pushGenerator(seed);
}

// Finds a seed whose FIRST Random.Float() draw is on the wanted side of
// `chance`. Re-seed with the returned value right before calling proc.
int64_t seedWhere(float chance, bool below) {
	const float threshold = below ? chance * 0.5f : chance * 2.0f;
	for (int64_t seed = 1; seed <= 5000; ++seed) {
		seedRandom(seed);
		const bool isBelow = utils::Random::Float() < threshold;
		if (isBelow == below) {
			return seed;
		}
	}
	return -1;
}

// Places `ch` on the level and in the scheduler (Actor.findChar needs both).
template <class T>
void place(const spd::Ref<T>& ch, int pos) {
	ch->pos = pos;
	actors::Actor::add(ch);
}

spd::Ref<weapon::Weapon> meleeWeapon(int level) {
	const spd::Ref<melee::WornShortsword> w =
		spd::makeRef<melee::WornShortsword>();
	if (level != 0) {
		w->level(level);
	}
	return w;
}

// ---------------------------------------------------------------------------
// Identity + registry.
// ---------------------------------------------------------------------------

template <class T>
void checkEnchantIdentity(const char* name) {
	const spd::Ref<T> e = spd::makeRef<T>();
	checkStr(e->javaClassName(), name, "enchantment javaClassName");
	check(e->isInstanceOf(name), "enchantment isInstanceOf itself");
	check(e->isInstanceOf(kEnchantmentBase),
	      "enchantment isInstanceOf Weapon$Enchantment");
	check(!e->curse(), "enchantment is not a curse");
	check(e->messageClass() != nullptr &&
	          std::strcmp(e->messageClass()->name, name) == 0,
	      "enchantment messageClass is its own class");
	check(spd::findClass(name) != nullptr,
	      "enchantment resolves through the registry");

	spd::Bundlable* const raw = spd::newInstance(name);
	check(raw != nullptr, "registry constructs the enchantment");
	if (raw != nullptr) {
		checkStr(raw->javaClassName(), name, "constructed enchantment name");
		delete raw;
	}
}

template <class T>
void checkBuffIdentity(const char* name) {
	const spd::Ref<T> b = spd::makeRef<T>();
	checkStr(b->javaClassName(), name, "nested buff javaClassName");
	check(b->isInstanceOf(name), "nested buff isInstanceOf itself");
	check(b->isInstanceOf(kBuffName), "nested buff isInstanceOf Buff");
	check(spd::findClass(name) != nullptr,
	      "nested buff resolves through the registry");

	spd::Bundlable* const raw = spd::newInstance(name);
	check(raw != nullptr, "registry constructs the nested buff");
	if (raw != nullptr) {
		checkStr(raw->javaClassName(), name, "constructed buff name");
		delete raw;
	}
}

void testIdentity() {
	checkEnchantIdentity<enchantments::Blocking>(kBlocking);
	checkEnchantIdentity<enchantments::Blooming>(kBlooming);
	checkEnchantIdentity<enchantments::Corrupting>(kCorrupting);
	checkEnchantIdentity<enchantments::Crystal>(kCrystal);
	checkEnchantIdentity<enchantments::Kinetic>(kKinetic);
	checkEnchantIdentity<enchantments::Unstable>(kUnstable);

	checkBuffIdentity<enchantments::Blocking::BlockBuff>(kBlockBuff);
	checkBuffIdentity<enchantments::Corrupting::CorruptingTracker>(
		kCorruptingTracker);
	checkBuffIdentity<enchantments::Crystal::CrystalRepair>(
		kCrystalRepair);
	checkBuffIdentity<enchantments::Kinetic::KineticTracker>(
		kKineticTracker);
	checkBuffIdentity<enchantments::Kinetic::ConservedDamage>(
		kConservedDamage);
}

// ---------------------------------------------------------------------------
// Shared proc-chance multiplier.
// ---------------------------------------------------------------------------

void testProcChanceMultiplier() {
	resetWorld();
	const spd::Ref<EnchTestChar> ch = spd::makeRef<EnchTestChar>();
	checkNear(enchantments::enchantProcChanceMultiplier(*ch), 1.0f,
	          "headless proc chance multiplier is 1");
}

// ---------------------------------------------------------------------------
// Blocking.
// ---------------------------------------------------------------------------

void testBlocking() {
	openLevel(8, 8);
	const spd::Ref<EnchTestChar> attacker = spd::makeRef<EnchTestChar>();
	const spd::Ref<EnchTestChar> defender = spd::makeRef<EnchTestChar>();
	defender->HP = defender->HT = 100;
	place(attacker, 9);
	place(defender, 10);

	const spd::Ref<weapon::Weapon> w = meleeWeapon(0);
	const spd::Ref<enchantments::Blocking> blocking =
		spd::makeRef<enchantments::Blocking>();

	const int64_t seed = seedWhere(1 / 10.0f, true);
	check(seed > 0, "blocking: found a proc seed");
	seedRandom(seed);
	checkInt(blocking->proc(*w, *attacker, *defender, 9), 9,
	         "blocking returns the damage");

	const spd::Ref<buffs::Buff> buff = attacker->buff(kBlockBuff);
	check(buff != nullptr, "blocking attaches BlockBuff to the attacker");
	if (buff == nullptr) return;

	enchantments::Blocking::BlockBuff* const block =
		static_cast<enchantments::Blocking::BlockBuff*>(buff.get());
	checkInt(block->shielding(), 2, "blocking's shield at +0 is 2");
	checkNear(block->left, 5.0f, "BlockBuff starts with 5 turns");
	checkInt(block->icon(), spdn::ui::BuffIndicator::ARMOR,
	         "BlockBuff uses the ARMOR icon");
	check(block->iconTextDisplay().equals("5"),
	      "BlockBuff's icon text is the turn count");

	check(block->act(), "BlockBuff::act returns true");
	checkNear(block->left, 4.0f, "BlockBuff decays one turn");

	// Raising the shield resets the timer.
	block->left = 1.0f;
	block->setShield(9);
	checkNear(block->left, 5.0f, "setShield resets the timer");
	checkInt(block->shielding(), 9, "setShield raises the shield");

	// At zero the buff detaches (HoldFast is absent -> decay factor 1).
	block->left = 0.0f;
	block->act();
	check(attacker->buff(kBlockBuff) == nullptr,
	      "BlockBuff detaches when its timer runs out");
}

// ---------------------------------------------------------------------------
// Blooming.
// ---------------------------------------------------------------------------

void testBlooming() {
	const spd::Ref<EnchTestLevel> level = openLevel(8, 8);
	const spd::Ref<actors::hero::Hero> hero = installHero();
	hero->pos = 27;

	const spd::Ref<EnchTestChar> attacker = spd::makeRef<EnchTestChar>();
	const spd::Ref<EnchTestChar> defender = spd::makeRef<EnchTestChar>();
	place(attacker, 27);
	place(defender, 28);

	const spd::Ref<ProbeSword> w = spd::makeRef<ProbeSword>();
	const spd::Ref<enchantments::Blooming> blooming =
		spd::makeRef<enchantments::Blooming>();

	const int64_t seed = seedWhere(1 / 3.0f, true);
	check(seed > 0, "blooming: found a proc seed");
	seedRandom(seed);
	checkInt(blooming->proc(*w, *attacker, *defender, 5), 5,
	         "blooming returns the damage");
	checkInt(level->map[static_cast<size_t>(defender->pos)],
	         levels::Terrain::HIGH_GRASS,
	         "blooming plants high grass on the defender");

	// The terrain gate: only the listed tiles, and only when no plant is
	// already there.
	level->map[9] = levels::Terrain::WALL;
	check(!blooming->plantGrass(9), "a wall never grows grass");
	level->map[10] = levels::Terrain::EMPTY;
	check(blooming->plantGrass(10), "an empty cell grows grass");
	checkInt(level->map[10], levels::Terrain::HIGH_GRASS,
	         "regeneration on -> high grass");
	check(!blooming->plantGrass(10), "high grass is not replanted");

	// Regeneration off (a LockedFloor with no time left) -> furrowed grass.
	const spd::Ref<buffs::LockedFloor> lock =
		spd::makeRef<buffs::LockedFloor>();
	lock->attachTo(*hero);
	lock->addTime(-100.0f);
	level->map[11] = levels::Terrain::EMPTY;
	check(blooming->plantGrass(11), "an empty cell grows grass without regen");
	checkInt(level->map[11], levels::Terrain::FURROWED_GRASS,
	         "regeneration off -> furrowed grass");
}

// ---------------------------------------------------------------------------
// Corrupting.
// ---------------------------------------------------------------------------

void testCorrupting() {
	openLevel(10, 10);
	const spd::Ref<EnchTestChar> attacker = spd::makeRef<EnchTestChar>();
	const spd::Ref<mobs::Rat> defender = spd::makeRef<mobs::Rat>();
	defender->HP = defender->HT = 20;
	place(attacker, 21);
	place(defender, 22);

	const spd::Ref<weapon::Weapon> w = meleeWeapon(0);
	const spd::Ref<enchantments::Corrupting> corrupting =
		spd::makeRef<enchantments::Corrupting>();

	// Enemies cannot inflict corruption.
	attacker->alignment = actors::Char::Alignment::ENEMY;
	int64_t seed = seedWhere(1 / 4.0f, true);
	check(seed > 0, "corrupting: found a proc seed");
	seedRandom(seed);
	corrupting->proc(*w, *attacker, *defender, 4);
	check(defender->buff(kCorruptingTracker) == nullptr,
	      "corrupting skips a non-ally attacker");

	// An ally attaches the tracker.
	attacker->alignment = actors::Char::Alignment::ALLY;
	seed = seedWhere(1 / 4.0f, true);
	seedRandom(seed);
	corrupting->proc(*w, *attacker, *defender, 4);
	const spd::Ref<buffs::Buff> trackerBuff =
		defender->buff(kCorruptingTracker);
	check(trackerBuff != nullptr, "corrupting attaches the tracker");
	if (trackerBuff == nullptr) return;

	enchantments::Corrupting::CorruptingTracker* const tracker =
		static_cast<enchantments::Corrupting::CorruptingTracker*>(
			trackerBuff.get());
	checkNear(tracker->powerMulti, 1.0f,
	          "corrupting's power multiplier at +0 is 1");
	tracker->powerMulti = 1.5f;

	// Killing the defender converts it: the tracker's detach duplicates the
	// dead Mob, heals it and corrupts it, plus 3 turns of Adrenaline for a
	// 150% proc rate.
	defender->HP = 0;
	const int pos = defender->pos;
	tracker->detach();

	actors::Char* converted = nullptr;
	for (const spd::Ref<actors::Actor>& a : actors::Actor::chars()) {
		actors::Char* const ch = static_cast<actors::Char*>(a.get());
		if (ch != defender.get() && ch->pos == pos) {
			converted = ch;
			break;
		}
	}
	check(converted != nullptr, "corrupting spawns the corrupted copy");
	if (converted != nullptr) {
		checkInt(converted->HP, converted->HT,
		         "the corrupted copy is healed to full");
		check(converted->buff(kCorruption) != nullptr,
		      "the corrupted copy gets Corruption");
		const spd::Ref<buffs::Buff> adrenaline =
			converted->buff(kAdrenaline);
		check(adrenaline != nullptr,
		      "a >110% proc rate adds Adrenaline");
		if (adrenaline != nullptr) {
			checkNear(adrenaline->cooldown(), 3.0f,
			          "Adrenaline lasts 3 turns at 150%");
		}
	}
}

// ---------------------------------------------------------------------------
// Crystal.
// ---------------------------------------------------------------------------

void testCrystal() {
	const spd::Ref<EnchTestLevel> level = openLevel(8, 8);
	(void)level;
	const spd::Ref<EnchTestChar> attacker = spd::makeRef<EnchTestChar>();
	const spd::Ref<EnchTestChar> defender = spd::makeRef<EnchTestChar>();
	defender->HP = defender->HT = 100;
	place(attacker, 9);
	place(defender, 10);

	const spd::Ref<weapon::Weapon> w = meleeWeapon(0);
	const spd::Ref<enchantments::Crystal> crystal =
		spd::makeRef<enchantments::Crystal>();

	// Every proc deals 33% magic damage, rounded up, and returns the damage.
	checkInt(crystal->proc(*w, *attacker, *defender, 10), 10,
	         "crystal returns the damage");
	checkInt(defender->HP, 96, "crystal's magic damage is ceil(33%)");
	check(attacker->buff(kCrystalRepair) == nullptr,
	      "a non-hero attacker gets no CrystalRepair");

	// Melee repair: +10 durability, the visual value lags by up to 10.
	crystal->setDurability(50.0f);
	checkNear(crystal->durability, 50.0f, "setDurability writes durability");
	checkNear(crystal->visualDurability, 50.0f,
	          "setDurability writes the visual value");
	crystal->repair(*w, false, 10.0f);
	checkNear(crystal->durability, 60.0f, "repair adds to durability");
	checkNear(crystal->visualDurability, 50.0f,
	          "the visual value lags behind");

	// Missile repair uses half the amount.
	const spd::Ref<missiles::ThrowingKnife> knife =
		spd::makeRef<missiles::ThrowingKnife>();
	knife->damage(40.0f);
	const float before = knife->durabilityLeft();
	crystal->repair(*knife, false, 20.0f);
	checkNear(knife->durabilityLeft(), before + 10.0f,
	          "crystal thrown weapons repair at half rate");

	crystal->setThrownWep();
	check(crystal->thrownWeapon, "setThrownWep flags the thrown weapon");

	// The hero wear path: a hero attack wears the crystal down, attaches
	// CrystalRepair, and a shattered crystal strips the enchantment.
	const spd::Ref<ProbeSword> probe = spd::makeRef<ProbeSword>();
	probe->enchant(spd::makeRef<enchantments::Blocking>());
	probe->level(0);

	// Keep a Crystal-enchanted weapon in the hero's weapon slot so the
	// CrystalRepair turn repairs it. Enchant it before Dungeon.hero exists:
	// Weapon::enchant refuses for an identified item while a hero is around.
	const spd::Ref<melee::WornShortsword> carried =
		spd::makeRef<melee::WornShortsword>();
	const spd::Ref<enchantments::Crystal> carriedEnch =
		spd::makeRef<enchantments::Crystal>();
	carriedEnch->setDurability(50.0f);
	carried->enchant(carriedEnch);

	const spd::Ref<actors::hero::Hero> hero = installHero();
	hero->pos = 11;
	hero->belongings.weapon_ = carried;

	crystal->setDurability(100.0f);
	seedRandom(1234);
	crystal->proc(*probe, *hero, *defender, 1);
	check(crystal->durability < 100.0f,
	      "a hero attack wears the crystal down");
	check(crystal->visualDurability <= crystal->durability,
	      "the visual gate never exceeds durability");

	const spd::Ref<buffs::Buff> repairBuff = hero->buff(kCrystalRepair);
	check(repairBuff != nullptr, "a hero attacker gets CrystalRepair");
	if (repairBuff != nullptr) {
		const float beforeRepair = carriedEnch->durability;
		check(repairBuff->act(), "CrystalRepair::act returns true");
		checkNear(carriedEnch->durability, beforeRepair + 0.2f,
		          "CrystalRepair repairs a carried crystal weapon");
	}

	// Shatter: force the durability below zero, the next hero proc removes
	// the enchantment.
	crystal->setDurability(0.0001f);
	seedRandom(1234);
	crystal->proc(*probe, *hero, *defender, 1);
	check(probe->enchantment == nullptr,
	      "a shattered crystal removes the enchantment");
}

// ---------------------------------------------------------------------------
// Kinetic.
// ---------------------------------------------------------------------------

void testKinetic() {
	openLevel(8, 8);
	const spd::Ref<EnchTestChar> attacker = spd::makeRef<EnchTestChar>();
	const spd::Ref<EnchTestChar> defender = spd::makeRef<EnchTestChar>();
	defender->HP = defender->HT = 100;
	place(attacker, 9);
	place(defender, 10);

	const spd::Ref<weapon::Weapon> w = meleeWeapon(0);
	const spd::Ref<enchantments::Kinetic> kinetic =
		spd::makeRef<enchantments::Kinetic>();

	// No conserved damage: the tracker carries 0 and the damage is unchanged.
	checkInt(kinetic->proc(*w, *attacker, *defender, 10), 10,
	         "kinetic returns the damage without a bonus");
	const spd::Ref<buffs::Buff> tracker = attacker->buff(kKineticTracker);
	check(tracker != nullptr, "kinetic attaches KineticTracker");
	if (tracker != nullptr) {
		checkInt(static_cast<enchantments::Kinetic::KineticTracker*>(
		             tracker.get())
		             ->conservedDamage,
		         0, "the first tracker conserves nothing");
		check(tracker->act(), "KineticTracker::act returns true");
		check(attacker->buff(kKineticTracker) == nullptr,
		      "KineticTracker::act detaches");
	}

	// With conserved damage: the bonus is added and parked on the tracker.
	const spd::Ref<enchantments::Kinetic::ConservedDamage> conserved =
		spd::makeRef<enchantments::Kinetic::ConservedDamage>();
	check(conserved->attachTo(*attacker), "ConservedDamage attaches");
	conserved->setBonus(7);
	checkInt(conserved->damageBonus(), 7, "damageBonus is the bonus");
	checkInt(kinetic->proc(*w, *attacker, *defender, 10), 17,
	         "kinetic adds the conserved damage");
	const spd::Ref<buffs::Buff> tracker2 = attacker->buff(kKineticTracker);
	check(tracker2 != nullptr, "kinetic attaches a second tracker");
	if (tracker2 != nullptr) {
		checkInt(static_cast<enchantments::Kinetic::KineticTracker*>(
		             tracker2.get())
		             ->conservedDamage,
		         7, "the tracker carries the conserved damage");
	}

	// delay() postpones the decay.
	const float beforeDelay = conserved->cooldown();
	conserved->delay(2.0f);
	checkNear(conserved->cooldown(), beforeDelay + 2.0f,
	          "ConservedDamage::delay postpones it");

	// act() decays by max(2.5%, 0.1) and detaches at zero. setBonus takes an
	// int, so 0 is the smallest bonus -- below the 0.1 decay floor.
	conserved->setBonus(0);
	check(conserved->act(), "ConservedDamage::act returns true");
	check(attacker->buff(kConservedDamage) == nullptr,
	      "ConservedDamage detaches at zero");
}

// ---------------------------------------------------------------------------
// Unstable.
// ---------------------------------------------------------------------------

void testUnstable() {
	openLevel(12, 8);
	const spd::Ref<actors::hero::Hero> hero = installHero();
	hero->pos = 13;
	const spd::Ref<EnchTestChar> defender = spd::makeRef<EnchTestChar>();
	defender->HP = defender->HT = 200;
	place(defender, 14);

	// A ProbeSword keeps every dispatched enchantment's Weapon reads legal
	// while the hero provides Blooming's Regeneration.regenOn() target.
	const spd::Ref<ProbeSword> w = spd::makeRef<ProbeSword>();
	const spd::Ref<enchantments::Unstable> unstable =
		spd::makeRef<enchantments::Unstable>();

	const spd::Ref<enchantments::Kinetic::ConservedDamage> conserved =
		spd::makeRef<enchantments::Kinetic::ConservedDamage>();
	check(conserved->attachTo(*hero), "Unstable test: ConservedDamage attaches");
	conserved->setBonus(5);

	seedRandom(42);
	const int out = unstable->proc(*w, *hero, *defender, 10);
	checkInt(out, 15, "unstable returns the damage plus the conserved bonus");
	check(hero->buff(kConservedDamage) == nullptr,
	      "unstable consumes ConservedDamage");
	check(out >= 10, "unstable's dispatched enchantment never lowers damage");
}

// ---------------------------------------------------------------------------
// Save round-trips.
// ---------------------------------------------------------------------------

template <class T>
void checkEnchantRoundTrip(const char* name) {
	const spd::Ref<T> e = spd::makeRef<T>();
	spd::Bundle parent;
	parent.putBundlable("e", e.get());

	spd::Bundlable* const raw = parent.get("e");
	check(raw != nullptr, "enchantment round-trips");
	if (raw == nullptr) return;
	const spd::Ref<weapon::Weapon::Enchantment> restored(
		static_cast<weapon::Weapon::Enchantment*>(raw));
	checkStr(restored->javaClassName(), name, "restored enchantment name");
	check(restored->isInstanceOf(kEnchantmentBase),
	      "restored enchantment is a Weapon$Enchantment");
}

template <class T>
spd::Ref<T> roundTripBuff(const spd::Ref<T>& b) {
	spd::Bundle parent;
	parent.putBundlable("b", b.get());
	spd::Bundlable* const raw = parent.get("b");
	check(raw != nullptr, "nested buff round-trips");
	if (raw == nullptr) return nullptr;
	return spd::Ref<T>(static_cast<T*>(raw));
}

void testBundleRoundTrips() {
	resetWorld();
	checkEnchantRoundTrip<enchantments::Blocking>(kBlocking);
	checkEnchantRoundTrip<enchantments::Blooming>(kBlooming);
	checkEnchantRoundTrip<enchantments::Corrupting>(kCorrupting);
	checkEnchantRoundTrip<enchantments::Crystal>(kCrystal);
	checkEnchantRoundTrip<enchantments::Kinetic>(kKinetic);
	checkEnchantRoundTrip<enchantments::Unstable>(kUnstable);

	const spd::Ref<enchantments::Blocking::BlockBuff> block =
		spd::makeRef<enchantments::Blocking::BlockBuff>();
	block->setShield(6);
	block->left = 2.5f;
	const spd::Ref<enchantments::Blocking::BlockBuff> blockBack =
		roundTripBuff(block);
	if (blockBack != nullptr) {
		checkInt(blockBack->shielding(), 6, "BlockBuff shield round-trips");
		checkNear(blockBack->left, 2.5f, "BlockBuff timer round-trips");
	}

	const spd::Ref<enchantments::Kinetic::ConservedDamage> conserved =
		spd::makeRef<enchantments::Kinetic::ConservedDamage>();
	// setBonus takes an int; seed the fractional preserved damage through the
	// save format (the only public float entry point) so the ceil below is
	// actually exercised.
	spd::Bundle seed;
	conserved->storeInBundle(seed);
	seed.putFloat(enchantments::Kinetic::ConservedDamage::PRESERVED_DAMAGE,
	              4.2f);
	conserved->restoreFromBundle(seed);
	const spd::Ref<enchantments::Kinetic::ConservedDamage> conservedBack =
		roundTripBuff(conserved);
	if (conservedBack != nullptr) {
		checkInt(conservedBack->damageBonus(), 5,
		         "ConservedDamage's preserved bonus round-trips");
	}

	const spd::Ref<enchantments::Crystal> crystal =
		spd::makeRef<enchantments::Crystal>();
	crystal->setDurability(42.0f);
	crystal->setThrownWep();
	const spd::Ref<enchantments::Crystal> crystalBack =
		roundTripBuff(crystal);
	if (crystalBack != nullptr) {
		checkNear(crystalBack->durability, 42.0f,
		          "Crystal durability round-trips");
		checkNear(crystalBack->visualDurability, 42.0f,
		          "Crystal visual durability round-trips");
		check(crystalBack->thrownWeapon, "Crystal thrown flag round-trips");
	}

	checkBuffIdentity<enchantments::Crystal::CrystalRepair>(kCrystalRepair);
	checkBuffIdentity<enchantments::Corrupting::CorruptingTracker>(
		kCorruptingTracker);
	checkBuffIdentity<enchantments::Kinetic::KineticTracker>(
		kKineticTracker);
}

}  // namespace

int main() {
	testIdentity();
	testProcChanceMultiplier();
	testBlocking();
	testBlooming();
	testCorrupting();
	testCrystal();
	testKinetic();
	testUnstable();
	testBundleRoundTrips();

	if (g_failures == 0) {
		std::printf("test_weapon_ench_b: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_weapon_ench_b: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
