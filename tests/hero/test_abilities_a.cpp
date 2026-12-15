// Tests for the Wave 32B abilities-A batch: Ratmogrify, Endure, HeroicLeap,
// Shockwave, ElementalBlast, WarpBeacon, WildMagic, DeathMark, ShadowClone,
// SmokeBomb and their nested helpers.
//
// WHAT THIS PINS
//   1. Identity: every ability and helper reports its exact Java binary name
//      (with '$' for nested classes) from javaClassName(), and every
//      messageClass() chain is rooted at the same binary name.
//   2. The Messages text resolves for the classes that have English keys.
//   3. talents(): each ability returns Java's talent array in declaration
//      order.
//   4. chargeUse(): the base charge (50/35/25), the Heroic Energy discount,
//      and the per-ability discounts (Double Jump, Double Mark, Shadow Step,
//      Shadow Clone's free recast).
//   5. targetingPrompt(): the base empty prompt versus the overridden ones,
//      including WarpBeacon's Remote Beacon conditional and ShadowClone's
//      ally conditional.
//   6. targetedPos(): the identity overrides and Shockwave's Ballistica.
//   7. The buff helpers: types, icons, tints, fades, message chains and the
//      exact bundle keys with round-trips (EndureTracker, WarpBeaconTracker,
//      DeathMarkTracker).
//   8. EndureTracker's damage math: the int-truncated damage bonus, the
//      Shrug It Off multiplier, endEnduring's Sustained Retribution / Even
//      the Odds bookkeeping and the hit counter detaching.
//   9. TransmogRat: setup()'s stat copy and state mapping, getOriginal()'s
//      write-back, the allied timer freeze and the original/allied save keys.
//  10. ShadowAlly: the 80 HP base, the Perfect Copy HP bonus, defense skill,
//      double speed while returning, the inlined directing state and the
//      def_skill save key.
//  11. NinjaLog: HT scaling with Body Replacement, INORGANIC, ALLY, drRoll's
//      talent range and the six immunities.
//  12. DeathMarkTracker attach/detach toggling Char.deathMarked and
//      processFearTheReaper's Terror/Cripple prolong.
//
// NOT TESTED (would abort: no exceptions in the port, and this suite has no
// fatal-test companion): every path that reaches an unported dependency
// (ClassArmor stubs, wand effects, Dungeon.observe without a hook, Bestiary,
// AscensionChallenge, ...). ShadowAlly::interact() is left out because its
// two-char occupyCell swap could abort.
//
// No gtest: plain checks and a nonzero exit, like every suite here.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>

#include "HeroFixture.h"
#include "TestLevel.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Terror.h"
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/utils/Random.h"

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

using game::Dungeon;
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

void checkEq(int32_t got, int32_t want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got,
		             want);
		++g_failures;
	}
}

void checkNear(float got, float want, float tol, const char* what) {
	++g_checks;
	if (std::fabs(got - want) > tol) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got),
		             static_cast<double>(want));
		++g_failures;
	}
}

void checkStr(const char* got, const char* want, const char* what) {
	++g_checks;
	if (std::strcmp(got, want) != 0) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
		             got, want);
		++g_failures;
	}
}

// The Ref-owned hero used by the tests; Dungeon.hero points at it.
spd::Ref<testhero::TestHero> makeHero() {
	testhero::resetWorld();
	const spd::Ref<testhero::TestHero> h =
		spd::makeRef<testhero::TestHero>();
	Dungeon::hero = h;
	testhero::heroSlot() = h.get();
	Dungeon::setHeroCharProvider(&testhero::heroProvider);
	return h;
}

spd::Ref<testhero::TestLevel> makeLevel() {
	return testhero::makeOpenLevel(10, 10);
}

// Sets a talent's points directly (bypassing upgradeTalent's hooks), adding a
// tier map when the hero has none.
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

void checkTalents(abilities::ArmorAbility& a, const std::vector<Talent>& want,
                  const char* what) {
	const std::vector<Talent> got = a.talents();
	check(got.size() == want.size(), what);
	for (size_t i = 0; i < got.size() && i < want.size(); ++i) {
		check(got[i] == want[i], what);
	}
}

// ---------------------------------------------------------------------------
// 1. Identity
// ---------------------------------------------------------------------------

