// Tests for the Wave 32B abilities-a batch: Ratmogrify (+$TransmogRat),
// Endure (+$EndureTracker), HeroicLeap (+$DoubleJumpTracker), Shockwave,
// ElementalBlast, WarpBeacon (+$WarpBeaconTracker), WildMagic
// (+$WildMagicTracker), DeathMark (+$DeathMarkTracker, $DoubleMarkTracker),
// ShadowClone (+$ShadowAlly) and SmokeBomb (+$NinjaLog).
//
// WHAT THIS PINS
//   1. Identity: every ability and helper reports its exact JVM binary name
//      (with '$' for nested classes), and every messageClass() chain starts at
//      that name and links to its Java superclass' chain.
//   2. The Messages text: the exact display name of every ability, the baked
//      short description, and desc()'s "desc + cost" composition (including
//      ElementalBlast's headless generic branch).
//   3. talents(): each ability returns Java's talent array in declaration
//      order.
//   4. chargeUse(): the base charge (50/35/25) and the Heroic Energy
//      reduction at every point count, plus the per-ability discounts
//      (Double Jump, Double Mark, Shadow Step, Shadow Clone's free recast).
//   5. targetingPrompt(): the base empty prompt and the overrides, including
//      the keys SPN 4.0.3 does not define (NO_TEXT_FOUND) and the conditional
//      WarpBeacon / ShadowClone prompts.
//   6. targetedPos(): the identity overrides and Shockwave's Ballistica.
//   7. Nested helpers: javaClassName/messageClass/isInstanceOf, their real
//      fields, and their exact Bundle keys with a direct store/restore
//      round-trip.
//   8. EndureTracker's damage math (int-truncated bonus, Shrug It Off
//      multiplier, endEnduring bookkeeping and the hit counter detaching).
//   9. TransmogRat: setup()'s stat copy and state mapping, getOriginal()'s
//      write-back, the 6-turn timer, makeAlly()'s field flips, the delegated
//      stats and the original/allied save keys (timeLeft is NOT saved).
//  10. ShadowAlly and NinjaLog constructor fields, and DeathMarkTracker's
//      attach/detach mark toggling.
//
// NOT TESTED (each would abort: no exceptions in the port and this suite has
// no fatal-test companion): activate() and every path reaching an unported
// dependency (ClassArmor stubs, wand effects, Dungeon.observe without a hook,
// Bestiary/Notes, AscensionChallenge), TransmogRat::name() (Char::name is
// unported), makeAlly() with an original (AllyBuff::affectAndLoot), and
// ShadowAlly::interact().
//
// No gtest: plain checks and a nonzero exit, like every suite here.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <memory>
#include <string>
#include <vector>

#include "HeroFixture.h"
#include "TestLevel.h"
#include "compat/Bundle.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace hero_ns = actors::hero;
namespace abilities = hero_ns::abilities;
namespace warrior = abilities::warrior;
namespace mage = abilities::mage;
namespace rogue = abilities::rogue;
namespace mobs = actors::mobs;
namespace messages = game::messages;
namespace ui = game::ui;
namespace noosa = spd::game::com::watabou::noosa;

using actors::Actor;
using actors::Char;
using buffs::Buff;
using hero_ns::Hero;
using hero_ns::Talent;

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

void checkNear(float got, float want, float tolerance, const char* what) {
	++g_checks;
	if (spd::Math::abs(got - want) > tolerance) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got),
		             static_cast<double>(want));
		++g_failures;
	}
}

void checkStr(const spd::String& got, const char* want, const char* what) {
	++g_checks;
	if (!(got == spd::String(want))) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
		             got.c_str(), want);
		++g_failures;
	}
}

// A managed hero with Dungeon.hero set, for the talent and buff tests.
spd::Ref<testhero::TestHero> makeHero() {
	testhero::resetWorld();
	const spd::Ref<testhero::TestHero> h =
		spd::makeRef<testhero::TestHero>();
	game::Dungeon::hero = h;
	testhero::heroSlot() = h.get();
	game::Dungeon::setHeroCharProvider(&testhero::heroProvider);
	return h;
}

// Sets a talent's points directly, adding a tier map when the hero has none.
void giveTalent(Hero& h, Talent t, int32_t points) {
	for (int32_t i = 0; i < h.talents.size(); ++i) {
		if (h.talents.get(i).containsKey(t)) {
			h.talents.get(i).put(t, points);
			return;
		}
	}
	if (h.talents.isEmpty()) {
		h.talents.add(spd::LinkedHashMap<Talent, int32_t>());
	}
	h.talents.get(0).put(t, points);
}

// Java's Heroic Energy factors for 1..4 points (ArmorAbility.chargeUse).
float heroicEnergyFactor(int32_t points) {
	switch (points) {
	case 2:
		return 0.77f;
	case 3:
		return 0.68f;
	case 4:
		return 0.6f;
	case 1:
	default:
		return 0.88f;
	}
}

bool containsName(const spd::ArrayList<spd::String>& names, const char* want) {
	for (const spd::String& s : names) {
		if (s.equals(want)) return true;
	}
	return false;
}

bool immuneTo(const Char& ch, const char* javaName) {
	return ch.isImmune(Char::DamageSource(javaName));
}

// ---------------------------------------------------------------------------
// 1. Ability identity, Messages text and talents
// ---------------------------------------------------------------------------

struct AbilityCase {
	abilities::ArmorAbility* ability;
	const char* jvm;
	const char* displayName;
	float charge;
	std::vector<Talent> talents;
};

