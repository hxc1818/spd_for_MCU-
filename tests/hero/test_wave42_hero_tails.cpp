// SPD-MCU -- Wave 42 lane C: hero tails.
//
// WHAT THIS PINS
//  * Hero::attack's virtual dispatch: a Char*-typed attack reaches a Hero
//    subclass's override (the 1-arg Java-final overload forwards to the
//    4-arg virtual one).
//  * Hero::attack's talent-tracker cleanup tails: PreciseAssaultTracker is
//    detached first, LiquidAgilACCTracker only when its uses are spent, and
//    neither is touched for a missile-weapon attack.
//  * Trinity's use text and charge table (Weapon.Enchantment.rare and
//    Armor.Glyph.rare double the cost; the wand/artifact exceptions).
//  * Artifact::resetForTrinity's level/exp/charge/cooldown reset.
//  * Two icon overrides (HeroSubClass and an ArmorAbility).
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <memory>

#include "HeroFixture.h"
#include "TestLevel.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invulnerability.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/cleric/Trinity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/duelist/Feint.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/Artifact.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/DriedRose.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/EtherealChains.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HornOfPlenty.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfAccuracy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfFireblast.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfMagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Blazing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Crystal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ThrowingStone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"

namespace {

namespace game =
	spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace hero = actors::hero;
namespace buffs = actors::buffs;
namespace talent = hero::talent;
namespace abilities = hero::abilities;
namespace cleric = abilities::cleric;
namespace duelist = abilities::duelist;
namespace spells = hero::spells;
namespace items = game::items;

using Hero = hero::Hero;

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

spd::Ref<testhero::TestHero> makeHero() {
	testhero::resetWorld();
	const spd::Ref<testhero::TestHero> h = spd::makeRef<testhero::TestHero>();
	game::Dungeon::hero = h;
	testhero::heroSlot() = h.get();
	game::Dungeon::setHeroCharProvider(&testhero::heroProvider);
	return h;
}

// The simplest concrete enemy: never acts, never dies in these tests (the
// attacks below stop at the Invulnerability check).
class TestEnemy : public actors::Char {
public:
	static constexpr const char* JAVA_NAME = "com.spdtest.hero.Wave42Enemy";

	const char* javaClassName() const override { return JAVA_NAME; }
	bool act() override { return false; }
};

const char* const kPreciseAssaultTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"PreciseAssaultTracker";
const char* const kLiquidAgilACCTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"LiquidAgilACCTracker";

// The two Chars adjacent on an open level, with the enemy invulnerable so the
// attack stops before damage/death bookkeeping.
struct AttackWorld {
	spd::Ref<testhero::TestHero> hero;
	spd::Ref<TestEnemy> enemy;

	AttackWorld() {
		hero = makeHero();
		testhero::makeOpenLevel(8, 8);
		hero->pos = 9;
		enemy = spd::makeRef<TestEnemy>();
		enemy->HP = enemy->HT = 100;
		enemy->pos = 10;
		spd::makeRef<buffs::Invulnerability>()->attachTo(*enemy);
	}
};

// A Hero subclass that records the 4-arg virtual entry.
class AttackProbeHero : public testhero::TestHero {
public:
	int attackCalls = 0;
	bool lastWasVirtual = false;

