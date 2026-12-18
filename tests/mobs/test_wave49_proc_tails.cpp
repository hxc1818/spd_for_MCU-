// Tests for the Wave 49 lane B proc tails and item emitters.
//
// WHAT THIS PINS
//  1. Mob::defenseProc's surprise tail (Java Mob.java:851-867): the
//     sneak-attack counter, Badges.validateRogueUnlock (UNLOCK_ROGUE at 10
//     sneak attacks) and the HIT_STRONG sample -- played immediately for an
//     ordinary attacking weapon and through Sample.playDelayed(0.125f) for a
//     SpiritArrow, which also credits a thrown attack (:845-849).
//  2. TargetHealthIndicator and the SHIELD_OF_LIGHT clause of
//     Char::defenseProc (Char.java:735-743): the constructor registers the
//     singleton, target() tracks a live char and clears for a dead one, and a
//     hero with talent points blocks 1 damage only while the indicator
//     targets the attacker (6 points make the 1/6 roll certain).
//  3. Sickle::harvestAbility (Java Sickle.java:83-123): the out-of-FOV
//     refusal leaves no trace, then the real flow attaches the
//     HarvestBleedTracker, lands the hit through Hero.attack -- which, per
//     Char.java:915-920, consumes the tracker and converts the damage into
//     Bleeding instead of direct HP loss -- and returns the borrowed ability
//     weapon.
//  4. The per-item emitter() overrides: Tengu's BombItem/ShockerItem pour
//     their Java factories into a fresh configured Emitter, and SpiritBow's
//     SpiritArrow only emits leaves while the hero carries the NaturesPower
//     tracker (and never for a sniper shot).
//  5. Weapon's hero factors: accuracyFactor's 1.5^encumbrance division,
//     baseDelay's 1.2^encumbrance multiplication, speedMultiplier's
//     SwordDance bonus, and Hero::STR's STRONGMAN term.
//
// SEAMS (documented, never called in-process -- they abort):
//   MeleeWeapon::beforeAbilityUsed/onAbilityKill/afterAbilityUsed are loud
//   stubs; harvestAbility skips them with TODO notes.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit on failure.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "MobFixture.h"
#include "TestLevel.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bleeding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Tengu.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/LeafParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/SmokeParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/SparkParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/SpiritBow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Sickle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TargetHealthIndicator.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "hal_stub.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace heroes = actors::hero;
namespace items = game::items;
namespace melee = items::weapon::melee;
namespace mobs = actors::mobs;
namespace noosa = spd::game::com::watabou::noosa;
namespace particles = noosa::particles;
namespace ui = game::ui;
namespace weapon = items::weapon;

using testmobs::MobTestMob;
using testmobs::TestLevel;

const char* const kHarvestBleedTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"Sickle$HarvestBleedTracker";
const char* const kBleeding =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";
const char* const kNaturesPowerTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.huntress."
	"NaturesPower$naturesPowerTracker";
const char* const kSwordDance =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"Scimitar$SwordDance";

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkEq(int got, int want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
		++g_failures;
	}
}

void checkNear(float got, float want, const char* what) {
	++g_checks;
	const float diff = got - want;
	const float dist = diff < 0.0f ? -diff : diff;
	if (dist > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

// Dungeon.heroChar() needs an explicit provider once a Hero object exists.
actors::Char* heroAsChar() {
	return game::Dungeon::hero.get();
}

void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
}

spd::Ref<TestLevel> makeLevel() {
	spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, 8, 8);
	game::Dungeon::level = level;
	return level;
}

// ---------------------------------- 1: surprise tail (badge + sample) --