void testAbilityTable() {
	testhero::resetWorld();

	abilities::Ratmogrify ratmogrify;
	warrior::Endure endure;
	warrior::HeroicLeap heroicLeap;
	warrior::Shockwave shockwave;
	mage::ElementalBlast elementalBlast;
	mage::WarpBeacon warpBeacon;
	mage::WildMagic wildMagic;
	rogue::DeathMark deathMark;
	rogue::ShadowClone shadowClone;
	rogue::SmokeBomb smokeBomb;

	const AbilityCase cases[] = {
		{&ratmogrify,
		 "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
		 "Ratmogrify",
		 "ratmogrify", 50.0f,
		 {Talent::RATSISTANCE, Talent::RATLOMACY, Talent::RATFORCEMENTS,
		  Talent::HEROIC_ENERGY}},
		{&endure,
		 "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
		 "warrior.Endure",
		 "endure", 50.0f,
		 {Talent::SUSTAINED_RETRIBUTION, Talent::SHRUG_IT_OFF,
		  Talent::EVEN_THE_ODDS, Talent::HEROIC_ENERGY}},
		{&heroicLeap,
		 "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
		 "warrior.HeroicLeap",
		 "heroic leap", 35.0f,
		 {Talent::BODY_SLAM, Talent::IMPACT_WAVE, Talent::DOUBLE_JUMP,
		  Talent::HEROIC_ENERGY}},
		{&shockwave,
		 "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
		 "warrior.Shockwave",
		 "shockwave", 35.0f,
		 {Talent::EXPANDING_WAVE, Talent::STRIKING_WAVE, Talent::SHOCK_FORCE,
		  Talent::HEROIC_ENERGY}},
		{&elementalBlast,
		 "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.mage."
		 "ElementalBlast",
		 "elemental blast", 35.0f,
		 {Talent::BLAST_RADIUS, Talent::ELEMENTAL_POWER,
		  Talent::REACTIVE_BARRIER, Talent::HEROIC_ENERGY}},
		{&warpBeacon,
		 "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.mage."
		 "WarpBeacon",
		 "warp beacon", 35.0f,
		 {Talent::TELEFRAG, Talent::REMOTE_BEACON, Talent::LONGRANGE_WARP,
		  Talent::HEROIC_ENERGY}},
		{&wildMagic,
		 "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.mage."
		 "WildMagic",
		 "wild magic", 25.0f,
		 {Talent::WILD_POWER, Talent::FIRE_EVERYTHING, Talent::CONSERVED_MAGIC,
		  Talent::HEROIC_ENERGY}},
		{&deathMark,
		 "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.rogue."
		 "DeathMark",
		 "death mark", 25.0f,
		 {Talent::FEAR_THE_REAPER, Talent::DEATHLY_DURABILITY,
		  Talent::DOUBLE_MARK, Talent::HEROIC_ENERGY}},
		{&shadowClone,
		 "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.rogue."
		 "ShadowClone",
		 "shadow clone", 35.0f,
		 {Talent::SHADOW_BLADE, Talent::CLONED_ARMOR, Talent::PERFECT_COPY,
		  Talent::HEROIC_ENERGY}},
		{&smokeBomb,
		 "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.rogue."
		 "SmokeBomb",
		 "smoke bomb", 50.0f,
		 {Talent::HASTY_RETREAT, Talent::BODY_REPLACEMENT, Talent::SHADOW_STEP,
		  Talent::HEROIC_ENERGY}},
	};

	Hero plainHero;  // no talents: chargeUse is exactly baseChargeUse

	for (const AbilityCase& c : cases) {
		checkStr(c.ability->javaClassName(), c.jvm, c.jvm);
		checkStr(c.ability->messageClass()->name, c.jvm, c.jvm);
		check(c.ability->messageClass()->superclass ==
		          c.ability->abilities::ArmorAbility::messageClass(),
		      "ability message chain links to ArmorAbility");

		checkStr(c.ability->name(), c.displayName, c.jvm);
		checkStr(c.ability->shortDesc(),
		         messages::Messages::get(c.ability->messageClass(),
		                                 "short_desc")
		             .c_str(),
		         c.jvm);

		spd::String expectedDesc =
			messages::Messages::get(c.ability->messageClass(), "desc");
		if (c.ability == &elementalBlast) {
			// No GameScene: Java's generic branch (:451-453).
			expectedDesc =
				expectedDesc + "\n\n" +
				messages::Messages::get(c.ability->messageClass(),
				                        "generic_desc");
		}
		expectedDesc =
			expectedDesc + "\n\n" +
			messages::Messages::get(c.ability->messageClass(), "cost",
			                        static_cast<int32_t>(c.charge));
		checkStr(c.ability->desc(), expectedDesc.c_str(), c.jvm);

		checkNear(c.ability->chargeUse(plainHero), c.charge, 0.0f, c.jvm);

		const std::vector<Talent> got = c.ability->talents();
		check(got == c.talents, c.jvm);
	}

	check(!abilities::Ratmogrify::useRatroicEnergy,
	      "useRatroicEnergy defaults to false");
}

// ---------------------------------------------------------------------------
// 2. chargeUse: Heroic Energy at every point count, and the extra discounts
// ---------------------------------------------------------------------------

