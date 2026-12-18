// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing
// and its nested classes (DwarfKing.java v4.0.3, 811 lines).
//
// WHAT THIS PINS
//  1. The instance initializer (:82-91): HP == HT == 300 (450 under
//     STRONGER_BOSSES), EXP 40, defenseSkill 22, the KingSprite dotted name,
//     BOSS/UNDEAD, phase 1 and the challenge-dependent cooldown bounds.
//  2. damageRoll = NormalIntRange(15,25), attackSkill = 26, and drRoll's Java
//     draw order (Char::drRoll first, then NormalIntRange(0,10)).
//  3. Phase 1 -> 2 (:491-517): HP clamps at 50, the king jumps to the arena
//     throne, gains IMMOVABLE and a DKBarrior shield of full HT, its Summoning
//     buffs are detached, summonsMade resets and the cooldowns lose dmg/8.
//  4. Phase 2 invulnerability (:446-453): every source is blocked except
//     KingDamager; a KingDamager hit with a depleted shield flips to phase 3
//     (:518-536), which removes IMMOVABLE, sets summonsMade = 1 and lets
//     isAlive() follow Char again at 0 HP (:542-545).
//  5. DKBarrior (:797-809): +1 shield then Barrier's decay, icon NONE.
//  6. KingDamager (:770-795): revivePersists, detach damages the king by
//     HT/12 (HT/18 under the challenge), act detaches off-ENEMY targets.
//  7. LifeLink (:347-372): the furthest unlinked subject and the king get
//     reciprocal LifeLink.object ids; already-linked subjects are skipped; a
//     LifeLink-sourced damage call routes through Char::damage.
//  8. Summon waves: phase 2 act() attaches a Summoning whose act() spawns the
//     selected minion at a pedestal (HUNTING, maxLvl -2, KingDamager in phase
//     2); the pool rotation is ghouls/monk-or-warlock and the challenge golem;
//     an occupied pedestal damages the occupant and the king.
//  9. LockedFloor (:485-489): addTime(dmg/3), dmg/5 under STRONGER_BOSSES, and
//     no credit for an immune source.
// 10. isImmune (:595-602): Doom's amplification is refused in phase 2+ only
//     while Doom is attached, dispatched through Char (virtual).
// 11. Bundle round-trips: the five king keys and the three Summoning keys,
//     including Java's "class <name>" encoding of the summon Class.
// 12. The registry resolves DwarfKing and each nested class under its JVM
//     binary name, and the linkage anchors keep LifeLink/Doom/Degrade/Sheep/
//     WandOfLightning registered.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#include "MobFixture.h"
#include "TestLevel.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "compat/java_list.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Doom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LifeLink.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DwarfKing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Sheep.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace mobs = actors::mobs;
namespace levels = game::levels;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::TestEnemy;
using testmobs::TestHero;
using testmobs::TestLevel;

const char* const kKingName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing";
const char* const kDKGhoulName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$DKGhoul";
const char* const kDKMonkName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$DKMonk";
const char* const kDKWarlockName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$DKWarlock";
const char* const kDKGolemName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$DKGolem";
const char* const kSummoningName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$Summoning";
const char* const kKingDamagerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$KingDamager";
const char* const kDKBarriorName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$DKBarrior";

const char* const kLifeLinkName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LifeLink";
const char* const kDoomName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Doom";
const char* const kDegradeName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Degrade";
const char* const kSheepName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.Sheep";
const char* const kWandOfLightningName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfLightning";

// 9x9 open arena: throne (4,4), four interior pedestals, king default (3,3).
constexpr int32_t kThrone = 40;
const std::vector<int32_t> kPedestals = {11, 13, 21, 23};
constexpr int32_t kKingPos = 30;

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

// Every test starts from a blank world: no actors, no level, no hero seam, no
// held allies, no limited drops, no challenges, a fresh scoreboard, the default
// RNG stack and no installed boss arena.
void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	testmobs::heroSlot() = nullptr;
	mobs::Mob::clearHeldAllies();
	game::Dungeon::LimitedDrops::reset();
	game::Dungeon::challenges = 0;
	game::Statistics::reset();
	watabou::Random::resetGenerators();
	mobs::DwarfKing::clearBossArenaForTest();
}

spd::Ref<TestLevel> openLevel() {
	resetWorld();
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, 9, 9);
	game::Dungeon::level = level;
	return level;
}

spd::Ref<TestHero> installHero(int pos = 14) {
	const auto hero = spd::makeRef<TestHero>();
	hero->pos = pos;
	hero->HP = 100;
	hero->HT = 100;
	actors::Actor::add(hero);
	testmobs::heroSlot() = hero.get();
	game::Dungeon::setHeroCharProvider(&testmobs::heroProvider);
	return hero;
}