	bool attack(actors::Char* enemy, float dmgMulti, float dmgBonus,
	            float accMulti) override {
		++attackCalls;
		lastWasVirtual = true;
		return Hero::attack(enemy, dmgMulti, dmgBonus, accMulti);
	}
};

// ---------------------------------------------------------------------------
// 1. Hero::attack dispatch.
// ---------------------------------------------------------------------------

void testAttackDispatch() {
	testhero::resetWorld();
	testhero::makeOpenLevel(8, 8);
	const spd::Ref<AttackProbeHero> probe =
		spd::makeRef<AttackProbeHero>();
	game::Dungeon::hero = probe;
	testhero::heroSlot() = probe.get();
	game::Dungeon::setHeroCharProvider(&testhero::heroProvider);
	probe->pos = 9;

	const spd::Ref<TestEnemy> enemy = spd::makeRef<TestEnemy>();
	enemy->HP = enemy->HT = 100;
	enemy->pos = 10;
	spd::makeRef<buffs::Invulnerability>()->attachTo(*enemy);

	// Java: the 1-arg attack is final and calls the 4-arg one, which Hero
	// overrides. Through a Char* the C++ port must dispatch the same way.
	actors::Char* const asChar = probe.get();
	const bool hit = asChar->attack(enemy.get());
	check(!hit, "an invulnerable enemy is not hit");
	checkEq(probe->attackCalls, 1, "Char::attack reached the Hero override");
}

// ---------------------------------------------------------------------------
// 2. Hero::attack tracker cleanup.
// ---------------------------------------------------------------------------

void testAttackTrackerCleanup() {
	AttackWorld world;
	const spd::Ref<Hero> h = world.hero;

	// Precise Assault is detached after a melee attack.
	buffs::Buff::affect<talent::PreciseAssaultTracker>(
		h->shared_from_this(), kPreciseAssaultTracker);
	check(h->buff(kPreciseAssaultTracker) != nullptr,
	      "PreciseAssaultTracker attached");
	(void)h->attack(world.enemy.get(), 1.0f, 0.0f, 1.0f);
	check(h->buff(kPreciseAssaultTracker) == nullptr,
	      "PreciseAssaultTracker detached after a melee attack");

	// Liquid Agility is detached only when its uses are spent.
	const spd::Ref<talent::LiquidAgilACCTracker> liquid =
		buffs::Buff::affect<talent::LiquidAgilACCTracker>(
			h->shared_from_this(), kLiquidAgilACCTracker);
	liquid->uses = 2;
	(void)h->attack(world.enemy.get(), 1.0f, 0.0f, 1.0f);
	check(h->buff(kLiquidAgilACCTracker) != nullptr,
	      "LiquidAgilACCTracker kept while it has uses");
	liquid->uses = 0;
	(void)h->attack(world.enemy.get(), 1.0f, 0.0f, 1.0f);
	check(h->buff(kLiquidAgilACCTracker) == nullptr,
	      "LiquidAgilACCTracker detached at zero uses");

	// Precise Assault wins the else-if: Liquid Agility stays.
	buffs::Buff::affect<talent::PreciseAssaultTracker>(
		h->shared_from_this(), kPreciseAssaultTracker);
	const spd::Ref<talent::LiquidAgilACCTracker> liquid2 =
		buffs::Buff::affect<talent::LiquidAgilACCTracker>(
			h->shared_from_this(), kLiquidAgilACCTracker);
	liquid2->uses = 0;
	(void)h->attack(world.enemy.get(), 1.0f, 0.0f, 1.0f);
	check(h->buff(kPreciseAssaultTracker) == nullptr,
	      "PreciseAssaultTracker detached first");
	check(h->buff(kLiquidAgilACCTracker) != nullptr,
	      "LiquidAgilACCTracker untouched by the else-if");

	// A missile weapon skips the cleanup entirely.
	h->belongings.weapon_ =
		spd::makeRef<items::weapon::missiles::ThrowingStone>();
	buffs::Buff::affect<talent::PreciseAssaultTracker>(
		h->shared_from_this(), kPreciseAssaultTracker);
	(void)h->attack(world.enemy.get(), 1.0f, 0.0f, 1.0f);
	check(h->buff(kPreciseAssaultTracker) != nullptr,
	      "missile attack keeps PreciseAssaultTracker");
}

// ---------------------------------------------------------------------------
// 3. Trinity charge table and use text.
// ---------------------------------------------------------------------------

void testTrinityCharge() {
	const spd::Ref<testhero::TestHero> h = makeHero();
	h->armorAbility = spd::makeRef<cleric::Trinity>();

	const items::weapon::enchantments::Blazing blazing;
	const items::weapon::enchantments::Crystal crystal;
	const items::wands::WandOfMagicMissile missileWand;
	const items::wands::WandOfFireblast fireWand;
	const items::rings::RingOfAccuracy ring;
	const items::artifacts::HornOfPlenty plenty;
	const items::artifacts::DriedRose rose;

	// baseChargeUse 25 with no HEROIC_ENERGY talent.
	checkBits(cleric::Trinity::trinityChargeUsePerEffect(blazing), 25.0f,
	          "common enchantment costs the base charge");
	checkBits(cleric::Trinity::trinityChargeUsePerEffect(crystal), 50.0f,
	          "rare enchantment costs double");
	checkBits(cleric::Trinity::trinityChargeUsePerEffect(missileWand),
	          25.0f, "single-charge wand costs the base charge");
	checkBits(cleric::Trinity::trinityChargeUsePerEffect(fireWand), 50.0f,
	          "multi-charge wand costs double");
	checkBits(cleric::Trinity::trinityChargeUsePerEffect(ring), 25.0f,
	          "ring costs the base charge");
	checkBits(cleric::Trinity::trinityChargeUsePerEffect(plenty), 25.0f,
	          "plain artifact costs the base charge");
	checkBits(cleric::Trinity::trinityChargeUsePerEffect(rose), 50.0f,
	          "DriedRose costs double");

	const float base = 25.0f;
	checkBits(cleric::Trinity::trinityChargeUsePerEffect(
	              items::artifacts::EtherealChains()),
	          1.4f * base, "EtherealChains costs 1.4x");
}

void testTrinityText() {
	const spd::Ref<testhero::TestHero> h = makeHero();
	h->armorAbility = spd::makeRef<cleric::Trinity>();

	const items::weapon::enchantments::Blazing blazing;
	const items::weapon::enchantments::Crystal crystal;
	const items::wands::WandOfFireblast fireWand;
	const items::rings::RingOfAccuracy ring;
	const items::artifacts::HornOfPlenty plenty;

	check(cleric::Trinity::trinityItemUseText(blazing).contains("effect"),
	      "common enchantment text resolves");
	check(cleric::Trinity::trinityItemUseText(crystal).contains("powerful"),
	      "rare enchantment text is the rare variant");
	check(!cleric::Trinity::trinityItemUseText(blazing).contains("powerful"),
	      "common enchantment text is not the rare variant");
	check(cleric::Trinity::trinityItemUseText(fireWand).contains(
	          "multi-charge"),
	      "multi-charge wand text");
	check(cleric::Trinity::trinityItemUseText(ring).contains("ring"),
	      "ring text");
	check(cleric::Trinity::trinityItemUseText(plenty).contains("snacking"),
	      "artifact text uses the simple class name");
}

// ---------------------------------------------------------------------------
// 4. Artifact::resetForTrinity.
// ---------------------------------------------------------------------------

class TrinityTestArtifact : public items::artifacts::Artifact {
public:
	TrinityTestArtifact() {
		levelCap = 10;
		chargeCap = 100;
	}

