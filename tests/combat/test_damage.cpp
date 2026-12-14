// Behaviour tests for Char's damage/shield/DOT bookkeeping and Hero's
// armour DR, on top of the golden-vector arithmetic in test_combat_golden.cpp.
//
// No gtest: plain checks, a nonzero exit on failure, like every suite here.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#include "CombatFixture.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Doom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invulnerability.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Corrosion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"

namespace {

namespace actors = testcombat::actors;
namespace buffs = actors::buffs;
namespace hero = actors::hero;
namespace items = spd::game::com::shatteredpixel::shatteredpixeldungeon::items;
namespace utils = testcombat::utils;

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

// A buff that declares resistances/immunities and answers a fake class name.
class DamageTestBuff : public buffs::Buff {
public:
	explicit DamageTestBuff(const char* n) : name(n) {}
	const char* name;
	const char* javaClassName() const override { return name; }
	bool isInstanceOf(const char* n) const override {
		return std::strcmp(n, name) == 0 || Buff::isInstanceOf(n);
	}
	void addResistance(const char* c) { resistances_.add(spd::String(c)); }
	void addImmunity(const char* c) { immunities_.add(spd::String(c)); }
};

const char* const kSourceName = "com.spdtest.combat.SourceBuff";

void testInvulnerable() {
	testcombat::resetWorld();
	const auto ch = spd::makeRef<testcombat::CombatTestChar>();
	ch->HP = ch->HT = 20;
	spd::makeRef<buffs::Invulnerability>()->attachTo(*ch);
	ch->damage(5, actors::Char::DamageSource("com.spdtest.combat.Hit"));
	checkInt(ch->HP, 20, "invulnerable char takes no damage");
}

void testDoomMultiplier() {
	testcombat::resetWorld();
	const auto ch = spd::makeRef<testcombat::CombatTestChar>();
	ch->HP = ch->HT = 100;
	spd::makeRef<buffs::Doom>()->attachTo(*ch);
	// 10 * 1.67f = 16.7 -> round = 17.
	ch->damage(10, actors::Char::DamageSource("com.spdtest.combat.Hit"));
	checkInt(ch->HP, 83, "doom multiplies incoming damage by 1.67");
}

void testShieldAbsorption() {
	testcombat::resetWorld();
	const auto ch = spd::makeRef<testcombat::CombatTestChar>();
	ch->HP = ch->HT = 20;
	const auto barrier = spd::makeRef<buffs::Barrier>();
	barrier->attachTo(*ch);
	barrier->incShield(10);

	checkInt(ch->shielding(), 10, "shielding sums the ShieldBuffs");
	ch->damage(4, actors::Char::DamageSource("com.spdtest.combat.Hit"));
	checkInt(ch->HP, 20, "shield absorbs the whole hit");
	checkInt(barrier->shielding(), 6, "shield left after absorption");

	// 8 damage vs 6 shield: 2 reaches HP; the barrier detaches at zero.
	ch->damage(8, actors::Char::DamageSource("com.spdtest.combat.Hit"));
	checkInt(ch->HP, 18, "overflow damage reaches HP");
	checkInt(ch->shielding(), 0, "empty shields sum to 0");
	check(ch->buff("com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	               "Barrier") == nullptr,
	      "barrier detached at zero");
}

void testIncomingDOT() {
	testcombat::resetWorld();
	const auto ch = spd::makeRef<testcombat::CombatTestChar>();
	ch->HP = ch->HT = 100;

	const auto poison = spd::makeRef<buffs::Poison>();
	poison->attachTo(*ch);
	poison->set(6.0f);
	const auto corrosion = spd::makeRef<buffs::Corrosion>();
	corrosion->attachTo(*ch);
	corrosion->set(10.0f, 3);

	const int32_t expected =
		poison->totalIncomingDMG() + corrosion->totalIncomingDMG();
	checkInt(ch->incomingDOT(), expected, "incomingDOT sums the DOTbuffs");

	// The cache: poisoning more must invalidate it.
	poison->extend(3.0f);
	checkInt(ch->incomingDOT(), poison->totalIncomingDMG() +
	                               corrosion->totalIncomingDMG(),
	         "incomingDOT re-caches after a DOT change");
}

void testResistAndImmune() {
	testcombat::resetWorld();
	const auto ch = spd::makeRef<testcombat::CombatTestChar>();
	ch->HP = ch->HT = 100;
	const auto resist =
		spd::makeRef<DamageTestBuff>("com.spdtest.combat.ResistBuff");
	resist->addResistance(kSourceName);
	resist->attachTo(*ch);

	const auto source =
		spd::makeRef<DamageTestBuff>(kSourceName);
	ch->damage(10, *source);
	checkInt(ch->HP, 95, "a matching resistance halves the damage");

	// Same query from a bare class token.
	const auto ch2 = spd::makeRef<testcombat::CombatTestChar>();
	ch2->HP = ch2->HT = 100;
	const auto resist2 =
		spd::makeRef<DamageTestBuff>("com.spdtest.combat.ResistBuff");
	resist2->addResistance(kSourceName);
	resist2->attachTo(*ch2);
	ch2->damage(10, actors::Char::DamageSource(kSourceName));
	checkInt(ch2->HP, 95, "class-token resistance halves too");

	const auto ch3 = spd::makeRef<testcombat::CombatTestChar>();
	ch3->HP = ch3->HT = 100;
	const auto immune =
		spd::makeRef<DamageTestBuff>("com.spdtest.combat.ImmuneBuff");
	immune->addImmunity(kSourceName);
	immune->attachTo(*ch3);
	ch3->damage(10, *source);
	checkInt(ch3->HP, 100, "a matching immunity zeroes the damage");
}

void testDeath() {
	testcombat::resetWorld();
	const auto ch = spd::makeRef<testcombat::CombatTestChar>();
	ch->HP = 3;
	ch->HT = 10;
	ch->damage(5, actors::Char::DamageSource("com.spdtest.combat.Hit"));
	checkInt(ch->HP, 0, "lethal damage clamps HP to 0");
	check(!ch->isAlive(), "dead after lethal damage");
}

void testInfiniteHitAndEvasion() {
	testcombat::resetWorld();
	const auto a = spd::makeRef<testcombat::CombatTestChar>();
	const auto d = spd::makeRef<testcombat::CombatTestChar>();
	a->invisible = 1;
	check(actors::Char::hit(a.get(), d.get(), false),
	      "an invisible surprise attacker always hits");

	const auto focus = spd::makeRef<testcombat::NamedBuff>(
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy$"
		"MonkAbility$Focus$FocusBuff");
	focus->attachTo(*d);
	check(!actors::Char::hit(a.get(), d.get(), false),
	      "infinite evasion beats infinite accuracy");
}

void testAttackInvulnerable() {
	testcombat::openLevel();
	const auto a = spd::makeRef<testcombat::CombatTestChar>();
	const auto d = spd::makeRef<testcombat::CombatTestChar>();
	a->atkSkill = 10;
	d->HP = d->HT = 50;
	spd::makeRef<buffs::Invulnerability>()->attachTo(*d);
	check(!a->attack(d.get()), "an invulnerable defender is not hit");
	checkInt(d->HP, 50, "invulnerable defender keeps its HP");
}

void testArmorDR() {
	testcombat::resetWorld();
	const auto h = spd::makeRef<hero::Hero>();
	h->belongings.armor_ = spd::makeRef<items::armor::ClothArmor>();
	const auto armor = h->belongings.armor();

	// drRoll = Char's Barkskin draw (NormalIntRange(0,0), two draws) then the
	// armor's NormalIntRange(DRMin, DRMax). Replaying the same seed pins the
	// composition.
	testcombat::seedRandom(12345);
	const int32_t got = h->drRoll();
	testcombat::seedRandom(12345);
	utils::Random::NormalIntRange(0, 0);
	const int32_t want =
		utils::Random::NormalIntRange(armor->DRMin(), armor->DRMax());
	checkInt(got, want, "hero drRoll = Barkskin draw + armor DR draw");
}

}  // namespace

int main() {
	testInvulnerable();
	testDoomMultiplier();
	testShieldAbsorption();
	testIncomingDOT();
	testResistAndImmune();
	testDeath();
	testInfiniteHitAndEvasion();
	testAttackInvulnerable();
	testArmorDR();

	std::printf("damage tests: %d checks, %d failures\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