void testSurpriseTail() {
	resetWorld();
	makeLevel();

	const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();
	hero->pos = 27;
	hero->HP = 10;
	hero->HT = 10;
	game::Dungeon::hero = hero;
	game::Dungeon::setHeroCharProvider(&heroAsChar);

	const spd::Ref<MobTestMob> mob = spd::makeRef<MobTestMob>();
	mob->pos = 28;
	mob->HP = 10;
	mob->HT = 10;
	mob->enemySeen = false;  // the stealth clause makes surprisedBy() true

	// The badge set must be loaded before validateRogueUnlock() asks for it;
	// a bundle with an empty badge array keeps the test off the filesystem.
	spd::Bundle empty;
	empty.putStringArray("badges", std::vector<std::string>());
	game::Badges::loadGlobal(empty);
	game::Statistics::sneakAttacks = 9;

	const int samplesBefore = hal_stub_sample_count();
	checkEq(mob->defenseProc(hero.get(), 3), 3,
	        "defenseProc returns Char::defenseProc's damage");
	checkEq(static_cast<int>(game::Statistics::sneakAttacks), 10,
	        "the surprise increments Statistics.sneakAttacks");
	check(game::Badges::isUnlocked(game::Badges::Badge::UNLOCK_ROGUE),
	      "10 sneak attacks validate the rogue unlock");
	checkEq(hal_stub_sample_count(), samplesBefore + 1,
	        "HIT_STRONG plays immediately for an ordinary weapon");

	// A SpiritArrow attacker takes Java's playDelayed branch: nothing plays
	// until the 0.125s delay elapses in game time. It also credits a thrown
	// attack (Mob.java:845-849).
	const spd::Ref<weapon::SpiritBow> bow = spd::makeRef<weapon::SpiritBow>();
	hero->belongings.thrownWeapon =
		spd::makeRef<weapon::SpiritBow::SpiritArrow>(bow.get());

	game::Statistics::thrownAttacks = 0;
	const int delayedBefore = hal_stub_sample_count();
	mob->defenseProc(hero.get(), 3);
	checkEq(hal_stub_sample_count(), delayedBefore,
	        "the SpiritArrow HIT_STRONG is delayed, not immediate");
	checkEq(static_cast<int>(game::Statistics::thrownAttacks), 1,
	        "a missile-weapon attacker credits a thrown attack");

	const float oldElapsed = noosa::Game::elapsed;
	noosa::Game::elapsed = 1.0f;  // more than the 0.125s delay
	noosa::Sample::instance().update();
	noosa::Game::elapsed = oldElapsed;
	checkEq(hal_stub_sample_count(), delayedBefore + 1,
	        "the delayed HIT_STRONG fires once the delay elapses");

	hero->belongings.thrownWeapon = nullptr;
	resetWorld();
}

// ------------------- 2: TargetHealthIndicator and the SHIELD_OF_LIGHT clause --

void testTargetIndicator() {
	resetWorld();
	makeLevel();

	const spd::Ref<MobTestMob> mob = spd::makeRef<MobTestMob>();
	mob->pos = 10;
	mob->HP = 5;
	mob->HT = 5;

	check(ui::TargetHealthIndicator::instance == nullptr,
	      "no indicator exists before one is constructed");
	const spd::Ref<ui::TargetHealthIndicator> indicator =
		spd::makeRef<ui::TargetHealthIndicator>();
	check(ui::TargetHealthIndicator::instance == indicator.get(),
	      "the constructor registers the singleton");

	indicator->target(mob.get());
	check(indicator->target() == mob.get(), "target() keeps a live char");
	// The exact expression Char::defenseProc's SHIELD_OF_LIGHT clause reads.
	check(ui::TargetHealthIndicator::instance->target() == mob.get(),
	      "instance.target() is the clause's left-hand side");

	mob->HP = 0;
	indicator->target(mob.get());
	check(indicator->target() == nullptr,
	      "a dead char clears the indicator's target");

	// The clause itself (Char.java:735-743): a hero with SHIELD_OF_LIGHT
	// blocks 1 damage when the indicator targets the attacker. 6 talent
	// points make `Random.Int(6) < 1+6` certain, so no RNG pin is needed.
	const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();
	hero->pos = 27;
	game::Dungeon::hero = hero;
	game::Dungeon::setHeroCharProvider(&heroAsChar);
	hero->talents.add(spd::LinkedHashMap<heroes::Talent, int32_t>());
	hero->talents.get(0).put(heroes::Talent::SHIELD_OF_LIGHT, 6);

	const spd::Ref<MobTestMob> attacker = spd::makeRef<MobTestMob>();
	attacker->pos = 28;
	attacker->HP = 10;
	attacker->HT = 10;

	indicator->target(attacker.get());
	checkEq(hero->defenseProc(attacker.get(), 5), 4,
	        "a targeted attacker is blocked for 1 damage");

	indicator->target(nullptr);
	checkEq(hero->defenseProc(attacker.get(), 5), 5,
	        "an untargeted attacker is not blocked");

	indicator->target(attacker.get());
	ui::TargetHealthIndicator::instance = nullptr;
	checkEq(hero->defenseProc(attacker.get(), 5), 5,
	        "no indicator instance: the clause is not taken");

	resetWorld();
}

// ------------------------------------------ 3: Sickle::harvestAbility --

// A real Sickle that keeps the harvest flow off Weapon::proc's loud stub --
// the only weapon stub the armed hero path still reaches now that
// KindOfWeapon::damageRoll(Hero) is ported (Wave 50 lane A). The same shape as
// lane B's Wave50RecordingSickle in tests/items/test_wave50_melee_abilities.cpp.
class HarvestTestSickle : public melee::Sickle {
public:
	int proc(actors::Char* attacker, actors::Char* defender,
	         int damage) override {
		(void)attacker;
		(void)defender;
		return damage;
	}
};