spd::Ref<buffs::LockedFloor> attachLock(const spd::Ref<TestHero>& hero) {
	const auto lock = spd::makeRef<buffs::LockedFloor>();
	const bool attached = lock->attachTo(*hero);
	check(attached, "LockedFloor attaches to the hero stand-in");
	return lock;
}

// LockedFloor.left is private; its own save key is the observable.
float lockLeft(const spd::Ref<buffs::LockedFloor>& lock) {
	spd::Bundle bundle;
	lock->storeInBundle(bundle);
	return bundle.getFloat("left");
}

// A buff that grants immunity to one damage-source class name.
class ImmuneBuff : public testmobs::bufftest::NamedBuff {
public:
	ImmuneBuff() : NamedBuff("com.test.DwarfKingImmuneBuff") {}

	spd::ArrayList<spd::String> immunities() const override {
		spd::ArrayList<spd::String> list =
			testmobs::bufftest::NamedBuff::immunities();
		list.add(spd::String("com.test.DwarfKingImmuneHit"));
		return list;
	}
};

// The last Summoning attached to `c` (insertion order), or null.
spd::Ref<mobs::DwarfKing::Summoning> summoningOf(actors::Char& c) {
	spd::Ref<mobs::DwarfKing::Summoning> last;
	for (const spd::Ref<buffs::Buff>& b : c.buffs(kSummoningName)) {
		last = std::static_pointer_cast<mobs::DwarfKing::Summoning>(b);
	}
	return last;
}

int32_t summoningCount(actors::Char& c) {
	return c.buffs(kSummoningName).size();
}

spd::Ref<mobs::DwarfKing::DKBarrior> barrierOf(actors::Char& c) {
	return std::static_pointer_cast<mobs::DwarfKing::DKBarrior>(
		c.buff(kDKBarriorName));
}

bool levelHasMob(levels::Level& level, actors::Char* ch) {
	for (const spd::Ref<mobs::Mob>& m : level.mobs) {
		if (m.get() == ch) return true;
	}
	return false;
}

void addToLevel(levels::Level& level, const spd::Ref<mobs::Mob>& m) {
	level.mobs.add(m);
	actors::Actor::add(m);
}

// ---------------------------------------------------------------------------
// 1. Constructor defaults
// ---------------------------------------------------------------------------

void testDefaults() {
	resetWorld();
	const auto king = spd::makeRef<mobs::DwarfKing>();
	checkEq(king->HP, 300, "DwarfKing HP");
	checkEq(king->HT, 300, "DwarfKing HT");
	checkEq(king->EXP, 40, "DwarfKing EXP");
	checkEq(king->defenseSkill_, 22, "DwarfKing defenseSkill field");
	checkEq(king->phase, 1, "DwarfKing starts in phase 1");
	checkEq(king->summonsMade, 0, "no summons yet");
	checkEq(king->MIN_COOLDOWN, 10, "MIN_COOLDOWN");
	checkEq(king->MAX_COOLDOWN, 14, "MAX_COOLDOWN");
	checkBits(king->summonCooldown, 0.0f, "summon cooldown starts at 0");
	checkBits(king->abilityCooldown, 0.0f, "ability cooldown starts at 0");
	checkEq(king->lastAbility, mobs::DwarfKing::NONE, "lastAbility starts NONE");
	check(king->alignment == actors::Char::Alignment::ENEMY,
	      "DwarfKing alignment ENEMY (Mob's constructor)");
	check(king->properties().contains(actors::Char::Property::BOSS),
	      "DwarfKing has the BOSS property");
	check(king->properties().contains(actors::Char::Property::UNDEAD),
	      "DwarfKing has the UNDEAD property");
	check(std::strcmp(king->javaClassName(), kKingName) == 0,
	      "DwarfKing javaClassName");
	check(king->spriteClass != nullptr &&
	          std::strcmp(king->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "KingSprite") == 0,
	      "DwarfKing spriteClass is KingSprite");

	resetWorld();
	game::Dungeon::challenges = game::Challenges::STRONGER_BOSSES;
	const auto strong = spd::makeRef<mobs::DwarfKing>();
	checkEq(strong->HP, 450, "STRONGER_BOSSES DwarfKing HP");
	checkEq(strong->HT, 450, "STRONGER_BOSSES DwarfKing HT");
	checkEq(strong->MIN_COOLDOWN, 8, "STRONGER_BOSSES MIN_COOLDOWN");
	checkEq(strong->MAX_COOLDOWN, 10, "STRONGER_BOSSES MAX_COOLDOWN");
}

// ---------------------------------------------------------------------------
// 2. damageRoll / attackSkill / drRoll
// ---------------------------------------------------------------------------

