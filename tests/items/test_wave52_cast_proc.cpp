// Wave 52 lane A tests: Item::cast/evoke, Weapon::proc and Hero::attackProc's
// HolyWeapon branch.
//
// WHAT THIS PINS
//  1. Item::cast (Item.java:641-698): the cast detaches the item from the
//     hero's backpack, throws it onto the target heap and spends the hero's
//     turn (delay = castDelay). With the Improvised Projectiles talent, an
//     enemy at the target cell also gets Blindness (1 + points), the hero the
//     50-turn cooldown, and the HIT sample plays on top of throwSound's MISS.
//  2. Item::evoke (Item.java:481-483): the hero emitter's EVOKE burst -- the
//     pooled emitter is armed in the scene's effects group -- and the
//     headless no-op when the hero has no sprite.
//  3. Weapon::proc (Weapon.java:136-207): the enchantment dispatch (else
//     branch), a fixed-seed deterministic draw, the HolyWeapon branch (2
//     damage, 6 for a Paladin; the enchantment only procs there for a Paladin
//     or a cursed enchantment) and the ID-progress tail.
//  4. Hero::attackProc's HolyWeapon branch (Hero.java:1554-1557): 2 damage
//     unarmed, 6 as a Paladin.
//
// SEAMS (not exercised here)
//  * The missile-sprite flight in Item::cast: without a sprite the callback
//    body runs inline (the CursedWand::FX convention), which is exactly the
//    game state this test drives.
//  * Weapon::proc's BodyForm "trinity" enchant: BodyFormBuff::enchant() only
//    accepts catalog-registered enchantments, and the trinity flow itself is
//    pinned by the BodyForm tests.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit on failure.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_map.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/HolyWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/WornShortsword.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/Random.h"
#include "hal_stub.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace heroes = actors::hero;
namespace items = spdn::items;
namespace levels = spdn::levels;
namespace noosa = spd::game::com::watabou::noosa;
namespace particles = noosa::particles;
namespace scenes = spdn::scenes;
namespace sprites = actors::sprites;
namespace weapon = items::weapon;
namespace utils = spd::game::com::watabou::utils;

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

void checkNear(float got, float want, const char* what) {
	++g_checks;
	const float diff = got - want;
	if ((diff < 0 ? -diff : diff) > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

}  // namespace

// ---------------------------------------------------------------------------
// Test doubles, inside the real namespaces. Every name carries a test-only
// Wave52 prefix so nothing can collide with a production class.
// ---------------------------------------------------------------------------

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace levels {

class Wave52TestLevel : public Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.wave52.TestLevel";
	}

	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}

	void open(int w, int h) {
		setSize(w, h);
		for (int32_t& tile : map) {
			tile = Terrain::EMPTY;
		}
		buildFlagMaps();
	}
};

}  // namespace levels

namespace actors {

class Wave52TestChar : public Char {
public:
	bool act() override { return false; }
	const char* javaClassName() const override {
		return "com.spdtest.wave52.TestChar";
	}
};

}  // namespace actors

namespace items {
namespace weapon {

// Records every proc call and the first Random.Float() draw it makes, so the
// Weapon::proc dispatch and its seed determinism are observable.
class Wave52RecordingEnchantment : public Weapon::Enchantment {
public:
	int calls = 0;
	float lastDraw = -1.0f;

	int proc(Weapon& weapon, actors::Char& attacker, actors::Char& defender,
	         int damage) override {
		(void)weapon;
		(void)attacker;
		(void)defender;
		++calls;
		lastDraw = spd::game::com::watabou::utils::Random::Float();
		return damage;
	}

	const char* javaClassName() const override {
		return "com.spdtest.wave52.RecordingEnchantment";
	}
};

// A curse-flavoured recording enchantment: curse() true takes
// Weapon::proc's `hasCurseEnchant()` side of the HolyWeapon branch.
class Wave52RecordingCurse : public Wave52RecordingEnchantment {
public:
	bool curse() override { return true; }
	const char* javaClassName() const override {
		return "com.spdtest.wave52.RecordingCurse";
	}
};

}  // namespace weapon
}  // namespace items

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd

namespace {

using actors::Wave52TestChar;
using levels::Wave52TestLevel;

const char* const kBlindness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kImprovisedProjectileCooldown =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"ImprovisedProjectileCooldown";

// Dungeon::heroChar() needs an explicit provider once a Hero object exists.
actors::Char* heroAsChar() {
	return spdn::Dungeon::hero.get();
}

// A blank world around each case: fresh scheduler, level, hero and quickslot.
struct WorldScope {
	spd::Ref<levels::Level> oldLevel;
	spd::Ref<heroes::Hero> oldHero;
	int32_t oldDepth;

	WorldScope()
	    : oldLevel(spdn::Dungeon::level),
	      oldHero(spdn::Dungeon::hero),
	      oldDepth(spdn::Dungeon::depth) {
		actors::Actor::clear();
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::depth = 1;
		spdn::Dungeon::quickslot.reset();
		scenes::GameScene::scene = nullptr;
		utils::Random::resetGenerators();
	}