void testHeroicEnergy() {
	testhero::resetWorld();

	abilities::Ratmogrify ratmogrify;
	warrior::Endure endure;
	warrior::HeroicLeap heroicLeap;
	warrior::Shockwave shockwave;
	mage::ElementalBlast elementalBlast;
	mage::WarpBeacon warpBeacon;
	mage::WildMagic wildMagic;
	rogue::DeathMark deathMark;
	rogue::ShadowClone shadowClone;
	rogue::SmokeBomb smokeBomb;

	struct Case {
		abilities::ArmorAbility* ability;
		float base;
	};
	const Case cases[] = {
		{&ratmogrify, 50.0f},   {&endure, 50.0f},
		{&heroicLeap, 35.0f},   {&shockwave, 35.0f},
		{&elementalBlast, 35.0f}, {&warpBeacon, 35.0f},
		{&wildMagic, 25.0f},    {&deathMark, 25.0f},
		{&shadowClone, 35.0f},  {&smokeBomb, 50.0f},
	};

	for (const Case& c : cases) {
		for (int32_t points = 1; points <= 4; ++points) {
			Hero h;
			giveTalent(h, Talent::HEROIC_ENERGY, points);
			checkNear(c.ability->chargeUse(h),
			          c.base * heroicEnergyFactor(points), 1e-6f,
			          "Heroic Energy reduces the charge");
		}
	}
}

void testExtraChargeDiscounts() {
	const auto h = makeHero();

	// Heroic Leap: x0.84^points while a DoubleJumpTracker is attached.
	const auto leap = spd::makeRef<warrior::HeroicLeap>();
	const auto djt = spd::makeRef<warrior::DoubleJumpTracker>();
	giveTalent(*h, Talent::DOUBLE_JUMP, 2);
	check(djt->attachTo(*h), "DoubleJumpTracker attaches");
	checkNear(leap->chargeUse(*h),
	          static_cast<float>(static_cast<double>(35.0f) *
	                             spd::Math::pow(0.84, 2.0)),
	          1e-5f, "Heroic Leap double jump discount");
	djt->detach();

	// Death Mark: x0.707^points while a DoubleMarkTracker is attached.
	const auto mark = spd::makeRef<rogue::DeathMark>();
	const auto dmt = spd::makeRef<rogue::DoubleMarkTracker>();
	giveTalent(*h, Talent::DOUBLE_MARK, 3);
	check(dmt->attachTo(*h), "DoubleMarkTracker attaches");
	checkNear(mark->chargeUse(*h),
	          static_cast<float>(static_cast<double>(25.0f) *
	                             spd::Math::pow(0.707, 3.0)),
	          1e-5f, "Death Mark double mark discount");
	dmt->detach();

	// Smoke Bomb: x0.84^points while invisible with Shadow Step.
	const auto smoke = spd::makeRef<rogue::SmokeBomb>();
	giveTalent(*h, Talent::SHADOW_STEP, 2);
	h->invisible = 0;
	checkNear(smoke->chargeUse(*h), 50.0f, 0.0f,
	          "Smoke Bomb visible has no discount");
	h->invisible = 1;
	checkNear(smoke->chargeUse(*h),
	          static_cast<float>(static_cast<double>(50.0f) *
	                             spd::Math::pow(0.84, 2.0)),
	          1e-5f, "Smoke Bomb shadow step discount");
	h->invisible = 0;

	// Shadow Clone: free while a ShadowAlly is in the scheduler.
	const auto clone = spd::makeRef<rogue::ShadowClone>();
	checkNear(clone->chargeUse(*h), 35.0f, 0.0f,
	          "Shadow Clone charges with no ally");
	const auto ally = spd::makeRef<rogue::ShadowAlly>();
	Actor::add(ally);
	checkNear(clone->chargeUse(*h), 0.0f, 0.0f,
	          "Shadow Clone is free with an ally");
}

// ---------------------------------------------------------------------------
// 3. targetingPrompt and targetedPos
// ---------------------------------------------------------------------------

void testTargeting() {
	const auto h = makeHero();

	// Abilities that do not override targetingPrompt use the base's empty one.
	check(warrior::Endure().targetingPrompt().isEmpty(),
	      "Endure uses the base empty prompt");
	check(mage::ElementalBlast().targetingPrompt().isEmpty(),
	      "Elemental Blast uses the base empty prompt");

	const auto promptOf = [](abilities::ArmorAbility& a) {
		return messages::Messages::get(a.messageClass(), "prompt");
	};

	// SPN 4.0.3 defines no "prompt" key for these classes; Java shows
	// NO_TEXT_FOUND and the port returns exactly the same String.
	checkStr(abilities::Ratmogrify().targetingPrompt(),
	         messages::Messages::NO_TEXT_FOUND, "Ratmogrify prompt is missing");
	checkStr(warrior::Shockwave().targetingPrompt(),
	         messages::Messages::NO_TEXT_FOUND, "Shockwave prompt is missing");
	checkStr(mage::WildMagic().targetingPrompt(),
	         messages::Messages::NO_TEXT_FOUND, "Wild Magic prompt is missing");
	checkStr(rogue::DeathMark().targetingPrompt(),
	         messages::Messages::NO_TEXT_FOUND, "Death Mark prompt is missing");

	warrior::HeroicLeap leap;
	checkStr(leap.targetingPrompt(), "Choose direction to leap",
	         "Heroic Leap prompt");
	checkStr(leap.targetingPrompt(), promptOf(leap).c_str(),
	         "Heroic Leap prompt comes from Messages");

	rogue::SmokeBomb smoke;
	checkStr(smoke.targetingPrompt(), "Choose a location to jump to",
	         "Smoke Bomb prompt");
	checkStr(smoke.targetingPrompt(), promptOf(smoke).c_str(),
	         "Smoke Bomb prompt comes from Messages");

	// WarpBeacon: the Remote Beacon prompt only without a placed tracker.
	mage::WarpBeacon beacon;
	check(beacon.targetingPrompt().isEmpty(),
	      "Warp Beacon base prompt without talent");
	giveTalent(*h, Talent::REMOTE_BEACON, 1);
	checkStr(beacon.targetingPrompt(), promptOf(beacon).c_str(),
	         "Warp Beacon prompts with Remote Beacon");
	const auto tracker = spd::makeRef<mage::WarpBeaconTracker>();
	check(tracker->attachTo(*h), "WarpBeaconTracker attaches");
	check(beacon.targetingPrompt().isEmpty(),
	      "Warp Beacon base prompt with a beacon placed");
	tracker->detach();

	// ShadowClone: the prompt only while the ally exists.
	rogue::ShadowClone clone;
	check(clone.targetingPrompt().isEmpty(),
	      "Shadow Clone base prompt without ally");
	const auto ally = spd::makeRef<rogue::ShadowAlly>();
	Actor::add(ally);
	checkStr(clone.targetingPrompt(), promptOf(clone).c_str(),
	         "Shadow Clone prompts with an ally");

	// The two Java useTargeting() overrides are C++ shadows of the frozen base.
	check(!rogue::ShadowClone().useTargeting(),
	      "Shadow Clone useTargeting false");
	check(!rogue::SmokeBomb().useTargeting(),
	      "Smoke Bomb useTargeting false");
}

