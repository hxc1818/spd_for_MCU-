// Unit tests for the Wave 32B abilities-a ports under
// src/game/.../actors/hero/abilities/: Ratmogrify (+$TransmogRat), Endure
// (+$EndureTracker), HeroicLeap (+$DoubleJumpTracker), Shockwave,
// ElementalBlast, WarpBeacon (+$WarpBeaconTracker), WildMagic
// (+$WildMagicTracker), DeathMark (+$DeathMarkTracker, $DoubleMarkTracker),
// ShadowClone (+$ShadowAlly) and SmokeBomb (+$NinjaLog).
//
// WHAT THIS PINS: each ability's JVM identity and Messages chain, its base
// charge cost, its exact Talent placement, and its name/short-desc/desc text
// from the real baked Messages data; each nested helper's JVM identity,
// instance-of chain and (where it carries state) its Bundle keys and a direct
// store/restore round-trip.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/Ratmogrify.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/mage/ElementalBlast.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/mage/WarpBeacon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/mage/WildMagic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/rogue/DeathMark.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/rogue/ShadowClone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/rogue/SmokeBomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/warrior/Endure.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/warrior/HeroicLeap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/warrior/Shockwave.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace abilities = spdn::actors::hero::abilities;
namespace warrior = abilities::warrior;
namespace mage = abilities::mage;
namespace rogue = abilities::rogue;
namespace hero = spdn::actors::hero;
namespace messages = spdn::messages;

// JVM binary names (nested classes use '$'), exactly as a save stores them.
const char* const kBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff";

const char* const kRatmogrify =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	"Ratmogrify";
const char* const kTransmogRat =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	"Ratmogrify$TransmogRat";
const char* const kEndure =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.warrior."
	"Endure";
const char* const kEndureTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.warrior."
	"Endure$EndureTracker";
const char* const kHeroicLeap =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.warrior."
	"HeroicLeap";
const char* const kDoubleJumpTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.warrior."
	"HeroicLeap$DoubleJumpTracker";
const char* const kShockwave =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.warrior."
	"Shockwave";
const char* const kElementalBlast =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.mage."
	"ElementalBlast";
const char* const kWarpBeacon =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.mage."
	"WarpBeacon";
const char* const kWarpBeaconTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.mage."
	"WarpBeacon$WarpBeaconTracker";
const char* const kWildMagic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.mage."
	"WildMagic";
const char* const kWildMagicTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.mage."
	"WildMagic$WildMagicTracker";
const char* const kDeathMark =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.rogue."
	"DeathMark";
const char* const kDeathMarkTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.rogue."
	"DeathMark$DeathMarkTracker";
const char* const kDoubleMarkTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.rogue."
	"DeathMark$DoubleMarkTracker";
const char* const kShadowClone =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.rogue."
	"ShadowClone";
const char* const kShadowAlly =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.rogue."
	"ShadowClone$ShadowAlly";
const char* const kSmokeBomb =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.rogue."
	"SmokeBomb";
const char* const kNinjaLog =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.rogue."
	"SmokeBomb$NinjaLog";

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

