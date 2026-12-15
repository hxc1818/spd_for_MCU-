// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Eye.
//
// WHAT THIS PINS (Eye.java v4.0.3, 286 lines)
//  1. The instance initializer (:50-68): HP == HT == 100, defenseSkill 20,
//     viewDistance 6 (Light.DISTANCE), EXP 13, maxLvl 26, flying, the Dewdrop
//     Class slot, lootChance 1f, the DEMONIC property, ENEMY alignment and
//     the EyeSprite dotted name; the resistances block (:269-273) stores the
//     three dotted class names.
//  2. canAttack (:90-108): with no cooldown it aims STOP_SOLID at a visible,
//     non-charmed enemy and records beam/beamTarget; an invisible enemy or a
//     wall short of the target makes it answer beamCharged (false); on
//     cooldown it is only super.canAttack (adjacency).
//  3. Charging (:125-150): a target on the beam's subPath(1, dist) costs
//     attackDelay()*2 and sets beamCharged without firing.
//  4. Damage resistance (:152-156): while charged damage() quarters the
//     damage; uncharged it is passed through. 40 -> 10, 41 -> 10 (integer
//     division), while uncharged 40 -> 40 and 41 -> 41.
//  5. deathGaze (:167-219): the second doAttack spends attackDelay(), walks
//     subPath(1, dist), destroys flamable terrain (Level.destroy +
//     GameScene.updateMap), hits the char on the path for
//     NormalIntRange(30, 50), arms beamCooldown with IntRange(4, 6) and clears
//     beam/beamTarget/beamCharged.
//  6. Eye::Hunting (:275-285) fires the charged beam even when the target is
//     not adjacent (the beam reset proves Eye's doAttack ran, not Mob's).
//  7. act (:110-123): cancels a charge outside HUNTING, rebuilds a missing
//     beam from beamTarget, and ticks the cooldown down.
//  8. Bundle round-trip through the registry: beamTarget / beamCooldown /
//     beamCharged survive; `beam` is not saved (Java does not save it).
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "MobFixture.h"
#include "TestLevel.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Eye.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace mobs = actors::mobs;
namespace levels = game::levels;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::TestEnemy;
using testmobs::TestLevel;

// Char::resistances is protected in the port (as in Java). A test subclass
// exposes the Eye's filled-in list without changing Eye's behaviour.
class ExposedEye : public mobs::Eye {
public:
	const spd::ArrayList<spd::String>& resistancesForTest() const {
		return resistances;
	}
};

const char* const kEyeName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Eye";
const char* const kDeathGaze =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Eye$DeathGaze";
const char* const kWandOfDisintegration =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfDisintegration";
const char* const kDisintegrationTrap =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.DisintegrationTrap";
const char* const kDewdrop =
	"com.shatteredpixel.shatteredpixeldungeon.items.Dewdrop";

// 9x9 open floor: the outer ring is solid and outside insideMap(), so every
// actor sits on an interior cell (1 <= x <= 7, 1 <= y <= 7).
constexpr int kW = 9;
constexpr int kH = 9;
constexpr int kEyeCell = 1 + 1 * kW;     // (1,1)
constexpr int kTargetCell = 7 + 1 * kW;  // (7,1)
constexpr int kFlameCell = 4 + 1 * kW;   // (4,1), between eye and target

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
// held allies, the default RNG stack.
void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	testmobs::heroSlot() = nullptr;
	mobs::Mob::clearHeldAllies();
	watabou::Random::resetGenerators();
}

// The open 9x9 level, installed as Dungeon.level (same helper shape as
// tests/mobs/test_warlock.cpp).
spd::Ref<TestLevel> openLevel() {
	resetWorld();
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, kW, kH);
	game::Dungeon::level = level;
	return level;
}

// ---------------------------------------------------------------------------
// 1. Constructor defaults
// ---------------------------------------------------------------------------