void testTargetedPos() {
	const auto h = makeHero();
	testhero::makeOpenLevel(10, 10);
	h->pos = 55;

	checkEq(abilities::Ratmogrify().targetedPos(*h, 42), 42,
	        "Ratmogrify targetedPos is the target");
	checkEq(mage::WarpBeacon().targetedPos(*h, 42), 42,
	        "Warp Beacon targetedPos is the target");
	checkEq(rogue::DeathMark().targetedPos(*h, 42), 42,
	        "Death Mark targetedPos is the target");

	// Shockwave: a Ballistica STOP_SOLID|STOP_TARGET ray on an open map
	// collides at the target cell.
	checkEq(warrior::Shockwave().targetedPos(*h, 99), 99,
	        "Shockwave targetedPos is the Ballistica collision");
}

// ---------------------------------------------------------------------------
// 4. Nested helpers: identity, fields, message chains
// ---------------------------------------------------------------------------

void testNestedIdentity() {
	testhero::resetWorld();

	const char* const kBuff =
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff";
	const char* const kFlavourBuff =
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FlavourBuff";
	const char* const kSlow =
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Slow";
	const char* const kAllyBuff =
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AllyBuff";

	// -- FlavourBuff-derived helpers ------------------------------------
	{
		const auto b = spd::makeRef<warrior::EndureTracker>();
		checkStr(b->javaClassName(),
		         "com.shatteredpixel.shatteredpixeldungeon.actors.hero."
		         "abilities.warrior.Endure$EndureTracker",
		         "EndureTracker name");
		check(b->isInstanceOf(b->javaClassName()), "EndureTracker is itself");
		check(b->isInstanceOf(kBuff), "EndureTracker is a Buff");
		check(b->isInstanceOf(kFlavourBuff),
		      "EndureTracker is a FlavourBuff");
		check(!b->isInstanceOf(kSlow), "EndureTracker is not a Slow");
		check(b->messageClass()->superclass ==
		          b->buffs::FlavourBuff::messageClass(),
		      "EndureTracker chain links to FlavourBuff");
		check(b->type == Buff::buffType::POSITIVE,
		      "EndureTracker is POSITIVE");
		check(b->enduring, "EndureTracker starts enduring");
		checkEq(b->damageBonus, 0, "EndureTracker damageBonus default");
		checkEq(b->hitsLeft, 0, "EndureTracker hitsLeft default");
		checkEq(b->icon(), ui::BuffIndicator::NONE,
		        "EndureTracker hides its icon while enduring");
		b->enduring = false;
		checkEq(b->icon(), ui::BuffIndicator::ARMOR,
		        "EndureTracker shows ARMOR afterwards");
		const auto img = spd::makeRef<noosa::Image>();
		b->tintIcon(*img);
		checkNear(img->rm, 1.0f, 0.0f, "EndureTracker tint r");
		checkNear(img->gm, 0.0f, 0.0f, "EndureTracker tint g");
		checkNear(img->bm, 0.0f, 0.0f, "EndureTracker tint b");
	}
	{
		const auto b = spd::makeRef<warrior::DoubleJumpTracker>();
		checkStr(b->javaClassName(),
		         "com.shatteredpixel.shatteredpixeldungeon.actors.hero."
		         "abilities.warrior.HeroicLeap$DoubleJumpTracker",
		         "DoubleJumpTracker name");
		check(b->isInstanceOf(b->javaClassName()),
		      "DoubleJumpTracker is itself");
		check(b->isInstanceOf(kBuff), "DoubleJumpTracker is a Buff");
	}
	{
		const auto b = spd::makeRef<mage::WildMagicTracker>();
		checkStr(b->javaClassName(),
		         "com.shatteredpixel.shatteredpixeldungeon.actors.hero."
		         "abilities.mage.WildMagic$WildMagicTracker",
		         "WildMagicTracker name");
		check(b->isInstanceOf(b->javaClassName()),
		      "WildMagicTracker is itself");
		check(b->isInstanceOf(kBuff), "WildMagicTracker is a Buff");
	}
	{
		const auto b = spd::makeRef<rogue::DoubleMarkTracker>();
		checkStr(b->javaClassName(),
		         "com.shatteredpixel.shatteredpixeldungeon.actors.hero."
		         "abilities.rogue.DeathMark$DoubleMarkTracker",
		         "DoubleMarkTracker name");
		check(b->isInstanceOf(b->javaClassName()),
		      "DoubleMarkTracker is itself");
		check(b->isInstanceOf(kBuff), "DoubleMarkTracker is a Buff");
	}

	// -- DeathMarkTracker ----------------------------------------------
	{
		const auto b = spd::makeRef<rogue::DeathMarkTracker>();
		checkStr(b->javaClassName(),
		         "com.shatteredpixel.shatteredpixeldungeon.actors.hero."
		         "abilities.rogue.DeathMark$DeathMarkTracker",
		         "DeathMarkTracker name");
		check(b->isInstanceOf(b->javaClassName()),
		      "DeathMarkTracker is itself");
		check(b->isInstanceOf(kBuff), "DeathMarkTracker is a Buff");
		check(b->type == Buff::buffType::NEGATIVE,
		      "DeathMarkTracker is NEGATIVE");
		check(b->announced, "DeathMarkTracker is announced");
		checkEq(b->icon(), ui::BuffIndicator::INVERT_MARK,
		        "DeathMarkTracker uses INVERT_MARK");
		checkNear(rogue::DeathMarkTracker::DURATION, 5.0f, 0.0f,
		          "DeathMarkTracker DURATION is 5");
		checkNear(b->iconFadePercent(), 0.8f, 1e-6f,
		          "DeathMarkTracker fade at full duration");
		const auto img = spd::makeRef<noosa::Image>();
		b->tintIcon(*img);
		checkNear(img->rm, 1.0f, 0.0f, "DeathMarkTracker tint r");
		checkNear(img->gm, 0.2f, 0.0f, "DeathMarkTracker tint g");
		checkNear(img->bm, 0.2f, 0.0f, "DeathMarkTracker tint b");
	}

	// -- WarpBeaconTracker ---------------------------------------------
	{
		const auto b = spd::makeRef<mage::WarpBeaconTracker>();
		checkStr(b->javaClassName(),
		         "com.shatteredpixel.shatteredpixeldungeon.actors.hero."
		         "abilities.mage.WarpBeacon$WarpBeaconTracker",
		         "WarpBeaconTracker name");
		check(b->isInstanceOf(b->javaClassName()),
		      "WarpBeaconTracker is itself");
		check(b->isInstanceOf(kBuff), "WarpBeaconTracker is a Buff");
		check(b->revivePersists, "WarpBeaconTracker revivePersists");
		checkEq(b->pos, 0, "WarpBeaconTracker pos default");
		checkEq(b->depth, 0, "WarpBeaconTracker depth default");
		checkEq(b->branch, 0, "WarpBeaconTracker branch default");
	}

	// -- TransmogRat ---------------------------------------------------
	{
		const auto b = spd::makeRef<abilities::TransmogRat>();
		checkStr(b->javaClassName(),
		         "com.shatteredpixel.shatteredpixeldungeon.actors.hero."
		         "abilities.Ratmogrify$TransmogRat",
		         "TransmogRat name");
		checkStr(b->messageClass()->name,
		         "com.shatteredpixel.shatteredpixeldungeon.actors.hero."
		         "abilities.Ratmogrify$TransmogRat",
		         "TransmogRat message name");
		check(!b->firstAdded, "TransmogRat is never first added");
		checkEq(b->timeLeft, 6, "TransmogRat timeLeft defaults to 6");
		check(!b->allied, "TransmogRat allied defaults false");
		check(b->original == nullptr, "TransmogRat has no original yet");
		check(immuneTo(*b, kAllyBuff),
		      "TransmogRat is immune to AllyBuff");
	}

	// -- ShadowAlly ----------------------------------------------------
	{
		const auto b = spd::makeRef<rogue::ShadowAlly>();
		checkStr(b->javaClassName(),
		         "com.shatteredpixel.shatteredpixeldungeon.actors.hero."
		         "abilities.rogue.ShadowClone$ShadowAlly",
		         "ShadowAlly name");
		checkEq(b->HT, 80, "ShadowAlly base HT");
		checkEq(b->HP, 80, "ShadowAlly base HP");
		check(b->alignment == Char::Alignment::ALLY, "ShadowAlly is ALLY");
		check(b->intelligentAlly, "ShadowAlly is intelligent");
		checkEq(b->actPriority(), Actor::MOB_PRIO + 1,
		        "ShadowAlly acts before other mobs");
		check(b->properties().contains(Char::Property::INORGANIC),
		      "ShadowAlly is INORGANIC");
		check(immuneTo(*b, kAllyBuff),
		      "ShadowAlly is immune to AllyBuff");
		checkEq(b->defendingPos, -1, "ShadowAlly defend pos default");
		check(!b->movingToDefendPos,
		      "ShadowAlly movingToDefendPos defaults false");
	}

	// -- NinjaLog ------------------------------------------------------
	{
		const auto b = spd::makeRef<rogue::NinjaLog>();
		checkStr(b->javaClassName(),
		         "com.shatteredpixel.shatteredpixeldungeon.actors.hero."
		         "abilities.rogue.SmokeBomb$NinjaLog",
		         "NinjaLog name");
		checkEq(b->HT, 20, "NinjaLog base HT");
		checkEq(b->HP, 20, "NinjaLog base HP");
		checkEq(b->defenseSkill_, 0, "NinjaLog defense skill");
		check(b->alignment == Char::Alignment::ALLY, "NinjaLog is ALLY");
		check(b->properties().contains(Char::Property::INORGANIC),
		      "NinjaLog is INORGANIC");
		const char* const immune[] = {
			"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Dread",
			"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror",
			"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Amok",
			"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Charm",
			"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Sleep",
			kAllyBuff};
		for (const char* name : immune) {
			check(immuneTo(*b, name),
			      "NinjaLog has Java's six immunities");
		}
	}
}