void testAbilityIdentity() {
	testhero::resetWorld();

	struct Case {
		spd::Ref<abilities::ArmorAbility> ability;
		const char* name;
	};
	const Case cases[] = {
		{spd::makeRef<abilities::Ratmogrify>(),
		 "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
		 "Ratmogrify"},
		{spd::makeRef<warrior::Endure>(),
		 "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
		 "warrior.Endure"},
		{spd::makeRef<warrior::HeroicLeap>(),
		 "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
		 "warrior.HeroicLeap"},
		{spd::makeRef<warrior::Shockwave>(),
		 "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
		 "warrior.Shockwave"},
		{spd::makeRef<mage::ElementalBlast>(),
		 "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
		 "mage.ElementalBlast"},
		{spd::makeRef<mage::WarpBeacon>(),
		 "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
		 "mage.WarpBeacon"},
		{spd::makeRef<mage::WildMagic>(),
		 "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
		 "mage.WildMagic"},
		{spd::makeRef<rogue::DeathMark>(),
		 "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
		 "rogue.DeathMark"},
		{spd::makeRef<rogue::ShadowClone>(),
		 "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
		 "rogue.ShadowClone"},
		{spd::makeRef<rogue::SmokeBomb>(),
		 "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
		 "rogue.SmokeBomb"},
	};

	for (const Case& c : cases) {
		checkStr(c.ability->javaClassName(), c.name, c.name);
		checkStr(c.ability->messageClass()->name, c.name, c.name);
		check(c.ability->messageClass()->superclass ==
		          c.ability->abilities::ArmorAbility::messageClass(),
		      "ability message chain links to ArmorAbility");
		check(!c.ability->name().equals(messages::Messages::NO_TEXT_FOUND),
		      "ability name resolves");
		check(!c.ability->shortDesc().equals(messages::Messages::NO_TEXT_FOUND),
		      "ability short_desc resolves");
	}

	check(!abilities::Ratmogrify::useRatroicEnergy,
	      "useRatroicEnergy defaults to false");

	// ElementalBlast::desc without a GameScene is Java's generic branch.
	const auto blast = spd::makeRef<mage::ElementalBlast>();
	const spd::String generic =
		messages::Messages::get(blast->messageClass(), "generic_desc");
	check(blast->desc().contains(generic),
	      "ElementalBlast desc uses the generic branch headless");
}

// ---------------------------------------------------------------------------
// 2. Talents
// ---------------------------------------------------------------------------

void testTalents() {
	testhero::resetWorld();
	checkTalents(*spd::makeRef<abilities::Ratmogrify>(),
	             {Talent::RATSISTANCE, Talent::RATLOMACY,
	              Talent::RATFORCEMENTS, Talent::HEROIC_ENERGY},
	             "Ratmogrify talents");
	checkTalents(*spd::makeRef<warrior::Endure>(),
	             {Talent::SUSTAINED_RETRIBUTION, Talent::SHRUG_IT_OFF,
	              Talent::EVEN_THE_ODDS, Talent::HEROIC_ENERGY},
	             "Endure talents");
	checkTalents(*spd::makeRef<warrior::HeroicLeap>(),
	             {Talent::BODY_SLAM, Talent::IMPACT_WAVE, Talent::DOUBLE_JUMP,
	              Talent::HEROIC_ENERGY},
	             "HeroicLeap talents");
	checkTalents(*spd::makeRef<warrior::Shockwave>(),
	             {Talent::EXPANDING_WAVE, Talent::STRIKING_WAVE,
	              Talent::SHOCK_FORCE, Talent::HEROIC_ENERGY},
	             "Shockwave talents");
	checkTalents(*spd::makeRef<mage::ElementalBlast>(),
	             {Talent::BLAST_RADIUS, Talent::ELEMENTAL_POWER,
	              Talent::REACTIVE_BARRIER, Talent::HEROIC_ENERGY},
	             "ElementalBlast talents");
	checkTalents(*spd::makeRef<mage::WarpBeacon>(),
	             {Talent::TELEFRAG, Talent::REMOTE_BEACON,
	              Talent::LONGRANGE_WARP, Talent::HEROIC_ENERGY},
	             "WarpBeacon talents");
	checkTalents(*spd::makeRef<mage::WildMagic>(),
	             {Talent::WILD_POWER, Talent::FIRE_EVERYTHING,
	              Talent::CONSERVED_MAGIC, Talent::HEROIC_ENERGY},
	             "WildMagic talents");
	checkTalents(*spd::makeRef<rogue::DeathMark>(),
	             {Talent::FEAR_THE_REAPER, Talent::DEATHLY_DURABILITY,
	              Talent::DOUBLE_MARK, Talent::HEROIC_ENERGY},
	             "DeathMark talents");
	checkTalents(*spd::makeRef<rogue::ShadowClone>(),
	             {Talent::SHADOW_BLADE, Talent::CLONED_ARMOR,
	              Talent::PERFECT_COPY, Talent::HEROIC_ENERGY},
	             "ShadowClone talents");
	checkTalents(*spd::makeRef<rogue::SmokeBomb>(),
	             {Talent::HASTY_RETREAT, Talent::BODY_REPLACEMENT,
	              Talent::SHADOW_STEP, Talent::HEROIC_ENERGY},
	             "SmokeBomb talents");
}