void testDefaults() {
	resetWorld();

	const auto eye = spd::makeRef<ExposedEye>();
	checkEq(eye->HP, 100, "Eye HP");
	checkEq(eye->HT, 100, "Eye HT");
	checkEq(eye->defenseSkill_, 20, "Eye defenseSkill field");
	checkEq(eye->viewDistance, 6, "Eye viewDistance is Light.DISTANCE (6)");
	checkEq(eye->EXP, 13, "Eye EXP");
	checkEq(eye->maxLvl, 26, "Eye maxLvl");
	check(eye->flying, "Eye flies");
	check(eye->loot != nullptr && std::strcmp(eye->loot, kDewdrop) == 0,
	      "Eye's Class loot slot is Dewdrop");
	check(!eye->lootCategory.has_value(), "Eye has no loot category");
	check(eye->lootChance_ == 1.0f, "Eye lootChance is 1f");
	check(eye->alignment == actors::Char::Alignment::ENEMY,
	      "Eye alignment ENEMY (Mob's constructor)");
	check(eye->properties().contains(actors::Char::Property::DEMONIC),
	      "Eye has the DEMONIC property");
	check(std::strcmp(eye->javaClassName(), kEyeName) == 0,
	      "Eye javaClassName");
	check(eye->spriteClass != nullptr &&
	          std::strcmp(eye->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "EyeSprite") == 0,
	      "Eye spriteClass is EyeSprite");

	bool hasDeathGaze = false;
	bool hasWand = false;
	bool hasTrap = false;
	for (const spd::String& r : eye->resistancesForTest()) {
		const char* const name = r.c_str();
		hasDeathGaze = hasDeathGaze || std::strcmp(name, kDeathGaze) == 0;
		hasWand =
			hasWand || std::strcmp(name, kWandOfDisintegration) == 0;
		hasTrap = hasTrap || std::strcmp(name, kDisintegrationTrap) == 0;
	}
	check(hasDeathGaze, "Eye resists its own DeathGaze");
	check(hasWand, "Eye resists WandOfDisintegration");
	check(hasTrap, "Eye resists DisintegrationTrap");
}

// ---------------------------------------------------------------------------
// 2. canAttack: aim and record, or answer beamCharged / super
// ---------------------------------------------------------------------------

void testCanAttack() {
	auto level = openLevel();
	const auto eye = spd::makeRef<mobs::Eye>();
	eye->pos = kEyeCell;
	eye->fieldOfView.assign(static_cast<size_t>(level->length()), 1);

	const auto target = spd::makeRef<TestEnemy>();
	target->pos = kTargetCell;
	actors::Actor::add(target);

	check(eye->canAttack(target.get()),
	      "a visible enemy on a clear STOP_SOLID line is attackable");
	checkEq(eye->beamTarget, kTargetCell, "canAttack records beamTarget");
	check(eye->beam.has_value() &&
	          eye->beam->collisionPos.value_or(-1) == kTargetCell,
	      "canAttack records the aim as the beam");

	// The invisible branch: Java returns beamCharged without aiming.
	eye->beamTarget = -1;
	eye->beam.reset();
	target->invisible = 1;
	check(!eye->canAttack(target.get()),
	      "an invisible enemy is not attackable while uncharged");
	checkEq(eye->beamTarget, -1, "the invisible branch records nothing");
	target->invisible = 0;

	// A wall short of the target stops the STOP_SOLID aim.
	level->map[static_cast<size_t>(kFlameCell)] = levels::Terrain::WALL;
	level->buildFlagMaps();
	check(!eye->canAttack(target.get()),
	      "a wall between eye and enemy blocks the aim");
	checkEq(eye->beamTarget, -1, "the blocked aim records nothing");
	level->map[static_cast<size_t>(kFlameCell)] = levels::Terrain::EMPTY;
	level->buildFlagMaps();

	// With a cooldown, only super.canAttack (adjacency) answers.
	eye->beamCooldown = 2;
	target->pos = kEyeCell + 1;  // adjacent
	check(eye->canAttack(target.get()),
	      "on cooldown an adjacent enemy is attackable via Mob::canAttack");
	target->pos = kTargetCell;  // distant again
	check(!eye->canAttack(target.get()),
	      "on cooldown a distant enemy is not attackable");
	eye->beamCooldown = 0;
}