void testStats() {
	resetWorld();
	const auto king = spd::makeRef<mobs::DwarfKing>();

	const int64_t seed = 0x9002;
	constexpr int kDraws = 100;

	std::vector<int32_t> got;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) got.push_back(king->damageRoll());
	watabou::Random::popGenerator();

	std::vector<int32_t> want;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) {
		want.push_back(watabou::Random::NormalIntRange(15, 25));
	}
	watabou::Random::popGenerator();
	check(got == want, "damageRoll is exactly NormalIntRange(15,25)");

	checkEq(king->attackSkill(nullptr), 26, "attackSkill is 26");

	// Char::drRoll() consumes its two draws before the (0,10) roll.
	watabou::Random::pushGenerator(seed);
	// Java evaluates the operands left to right; C++ does not.
	const int32_t charRoll = watabou::Random::NormalIntRange(0, 0);
	const int32_t kingRoll = watabou::Random::NormalIntRange(0, 10);
	const int32_t wantDr = charRoll + kingRoll;
	watabou::Random::popGenerator();
	watabou::Random::pushGenerator(seed);
	const int32_t gotDr = king->drRoll();
	watabou::Random::popGenerator();
	checkEq(gotDr, wantDr, "drRoll is Char::drRoll + NormalIntRange(0,10)");
	check(gotDr >= 0 && gotDr <= 10, "drRoll stays in range");
}

// ---------------------------------------------------------------------------
// 3. Phase 1 -> 2
// ---------------------------------------------------------------------------

void testPhase1ToPhase2() {
	const auto level = openLevel();
	mobs::DwarfKing::setBossArenaForTest(kThrone, kPedestals);

	const auto king = spd::makeRef<mobs::DwarfKing>();
	king->pos = kKingPos;
	king->HP = 100;
	king->HT = 300;

	const auto pending = spd::makeRef<mobs::DwarfKing::Summoning>();
	pending->pos = kPedestals[0];
	pending->delay = 2;
	pending->summon = kDKGhoulName;
	check(pending->attachTo(*king), "a Summoning attaches to the king");

	king->damage(60, actors::Char::DamageSource("com.test.DwarfKingHit"));

	checkEq(king->phase, 2, "50 HP clamps and enters phase 2");
	checkEq(king->HP, 50, "phase 2 starts at 50 HP");
	checkEq(king->pos, kThrone, "the king jumps to the arena throne");
	check(king->properties().contains(actors::Char::Property::IMMOVABLE),
	      "phase 2 is IMMOVABLE");
	checkEq(king->summonsMade, 0, "phase 2 resets summonsMade");
	checkBits(king->abilityCooldown, -7.5f,
	          "60 damage removes 60/8 ability cooldown");
	checkBits(king->summonCooldown, -7.5f,
	          "60 damage removes 60/8 summon cooldown");
	check(summoningCount(*king) == 0, "phase 2 detaches every Summoning");

	const auto barrier = barrierOf(*king);
	check(barrier != nullptr, "phase 2 attaches DKBarrior");
	if (barrier != nullptr) {
		checkEq(barrier->shielding(), 300, "DKBarrior starts at full HT");
	}

	check(king->isInvulnerable("com.test.DwarfKingHit"),
	      "phase 2 is invulnerable to ordinary sources");
	check(!king->isInvulnerable(kKingDamagerName),
	      "phase 2 is not invulnerable to KingDamager");

	// A second hit in phase 2 does not move HP.
	king->damage(50, actors::Char::DamageSource("com.test.DwarfKingHit"));
	checkEq(king->HP, 50, "phase 2 ignores ordinary damage");

	(void)level;
}

// ---------------------------------------------------------------------------
// 4. Phase 2 -> 3 and isAlive
// ---------------------------------------------------------------------------

void testPhase2ToPhase3() {
	openLevel();
	const auto king = spd::makeRef<mobs::DwarfKing>();
	king->pos = kKingPos;
	king->phase = 2;
	king->HP = king->HT = 300;

	const auto barrier = barrierOf(*king);
	check(barrier == nullptr, "no barrier before it is attached");

	const auto attached = spd::makeRef<mobs::DwarfKing::DKBarrior>();
	check(attached->attachTo(*king), "DKBarrior attaches");
	attached->setShield(50);

	// A plain source is invulnerable: Java returns before the shield check.
	attached->decShield(50);
	king->damage(50, actors::Char::DamageSource("com.test.DwarfKingHit"));
	checkEq(king->phase, 2, "invulnerable damage does not advance the phase");
	checkEq(king->HP, 300, "invulnerable damage leaves HP alone");

	// KingDamager goes through, and with no shield left flips phase 3.
	const auto damager = spd::makeRef<mobs::DwarfKing::KingDamager>();
	king->damage(20, *damager);
	checkEq(king->phase, 3, "KingDamager with 0 shield enters phase 3");
	checkEq(king->HP, 280, "KingDamager damage lands");
	checkEq(king->summonsMade, 1,
	      "phase 3 starts summonsMade at 1 (monk/warlock on 3rd)");
	check(!king->properties().contains(actors::Char::Property::IMMOVABLE),
	      "phase 3 is mobile again");

	check(king->isAlive(), "phase 3 is alive at positive HP");
	king->HP = 0;
	// Java: super.isAlive() || phase != 3 -- the extra clause is exactly what
	// stops applying in phase 3, so 0 HP is dead there.
	check(!king->isAlive(), "phase 3 isAlive follows Char at 0 HP");
	check(!king->Mob::isAlive(), "Mob::isAlive is false at 0 HP");
	check(king->isInvulnerable("com.test.DwarfKingHit") == false,
	      "phase 3 loses the blanket invulnerability");

	// Java's deferred damage: Viscosity is unported, so the port applies the
	// damage directly (documented divergence) -- HP must still drop.
	king->HP = 100;
	king->damage(10, actors::Char::DamageSource("com.test.DwarfKingHit"));
	checkEq(king->HP, 90, "phase 3 damage applies directly (Viscosity seam)");
}