// ---------------------------------------------------------------------------
// 3. chargeUse
// ---------------------------------------------------------------------------

void testChargeUse() {
	const auto h = makeHero();

	// Base costs with no talents.
	checkNear(spd::makeRef<abilities::Ratmogrify>()->chargeUse(*h), 50.0f,
	          1e-6f, "Ratmogrify base charge 50");
	checkNear(spd::makeRef<warrior::Endure>()->chargeUse(*h), 50.0f, 1e-6f,
	          "Endure base charge 50");
	checkNear(spd::makeRef<warrior::HeroicLeap>()->chargeUse(*h), 35.0f,
	          1e-6f, "HeroicLeap base charge 35");
	checkNear(spd::makeRef<warrior::Shockwave>()->chargeUse(*h), 35.0f, 1e-6f,
	          "Shockwave base charge 35");
	checkNear(spd::makeRef<mage::ElementalBlast>()->chargeUse(*h), 35.0f,
	          1e-6f, "ElementalBlast base charge 35");
	checkNear(spd::makeRef<mage::WarpBeacon>()->chargeUse(*h), 35.0f, 1e-6f,
	          "WarpBeacon base charge 35");
	checkNear(spd::makeRef<mage::WildMagic>()->chargeUse(*h), 25.0f, 1e-6f,
	          "WildMagic base charge 25");
	checkNear(spd::makeRef<rogue::DeathMark>()->chargeUse(*h), 25.0f, 1e-6f,
	          "DeathMark base charge 25");
	checkNear(spd::makeRef<rogue::ShadowClone>()->chargeUse(*h), 35.0f,
	          1e-6f, "ShadowClone base charge 35");
	checkNear(spd::makeRef<rogue::SmokeBomb>()->chargeUse(*h), 50.0f, 1e-6f,
	          "SmokeBomb base charge 50");

	// Heroic Energy: 2 points -> x0.77 for every ability.
	giveTalent(*h, Talent::HEROIC_ENERGY, 2);
	const float he = 0.77f;
	checkNear(spd::makeRef<warrior::Endure>()->chargeUse(*h), 50.0f * he,
	          1e-5f, "Heroic Energy discounts Endure");

	// Heroic Leap: Double Jump 2 -> x0.84^2 while the tracker is attached.
	const auto leap = spd::makeRef<warrior::HeroicLeap>();
	checkNear(leap->chargeUse(*h), 35.0f * he, 1e-5f,
	          "HeroicLeap without double jump");
	giveTalent(*h, Talent::DOUBLE_JUMP, 2);
	const auto djt = spd::makeRef<warrior::DoubleJumpTracker>();
	check(djt->attachTo(*h), "double jump tracker attaches");
	const float leapExpected = static_cast<float>(
		static_cast<double>(35.0f * he) * spd::Math::pow(0.84, 2.0));
	checkNear(leap->chargeUse(*h), leapExpected, 1e-5f,
	          "HeroicLeap double jump discount");
	djt->detach();

	// Death Mark: Double Mark 3 -> x0.707^3 while the tracker is attached.
	const auto mark = spd::makeRef<rogue::DeathMark>();
	giveTalent(*h, Talent::DOUBLE_MARK, 3);
	const auto dmt = spd::makeRef<rogue::DoubleMarkTracker>();
	check(dmt->attachTo(*h), "double mark tracker attaches");
	const float markExpected = static_cast<float>(
		static_cast<double>(25.0f * he) * spd::Math::pow(0.707, 3.0));
	checkNear(mark->chargeUse(*h), markExpected, 1e-5f,
	          "DeathMark double mark discount");
	dmt->detach();

	// Smoke Bomb: Shadow Step 2 while invisible.
	const auto smoke = spd::makeRef<rogue::SmokeBomb>();
	giveTalent(*h, Talent::SHADOW_STEP, 2);
	h->invisible = 0;
	checkNear(smoke->chargeUse(*h), 50.0f * he, 1e-5f,
	          "SmokeBomb visible has no discount");
	h->invisible = 1;
	const float smokeExpected = static_cast<float>(
		static_cast<double>(50.0f * he) * spd::Math::pow(0.84, 2.0));
	checkNear(smoke->chargeUse(*h), smokeExpected, 1e-5f,
	          "SmokeBomb shadow step discount");
	h->invisible = 0;

	// Shadow Clone: free while a ShadowAlly is in the scheduler.
	const auto clone = spd::makeRef<rogue::ShadowClone>();
	checkNear(clone->chargeUse(*h), 35.0f * he, 1e-5f,
	          "ShadowClone charges with no ally");
	const auto ally = spd::makeRef<rogue::ShadowAlly>();
	Actor::add(ally);
	checkNear(clone->chargeUse(*h), 0.0f, 0.0f,
	          "ShadowClone is free with an ally");
}