// ---------------------------------------------------------------------------
// 5. Nested helper bundles: exact keys and direct round-trips
// ---------------------------------------------------------------------------

void testNestedBundles() {
	testhero::resetWorld();

	// A fieldless FlavourBuff helper stores exactly Actor's time/id.
	{
		const auto b = spd::makeRef<warrior::DoubleJumpTracker>();
		spd::Bundle saved;
		b->storeInBundle(saved);
		const std::vector<std::string> keys = saved.getKeys();
		check(keys.size() == 2 && saved.contains("time") && saved.contains("id"),
		      "fieldless helper stores only time/id");
	}
	{
		const auto b = spd::makeRef<mage::WildMagicTracker>();
		spd::Bundle saved;
		b->storeInBundle(saved);
		const std::vector<std::string> keys = saved.getKeys();
		check(keys.size() == 2 && saved.contains("time") && saved.contains("id"),
		      "WildMagicTracker stores only time/id");
	}
	{
		const auto b = spd::makeRef<rogue::DoubleMarkTracker>();
		spd::Bundle saved;
		b->storeInBundle(saved);
		const std::vector<std::string> keys = saved.getKeys();
		check(keys.size() == 2 && saved.contains("time") && saved.contains("id"),
		      "DoubleMarkTracker stores only time/id");
	}

	// EndureTracker: enduring/damage_bonus/hits_left.
	{
		const auto b = spd::makeRef<warrior::EndureTracker>();
		b->enduring = false;
		b->damageBonus = 7;
		b->hitsLeft = 2;
		spd::Bundle saved;
		b->storeInBundle(saved);
		check(saved.contains("enduring"), "EndureTracker saves enduring");
		checkEq(saved.getInt("damage_bonus"), 7,
		        "EndureTracker saves damage_bonus");
		checkEq(saved.getInt("hits_left"), 2,
		        "EndureTracker saves hits_left");
		const auto b2 = spd::makeRef<warrior::EndureTracker>();
		b2->restoreFromBundle(saved);
		check(!b2->enduring, "EndureTracker restores enduring");
		checkEq(b2->damageBonus, 7, "EndureTracker restores damage_bonus");
		checkEq(b2->hitsLeft, 2, "EndureTracker restores hits_left");
	}

	// WarpBeaconTracker: pos/depth/branch.
	{
		const auto b = spd::makeRef<mage::WarpBeaconTracker>();
		b->pos = 123;
		b->depth = 7;
		b->branch = 1;
		spd::Bundle saved;
		b->storeInBundle(saved);
		checkEq(saved.getInt("pos"), 123, "WarpBeaconTracker saves pos");
		checkEq(saved.getInt("depth"), 7, "WarpBeaconTracker saves depth");
		checkEq(saved.getInt("branch"), 1, "WarpBeaconTracker saves branch");
		const auto b2 = spd::makeRef<mage::WarpBeaconTracker>();
		b2->restoreFromBundle(saved);
		checkEq(b2->pos, 123, "WarpBeaconTracker restores pos");
		checkEq(b2->depth, 7, "WarpBeaconTracker restores depth");
		checkEq(b2->branch, 1, "WarpBeaconTracker restores branch");
	}

	// DeathMarkTracker: initial_hp.
	{
		const auto b = spd::makeRef<rogue::DeathMarkTracker>();
		b->setInitialHP(30);
		b->setInitialHP(20);  // Java keeps the maximum
		spd::Bundle saved;
		b->storeInBundle(saved);
		checkEq(saved.getInt("initial_hp"), 30,
		        "DeathMarkTracker saves initial_hp");
		const auto b2 = spd::makeRef<rogue::DeathMarkTracker>();
		b2->restoreFromBundle(saved);
		spd::Bundle again;
		b2->storeInBundle(again);
		checkEq(again.getInt("initial_hp"), 30,
		        "DeathMarkTracker restores initial_hp");
	}

	// TransmogRat: original/allied. timeLeft is NOT a save field.
	{
		const auto original = spd::makeRef<mobs::Rat>();
		original->HP = 7;
		original->pos = 11;

		const auto b = spd::makeRef<abilities::TransmogRat>();
		b->setup(original);
		b->allied = true;
		b->timeLeft = 2.5f;
		b->alignment = Char::Alignment::NEUTRAL;
		spd::Bundle saved;
		b->storeInBundle(saved);
		check(saved.contains("original"), "TransmogRat saves original");
		check(saved.getBoolean("allied"), "TransmogRat saves allied");

		const auto b2 = spd::makeRef<abilities::TransmogRat>();
		b2->restoreFromBundle(saved);
		check(b2->original != nullptr, "TransmogRat restores original");
		if (b2->original != nullptr) {
			checkStr(b2->original->javaClassName(),
			         "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
			         "Rat",
			         "TransmogRat restores the Rat class");
		}
		check(b2->allied, "TransmogRat restores allied");
		check(b2->alignment == Char::Alignment::ALLY,
		      "an allied TransmogRat restores as ALLY");
		checkNear(b2->timeLeft, 6.0f, 0.0f,
		          "TransmogRat timeLeft is not saved");
		if (b2->original != nullptr) {
			checkEq(b2->defenseSkill_, b2->original->defenseSkill_,
			        "TransmogRat copies the restored defense skill");
			checkEq(b2->EXP, b2->original->EXP,
			        "TransmogRat copies the restored EXP");
		}
	}

	// ShadowAlly: def_skill (plus the inlined DirectableAlly keys).
	{
		const auto b = spd::makeRef<rogue::ShadowAlly>();
		b->pos = 11;
		b->defenseSkill_ = 7;
		b->defendingPos = 22;
		b->movingToDefendPos = true;
		spd::Bundle saved;
		b->storeInBundle(saved);
		checkEq(saved.getInt("def_skill"), 7, "ShadowAlly saves def_skill");
		checkEq(saved.getInt("defend_pos"), 22,
		        "ShadowAlly saves defend_pos");
		check(saved.getBoolean("moving_to_defend"),
		      "ShadowAlly saves moving_to_defend");

		const auto b2 = spd::makeRef<rogue::ShadowAlly>();
		b2->restoreFromBundle(saved);
		checkEq(b2->pos, 11, "ShadowAlly restores pos");
		checkEq(b2->defenseSkill_, 7, "ShadowAlly restores def_skill");
		checkEq(b2->defendingPos, 22, "ShadowAlly restores defend_pos");
		check(b2->movingToDefendPos,
		      "ShadowAlly restores moving_to_defend");
	}
}