// ---------------------------------------------------------------------------
// 5. DKBarrior
// ---------------------------------------------------------------------------

void testDKBarrior() {
	openLevel();
	const auto king = spd::makeRef<mobs::DwarfKing>();
	king->pos = kKingPos;

	const auto barrier = spd::makeRef<mobs::DwarfKing::DKBarrior>();
	check(barrier->attachTo(*king), "DKBarrior attaches for the act test");
	barrier->setShield(19);
	checkEq(barrier->icon(), game::ui::BuffIndicator::NONE,
	        "DKBarrior icon is NONE");

	// incShield() (+1) then Barrier's decay (min(1, 20/20) == 1) cancel out.
	check(barrier->act(), "DKBarrior::act returns Barrier's result");
	checkEq(barrier->shielding(), 19, "DKBarrior act is +1 then -1");
	barrier->detach();
}

// ---------------------------------------------------------------------------
// 6. KingDamager
// ---------------------------------------------------------------------------

void testKingDamager() {
	const auto level = openLevel();
	const auto king = spd::makeRef<mobs::DwarfKing>();
	king->pos = kKingPos;
	king->HP = king->HT = 300;
	level->mobs.add(king);

	const auto minion = spd::makeRef<mobs::DwarfKing::DKMonk>();
	minion->pos = kKingPos + 1;
	addToLevel(*level, minion);

	const auto damager =
		buffs::Buff::affect<mobs::DwarfKing::KingDamager>(minion,
		                                                  kKingDamagerName);
	check(damager != nullptr, "KingDamager attaches to a minion");
	check(damager->revivePersists, "KingDamager sets revivePersists");

	// ENEMY target: the damager stays.
	minion->alignment = actors::Char::Alignment::ENEMY;
	check(damager->act(), "KingDamager::act returns true");
	check(minion->buff(kKingDamagerName) != nullptr,
	      "KingDamager stays on an ENEMY target");

	// Off-ENEMY: detach, which damages every DwarfKing by HT/12.
	minion->alignment = actors::Char::Alignment::ALLY;
	check(damager->act(), "KingDamager::act still returns true");
	check(minion->buff(kKingDamagerName) == nullptr,
	      "KingDamager detaches off an ENEMY target");
	checkEq(king->HP, 300 - 300 / 12,
	        "detach deals HT/12 to the king");

	// STRONGER_BOSSES uses HT/18.
	game::Dungeon::challenges = game::Challenges::STRONGER_BOSSES;
	king->HP = 300;
	const auto damager2 =
		buffs::Buff::affect<mobs::DwarfKing::KingDamager>(minion,
		                                                  kKingDamagerName);
	minion->alignment = actors::Char::Alignment::ALLY;
	(void)damager2->act();
	checkEq(king->HP, 300 - 300 / 18,
	        "detach deals HT/18 under STRONGER_BOSSES");
}

// ---------------------------------------------------------------------------
// 7. LifeLink subjects
// ---------------------------------------------------------------------------