	const char* javaClassName() const override {
		return "com.spdtest.hero.TrinityTestArtifact";
	}

	void setForTest(int32_t charge, float partial, int32_t cd) {
		charge_ = charge;
		partialCharge = partial;
		cooldown = cd;
	}

	int32_t expValue() const { return exp; }
	int32_t chargeValue() const { return charge_; }
	int32_t cooldownValue() const { return cooldown; }
};

void testResetForTrinity() {
	const spd::Ref<TrinityTestArtifact> artifact =
		spd::makeRef<TrinityTestArtifact>();
	artifact->setForTest(3, 12.0f, 7);

	artifact->resetForTrinity(7);
	checkEq(artifact->level(), 7, "resetForTrinity sets the raw level");
	checkEq(artifact->expValue(),
	        static_cast<long long>(std::numeric_limits<int32_t>::min()),
	        "resetForTrinity pins exp to Integer.MIN_VALUE");
	checkEq(artifact->chargeValue(), 100,
	        "resetForTrinity refills the charge to the cap");
	checkEq(artifact->cooldownValue(), 0,
	        "resetForTrinity clears the cooldown");

	// Java Math.round on the display scale: 4 -> 4 at cap 10.
	artifact->resetForTrinity(4);
	checkEq(artifact->level(), 4, "resetForTrinity rounds the level");
}

// ---------------------------------------------------------------------------
// 5. Icon overrides.
// ---------------------------------------------------------------------------

void testIconOverrides() {
	checkEq(hero::heroSubClassIcon(hero::HeroSubClass::GLADIATOR),
	        game::ui::HeroIcon::GLADIATOR, "HeroSubClass::icon");
	checkEq(hero::heroSubClassIcon(hero::HeroSubClass::NONE),
	        game::ui::HeroIcon::NONE, "HeroSubClass::icon for NONE");
	duelist::Feint feint;
	checkEq(feint.icon(), game::ui::HeroIcon::FEINT, "Feint::icon");
}

}  // namespace

int main() {
	testAttackDispatch();
	testAttackTrackerCleanup();
	testTrinityCharge();
	testTrinityText();
	testResetForTrinity();
	testIconOverrides();

	std::printf("%d checks, %d failures\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