// ---------------------------------------------------------------------------
// 6. EndureTracker's damage math
// ---------------------------------------------------------------------------

void testEndureTrackerMath() {
	const auto h = makeHero();
	testhero::makeOpenLevel(10, 10);
	h->pos = 15;

	const auto tracker = spd::makeRef<warrior::EndureTracker>();
	check(tracker->attachTo(*h), "EndureTracker attaches");

	// damageBonus += damage/2 truncates back to int; half damage is returned.
	checkNear(tracker->adjustDamageTaken(9.0f), 4.5f, 0.0f,
	          "EndureTracker takes half damage");
	checkEq(tracker->damageBonus, 4, "EndureTracker stores half damage");

	// Shrug It Off multiplies the factor in double, narrowed back.
	giveTalent(*h, Talent::SHRUG_IT_OFF, 2);
	const float expectedMulti = static_cast<float>(
		static_cast<double>(0.5f) *
		spd::Math::pow(static_cast<double>(0.8f), 2.0));
	checkNear(tracker->adjustDamageTaken(10.0f), 10.0f * expectedMulti,
	          1e-6f, "EndureTracker Shrug It Off multiplier");
	checkEq(tracker->damageBonus, 9, "EndureTracker accumulates the bonus");

	// endEnduring: Even the Odds counts the adjacent enemy, hitsLeft becomes
	// 1 + Sustained Retribution.
	giveTalent(*h, Talent::EVEN_THE_ODDS, 2);
	const auto enemy = spd::makeRef<mobs::Rat>();
	enemy->alignment = Char::Alignment::ENEMY;
	enemy->pos = h->pos + 1;
	Actor::add(enemy);

	tracker->damageBonus = 100;
	tracker->endEnduring();
	check(!tracker->enduring, "endEnduring flips enduring");
	checkEq(tracker->hitsLeft, 1, "endEnduring sets the hit count");
	checkEq(tracker->damageBonus, 110,
	        "endEnduring applies Even the Odds");

	// damageFactor consumes the last hit and detaches.
	checkNear(tracker->damageFactor(5.0f), 115.0f, 0.0f,
	          "damageFactor adds the bonus");
	check(h->buff(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.hero."
	          "abilities.warrior.Endure$EndureTracker") == nullptr,
	      "damageFactor detaches after the last hit");

	// endEnduring is a no-op once enduring is false.
	const auto second = spd::makeRef<warrior::EndureTracker>();
	second->enduring = false;
	second->damageBonus = 3;
	second->endEnduring();
	checkEq(second->damageBonus, 3, "endEnduring is a no-op after the first");
}