void testHarvestAbility() {
	resetWorld();
	const spd::Ref<TestLevel> level = makeLevel();

	const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();
	hero->pos = 27;
	hero->HP = 40;
	hero->HT = 40;
	game::Dungeon::hero = hero;
	game::Dungeon::setHeroCharProvider(&heroAsChar);

	const spd::Ref<MobTestMob> enemy = spd::makeRef<MobTestMob>();
	enemy->pos = 28;
	enemy->HP = 100;
	enemy->HT = 100;
	actors::Actor::add(enemy);

	const spd::Ref<HarvestTestSickle> wep =
		spd::makeRef<HarvestTestSickle>();
	// The Sickle is the ABILITY weapon, not the equipped one. MeleeWeapon's
	// beforeAbilityUsed now installs it as belongings.abilityWeapon, so the
	// attack runs the armed hero path: KindOfWeapon::damageRoll(Hero) is
	// ported (Wave 50 lane A), and Weapon::proc -- still a loud stub -- is
	// overridden by HarvestTestSickle. Weapon::accuracyFactor/baseDelay/
	// speedMultiplier are pinned directly in testWeaponHeroFactors() instead.

	game::Statistics::sneakAttacks = 0;

	// Out of the hero's FOV: Java warns and returns before touching anything.
	level->heroFOV[28] = 0;
	const int hpBeforeRefusal = enemy->HP;
	melee::Sickle::harvestAbility(hero.get(), 28, 0.0f, 5, *wep);
	check(hero->buff(kHarvestBleedTracker) == nullptr,
	      "an out-of-FOV harvest attaches no tracker");
	checkEq(enemy->HP, hpBeforeRefusal,
	        "an out-of-FOV harvest deals no damage");

	// The full flow: the hit lands, and because the hero carries the harvest
	// tracker the damage is converted into Bleeding (Char.java:915-920) --
	// the tracker is consumed and no direct HP damage is dealt.
	level->heroFOV[28] = 1;
	const int hpBefore = enemy->HP;
	melee::Sickle::harvestAbility(hero.get(), 28, 0.0f, 5, *wep);
	check(hero->buff(kHarvestBleedTracker) == nullptr,
	      "the harvest tracker is consumed by the bleed conversion");
	const spd::Ref<buffs::Buff> bleedBuff = enemy->buff(kBleeding);
	check(bleedBuff != nullptr, "the harvest hit lands as Bleeding");
	if (bleedBuff != nullptr) {
		check(static_cast<buffs::Bleeding*>(bleedBuff.get())->level() > 0.0f,
		      "the bleed carries the hit's level");
	}
	checkEq(enemy->HP, hpBefore,
	        "the harvest deals no direct HP damage (bleed instead)");
	check(hero->belongings.abilityWeapon == nullptr,
	      "the ability weapon is cleared after the ability");

	resetWorld();
}

// --------------------- 3b: Weapon's hero factors and Hero::STR --------

// Weapon::accuracyFactor/baseDelay/speedMultiplier used to refuse for a Hero
// even though every dependency they need is ported. Pin the encumbrance
// arithmetic, the speed multiplier and Hero::STR itself.
void testWeaponHeroFactors() {
	resetWorld();
	makeLevel();

	const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();
	hero->pos = 27;
	game::Dungeon::hero = hero;
	game::Dungeon::setHeroCharProvider(&heroAsChar);
	const spd::Ref<MobTestMob> target = spd::makeRef<MobTestMob>();
	target->pos = 28;
	target->HP = 10;
	target->HT = 10;

	const spd::Ref<melee::Sickle> wep = spd::makeRef<melee::Sickle>();

	// Sickle is tier 2: STRReq 12 at +0. STR 10 -> encumbrance 2.
	hero->STR_ = 10;
	checkEq(hero->STR(), 10, "a bare hero has its base STR");
	checkEq(wep->STRReq(), 12, "the sickle needs 12 STR");
	checkNear(wep->accuracyFactor(hero.get(), target.get()),
	          0.68f / 2.25f, "accuracyFactor: ACC / 1.5^encumbrance");
	hero->STR_ = 20;
	checkNear(wep->accuracyFactor(hero.get(), target.get()), 0.68f,
	          "accuracyFactor: no penalty once STR meets the requirement");

	// baseDelay multiplies by 1.2^encumbrance (2 -> 1.44).
	hero->STR_ = 10;
	const float encumberedDelay = wep->baseDelay(hero.get());
	hero->STR_ = 20;
	const float freeDelay = wep->baseDelay(hero.get());
	checkNear(encumberedDelay / freeDelay, 1.44f,
	          "baseDelay: delay * 1.2^encumbrance");

	// speedMultiplier: RingOfFuror with no ring is 1, SwordDance adds 0.6.
	checkNear(wep->speedMultiplier(hero.get()), 1.0f,
	          "no ring and no sword dance: speed 1");
	const spd::Ref<testmobs::bufftest::NamedBuff> dance =
		spd::makeRef<testmobs::bufftest::NamedBuff>(kSwordDance);
	check(dance->attachTo(*hero), "the SwordDance tracker attaches");
	checkNear(wep->speedMultiplier(hero.get()), 1.6f,
	          "SwordDance adds 0.6 speed");

	// Hero::STR: base STR plus the STRONGMAN talent's
	// floor(STR*(0.03+0.05*n)).
	hero->STR_ = 10;
	hero->talents.add(spd::LinkedHashMap<heroes::Talent, int32_t>());
	hero->talents.get(0).put(heroes::Talent::STRONGMAN, 2);
	checkEq(hero->STR(), 11, "STRONGMAN 2 adds floor(10*0.13) = 1 STR");

	resetWorld();
}