	~WorldScope() {
		actors::Actor::clear();
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::level = oldLevel;
		spdn::Dungeon::hero = oldHero;
		spdn::Dungeon::depth = oldDepth;
		spdn::Dungeon::quickslot.reset();
		scenes::GameScene::scene = nullptr;
		utils::Random::resetGenerators();
	}
};

spd::Ref<Wave52TestLevel> installLevel() {
	const spd::Ref<Wave52TestLevel> level =
		spd::makeRef<Wave52TestLevel>();
	level->open(8, 8);
	spdn::Dungeon::level = level;
	return level;
}

spd::Ref<heroes::Hero> makeHero() {
	const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();
	hero->pos = 27;
	hero->HP = 40;
	hero->HT = 40;
	spdn::Dungeon::hero = hero;
	spdn::Dungeon::setHeroCharProvider(&heroAsChar);
	return hero;
}

spd::Ref<Wave52TestChar> addEnemy(int pos, int hp = 100) {
	const spd::Ref<Wave52TestChar> enemy = spd::makeRef<Wave52TestChar>();
	enemy->pos = pos;
	enemy->HP = hp;
	enemy->HT = hp;
	enemy->alignment = actors::Char::Alignment::ENEMY;
	actors::Actor::add(enemy);
	return enemy;
}

void learnTalent(const spd::Ref<heroes::Hero>& hero, heroes::Talent t,
                 int points) {
	if (hero->talents.isEmpty()) {
		hero->talents.add(spd::LinkedHashMap<heroes::Talent, int32_t>());
	}
	hero->talents.get(0).put(t, points);
}

void seedRandom(int64_t seed) {
	utils::Random::resetGenerators();
	utils::Random::pushGenerator(seed);
}

// Finds a seed whose FIRST Random.Float() draw is on the wanted side of
// `chance` (the test_weapon_ench_a helper). Re-seed with the result right
// before the call under test.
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

// ---------------------------------------------------------------------------
// 1. Item::cast.
// ---------------------------------------------------------------------------
void testCast() {
	WorldScope world;
	installLevel();
	const spd::Ref<heroes::Hero> hero = makeHero();
	const spd::Ref<Wave52TestChar> enemy = addEnemy(28);
	learnTalent(hero, heroes::Talent::IMPROVISED_PROJECTILES, 1);

	const spd::Ref<items::Item> item = spd::makeRef<items::Item>();
	hero->belongings.backpack.items.add(item);

	const float cooldownBefore = hero->cooldown();
	const int samplesBefore = hal_stub_sample_count();

	item->cast(hero.get(), 28);

	// The callback detached the item and threw it onto the target heap.
	check(!hero->belongings.backpack.items.contains(item),
	      "cast detaches the item from the backpack");
	const spd::Ref<items::Heap> heap = spdn::Dungeon::level->heaps.get(28);
	check(heap != nullptr, "cast drops the item on the target cell");
	if (heap != nullptr) {
		checkEq(heap->items.size(), 1, "the target heap holds the item");
		check(heap->items.get(0) == item, "the heap holds the cast item");
	}

	// The Improvised Projectiles talent blinds the enemy and starts the
	// 50-turn cooldown; MISS (throwSound) and HIT both play.
	check(enemy->buff(kBlindness) != nullptr,
	      "improvised projectiles blind the enemy");
	check(hero->buff(kImprovisedProjectileCooldown) != nullptr,
	      "improvised projectiles start the hero's cooldown");
	checkEq(hal_stub_sample_count() - samplesBefore, 2,
	        "throwSound plays MISS and the talent plays HIT");

	// The turn is spent with castDelay (Item.TIME_TO_THROW).
	checkNear(hero->cooldown(), cooldownBefore + 1.0f,
	          "cast spends one throw of time");
	check(!hero->ready_, "cast leaves the hero not ready");
}

// ---------------------------------------------------------------------------
// 2. Item::evoke.
// ---------------------------------------------------------------------------
void testEvoke() {
	WorldScope world;
	const spd::Ref<heroes::Hero> hero = makeHero();

	// Headless: no sprite means no emitter, and evoke is a documented no-op.
	check(hero->sprite == nullptr, "the headless hero has no sprite");
	items::Item::evoke(hero.get());
	check(scenes::GameScene::scene == nullptr,
	      "evoke without a sprite touches no scene");

	// With a scene the hero emitter is the scene's pooled Emitter.
	const spd::Ref<scenes::GameScene> scene =
		spd::makeRef<scenes::GameScene>();
	scene->effects = spd::makeRef<noosa::Group>();
	scenes::GameScene::scene = scene.get();

	const spd::Ref<sprites::CharSprite> sprite =
		spd::makeRef<sprites::CharSprite>();
	hero->sprite = sprite.get();

	seedRandom(1);
	items::Item::evoke(hero.get());

	// Read the pooled emitter from the group: a second emitter() call would
	// ask acquireEmitter for another live emitter and grow the pool.
	checkEq(scene->effects->length, 1,
	        "the emitter is added to the effects group");
	particles::Emitter* emitter = nullptr;
	if (scene->effects->length == 1) {
		emitter = static_cast<particles::Emitter*>(
			scene->effects->get(0).get());
	}
	check(emitter != nullptr, "evoke obtains the scene's emitter");
	if (emitter != nullptr) {
		check(emitter->on, "evoke arms the EVOKE burst");
	}

	scenes::GameScene::scene = nullptr;
}

// ---------------------------------------------------------------------------
// 3. Weapon::proc.
// ---------------------------------------------------------------------------
void testWeaponProc() {
	WorldScope world;
	installLevel();
	const spd::Ref<heroes::Hero> hero = makeHero();
	const spd::Ref<Wave52TestChar> enemy = addEnemy(28, 100);

	const spd::Ref<weapon::melee::WornShortsword> wep =
		spd::makeRef<weapon::melee::WornShortsword>();
	hero->belongings.weapon_ = wep;

	// No enchantment and no holy buff: the proc returns the damage unchanged.
	checkEq(wep->proc(hero.get(), enemy.get(), 10), 10,
	        "a bare weapon proc returns the damage");

	// The enchantment dispatch of the else branch, under a fixed seed.
	const spd::Ref<weapon::Wave52RecordingEnchantment> ench =
		spd::makeRef<weapon::Wave52RecordingEnchantment>();
	wep->enchantment = ench;

	const int64_t lowSeed = seedWhere(0.5f, true);
	check(lowSeed > 0, "found a seed whose first Float is below 0.5");
	seedRandom(lowSeed);
	wep->proc(hero.get(), enemy.get(), 10);
	checkEq(ench->calls, 1, "the equipable enchantment procs once");
	const float firstDraw = ench->lastDraw;
	check(firstDraw >= 0.0f && firstDraw < 0.5f,
	      "the seeded draw is below 0.5");

	// The same seed replays the same draw: the proc path is deterministic.
	seedRandom(lowSeed);
	wep->proc(hero.get(), enemy.get(), 10);
	checkNear(ench->lastDraw, firstDraw,
	          "the same seed replays the same draw");

	// HolyWeapon branch: the holy buff on the equipped hero's weapon adds a
	// flat Math.round(dmg * genericProcChanceMultiplier) hit.
	const spd::Ref<heroes::spells::HolyWeapon::HolyWepBuff> holy =
		spd::makeRef<heroes::spells::HolyWeapon::HolyWepBuff>();
	holy->attachTo(*hero);

	int hpBefore = enemy->HP;
	int callsBefore = ench->calls;
	wep->proc(hero.get(), enemy.get(), 10);
	checkEq(enemy->HP, hpBefore - 2,
	        "holy weapon (non-Paladin) deals 2 damage");
	checkEq(ench->calls, callsBefore,
	        "a non-Paladin's holy branch skips the normal enchantment");

	hero->subClass = heroes::HeroSubClass::PALADIN;
	hpBefore = enemy->HP;
	callsBefore = ench->calls;
	wep->proc(hero.get(), enemy.get(), 10);
	checkEq(enemy->HP, hpBefore - 6,
	        "holy weapon (Paladin) deals 6 damage");
	checkEq(ench->calls, callsBefore + 1,
	        "a Paladin's holy branch procs the enchantment too");

	// A cursed enchantment procs in the holy branch for any subclass.
	hero->subClass = heroes::HeroSubClass::NONE;
	const spd::Ref<weapon::Wave52RecordingCurse> curse =
		spd::makeRef<weapon::Wave52RecordingCurse>();
	wep->enchantment = curse;
	hpBefore = enemy->HP;
	wep->proc(hero.get(), enemy.get(), 10);
	checkEq(enemy->HP, hpBefore - 2,
	        "a cursed enchantment keeps the holy 2 damage");
	checkEq(curse->calls, 1,
	        "a cursed enchantment procs in the holy branch");
}

// ---------------------------------------------------------------------------
// 4. Hero::attackProc's HolyWeapon branch.
// ---------------------------------------------------------------------------
void testHeroAttackProc() {
	WorldScope world;
	installLevel();
	const spd::Ref<heroes::Hero> hero = makeHero();
	const spd::Ref<Wave52TestChar> enemy = addEnemy(28, 100);

	const spd::Ref<heroes::spells::HolyWeapon::HolyWepBuff> holy =
		spd::makeRef<heroes::spells::HolyWeapon::HolyWepBuff>();
	holy->attachTo(*hero);

	int hpBefore = enemy->HP;
	checkEq(hero->attackProc(enemy.get(), 5), 5,
	        "attackProc returns the incoming damage");
	checkEq(enemy->HP, hpBefore - 2,
	        "the unarmed holy branch deals 2 damage");

	hero->subClass = heroes::HeroSubClass::PALADIN;
	hpBefore = enemy->HP;
	hero->attackProc(enemy.get(), 5);
	checkEq(enemy->HP, hpBefore - 6, "the Paladin holy branch deals 6");
}

}  // namespace

int main() {
	testCast();
	testEvoke();
	testWeaponProc();
	testHeroAttackProc();

	if (g_failures == 0) {
		std::printf("test_wave52_cast_proc: all %d checks passed\n",
		            g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave52_cast_proc: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