void testLifeLinkSubjects() {
	const auto level = openLevel();

	const auto king = spd::makeRef<mobs::DwarfKing>();
	king->pos = kKingPos;

	const auto nearMonk = spd::makeRef<mobs::DwarfKing::DKMonk>();
	nearMonk->pos = kKingPos + 1;
	addToLevel(*level, nearMonk);

	const auto farMonk = spd::makeRef<mobs::DwarfKing::DKMonk>();
	farMonk->pos = 70;  // (7,7), far corner of the interior
	addToLevel(*level, farMonk);

	// Not subjects: a wrong alignment and a non-minion mob.
	const auto allyMonk = spd::makeRef<mobs::DwarfKing::DKMonk>();
	allyMonk->pos = 50;
	allyMonk->alignment = actors::Char::Alignment::ALLY;
	addToLevel(*level, allyMonk);
	const auto nonMinion = spd::makeRef<mobs::Rat>();
	nonMinion->pos = 60;
	addToLevel(*level, nonMinion);

	checkEq(king->getSubjects().size(), 2,
	        "getSubjects keeps only ENEMY DK-pool minions");

	check(king->lifeLinkSubject(), "the first LifeLink finds a subject");
	const spd::Ref<buffs::Buff> kingLink =
		king->buff(kLifeLinkName);
	check(kingLink != nullptr, "the king carries LifeLink");
	const auto farLink = std::static_pointer_cast<buffs::LifeLink>(
		farMonk->buff(kLifeLinkName));
	check(farLink != nullptr, "the furthest subject carries LifeLink");
	if (kingLink != nullptr && farLink != nullptr) {
		const auto kingAsLink =
			std::static_pointer_cast<buffs::LifeLink>(kingLink);
		checkEq(kingAsLink->object, farMonk->id(),
		        "the king links to the furthest subject");
		checkEq(farLink->object, king->id(),
		        "the subject links back to the king");
	}

	// The far one is linked now, so the next call picks the near one.
	check(king->lifeLinkSubject(), "a second LifeLink finds the next subject");
	const auto nearLink = std::static_pointer_cast<buffs::LifeLink>(
		nearMonk->buff(kLifeLinkName));
	check(nearLink != nullptr, "the near subject is linked next");
	if (nearLink != nullptr) {
		checkEq(nearLink->object, king->id(),
		        "the near subject links back to the king");
	}

	// Both subjects are linked: nothing left.
	check(!king->lifeLinkSubject(), "no unlinked subject remains");

	// LifeLink-sourced damage is accepted by Char::damage (its gate refuses
	// only the unported split for other sources).
	const int32_t hpBefore = king->HP;
	const auto ownLink = std::static_pointer_cast<buffs::LifeLink>(
		king->buff(kLifeLinkName));
	if (ownLink != nullptr) {
		king->damage(5, *ownLink);
		checkEq(king->HP, hpBefore - 5,
		        "LifeLink-sourced damage routes through Char::damage");
	}
}

// ---------------------------------------------------------------------------
// 8. Summon waves
// ---------------------------------------------------------------------------

void testSummonWaves() {
	const auto level = openLevel();
	mobs::DwarfKing::setBossArenaForTest(kThrone, kPedestals);

	const auto king = spd::makeRef<mobs::DwarfKing>();
	king->pos = kKingPos;
	king->phase = 2;
	king->HP = king->HT = 300;
	king->summonsMade = 0;

	check(king->act(), "phase 2 act returns true");
	checkEq(king->summonsMade, 1, "one summon was queued");
	checkBits(king->cooldown(), 3.0f, "phase 2 spends 3 turns");

	const auto summoning = summoningOf(*king);
	check(summoning != nullptr, "a Summoning is attached");
	if (summoning == nullptr) return;
	checkEq(summoning->delay, 3, "the summoning delay is 3");
	check(std::strcmp(summoning->summon, kDKGhoulName) == 0,
	      "the first summon is a ghoul");
	bool posIsPedestal = false;
	for (const int32_t p : kPedestals) {
		if (summoning->getPos() == p) posIsPedestal = true;
	}
	check(posIsPedestal, "the summoning position is one of the pedestals");

	// Drive the delay down to the spawn.
	check(summoning->act() && summoning->delay == 2, "delay 3 -> 2");
	check(summoning->act() && summoning->delay == 1, "delay 3 -> 1");
	check(summoning->act(), "the spawn turn returns true");

	actors::Char* const spawnedChar =
		actors::Actor::findChar(summoning->pos);
	mobs::Mob* const spawned =
		spawnedChar == nullptr ? nullptr
		                       : static_cast<mobs::Mob*>(spawnedChar);
	check(spawned != nullptr, "a minion spawned at the pedestal");
	if (spawned != nullptr) {
		check(std::strcmp(spawned->javaClassName(), kDKGhoulName) == 0,
		      "the spawned minion is a DKGhoul");
		checkEq(spawned->maxLvl, -2, "the minion has maxLvl -2");
		check(spawned->state == spawned->HUNTING,
		      "the minion starts HUNTING");
		check(spawned->buff(kKingDamagerName) != nullptr,
		      "phase 2 minions carry KingDamager");
		check(levelHasMob(*level, spawned),
		      "the minion joined Dungeon.level.mobs");
	}
	check(king->buff(kSummoningName) == nullptr,
	      "the Summoning detaches after spawning");

	// Non-challenge pool: the 4th summon is a monk or a warlock.
	king->summonsMade = 3;
	check(king->summonSubject(3), "the 4th summon is queued");
	const auto fourth = summoningOf(*king);
	check(fourth != nullptr, "the 4th Summoning is attached");
	if (fourth != nullptr) {
		check(std::strcmp(fourth->summon, kDKMonkName) == 0 ||
		          std::strcmp(fourth->summon, kDKWarlockName) == 0,
		      "the 4th summon is a monk or a warlock");
		fourth->detach();
	}

	// Challenge pool: every 9th summon is a golem.
	game::Dungeon::challenges = game::Challenges::STRONGER_BOSSES;
	king->summonsMade = 8;
	check(king->summonSubject(3), "the 9th challenge summon is queued");
	const auto ninth = summoningOf(*king);
	check(ninth != nullptr, "the 9th Summoning is attached");
	if (ninth != nullptr) {
		check(std::strcmp(ninth->summon, kDKGolemName) == 0,
		      "the 9th challenge summon is a golem");
		ninth->detach();
	}
}