// --------------------------------------------- 4: per-item emitters --

void testItemEmitters() {
	resetWorld();
	makeLevel();

	// Tengu's BombItem: smoke spew at (7.5, 3.5).
	{
		const spd::Ref<mobs::Tengu::BombAbility::BombItem> bomb =
			spd::makeRef<mobs::Tengu::BombAbility::BombItem>();
		const spd::Ref<particles::Emitter> emitter(bomb->emitter());
		check(emitter != nullptr, "BombItem returns an emitter");
		if (emitter != nullptr) {
			checkNear(emitter->x, 7.5f, "BombItem emitter x");
			checkNear(emitter->y, 3.5f, "BombItem emitter y");
			check(!emitter->fillTarget,
			      "BombItem emitter does not fill its target");
			check(emitter->on, "BombItem emitter pours");
		}
	}

	// Tengu's ShockerItem: sparks at (5, 5).
	{
		const spd::Ref<mobs::Tengu::ShockerAbility::ShockerItem>
			shocker =
				spd::makeRef<mobs::Tengu::ShockerAbility::ShockerItem>();
		const spd::Ref<particles::Emitter> emitter(shocker->emitter());
		check(emitter != nullptr, "ShockerItem returns an emitter");
		if (emitter != nullptr) {
			checkNear(emitter->x, 5.0f, "ShockerItem emitter x");
			checkNear(emitter->y, 5.0f, "ShockerItem emitter y");
			check(!emitter->fillTarget,
			      "ShockerItem emitter does not fill its target");
			check(emitter->on, "ShockerItem emitter pours");
		}
	}

	// SpiritBow's SpiritArrow: no tracker, no emitter; with the NaturesPower
	// tracker on the hero it pours leaves at (5, 5); a sniper shot stays off.
	const spd::Ref<weapon::SpiritBow> bow = spd::makeRef<weapon::SpiritBow>();
	const spd::Ref<weapon::SpiritBow::SpiritArrow> arrow =
		spd::makeRef<weapon::SpiritBow::SpiritArrow>(bow.get());
	check(arrow->emitter() == nullptr,
	      "a plain SpiritArrow returns the inherited null emitter");

	const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();
	game::Dungeon::hero = hero;
	const spd::Ref<testmobs::bufftest::NamedBuff> tracker =
		spd::makeRef<testmobs::bufftest::NamedBuff>(kNaturesPowerTracker);
	check(tracker->attachTo(*hero), "the NaturesPower tracker attaches");
	{
		const spd::Ref<particles::Emitter> emitter(arrow->emitter());
		check(emitter != nullptr,
		      "the NaturesPower tracker turns the arrow's emitter on");
		if (emitter != nullptr) {
			checkNear(emitter->x, 5.0f, "SpiritArrow emitter x");
			checkNear(emitter->y, 5.0f, "SpiritArrow emitter y");
			check(!emitter->fillTarget,
			      "SpiritArrow emitter does not fill its target");
			check(emitter->on, "SpiritArrow emitter pours");
		}
	}

	bow->sniperSpecial = true;
	check(arrow->emitter() == nullptr,
	      "a sniper shot suppresses the arrow's leaf emitter");

	resetWorld();
}

}  // namespace

int main() {
	testSurpriseTail();
	testTargetIndicator();
	testHarvestAbility();
	testWeaponHeroFactors();
	testItemEmitters();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave49_proc_tails: all %d checks passed\n", g_checks);
	return 0;
}