// ---------------------------------------------------------------------------
// 3. Charging: doAttack spends double and sets beamCharged
// ---------------------------------------------------------------------------

void testCharging() {
	auto level = openLevel();
	const auto eye = spd::makeRef<mobs::Eye>();
	eye->pos = kEyeCell;
	eye->fieldOfView.assign(static_cast<size_t>(level->length()), 1);

	const auto target = spd::makeRef<TestEnemy>();
	target->pos = kTargetCell;
	target->HP = target->HT = 100;
	actors::Actor::add(target);

	check(eye->canAttack(target.get()),
	      "the target is aimed at before charging");
	const int savedTarget = eye->beamTarget;

	check(eye->doAttack(target.get()), "the charge turn returns true");
	check(eye->beamCharged, "doAttack sets beamCharged");
	checkEq(eye->beamTarget, savedTarget,
	        "charging keeps the aimed beamTarget");
	checkBits(eye->cooldown(), 2.0f,
	          "charging spends attackDelay()*2 (1f * 2)");
	checkEq(target->HP, 100, "charging deals no damage");
}

// ---------------------------------------------------------------------------
// 4. Damage resistance: a quarter while charged
// ---------------------------------------------------------------------------

void testDamageResistance() {
	openLevel();
	const actors::Char::DamageSource src("com.testmobs.TestSource");

	const auto charged = spd::makeRef<mobs::Eye>();
	charged->HP = charged->HT = 1000;
	charged->beamCharged = true;
	charged->damage(40, src);
	checkEq(charged->HP, 990, "charged damage(40) takes 40/4 == 10");

	charged->HP = 1000;
	charged->damage(41, src);
	checkEq(charged->HP, 990,
	        "charged damage(41) takes 41/4 == 10 (integer division)");

	const auto uncharged = spd::makeRef<mobs::Eye>();
	uncharged->HP = uncharged->HT = 1000;
	uncharged->damage(40, src);
	checkEq(uncharged->HP, 960, "uncharged damage(40) takes 40");

	uncharged->HP = 1000;
	uncharged->damage(41, src);
	checkEq(uncharged->HP, 959, "uncharged damage(41) takes 41");
}

// ---------------------------------------------------------------------------
// 5. deathGaze: hits the char on the beam and burns flamable terrain
// ---------------------------------------------------------------------------

void testDeathGaze() {
	auto level = openLevel();
	const auto eye = spd::makeRef<mobs::Eye>();
	eye->pos = kEyeCell;

	const auto target = spd::makeRef<TestEnemy>();
	target->pos = kTargetCell;
	target->HP = target->HT = 100;
	actors::Actor::add(target);

	level->flamable[static_cast<size_t>(kFlameCell)] = 1;
	checkEq(level->map[static_cast<size_t>(kFlameCell)], levels::Terrain::EMPTY,
	        "the flamable cell starts as floor");

	eye->beamTarget = kTargetCell;
	check(eye->doAttack(target.get()), "the first doAttack charges");
	check(eye->beamCharged, "the beam is charged");
	checkEq(level->map[static_cast<size_t>(kFlameCell)],
	        levels::Terrain::EMPTY,
	        "the flamable cell is untouched while charging");
	checkEq(target->HP, 100, "charging hits nothing");

	check(eye->doAttack(target.get()),
	      "the charged doAttack fires deathGaze and returns true");

	check(!eye->beamCharged, "firing clears beamCharged");
	check(eye->beamCooldown >= 4 && eye->beamCooldown <= 6,
	      "deathGaze arms beamCooldown with IntRange(4,6)");
	checkEq(eye->beamTarget, -1, "deathGaze clears beamTarget");
	check(!eye->beam.has_value(), "deathGaze clears the beam");
	check(target->HP >= 50 && target->HP <= 70,
	      "the char on the beam took NormalIntRange(30,50)");
	checkEq(level->map[static_cast<size_t>(kFlameCell)],
	        levels::Terrain::EMBERS,
	        "Level.destroy burned the flamable cell to embers");
	checkBits(eye->cooldown(), 3.0f, "charge (2f) + fire (1f) spent");
}