void testPhase3Summons() {
	openLevel();
	mobs::DwarfKing::setBossArenaForTest(kThrone, kPedestals);

	const auto king = spd::makeRef<mobs::DwarfKing>();
	king->pos = kKingPos;
	king->phase = 3;
	king->HP = king->HT = 300;
	king->state = king->PASSIVE;
	king->summonsMade = 0;

	check(king->act(), "phase 3 act returns Mob's result");
	checkEq(king->summonsMade, 1, "phase 3 summoned one subject");
	checkEq(summoningCount(*king), 1, "phase 3 attached one Summoning");

	// Four inbound summons is the cap (:296).
	const auto first = summoningOf(*king);
	if (first != nullptr) first->detach();
	for (const int32_t p : kPedestals) {
		const auto filler = spd::makeRef<mobs::DwarfKing::Summoning>();
		filler->pos = p;
		filler->delay = 5;
		filler->summon = kDKMonkName;
		check(filler->attachTo(*king), "a filler Summoning attaches");
	}
	checkEq(summoningCount(*king), 4, "four pending summons");
	(void)king->act();
	checkEq(summoningCount(*king), 4,
	        "four pending summons stop new summons");
	checkEq(king->summonsMade, 1, "no summon counter increment at the cap");
}

void testSummonOccupied() {
	const auto level = openLevel();
	mobs::DwarfKing::setBossArenaForTest(kThrone, {10});

	// Wall in every neighbour of pedestal 10 so it cannot relocate.
	const int32_t pedestal = 10;
	const std::vector<int32_t> neighbours =
		spd::game::com::watabou::utils::PathFinder::NEIGHBOURS8;
	for (const int32_t i : neighbours) {
		level->map[static_cast<size_t>(pedestal + i)] = levels::Terrain::WALL;
	}
	level->buildFlagMaps();

	const auto occupant = spd::makeRef<TestEnemy>();
	occupant->pos = pedestal;
	occupant->HP = occupant->HT = 1000;
	actors::Actor::add(occupant);

	const auto king = spd::makeRef<mobs::DwarfKing>();
	king->pos = kKingPos;
	king->phase = 2;
	king->HP = king->HT = 300;
	const auto barrier = spd::makeRef<mobs::DwarfKing::DKBarrior>();
	check(barrier->attachTo(*king), "the barrier attaches");
	barrier->setShield(1000);

	const auto summoning = spd::makeRef<mobs::DwarfKing::Summoning>();
	summoning->pos = pedestal;
	summoning->delay = 1;
	summoning->summon = kDKGhoulName;
	check(summoning->attachTo(*king), "the Summoning attaches");

	check(summoning->act(), "the occupied summon act returns true");
	const int32_t lost = 1000 - occupant->HP;
	check(lost >= 20 && lost <= 40,
	      "an occupied pedestal takes NormalIntRange(20,40)");
	// The attached barrier is a ShieldBuff, so Char::damage routes the king's
	// HT/12 hit through ShieldBuff.processDamage first (Char.java:986-989):
	// the shield takes it and HP is untouched, exactly like Java.
	checkEq(king->HP, 300, "the king's HP is untouched while shielded");
	checkEq(barrier->shielding(), 1000 - 300 / 12,
	        "the king's barrier takes HT/12 when the summon is blocked");
	checkEq(king->phase, 2, "the barrier keeps the king in phase 2");
	check(king->buff(kSummoningName) == nullptr,
	      "the blocked Summoning detaches");

	// Without the barrier the same hit lands on HP, and the now-empty shield
	// ends phase 2 inside DwarfKing::damage (:518-536).
	barrier->detach();
	const auto summoning2 = spd::makeRef<mobs::DwarfKing::Summoning>();
	summoning2->pos = pedestal;
	summoning2->delay = 1;
	summoning2->summon = kDKGhoulName;
	check(summoning2->attachTo(*king), "a second Summoning attaches");
	check(summoning2->act(), "the second occupied summon act returns true");
	checkEq(king->HP, 300 - 300 / 12,
	        "the unshielded king takes HT/12 when the summon is blocked");
	checkEq(king->phase, 3, "an unshielded HT/12 hit ends phase 2");
}

