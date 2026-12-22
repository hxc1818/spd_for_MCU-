// Wave 71 lane C tests: the wand/melee ability helpers closed this wave.
//
// WHAT THIS PINS
//  1. Dagger::sneakAbility: a real teleport into an empty FOV cell -- the
//     hero lands on the target, gains Invisibility (invisTurns-1), the
//     Charger drains one charge and the borrowed ability weapon is returned.
//     An occupied cell logs and cancels without moving the hero.
//  2. Mace::heavyBlowAbility: the attack lands on the target, Daze is applied
//     to the survivor, and the ability bookkeeping runs (Charger 2 -> 1).
//  3. Sword::cleaveAbility: a lethal cleave kills the target, grants the
//     CleaveTracker and drains one Charger charge.
//  4. RoundShield::guardAbility: GuardTracker is attached with the DUEL_GUARD
//     icon and the Charger is drained.
//
// SEAMS (documented, not exercised here)
//  * The hero has no sprite, so the sprite-only branches (turnTo/place,
//    operate, emitter bursts) are skipped, exactly like the headless port.
//  * Attack damage is random; the tests assert HP decreased, not a value.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>

#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Mace.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/RoundShield.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Sword.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"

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

void checkInt(long long got, long long want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what, got,
		             want);
		++g_failures;
	}
}

}  // namespace

// ---------------------------------------------------------------------------
// Test doubles, inside the real namespaces. Every name carries a test-only
// Wave71 prefix so nothing can collide with a production class.
// ---------------------------------------------------------------------------

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace levels {

class Wave71TestLevel : public Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.wave71.TestLevel";
	}

	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

}  // namespace levels

namespace actors {

class Wave71TestChar : public Char {
public:
	bool act() override { return false; }
	const char* javaClassName() const override {
		return "com.spdtest.wave71.TestChar";
	}
};

}  // namespace actors

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace heroes = actors::hero;
namespace items = spdn::items;
namespace levels = spdn::levels;
namespace melee = items::weapon::melee;

using actors::Char;

const char* const kCharger = "com.shatteredpixel.shatteredpixeldungeon."
                             "items.weapon.melee.MeleeWeapon$Charger";
const char* const kInvisibility =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Invisibility";
const char* const kDaze =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Daze";
const char* const kCleaveTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"Sword$CleaveTracker";
const char* const kGuardTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"RoundShield$GuardTracker";

// The 7x7 world: interior cells only, heroFOV all dark until a case lights a
// cell.
struct WorldScope {
	spd::Ref<levels::Level> oldLevel;
	spd::Ref<heroes::Hero> oldHero;
	int32_t oldDepth;

	WorldScope()
	    : oldLevel(spdn::Dungeon::level),
	      oldHero(spdn::Dungeon::hero),
	      oldDepth(spdn::Dungeon::depth) {
		actors::Actor::clear();
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::depth = 1;
	}

	~WorldScope() {
		actors::Actor::clear();
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::level = oldLevel;
		spdn::Dungeon::hero = oldHero;
		spdn::Dungeon::depth = oldDepth;
	}
};

actors::Char* heroAsChar() {
	return spdn::Dungeon::hero.get();
}

spd::Ref<levels::Wave71TestLevel> installLevel() {
	const spd::Ref<levels::Wave71TestLevel> level =
		spd::makeRef<levels::Wave71TestLevel>();
	level->setSize(7, 7);
	for (int32_t& tile : level->map) {
		tile = levels::Terrain::EMPTY;
	}
	level->buildFlagMaps();
	spdn::Dungeon::level = level;
	return level;
}

spd::Ref<heroes::Hero> makeHero(int hp = 40, int ht = 40) {
	const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();
	hero->pos = 24;
	hero->HP = hp;
	hero->HT = ht;
	spdn::Dungeon::hero = hero;
	spdn::Dungeon::setHeroCharProvider(&heroAsChar);
	return hero;
}

spd::Ref<actors::Wave71TestChar> addEnemy(int pos, int hp = 100) {
	const spd::Ref<actors::Wave71TestChar> enemy =
		spd::makeRef<actors::Wave71TestChar>();
	enemy->pos = pos;
	enemy->HP = hp;
	enemy->HT = hp;
	actors::Actor::add(enemy);
	return enemy;
}

int chargerCharges(heroes::Hero& hero) {
	const spd::Ref<buffs::Buff> charger = hero.buff(kCharger);
	if (charger == nullptr) {
		return -1;
	}
	return static_cast<melee::MeleeWeapon::Charger*>(charger.get())->charges;
}