// ---------------------------------------------------------------------------
// 7. TransmogRat behaviour
// ---------------------------------------------------------------------------

// A deterministic Mob for the delegation tests (never registered or saved).
class TestMob : public mobs::Mob {
public:
	int32_t damage = 100;
	int32_t accuracy = 7;
	int32_t armor = 3;
	float delay = 1.5f;
	int32_t lootRolls = 0;

	const char* javaClassName() const override { return "com.testhero.TestMob"; }

	int32_t damageRoll() override { return damage; }
	int32_t attackSkill(Char* target) override {
		(void)target;
		return accuracy;
	}
	int32_t drRoll() override { return armor; }
	float attackDelay() override { return delay; }
	void rollToDropLoot() override { ++lootRolls; }
};

void testTransmogRat() {
	testhero::resetWorld();

	// Defaults.
	{
		const auto bare = spd::makeRef<abilities::TransmogRat>();
		check(bare->getOriginal() == nullptr,
		      "getOriginal is null without an original");
		bare->makeAlly();
		check(bare->allied, "makeAlly sets allied");
		check(bare->alignment == Char::Alignment::ALLY,
		      "makeAlly flips the alignment");
		check(bare->timeLeft ==
		          std::numeric_limits<float>::infinity(),
		      "makeAlly freezes the timer");
	}

	// setup() copies the stats and maps the AI state.
	const auto original = spd::makeRef<TestMob>();
	original->HP = 7;
	original->HT = 8;
	original->defenseSkill_ = 2;
	original->EXP = 3;
	original->maxLvl = 5;
	original->state = original->HUNTING;
	original->pos = 11;

	const auto rat = spd::makeRef<abilities::TransmogRat>();
	rat->setup(original);
	checkEq(rat->HP, 7, "setup copies HP");
	checkEq(rat->HT, 8, "setup copies HT");
	checkEq(rat->defenseSkill_, 2, "setup copies defenseSkill");
	checkEq(rat->EXP, 3, "setup copies EXP");
	checkEq(rat->maxLvl, 5, "setup copies maxLvl");
	check(rat->state == rat->HUNTING, "setup maps HUNTING");
	original->state = original->SLEEPING;
	rat->setup(original);
	check(rat->state == rat->SLEEPING, "setup maps SLEEPING");
	original->state = original->WANDERING;
	rat->setup(original);
	check(rat->state == rat->WANDERING, "setup maps anything else to WANDERING");

	// getOriginal() writes the live HP/position back.
	rat->pos = 12;
	rat->HP = 5;
	check(rat->getOriginal().get() == original.get(),
	      "getOriginal returns the original");
	checkEq(original->HP, 5, "getOriginal writes HP back");
	checkEq(original->pos, 12, "getOriginal writes pos back");

	// The 6-turn timer counts down unless allied.
	rat->allied = false;
	rat->timeLeft = 6.0f;
	rat->spend(2.0f);
	checkNear(rat->timeLeft, 4.0f, 1e-6f, "spend counts the timer down");
	rat->allied = true;
	rat->timeLeft = 6.0f;
	rat->spend(2.0f);
	checkNear(rat->timeLeft, 6.0f, 0.0f, "an allied rat freezes the timer");

	// The delegated stats are the original's.
	checkEq(rat->attackSkill(nullptr), 7, "attackSkill delegates");
	checkEq(rat->drRoll(), 3, "drRoll delegates");
	checkNear(rat->attackDelay(), 1.5f, 0.0f, "attackDelay delegates");
	rat->pos = 9;
	rat->rollToDropLoot();
	checkEq(original->pos, 9, "rollToDropLoot moves the original first");
	checkEq(original->lootRolls, 1, "rollToDropLoot delegates");

	// damageRoll: allied short-circuits before Dungeon.hero and deals the
	// original's damage unchanged.
	testhero::resetWorld();
	rat->allied = true;
	checkEq(rat->damageRoll(), 100,
	        "an allied rat deals the original's damage with no hero");

	// Hostile: Rat Sistance scales by 0.9^points (double, truncated).
	const auto h = makeHero();
	rat->allied = false;
	giveTalent(*h, Talent::RATSISTANCE, 2);
	checkEq(rat->damageRoll(),
	        static_cast<int32_t>(100.0 *
	                             spd::Math::pow(
	                                 static_cast<double>(0.9f), 2.0)),
	        "Rat Sistance reduces the hostile rat's damage");
}