void testSummonKillsSheep() {
	const auto level = openLevel();
	mobs::DwarfKing::setBossArenaForTest(kThrone, {12});

	// Wall in the neighbours so the summoner cannot relocate off the sheep.
	const std::vector<int32_t> neighbours = watabou::PathFinder::NEIGHBOURS8;
	for (const int32_t i : neighbours) {
		level->map[static_cast<size_t>(12 + i)] = levels::Terrain::WALL;
	}
	level->buildFlagMaps();

	const auto sheep = spd::makeRef<mobs::npcs::Sheep>();
	sheep->pos = 12;
	addToLevel(*level, sheep);

	const auto king = spd::makeRef<mobs::DwarfKing>();
	king->pos = kKingPos;
	king->HP = king->HT = 300;

	const auto summoning = spd::makeRef<mobs::DwarfKing::Summoning>();
	summoning->pos = 12;
	summoning->delay = 1;
	summoning->summon = kDKMonkName;
	check(summoning->attachTo(*king), "the sheep summoning attaches");

	check(summoning->act(), "the sheep summon act returns true");
	check(!level->mobs.contains(sheep), "the sheep on the spawner dies");
	actors::Char* const spawned = actors::Actor::findChar(12);
	check(spawned != nullptr &&
	          std::strcmp(spawned->javaClassName(), kDKMonkName) == 0,
	      "the minion spawns after the sheep dies");
}

// ---------------------------------------------------------------------------
// 9. LockedFloor
// ---------------------------------------------------------------------------

void testLockedFloor() {
	const auto level = openLevel();
	const auto hero = installHero();
	const auto lock = attachLock(hero);
	level->locked = true;

	const auto king = spd::makeRef<mobs::DwarfKing>();
	king->pos = kKingPos;
	king->HP = king->HT = 300;

	lock->removeTime(20.0f);
	checkBits(lockLeft(lock), 30.0f, "LockedFloor lowered to 30");

	king->damage(30, actors::Char::DamageSource("com.test.DwarfKingHit"));
	checkBits(lockLeft(lock), 40.0f,
	          "30 damage credits dmg/3 LockedFloor time");

	game::Dungeon::challenges = game::Challenges::STRONGER_BOSSES;
	lock->removeTime(20.0f);
	checkBits(lockLeft(lock), 20.0f, "LockedFloor lowered again");
	king->HP = 300;
	king->damage(30, actors::Char::DamageSource("com.test.DwarfKingHit"));
	checkBits(lockLeft(lock), 26.0f,
	          "under STRONGER_BOSSES 30 damage credits dmg/5");

	// An immune source is neither damaging nor credited.
	const auto immune = spd::makeRef<ImmuneBuff>();
	check(immune->attachTo(*king), "the immunity buff attaches to the king");
	lock->removeTime(20.0f);
	king->HP = 300;
	king->damage(30,
	             actors::Char::DamageSource("com.test.DwarfKingImmuneHit"));
	checkEq(king->HP, 300, "an immune source deals no damage");
	checkBits(lockLeft(lock), 6.0f,
	          "an immune source credits no LockedFloor time");
}

// ---------------------------------------------------------------------------
// 10. isImmune / Doom
// ---------------------------------------------------------------------------

void testDoomImmunity() {
	resetWorld();
	const auto king = spd::makeRef<mobs::DwarfKing>();

	const auto doom = buffs::Buff::affect<buffs::Doom>(king, kDoomName);
	check(doom != nullptr, "Doom attaches to the king");

	check(!king->isImmune(actors::Char::DamageSource(*doom)),
	      "phase 1 is not immune to Doom's amplification");

	king->phase = 2;
	check(king->isImmune(actors::Char::DamageSource(*doom)),
	      "phase 2 is immune to Doom's amplification while doomed");
	check(king->isImmune(*doom),
	      "the Buff query Char::damage uses is immune too");

	// The query is virtual on Char now: dispatch must reach DwarfKing.
	actors::Char& asChar = *king;
	check(asChar.isImmune(actors::Char::DamageSource(*doom)),
	      "isImmune dispatches through Char");

	doom->detach();
	check(!king->isImmune(actors::Char::DamageSource("com.test.Other")),
	      "a non-Doom source stays non-immune");
}

// ---------------------------------------------------------------------------
// 11. Bundle round-trips
// ---------------------------------------------------------------------------