// ---------------------------------------------------------------------------
// 6. Eye::Hunting fires the charged beam at a non-adjacent target
// ---------------------------------------------------------------------------

void testHuntingFiresChargedBeam() {
	auto level = openLevel();
	const auto eye = spd::makeRef<mobs::Eye>();
	eye->pos = kEyeCell;
	eye->fieldOfView.assign(static_cast<size_t>(level->length()), 1);

	const auto target = spd::makeRef<TestEnemy>();
	target->pos = kTargetCell;
	target->HP = target->HT = 100;
	actors::Actor::add(target);

	eye->aggro(target.get());  // enemy = target, state = HUNTING
	eye->beamCharged = true;
	eye->beamCooldown = 0;
	eye->beamTarget = kTargetCell;

	check(eye->HUNTING->act(true, false),
	      "Eye::Hunting::act returns the charged attack's result");

	// Mob::Hunting::act would have called the non-virtual Mob::doAttack
	// (a melee hit) and left beamTarget at the target; deathGaze resets it.
	checkEq(eye->beamTarget, -1,
	        "the charged beam fired (Eye::doAttack ran, not Mob's)");
	check(eye->beamCooldown >= 4 && eye->beamCooldown <= 6,
	      "the fired gaze arms the cooldown");
	check(target->HP >= 50 && target->HP <= 70,
	      "the non-adjacent target took the gaze damage");
}

// ---------------------------------------------------------------------------
// 7. act: charge cancel, beam rebuild, cooldown tick
// ---------------------------------------------------------------------------

void testAct() {
	openLevel();
	const auto eye = spd::makeRef<mobs::Eye>();
	eye->pos = kEyeCell;
	eye->state = eye->PASSIVE;
	eye->beamCharged = true;
	eye->beamCooldown = 3;
	eye->beamTarget = -1;

	eye->act();
	check(!eye->beamCharged, "act cancels the charge outside HUNTING");
	checkEq(eye->beamCooldown, 2, "act decrements the beam cooldown");

	eye->beamTarget = kTargetCell;
	eye->beam.reset();
	eye->act();
	check(eye->beam.has_value(), "act rebuilds the beam from beamTarget");
	checkEq(eye->beamTarget, kTargetCell, "the rebuild keeps beamTarget");
}

// ---------------------------------------------------------------------------
// 8. Registry round-trip
// ---------------------------------------------------------------------------

void testRegistryRoundTrip() {
	resetWorld();
	// Force this TU into the link: its registration lives here.
	const auto probe = spd::makeRef<mobs::Eye>();
	(void)probe;

	spd::Bundlable* const rawMob = spd::newInstance(kEyeName);
	check(rawMob != nullptr, "Eye is registered");
	if (rawMob == nullptr) return;

	auto* const eye = static_cast<mobs::Eye*>(rawMob);
	check(std::strcmp(eye->javaClassName(), kEyeName) == 0,
	      "registry built the Eye");

	eye->beamTarget = kTargetCell;
	eye->beamCooldown = 5;
	eye->beamCharged = true;

	spd::Bundle parent;
	parent.putBundlable("mob", eye);
	spd::Bundlable* const raw2 = parent.get("mob");
	check(raw2 != nullptr, "Eye registry name resolves");
	if (raw2 == nullptr) return;

	spd::Bundle inner = parent.getBundle("mob");
	raw2->restoreFromBundle(inner);

	auto* const restored = static_cast<mobs::Eye*>(raw2);
	checkEq(restored->beamTarget, kTargetCell, "beamTarget round-trips");
	checkEq(restored->beamCooldown, 5, "beamCooldown round-trips");
	check(restored->beamCharged, "beamCharged round-trips");
	checkEq(restored->HT, 100, "Eye bundle HT");
	check(!restored->beam.has_value(),
	      "beam is not saved (Java does not save it)");
}

}  // namespace

int main() {
	testDefaults();
	testCanAttack();
	testCharging();
	testDamageResistance();
	testDeathGaze();
	testHuntingFiresChargedBeam();
	testAct();
	testRegistryRoundTrip();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