void checkFloat(float got, float want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

// The identity seam every port shares: the exact JVM name.
void checkJavaName(const spd::Bundlable& obj, const char* want,
                   const char* what) {
	++g_checks;
	if (std::strcmp(obj.javaClassName(), want) != 0) {
		std::fprintf(stderr, "FAIL: %s (javaClassName got \"%s\", want \"%s\")\n",
		             what, obj.javaClassName(), want);
		++g_failures;
	}
}

void checkMessageName(const messages::MessageClass* mc, const char* want,
                      const char* what) {
	++g_checks;
	if (mc == nullptr || std::strcmp(mc->name, want) != 0) {
		std::fprintf(stderr, "FAIL: %s (messageClass name)\n", what);
		++g_failures;
	}
}

// ---------------------------------------------------------------------------
// Ability identity, charge cost, talents and Messages text
// ---------------------------------------------------------------------------
struct AbilityCase {
	abilities::ArmorAbility* ability;
	const char* jvm;
	float charge;
	std::vector<hero::Talent> talents;
};

void testAbilities() {
	warrior::Endure endure;
	warrior::HeroicLeap heroicLeap;
	warrior::Shockwave shockwave;
	mage::ElementalBlast elementalBlast;
	mage::WarpBeacon warpBeacon;
	mage::WildMagic wildMagic;
	rogue::DeathMark deathMark;
	rogue::ShadowClone shadowClone;
	rogue::SmokeBomb smokeBomb;
	abilities::Ratmogrify ratmogrify;

	const AbilityCase cases[] = {
		{&ratmogrify, kRatmogrify, 50.0f,
		 {hero::Talent::RATSISTANCE, hero::Talent::RATLOMACY,
		  hero::Talent::RATFORCEMENTS, hero::Talent::HEROIC_ENERGY}},
		{&endure, kEndure, 50.0f,
		 {hero::Talent::SUSTAINED_RETRIBUTION, hero::Talent::SHRUG_IT_OFF,
		  hero::Talent::EVEN_THE_ODDS, hero::Talent::HEROIC_ENERGY}},
		{&heroicLeap, kHeroicLeap, 35.0f,
		 {hero::Talent::BODY_SLAM, hero::Talent::IMPACT_WAVE,
		  hero::Talent::DOUBLE_JUMP, hero::Talent::HEROIC_ENERGY}},
		{&shockwave, kShockwave, 35.0f,
		 {hero::Talent::EXPANDING_WAVE, hero::Talent::STRIKING_WAVE,
		  hero::Talent::SHOCK_FORCE, hero::Talent::HEROIC_ENERGY}},
		{&elementalBlast, kElementalBlast, 35.0f,
		 {hero::Talent::BLAST_RADIUS, hero::Talent::ELEMENTAL_POWER,
		  hero::Talent::REACTIVE_BARRIER, hero::Talent::HEROIC_ENERGY}},
		{&warpBeacon, kWarpBeacon, 35.0f,
		 {hero::Talent::TELEFRAG, hero::Talent::REMOTE_BEACON,
		  hero::Talent::LONGRANGE_WARP, hero::Talent::HEROIC_ENERGY}},
		{&wildMagic, kWildMagic, 25.0f,
		 {hero::Talent::WILD_POWER, hero::Talent::FIRE_EVERYTHING,
		  hero::Talent::CONSERVED_MAGIC, hero::Talent::HEROIC_ENERGY}},
		{&deathMark, kDeathMark, 25.0f,
		 {hero::Talent::FEAR_THE_REAPER, hero::Talent::DEATHLY_DURABILITY,
		  hero::Talent::DOUBLE_MARK, hero::Talent::HEROIC_ENERGY}},
		{&shadowClone, kShadowClone, 35.0f,
		 {hero::Talent::SHADOW_BLADE, hero::Talent::CLONED_ARMOR,
		  hero::Talent::PERFECT_COPY, hero::Talent::HEROIC_ENERGY}},
		{&smokeBomb, kSmokeBomb, 50.0f,
		 {hero::Talent::HASTY_RETREAT, hero::Talent::BODY_REPLACEMENT,
		  hero::Talent::SHADOW_STEP, hero::Talent::HEROIC_ENERGY}},
	};

	hero::Hero plainHero;

	for (const AbilityCase& c : cases) {
		checkJavaName(*c.ability, c.jvm, c.jvm);
		checkMessageName(c.ability->messageClass(), c.jvm, c.jvm);

		// No talents on a fresh Hero: every ability's charge is its base cost
		// (DeathMark/ShadowClone only reduce it when their tracker/ally exists).
		checkFloat(c.ability->chargeUse(plainHero), c.charge, c.jvm);

		check(c.ability->talents() == c.talents, c.jvm);

		// The Messages text is real baked data for every ability.
		check(!c.ability->name().isEmpty(), c.jvm);
		check(!c.ability->shortDesc().isEmpty(), c.jvm);
		check(!c.ability->desc().isEmpty(), c.jvm);
	}
}

// ---------------------------------------------------------------------------
// Nested helpers: identity and instance-of chain
// ---------------------------------------------------------------------------
void testNestedIdentity() {
	// Abilities.
	{
		abilities::Ratmogrify a;
		checkJavaName(a, kRatmogrify, "Ratmogrify");
	}
	{
		warrior::Endure a;
		checkJavaName(a, kEndure, "Endure");
	}
	{
		warrior::HeroicLeap a;
		checkJavaName(a, kHeroicLeap, "HeroicLeap");
	}
	{
		warrior::Shockwave a;
		checkJavaName(a, kShockwave, "Shockwave");
	}
	{
		mage::ElementalBlast a;
		checkJavaName(a, kElementalBlast, "ElementalBlast");
	}
	{
		mage::WarpBeacon a;
		checkJavaName(a, kWarpBeacon, "WarpBeacon");
	}
	{
		mage::WildMagic a;
		checkJavaName(a, kWildMagic, "WildMagic");
	}
	{
		rogue::DeathMark a;
		checkJavaName(a, kDeathMark, "DeathMark");
	}
	{
		rogue::ShadowClone a;
		checkJavaName(a, kShadowClone, "ShadowClone");
	}
	{
		rogue::SmokeBomb a;
		checkJavaName(a, kSmokeBomb, "SmokeBomb");
	}

	// Buff-style helpers: own name first, then the Buff chain.
	{
		warrior::EndureTracker b;
		checkJavaName(b, kEndureTracker, "EndureTracker");
		check(b.isInstanceOf(kEndureTracker), "EndureTracker is itself");
		check(b.isInstanceOf(kBuff), "EndureTracker is a Buff");
		checkMessageName(b.messageClass(), kEndureTracker, "EndureTracker");
		check(b.enduring, "EndureTracker enduring defaults true");
		checkEq(b.damageBonus, 0, "EndureTracker damageBonus defaults 0");
		checkEq(b.hitsLeft, 0, "EndureTracker hitsLeft defaults 0");
	}
	{
		warrior::DoubleJumpTracker b;
		checkJavaName(b, kDoubleJumpTracker, "DoubleJumpTracker");
		check(b.isInstanceOf(kDoubleJumpTracker), "DoubleJumpTracker is itself");
		check(b.isInstanceOf(kBuff), "DoubleJumpTracker is a Buff");
		checkMessageName(b.messageClass(), kDoubleJumpTracker,
		                 "DoubleJumpTracker");
	}
	{
		mage::WarpBeaconTracker b;
		checkJavaName(b, kWarpBeaconTracker, "WarpBeaconTracker");
		check(b.isInstanceOf(kWarpBeaconTracker), "WarpBeaconTracker is itself");
		check(b.isInstanceOf(kBuff), "WarpBeaconTracker is a Buff");
		checkMessageName(b.messageClass(), kWarpBeaconTracker,
		                 "WarpBeaconTracker");
	}
	{
		mage::WildMagicTracker b;
		checkJavaName(b, kWildMagicTracker, "WildMagicTracker");
		check(b.isInstanceOf(kWildMagicTracker), "WildMagicTracker is itself");
		check(b.isInstanceOf(kBuff), "WildMagicTracker is a Buff");
		checkMessageName(b.messageClass(), kWildMagicTracker,
		                 "WildMagicTracker");
	}
	{
		rogue::DeathMarkTracker b;
		checkJavaName(b, kDeathMarkTracker, "DeathMarkTracker");
		check(b.isInstanceOf(kDeathMarkTracker), "DeathMarkTracker is itself");
		check(b.isInstanceOf(kBuff), "DeathMarkTracker is a Buff");
		checkFloat(rogue::DeathMarkTracker::DURATION, 5.0f,
		           "DeathMarkTracker DURATION is 5");
	}
	{
		rogue::DoubleMarkTracker b;
		checkJavaName(b, kDoubleMarkTracker, "DoubleMarkTracker");
		check(b.isInstanceOf(kDoubleMarkTracker), "DoubleMarkTracker is itself");
		check(b.isInstanceOf(kBuff), "DoubleMarkTracker is a Buff");
	}
	{
		abilities::TransmogRat b;
		checkJavaName(b, kTransmogRat, "TransmogRat");
		checkFloat(b.timeLeft, 6.0f, "TransmogRat timeLeft defaults 6");
		check(!b.allied, "TransmogRat allied defaults false");
	}
	{
		rogue::ShadowAlly b;
		checkJavaName(b, kShadowAlly, "ShadowAlly");
		check(!b.movingToDefendPos, "ShadowAlly movingToDefendPos defaults false");
	}
	{
		rogue::NinjaLog b;
		checkJavaName(b, kNinjaLog, "NinjaLog");
	}

	check(!abilities::Ratmogrify::useRatroicEnergy,
	      "Ratmogrify useRatroicEnergy defaults false");
}

// ---------------------------------------------------------------------------
// Nested helper save state: Bundle keys and direct round-trips
// ---------------------------------------------------------------------------
void testNestedBundle() {
	{
		// Java: ENDURING / DAMAGE_BONUS / HITS_LEFT (Endure.java:159-177).
		warrior::EndureTracker t;
		t.enduring = false;
		t.damageBonus = 7;
		t.hitsLeft = 2;
		spd::Bundle saved;
		t.storeInBundle(saved);

		warrior::EndureTracker restored;
		restored.restoreFromBundle(saved);
		check(!restored.enduring, "EndureTracker restored enduring");
		checkEq(restored.damageBonus, 7, "EndureTracker restored damageBonus");
		checkEq(restored.hitsLeft, 2, "EndureTracker restored hitsLeft");
	}
	{
		// Java: POS / DEPTH / BRANCH (WarpBeacon.java:252-270).
		mage::WarpBeaconTracker t;
		t.pos = 123;
		t.depth = 7;
		t.branch = 1;
		spd::Bundle saved;
		t.storeInBundle(saved);

		mage::WarpBeaconTracker restored;
		restored.restoreFromBundle(saved);
		checkEq(restored.pos, 123, "WarpBeaconTracker restored pos");
		checkEq(restored.depth, 7, "WarpBeaconTracker restored depth");
		checkEq(restored.branch, 1, "WarpBeaconTracker restored branch");
	}
	{
		// Java: ALLIED / TIME_LEFT (Ratmogrify.java TransmogRat).
		abilities::TransmogRat t;
		t.allied = true;
		t.timeLeft = 2.5f;
		spd::Bundle saved;
		t.storeInBundle(saved);

		abilities::TransmogRat restored;
		restored.restoreFromBundle(saved);
		check(restored.allied, "TransmogRat restored allied");
		checkFloat(restored.timeLeft, 2.5f, "TransmogRat restored timeLeft");
	}
}

}  // namespace

int main() {
	testAbilities();
	testNestedIdentity();
	testNestedBundle();

	if (g_failures == 0) {
		std::printf("test_abilities_a: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_abilities_a: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