// ---------------------------------------------------------------------------
// 1. Dagger::sneakAbility.
// ---------------------------------------------------------------------------
void testDaggerSneak() {
	WorldScope world;
	installLevel();
	const spd::Ref<heroes::Hero> hero = makeHero();
	spdn::Dungeon::level->heroFOV[25] = 1;
	const spd::Ref<melee::Dagger> dagger = spd::makeRef<melee::Dagger>();

	melee::Dagger::sneakAbility(hero.get(), 25, 5, 3, *dagger);

	checkInt(hero->pos, 25, "the sneak moves the hero onto the target cell");
	check(hero->buff(kInvisibility) != nullptr,
	      "the sneak grants Invisibility (invisTurns-1)");
	checkInt(chargerCharges(*hero), 1,
	         "beforeAbilityUsed drains one Charger charge");
	check(hero->belongings.abilityWeapon == nullptr,
	      "afterAbilityUsed returns the borrowed ability weapon");
}

void testDaggerSneakOccupied() {
	WorldScope world;
	installLevel();
	const spd::Ref<heroes::Hero> hero = makeHero();
	spdn::Dungeon::level->heroFOV[25] = 1;
	const spd::Ref<actors::Wave71TestChar> enemy = addEnemy(25);
	(void)enemy;
	const spd::Ref<melee::Dagger> dagger = spd::makeRef<melee::Dagger>();

	melee::Dagger::sneakAbility(hero.get(), 25, 5, 3, *dagger);

	checkInt(hero->pos, 24, "an occupied cell cancels the sneak");
	check(hero->buff(kInvisibility) == nullptr,
	      "a cancelled sneak grants no Invisibility");
}

// ---------------------------------------------------------------------------
// 2. Mace::heavyBlowAbility.
// ---------------------------------------------------------------------------
void testMaceHeavyBlow() {
	WorldScope world;
	installLevel();
	const spd::Ref<heroes::Hero> hero = makeHero();
	spdn::Dungeon::level->heroFOV[25] = 1;
	const spd::Ref<actors::Wave71TestChar> enemy = addEnemy(25);
	enemy->alignment = Char::Alignment::ENEMY;
	const spd::Ref<melee::Mace> mace = spd::makeRef<melee::Mace>();

	melee::Mace::heavyBlowAbility(hero.get(), 25, 1.0f, 3, *mace);

	check(enemy->HP < 100, "the heavy blow damages the target");
	check(enemy->buff(kDaze) != nullptr,
	      "a surviving target is dazed (Daze.DURATION)");
	checkInt(chargerCharges(*hero), 1,
	         "the heavy blow drains one Charger charge");
}

// ---------------------------------------------------------------------------
// 3. Sword::cleaveAbility.
// ---------------------------------------------------------------------------
void testSwordCleave() {
	WorldScope world;
	installLevel();
	const spd::Ref<heroes::Hero> hero = makeHero();
	spdn::Dungeon::level->heroFOV[25] = 1;
	const spd::Ref<actors::Wave71TestChar> enemy = addEnemy(25, 1);
	enemy->alignment = Char::Alignment::ENEMY;
	const spd::Ref<melee::Sword> sword = spd::makeRef<melee::Sword>();

	melee::Sword::cleaveAbility(hero.get(), 25, 1.0f, 2, *sword);

	check(!enemy->isAlive(), "the cleave kills a 1-HP target");
	check(hero->buff(kCleaveTracker) != nullptr,
	      "a lethal cleave grants CleaveTracker");
	checkInt(chargerCharges(*hero), 1,
	         "the cleave drains one Charger charge");
}

// ---------------------------------------------------------------------------
// 4. RoundShield::guardAbility.
// ---------------------------------------------------------------------------
void testRoundShieldGuard() {
	WorldScope world;
	installLevel();
	const spd::Ref<heroes::Hero> hero = makeHero();
	const spd::Ref<melee::RoundShield> shield =
		spd::makeRef<melee::RoundShield>();

	melee::RoundShield::guardAbility(hero.get(), 5, *shield);

	const spd::Ref<buffs::Buff> guard = hero->buff(kGuardTracker);
	check(guard != nullptr, "guardAbility attaches GuardTracker");
	if (guard != nullptr) {
		checkInt(guard->icon(), spdn::ui::BuffIndicator::DUEL_GUARD,
		         "GuardTracker uses the DUEL_GUARD icon");
	}
	checkInt(chargerCharges(*hero), 1,
	         "the guard drains one Charger charge");
}

}  // namespace

int main() {
	testDaggerSneak();
	testDaggerSneakOccupied();
	testMaceHeavyBlow();
	testSwordCleave();
	testRoundShieldGuard();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d/%d checks failed\n", g_failures, g_checks);
		return 1;
	}
	std::printf("all %d checks passed\n", g_checks);
	return 0;
}