// ---------------------------------------------------------------------------
// 4. targetingPrompt
// ---------------------------------------------------------------------------

void testTargeting() {
	const auto h = makeHero();

	check(spd::makeRef<warrior::Endure>()->targetingPrompt().isEmpty(),
	      "Endure uses the base empty prompt");
	check(spd::makeRef<mage::ElementalBlast>()->targetingPrompt().isEmpty(),
	      "ElementalBlast uses the base empty prompt");

	const auto promptOf = [](abilities::ArmorAbility& a) {
		return messages::Messages::get(a.messageClass(), "prompt");
	};

	check(spd::makeRef<abilities::Ratmogrify>()->targetingPrompt() ==
	          promptOf(*spd::makeRef<abilities::Ratmogrify>()),
	      "Ratmogrify prompt");
	check(spd::makeRef<warrior::HeroicLeap>()->targetingPrompt() ==
	          promptOf(*spd::makeRef<warrior::HeroicLeap>()),
	      "HeroicLeap prompt");
	check(spd::makeRef<warrior::Shockwave>()->targetingPrompt() ==
	          promptOf(*spd::makeRef<warrior::Shockwave>()),
	      "Shockwave prompt");
	check(spd::makeRef<mage::WildMagic>()->targetingPrompt() ==
	          promptOf(*spd::makeRef<mage::WildMagic>()),
	      "WildMagic prompt");
	check(spd::makeRef<rogue::DeathMark>()->targetingPrompt() ==
	          promptOf(*spd::makeRef<rogue::DeathMark>()),
	      "DeathMark prompt");
	check(spd::makeRef<rogue::SmokeBomb>()->targetingPrompt() ==
	          promptOf(*spd::makeRef<rogue::SmokeBomb>()),
	      "SmokeBomb prompt");

	// WarpBeacon: Remote Beacon only when no tracker is attached.
	const auto beacon = spd::makeRef<mage::WarpBeacon>();
	check(beacon->targetingPrompt().isEmpty(),
	      "WarpBeacon base prompt without talent");
	giveTalent(*h, Talent::REMOTE_BEACON, 1);
	check(beacon->targetingPrompt() == promptOf(*beacon),
	      "WarpBeacon prompts with Remote Beacon");
	const auto tracker = spd::makeRef<mage::WarpBeaconTracker>();
	check(tracker->attachTo(*h), "warp beacon tracker attaches");
	check(beacon->targetingPrompt().isEmpty(),
	      "WarpBeacon base prompt with a beacon placed");
	tracker->detach();

	// ShadowClone: prompt only while the ally exists.
	const auto clone = spd::makeRef<rogue::ShadowClone>();
	check(clone->targetingPrompt().isEmpty(),
	      "ShadowClone base prompt without ally");
	const auto ally = spd::makeRef<rogue::ShadowAlly>();
	Actor::add(ally);
	check(clone->targetingPrompt() == promptOf(*clone),
	      "ShadowClone prompts with an ally");

	// useTargeting: the two Java overrides are C++ shadows of the
	// non-virtual base.
	check(!spd::makeRef<rogue::ShadowClone>()->useTargeting(),
	      "ShadowClone useTargeting false");
	check(!spd::makeRef<rogue::SmokeBomb>()->useTargeting(),
	      "SmokeBomb useTargeting false");
}

// ---------------------------------------------------------------------------
// 5. targetedPos
// ---------------------------------------------------------------------------

void testTargetedPos() {
	const auto h = makeHero();
	makeLevel();
	h->pos = 55;

	checkEq(spd::makeRef<abilities::Ratmogrify>()->targetedPos(*h, 42), 42,
	        "Ratmogrify targetedPos is the target");
	checkEq(spd::makeRef<mage::WarpBeacon>()->targetedPos(*h, 42), 42,
	        "WarpBeacon targetedPos is the target");
	checkEq(spd::makeRef<rogue::DeathMark>()->targetedPos(*h, 42), 42,
	        "DeathMark targetedPos is the target");

	// Shockwave: Ballistica STOP_SOLID|STOP_TARGET on a 10x10 level. Note that
	// Level::buildFlagMaps makes the last row/column solid (Java does the same),
	// so the ray from 55 towards 99 collides with the cell before the border:
	// Java returns 88 here, not the (solid) target 99.
	checkEq(spd::makeRef<warrior::Shockwave>()->targetedPos(*h, 99), 88,
	        "Shockwave targetedPos is the Ballistica collision");
}

// ---------------------------------------------------------------------------
// 6. Buff helpers
// ---------------------------------------------------------------------------