void testKingSave() {
	resetWorld();
	const auto king = spd::makeRef<mobs::DwarfKing>();
	king->phase = 2;
	king->summonsMade = 5;
	king->summonCooldown = 3.5f;
	king->abilityCooldown = 7.25f;
	king->lastAbility = mobs::DwarfKing::LINK;
	king->HP = 123;
	king->HT = 300;

	spd::Bundle bundle;
	king->storeInBundle(bundle);
	check(bundle.contains("phase"), "the king writes phase");
	check(bundle.contains("summons_made"), "the king writes summons_made");
	check(bundle.contains("summon_cd"), "the king writes summon_cd");
	check(bundle.contains("ability_cd"), "the king writes ability_cd");
	check(bundle.contains("last_ability"), "the king writes last_ability");
	checkEq(bundle.getInt("phase"), 2, "phase value");
	checkEq(bundle.getInt("summons_made"), 5, "summons_made value");
	checkEq(bundle.getInt("last_ability"), mobs::DwarfKing::LINK,
	        "last_ability value");

	const auto restored = spd::makeRef<mobs::DwarfKing>();
	restored->restoreFromBundle(bundle);
	checkEq(restored->phase, 2, "phase round-trips");
	checkEq(restored->summonsMade, 5, "summonsMade round-trips");
	checkBits(restored->summonCooldown, 3.5f, "summonCooldown round-trips");
	checkBits(restored->abilityCooldown, 7.25f,
	          "abilityCooldown round-trips");
	checkEq(restored->lastAbility, mobs::DwarfKing::LINK,
	        "lastAbility round-trips");
	checkEq(restored->HP, 123, "HP round-trips through Mob/Char");
	check(restored->properties().contains(actors::Char::Property::IMMOVABLE),
	      "a phase-2 restore regains IMMOVABLE");

	// Phase 3 restores without the IMMOVABLE property.
	const auto king3 = spd::makeRef<mobs::DwarfKing>();
	king3->phase = 3;
	spd::Bundle bundle3;
	king3->storeInBundle(bundle3);
	const auto restored3 = spd::makeRef<mobs::DwarfKing>();
	restored3->restoreFromBundle(bundle3);
	checkEq(restored3->phase, 3, "phase 3 round-trips");
	check(!restored3->properties().contains(
	          actors::Char::Property::IMMOVABLE),
	      "phase 3 restore is not IMMOVABLE");
}

void testSummoningSave() {
	resetWorld();
	const auto summoning = spd::makeRef<mobs::DwarfKing::Summoning>();
	summoning->delay = 2;
	summoning->pos = 21;
	summoning->summon = kDKMonkName;

	spd::Bundle bundle;
	summoning->storeInBundle(bundle);
	check(bundle.contains("delay"), "Summoning writes delay");
	check(bundle.contains("pos"), "Summoning writes pos");
	check(bundle.contains("summon"), "Summoning writes summon");
	checkEq(bundle.getInt("delay"), 2, "delay value");
	checkEq(bundle.getInt("pos"), 21, "pos value");
	const spd::Class* const cls = bundle.getClass("summon");
	check(cls != nullptr && std::strcmp(cls->name, kDKMonkName) == 0,
	      "summon is stored as the DKMonk Class");

	const auto restored = spd::makeRef<mobs::DwarfKing::Summoning>();
	restored->restoreFromBundle(bundle);
	checkEq(restored->delay, 2, "delay round-trips");
	checkEq(restored->pos, 21, "pos round-trips");
	check(restored->summon != nullptr &&
	          std::strcmp(restored->summon, kDKMonkName) == 0,
	      "summon round-trips");

	// A missing summon member restores Java's null Class.
	const auto empty = spd::makeRef<mobs::DwarfKing::Summoning>();
	spd::Bundle emptyBundle;
	empty->restoreFromBundle(emptyBundle);
	check(empty->summon == nullptr, "a missing summon restores null");
	checkEq(empty->delay, 0, "a missing delay reads 0");
}

void testRegistry() {
	resetWorld();
	// Force this TU into the link before asking the registry.
	const auto probe = spd::makeRef<mobs::DwarfKing>();
	(void)probe;

	const char* const names[] = {
		kKingName,      kDKGhoulName,      kDKMonkName,    kDKWarlockName,
		kDKGolemName,   kSummoningName,    kKingDamagerName,
		kDKBarriorName,
	};
	for (const char* const name : names) {
		const spd::Ref<spd::Bundlable> owned(spd::newInstance(name));
		check(owned != nullptr, "the registry resolves a DwarfKing class");
		if (owned != nullptr) {
			check(std::strcmp(owned->javaClassName(), name) == 0,
			      "the registry-built object reports its binary name");
		}
	}

	// The linkage anchors keep these TUs (and their registrations) alive.
	const char* const anchored[] = {
		kLifeLinkName, kDoomName, kDegradeName, kSheepName,
		kWandOfLightningName,
	};
	for (const char* const name : anchored) {
		const spd::Ref<spd::Bundlable> owned(spd::newInstance(name));
		check(owned != nullptr,
		      "a DwarfKing anchor keeps the class registered");
	}
}

}  // namespace

int main() {
	testDefaults();
	testStats();
	testPhase1ToPhase2();
	testPhase2ToPhase3();
	testDKBarrior();
	testKingDamager();
	testLifeLinkSubjects();
	testSummonWaves();
	testPhase3Summons();
	testSummonOccupied();
	testSummonKillsSheep();
	testLockedFloor();
	testDoomImmunity();
	testKingSave();
	testSummoningSave();
	testRegistry();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