// ---------------------------------------------------------------------------
// 8. ShadowAlly's Perfect Copy constructor
// ---------------------------------------------------------------------------

void testShadowAlly() {
	const auto h = makeHero();
	testhero::makeOpenLevel(10, 10);
	h->pos = 55;

	// hpBonus = round(0.1f * points * (15 + 5*heroLevel)).
	giveTalent(*h, Talent::PERFECT_COPY, 3);
	const auto skilled = spd::makeRef<rogue::ShadowAlly>(5);
	checkEq(skilled->HT, 92, "ShadowAlly Perfect Copy HT bonus");
	checkEq(skilled->HP, 92, "ShadowAlly Perfect Copy HP bonus");
	checkEq(skilled->defenseSkill_, 9, "ShadowAlly defense skill");

	giveTalent(*h, Talent::PERFECT_COPY, 0);
	const auto plain = spd::makeRef<rogue::ShadowAlly>(5);
	checkEq(plain->HT, 80, "ShadowAlly has no bonus at 0 points");
	checkEq(plain->defenseSkill_, 9, "ShadowAlly defense skill is level+4");

	// Speed doubles while returning to the hero.
	plain->pos = 11;
	plain->state = plain->WANDERING;
	plain->defendingPos = -1;
	checkNear(plain->speed(), 2.0f, 1e-6f,
	          "ShadowAlly moves twice as fast returning");
	plain->defendingPos = 33;
	checkNear(plain->speed(), 1.0f, 1e-6f,
	          "ShadowAlly normal speed at a defend position");

	// The inlined DirectableAlly directing state.
	plain->directTocell(22);
	checkEq(plain->defendingPos, 22, "directTocell sets the defend position");
	check(plain->movingToDefendPos, "directTocell marks the move");
	check(plain->state == plain->WANDERING,
	      "directTocell switches to WANDERING");
	plain->followHero();
	checkEq(plain->defendingPos, -1, "followHero clears the defend position");
	check(!plain->movingToDefendPos, "followHero clears the move flag");

	plain->state = plain->WANDERING;
	plain->targetChar(h.get());
	checkEq(plain->target, h->pos, "targetChar targets the char's cell");
	check(plain->state == plain->HUNTING,
	      "targetChar switches to HUNTING");

	plain->state = plain->PASSIVE;
	plain->aggro(h.get());
	check(plain->state == plain->PASSIVE,
	      "aggro keeps a PASSIVE ally passive");
	plain->state = plain->WANDERING;
	plain->aggro(h.get());
	check(plain->state == plain->HUNTING, "aggro switches to HUNTING");
	check(plain->enemy == h.get(), "aggro stores the enemy");
}

// ---------------------------------------------------------------------------
// 9. DeathMarkTracker's mark toggling
// ---------------------------------------------------------------------------

void testDeathMarkTracker() {
	const auto h = makeHero();
	h->HP = 20;

	const auto mark = spd::makeRef<rogue::DeathMarkTracker>();
	check(mark->attachTo(*h), "DeathMarkTracker attaches");
	check(h->deathMarked, "DeathMarkTracker marks the target");
	mark->detach();
	check(!h->deathMarked, "DeathMarkTracker clears the mark");
}

}  // namespace

int main() {
	testAbilityTable();
	testHeroicEnergy();
	testExtraChargeDiscounts();
	testTargeting();
	testTargetedPos();
	testNestedIdentity();
	testNestedBundles();
	testEndureTrackerMath();
	testTransmogRat();
	testShadowAlly();
	testDeathMarkTracker();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures,
		             g_checks);
		return 1;
	}
	std::printf("test_abilities_a: all %d checks passed\n", g_checks);
	return 0;
}