void testBuffHelpers() {
	testhero::resetWorld();

	struct Fieldless {
		spd::Ref<buffs::Buff> buff;
		const char* name;
	};
	const Fieldless fieldless[] = {
		{spd::makeRef<warrior::DoubleJumpTracker>(),
		 "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
		 "warrior.HeroicLeap$DoubleJumpTracker"},
		{spd::makeRef<mage::WildMagicTracker>(),
		 "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
		 "mage.WildMagic$WildMagicTracker"},
		{spd::makeRef<rogue::DoubleMarkTracker>(),
		 "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
		 "rogue.DeathMark$DoubleMarkTracker"},
	};
	for (const Fieldless& f : fieldless) {
		checkStr(f.buff->javaClassName(), f.name, f.name);
		check(f.buff->isInstanceOf(f.name), "helper isInstanceOf itself");
		check(f.buff->isInstanceOf(
		          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
		          "FlavourBuff"),
		      "helper isInstanceOf FlavourBuff");
		check(f.buff->isInstanceOf(
		          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
		          "Buff"),
		      "helper isInstanceOf Buff");
		check(!f.buff->isInstanceOf(
		          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
		          "Slow"),
		      "helper is not a Slow");
		checkEq(f.buff->icon(), ui::BuffIndicator::NONE,
		        "fieldless helper uses Buff's NONE icon");
		checkStr(f.buff->messageClass()->name, f.name,
		         "helper message chain");
	}

	// EndureTracker: POSITIVE, NONE while enduring, ARMOR afterwards.
	const auto endure = spd::makeRef<warrior::EndureTracker>();
	check(endure->type == Buff::buffType::POSITIVE,
	      "EndureTracker is POSITIVE");
	check(endure->enduring, "EndureTracker starts enduring");
	checkEq(endure->icon(), ui::BuffIndicator::NONE,
	        "EndureTracker hides its icon while enduring");
	endure->enduring = false;
	checkEq(endure->icon(), ui::BuffIndicator::ARMOR,
	        "EndureTracker shows ARMOR after enduring");
	endure->damageBonus = 7;
	endure->hitsLeft = 3;
	check(!endure->desc().equals(messages::Messages::NO_TEXT_FOUND),
	      "EndureTracker desc resolves");
	const float fade = endure->iconFadePercent();
	check(fade >= 0.0f && fade <= 1.0f, "EndureTracker fade is a fraction");

	const auto endureImage = spd::makeRef<noosa::Image>();
	endure->tintIcon(*endureImage);
	checkNear(endureImage->rm, 1.0f, 0.0f, "EndureTracker red tint r");
	checkNear(endureImage->gm, 0.0f, 0.0f, "EndureTracker red tint g");
	checkNear(endureImage->bm, 0.0f, 0.0f, "EndureTracker red tint b");

	// DeathMarkTracker: NEGATIVE, announced, INVERT_MARK, red tint.
	const auto death = spd::makeRef<rogue::DeathMarkTracker>();
	check(death->type == Buff::buffType::NEGATIVE,
	      "DeathMarkTracker is NEGATIVE");
	check(death->announced, "DeathMarkTracker is announced");
	checkEq(death->icon(), ui::BuffIndicator::INVERT_MARK,
	        "DeathMarkTracker uses INVERT_MARK");
	const auto deathImage = spd::makeRef<noosa::Image>();
	death->tintIcon(*deathImage);
	checkNear(deathImage->rm, 1.0f, 0.0f, "DeathMarkTracker tint r");
	checkNear(deathImage->gm, 0.2f, 0.0f, "DeathMarkTracker tint g");
	checkNear(deathImage->bm, 0.2f, 0.0f, "DeathMarkTracker tint b");
	checkNear(rogue::DeathMarkTracker::DURATION, 5.0f, 0.0f,
	          "DeathMarkTracker DURATION 5");

	// WarpBeaconTracker: revivePersists.
	const auto warp = spd::makeRef<mage::WarpBeaconTracker>();
	check(warp->revivePersists, "WarpBeaconTracker revivePersists");

	// Bundle round trips.
	{
		const auto b = spd::makeRef<warrior::EndureTracker>();
		b->enduring = false;
		b->damageBonus = 7;
		b->hitsLeft = 2;
		spd::Bundle saved;
		b->storeInBundle(saved);
		check(!saved.getBoolean("enduring"), "EndureTracker saves enduring");
		checkEq(saved.getInt("damage_bonus"), 7,
		        "EndureTracker saves damage_bonus");
		checkEq(saved.getInt("hits_left"), 2, "EndureTracker saves hits_left");
		const auto b2 = spd::makeRef<warrior::EndureTracker>();
		b2->restoreFromBundle(saved);
		check(!b2->enduring && b2->damageBonus == 7 && b2->hitsLeft == 2,
		      "EndureTracker restores its fields");
	}
	{
		const auto b = spd::makeRef<mage::WarpBeaconTracker>();
		b->pos = 3;
		b->depth = 4;
		b->branch = 1;
		spd::Bundle saved;
		b->storeInBundle(saved);
		const auto b2 = spd::makeRef<mage::WarpBeaconTracker>();
		b2->restoreFromBundle(saved);
		check(b2->pos == 3 && b2->depth == 4 && b2->branch == 1,
		      "WarpBeaconTracker round-trips pos/depth/branch");
		// fx(false) with no emitter is a no-op; fx(true) on another depth is
		// the emitter-off branch too.
		Dungeon::depth = 1;
		b2->depth = 2;
		b2->fx(false);
		b2->fx(true);
		check(b2->e == nullptr, "WarpBeaconTracker has no emitter headless");
	}
	{
		const auto b = spd::makeRef<rogue::DeathMarkTracker>();
		b->setInitialHP(30);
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
}

// ---------------------------------------------------------------------------
// 7. EndureTracker damage math
// ---------------------------------------------------------------------------

void testEndureTrackerMath() {
	const auto h = makeHero();
	makeLevel();
	h->pos = 15;

	const auto tracker = spd::makeRef<warrior::EndureTracker>();
	check(tracker->attachTo(*h), "EndureTracker attaches");

	// damageBonus += damage/2 truncates to int; half damage is returned.
	const float taken = tracker->adjustDamageTaken(9.0f);
	checkEq(tracker->damageBonus, 4, "EndureTracker stores half damage");
	checkNear(taken, 4.5f, 0.0f, "EndureTracker takes half damage");

	// Shrug It Off: damageMulti *= pow(0.8f, points) in double, narrowed.
	giveTalent(*h, Talent::SHRUG_IT_OFF, 2);
	const float shrugged = tracker->adjustDamageTaken(10.0f);
	const float expectedMulti = static_cast<float>(
		static_cast<double>(0.5f) *
		spd::Math::pow(static_cast<double>(0.8f), 2.0));
	checkNear(shrugged, 10.0f * expectedMulti, 1e-6f,
	          "EndureTracker Shrug It Off multiplier");
	checkEq(tracker->damageBonus, 9, "EndureTracker accumulates bonus");

	// endEnduring: Even the Odds counts nearby enemies (one rat adjacent).
	giveTalent(*h, Talent::EVEN_THE_ODDS, 2);
	const auto rat = spd::makeRef<mobs::Rat>();
	rat->alignment = Char::Alignment::ENEMY;
	rat->pos = h->pos + 1;
	Actor::add(rat);

	tracker->damageBonus = 100;
	tracker->endEnduring();
	check(!tracker->enduring, "endEnduring flips enduring");
	checkEq(tracker->hitsLeft, 1, "endEnduring sets the hit count");
	checkEq(tracker->damageBonus, 110,
	        "endEnduring applies Even the Odds");

	// damageFactor consumes one hit, then detaches at zero.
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
	checkEq(second->damageBonus, 3, "endEnduring no-op after the first call");
}

// ---------------------------------------------------------------------------
// 8. TransmogRat
// ---------------------------------------------------------------------------

void testTransmogRat() {
	makeLevel();

	const auto original = spd::makeRef<mobs::Rat>();
	original->HP = 7;
	original->HT = 8;
	original->defenseSkill_ = 2;
	original->EXP = 3;
	original->maxLvl = 5;
	original->state = original->HUNTING;
	original->pos = 11;

	const auto rat = spd::makeRef<abilities::TransmogRat>();
	rat->setup(original);
	checkEq(rat->HP, 7, "TransmogRat copies HP");
	checkEq(rat->HT, 8, "TransmogRat copies HT");
	checkEq(rat->defenseSkill_, 2, "TransmogRat copies defense skill");
	checkEq(rat->EXP, 3, "TransmogRat copies EXP");
	checkEq(rat->maxLvl, 5, "TransmogRat copies maxLvl");
	check(rat->state == rat->HUNTING, "TransmogRat maps HUNTING");

	// getOriginal writes the current HP/pos back.
	rat->pos = 12;
	rat->HP = 5;
	const spd::Ref<mobs::Mob> back = rat->getOriginal();
	check(back.get() == original.get(), "getOriginal returns the original");
	checkEq(original->HP, 5, "getOriginal writes HP back");
	checkEq(original->pos, 12, "getOriginal writes pos back");

	// The 6-turn timer: frozen while allied, counting down otherwise.
	rat->allied = false;
	rat->timeLeft = 6.0f;
	rat->spend(2.0f);
	checkNear(rat->timeLeft, 4.0f, 1e-6f, "TransmogRat spends its timer");
	rat->allied = true;
	rat->timeLeft = 6.0f;
	rat->spend(2.0f);
	checkNear(rat->timeLeft, 6.0f, 0.0f,
	          "an allied TransmogRat freezes its timer");

	// Save: original + allied, and the restored fields.
	rat->alignment = Char::Alignment::NEUTRAL;
	rat->allied = true;
	spd::Bundle saved;
	rat->storeInBundle(saved);
	check(saved.contains("original"), "TransmogRat saves original");
	check(saved.getBoolean("allied"), "TransmogRat saves allied");

	const auto restored = spd::makeRef<abilities::TransmogRat>();
	restored->restoreFromBundle(saved);
	check(restored->original != nullptr,
	      "TransmogRat restores the original");
	check(restored->allied, "TransmogRat restores allied");
	check(restored->alignment == Char::Alignment::ALLY,
	      "an allied TransmogRat restores as ALLY");
	checkEq(restored->defenseSkill_, original->defenseSkill_,
	        "TransmogRat restores defense skill from the original");
	// The port's Bundle deep-copies a Bundlable (Java's in-memory Bundle keeps
	// the object reference), and Mob does not save EXP -- so the restored
	// original is a fresh Rat with the class default. Compare against that
	// object, which is exactly what Java's `EXP = original.EXP` reads after a
	// real save/load.
	checkEq(restored->EXP, restored->original->EXP,
	        "TransmogRat restores EXP from the original");

	// makeAlly() is not tested: it calls AllyBuff.affectAndLoot, which is a
	// loud refusal in this build.
}

// ---------------------------------------------------------------------------
// 9. ShadowAlly
// ---------------------------------------------------------------------------

void testShadowAlly() {
	const auto h = makeHero();
	makeLevel();
	h->pos = 55;

	const auto ally = spd::makeRef<rogue::ShadowAlly>();
	checkEq(ally->HT, 80, "ShadowAlly base HT");
	checkEq(ally->HP, 80, "ShadowAlly base HP");
	check(ally->alignment == Char::Alignment::ALLY,
	      "ShadowAlly is an ALLY");
	check(ally->intelligentAlly, "ShadowAlly is intelligent");
	checkEq(ally->actPriority(), Actor::MOB_PRIO + 1,
	        "ShadowAlly acts before other mobs");
	check(ally->properties().contains(Char::Property::INORGANIC),
	      "ShadowAlly is INORGANIC");

	// Perfect Copy: hpBonus = round(0.1f * points * (15 + 5*heroLevel)).
	giveTalent(*h, Talent::PERFECT_COPY, 3);
	const auto skilled = spd::makeRef<rogue::ShadowAlly>(5);
	checkEq(skilled->HT, 92, "ShadowAlly Perfect Copy HT bonus");
	checkEq(skilled->HP, 92, "ShadowAlly Perfect Copy HP bonus");
	checkEq(skilled->defenseSkill_, 9, "ShadowAlly defense skill");

	// Speed doubles while returning to the hero.
	ally->pos = 11;
	ally->state = ally->WANDERING;
	ally->defendingPos = -1;
	checkNear(ally->speed(), 2.0f, 1e-6f,
	          "ShadowAlly moves twice as fast returning");
	ally->defendingPos = 33;
	checkNear(ally->speed(), 1.0f, 1e-6f,
	          "ShadowAlly normal speed at a defend position");

	// The inlined DirectableAlly directing state.
	ally->directTocell(22);
	checkEq(ally->defendingPos, 22, "directTocell sets the defend position");
	check(ally->movingToDefendPos, "directTocell marks the move");
	check(ally->state == ally->WANDERING,
	      "directTocell switches to WANDERING");
	ally->followHero();
	checkEq(ally->defendingPos, -1, "followHero clears the defend position");
	check(!ally->movingToDefendPos, "followHero clears the move flag");

	ally->state = ally->WANDERING;
	ally->targetChar(h.get());
	checkEq(ally->target, h->pos, "targetChar targets the char's cell");
	check(ally->state == ally->HUNTING, "targetChar switches to HUNTING");

	ally->state = ally->PASSIVE;
	ally->aggro(h.get());
	check(ally->state == ally->PASSIVE,
	      "aggro keeps a PASSIVE ally passive");
	ally->state = ally->WANDERING;
	ally->aggro(h.get());
	check(ally->state == ally->HUNTING, "aggro switches to HUNTING");
	check(ally->enemy == h.get(), "aggro stores the enemy");

	// def_skill round-trip.
	ally->defenseSkill_ = 7;
	ally->enemy = nullptr;
	spd::Bundle saved;
	ally->storeInBundle(saved);
	checkEq(saved.getInt("def_skill"), 7, "ShadowAlly saves def_skill");
	const auto restored = spd::makeRef<rogue::ShadowAlly>();
	restored->restoreFromBundle(saved);
	checkEq(restored->defenseSkill_, 7, "ShadowAlly restores def_skill");

	// canInteract()/interact() are not tested: the first refuses (Char's
	// method is unported), the second's two-char occupyCell swap could abort.
}

// ---------------------------------------------------------------------------
// 10. NinjaLog
// ---------------------------------------------------------------------------

class TestNinjaLog : public rogue::NinjaLog {
public:
	bool immuneTo(const char* javaName) const {
		for (const spd::String& s : immunities) {
			if (s.equals(javaName)) return true;
		}
		return false;
	}
};

void testNinjaLog() {
	testhero::resetWorld();
	{
		const auto log = spd::makeRef<TestNinjaLog>();
		checkEq(log->HT, 20, "NinjaLog base HT");
		checkEq(log->HP, 20, "NinjaLog base HP");
		check(log->alignment == Char::Alignment::ALLY,
		      "NinjaLog is an ALLY");
		check(log->properties().contains(Char::Property::INORGANIC),
		      "NinjaLog is INORGANIC");
	}

	const auto h = makeHero();
	giveTalent(*h, Talent::BODY_REPLACEMENT, 2);
	const auto log = spd::makeRef<TestNinjaLog>();
	checkEq(log->HT, 40, "NinjaLog HT scales with Body Replacement");
	checkEq(log->HP, 40, "NinjaLog HP scales with Body Replacement");
	const int32_t dr = log->drRoll();
	check(dr >= 2 && dr <= 6, "NinjaLog drRoll is in the talent range");

	check(log->immuneTo(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Dread"),
	      "NinjaLog immune to Dread");
	check(log->immuneTo(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror"),
	      "NinjaLog immune to Terror");
	check(log->immuneTo(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Amok"),
	      "NinjaLog immune to Amok");
	check(log->immuneTo(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Charm"),
	      "NinjaLog immune to Charm");
	check(log->immuneTo(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Sleep"),
	      "NinjaLog immune to Sleep");
	check(log->immuneTo(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	          "AllyBuff"),
	      "NinjaLog immune to AllyBuff");
}

// ---------------------------------------------------------------------------
// 11. DeathMarkTracker
// ---------------------------------------------------------------------------

void testDeathMarkTracker() {
	const auto h = makeHero();
	makeLevel();
	h->pos = 15;

	const char* const kDeathMarkTracker =
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
		"rogue.DeathMark$DeathMarkTracker";

	const auto mark = spd::makeRef<rogue::DeathMarkTracker>();
	check(mark->attachTo(*h), "DeathMarkTracker attaches");
	check(h->deathMarked, "DeathMarkTracker marks the target");
	mark->detach();
	check(!h->deathMarked, "DeathMarkTracker clears the mark");

	// processFearTheReaper does nothing while the target is alive...
	const auto rat = spd::makeRef<mobs::Rat>();
	rogue::DeathMark::processFearTheReaper(*rat);
	check(rat->buff(kDeathMarkTracker) == nullptr,
	      "no Fear the Reaper without a mark");

	// ...or when no mark is attached.
	rat->HP = 0;
	rogue::DeathMark::processFearTheReaper(*rat);
	check(rat->buff(kDeathMarkTracker) == nullptr,
	      "no Fear the Reaper without the tracker");

	// With a mark, 0 HP and 2 points: Terror + Cripple are prolonged.
	giveTalent(*h, Talent::FEAR_THE_REAPER, 2);
	const auto mark2 = spd::makeRef<rogue::DeathMarkTracker>();
	check(mark2->attachTo(*h), "second DeathMarkTracker attaches");
	h->HP = 0;
	rogue::DeathMark::processFearTheReaper(*h);
	check(h->buff(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror") !=
	          nullptr,
	      "Fear the Reaper applies Terror");
	check(h->buff(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	          "Cripple") != nullptr,
	      "Fear the Reaper applies Cripple");

	// Clean up while the hero is alive again (detach would kill at 0 HP).
	h->HP = 20;
	h->buff(
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror")
		->detach();
	h->buff(
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple")
		->detach();
	mark2->detach();
	check(!h->deathMarked, "the mark is cleared at the end");

	// The Barrier shield tail on death is not tested: it needs a dying char
	// and would call the unported sprite status line.
}

}  // namespace

int main() {
	testAbilityIdentity();
	testTalents();
	testChargeUse();
	testTargeting();
	testTargetedPos();
	testBuffHelpers();
	testEndureTrackerMath();
	testTransmogRat();
	testShadowAlly();
	testNinjaLog();
	testDeathMarkTracker();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d failure(s) in %d check(s)\n", g_failures,
		             g_checks);
		return 1;
	}
	std::printf("OK %d checks\n", g_checks);
	return 0;
}
