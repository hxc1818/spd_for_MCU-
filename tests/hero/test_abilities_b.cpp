// SPD-MCU -- tests for the Wave 32B armor-ability ports and their nested
// helper classes.
//
// WHAT THIS PINS
//  * each ability's exact JVM name, MessageClass chain and Messages text;
//  * each ability's talents() list, in Java declaration order;
//  * chargeUse(): the base charge, Challenge's Elimination Match multiplier,
//    SpiritHawk's and Power of Many's zero-cost "ally already exists" branch;
//  * the nested helpers' javaClassName()/isInstanceOf()/messageClass(),
//    fields, bundle keys and pure math (Nature's Power extensions and fade,
//    Duel Participant's countdown/damage bookkeeping, Ascend Buff's shield
//    and duration, Power Buff's duration, the counter/tracker defaults).
//
// The generated registry still holds unportedClass() stubs for these names,
// and duplicate registration is FIRST-WINS with unspecified static-init
// order, so nothing here asserts registry-factory behaviour; the JVM names
// are checked directly on the objects instead.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.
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
#include "compat/java_map.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/PrismaticGuard.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/huntress/NaturesPower.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/huntress/SpectralBlades.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/huntress/SpiritHawk.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/cleric/AscendedForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/cleric/PowerOfMany.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/cleric/Trinity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/duelist/Challenge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/duelist/ElementalStrike.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/duelist/Feint.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/PrismaticImage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace hero = actors::hero;
namespace abilities = hero::abilities;
namespace huntress = abilities::huntress;
namespace cleric = abilities::cleric;
namespace duelist = abilities::duelist;
namespace buffs = actors::buffs;
namespace mobs = actors::mobs;
namespace messages = game::messages;

using hero::Hero;
using hero::Talent;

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

void checkStr(const spd::String& got, const char* want, const char* what) {
	++g_checks;
	if (!(got == spd::String(want))) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
		             got.c_str(), want);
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

// The Ref-owned hero used by the ability tests; Dungeon.hero points at it.
spd::Ref<testhero::TestHero> makeHero() {
	testhero::resetWorld();
	const spd::Ref<testhero::TestHero> h =
		spd::makeRef<testhero::TestHero>();
	game::Dungeon::hero = h;
	testhero::heroSlot() = h.get();
	game::Dungeon::setHeroCharProvider(&testhero::heroProvider);
	return h;
}

// Adds one talent point entry directly (upgradeTalent would run the
// onTalentUpgraded hook chain; tests only need pointsInTalent).
void giveTalent(Hero& h, Talent t, int32_t points) {
	if (h.talents.isEmpty()) {
		h.talents.add(spd::LinkedHashMap<Talent, int32_t>());
	}
	h.talents.get(0).put(t, points);
}

// A bundle-less buff whose JVM name the test chooses: the name seam lets it
// stand in for an unported buff in Char's exact-class queries.
class TestNamedBuff : public buffs::Buff {
public:
	explicit TestNamedBuff(const char* name) : name_(name) {}
	const char* javaClassName() const override { return name_; }

private:
	const char* name_;
};

void noopObserve() {}

// The exact names the generated registry uses.
const char* const kFlavourBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FlavourBuff";
const char* const kBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff";
const char* const kPrismaticGuardName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.PrismaticGuard";

// ---------------------------------------------------------------------------
// NaturesPower + naturesPowerTracker
// ---------------------------------------------------------------------------

void testNaturesPower() {
	const spd::Ref<Hero> h = makeHero();
	const spd::Ref<huntress::NaturesPower> ab =
		spd::makeRef<huntress::NaturesPower>();

	checkStr(ab->javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	         "huntress.NaturesPower",
	         "NaturesPower javaClassName");
	checkStr(ab->messageClass()->name, ab->javaClassName(),
	         "NaturesPower messageClass is its own name");
	checkStr(messages::Messages::get(ab->messageClass(), "name"),
	         "nature's power", "NaturesPower name message");
	check(!(messages::Messages::get(ab->messageClass(), "short_desc") ==
	        spd::String(messages::Messages::NO_TEXT_FOUND)),
	      "NaturesPower short_desc exists");
	check(!(messages::Messages::get(ab->messageClass(), "desc") ==
	        spd::String(messages::Messages::NO_TEXT_FOUND)),
	      "NaturesPower desc exists");

	const std::vector<Talent> t = ab->talents();
	checkEq(static_cast<long long>(t.size()), 4, "NaturesPower talent count");
	check(t[0] == Talent::GROWING_POWER, "NaturesPower talent 0");
	check(t[1] == Talent::NATURES_WRATH, "NaturesPower talent 1");
	check(t[2] == Talent::WILD_MOMENTUM, "NaturesPower talent 2");
	check(t[3] == Talent::HEROIC_ENERGY, "NaturesPower talent 3");

	checkBits(ab->chargeUse(*h), 35.0f, "NaturesPower base charge");
	check(ab->desc().contains(spd::String("Charge cost: _35_")),
	      "NaturesPower desc carries the base charge");
}

void testNaturesPowerTracker() {
	const spd::Ref<Hero> h = makeHero();
	const spd::Ref<huntress::naturesPowerTracker> b =
		spd::makeRef<huntress::naturesPowerTracker>();

	checkStr(b->javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	         "huntress.NaturesPower$naturesPowerTracker",
	         "naturesPowerTracker javaClassName");
	check(b->isInstanceOf(b->javaClassName()),
	      "naturesPowerTracker isInstanceOf itself");
	check(b->isInstanceOf(kFlavourBuff),
	      "naturesPowerTracker isInstanceOf FlavourBuff");
	check(b->isInstanceOf(kBuff), "naturesPowerTracker isInstanceOf Buff");
	check(!b->isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Haste"),
	      "naturesPowerTracker is not Haste");
	check(b->type == buffs::Buff::buffType::POSITIVE,
	      "naturesPowerTracker is POSITIVE");
	checkEq(b->extensionsLeft, 2, "naturesPowerTracker starts with 2");

	check(b->attachTo(*h), "naturesPowerTracker attaches");
	// visualcooldown() = cooldown() + 1 = 1 right after attach.
	checkBits(b->iconFadePercent(), (huntress::naturesPowerTracker::DURATION -
	                                 1.0f) /
	                                    huntress::naturesPowerTracker::DURATION,
	          "naturesPowerTracker initial fade");

	b->extend(3);
	checkEq(b->extensionsLeft, 1, "extend(3) uses one extension");
	checkBits(b->cooldown(), 3.0f, "extend(3) spends 3 turns");

	b->extend(0);
	checkEq(b->extensionsLeft, 1, "extend(0) is a no-op");
	checkBits(b->cooldown(), 3.0f, "extend(0) spends nothing");

	b->extend(2);
	checkEq(b->extensionsLeft, 0, "extend(2) uses the last extension");
	checkBits(b->cooldown(), 5.0f, "extend(2) spends 2 turns");

	b->extend(9);
	checkEq(b->extensionsLeft, 0, "no extensions left");
	checkBits(b->cooldown(), 5.0f, "exhausted extend spends nothing");
	checkBits(b->iconFadePercent(),
	          (huntress::naturesPowerTracker::DURATION - 6.0f) /
	              huntress::naturesPowerTracker::DURATION,
	          "naturesPowerTracker fade after extensions");
}

// ---------------------------------------------------------------------------
// SpectralBlades
// ---------------------------------------------------------------------------

void testSpectralBlades() {
	const spd::Ref<Hero> h = makeHero();
	const spd::Ref<huntress::SpectralBlades> ab =
		spd::makeRef<huntress::SpectralBlades>();

	checkStr(ab->javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	         "huntress.SpectralBlades",
	         "SpectralBlades javaClassName");
	checkStr(messages::Messages::get(ab->messageClass(), "name"),
	         "spectral blades", "SpectralBlades name message");
	// The class has no own prompt: Java falls back to ArmorAbility's.
	checkStr(ab->targetingPrompt(), "Choose a location to target",
	         "SpectralBlades targeting prompt (ArmorAbility fallback)");
	check(ab->useTargeting(), "SpectralBlades uses targeting");

	const std::vector<Talent> t = ab->talents();
	checkEq(static_cast<long long>(t.size()), 4,
	        "SpectralBlades talent count");
	check(t[0] == Talent::FAN_OF_BLADES, "SpectralBlades talent 0");
	check(t[1] == Talent::PROJECTING_BLADES, "SpectralBlades talent 1");
	check(t[2] == Talent::SPIRIT_BLADES, "SpectralBlades talent 2");
	check(t[3] == Talent::HEROIC_ENERGY, "SpectralBlades talent 3");

	checkBits(ab->chargeUse(*h), 25.0f, "SpectralBlades base charge");
}

// ---------------------------------------------------------------------------
// SpiritHawk + HawkAlly
// ---------------------------------------------------------------------------

void testSpiritHawk() {
	const spd::Ref<Hero> h = makeHero();
	const spd::Ref<huntress::SpiritHawk> ab =
		spd::makeRef<huntress::SpiritHawk>();

	checkStr(ab->javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	         "huntress.SpiritHawk",
	         "SpiritHawk javaClassName");
	check(!ab->useTargeting(), "SpiritHawk never uses targeting");
	checkBits(ab->chargeUse(*h), 35.0f, "SpiritHawk base charge");
	check(ab->targetingPrompt().isEmpty(),
	      "SpiritHawk prompt is empty with no hawk (Java null)");

	const std::vector<Talent> t = ab->talents();
	checkEq(static_cast<long long>(t.size()), 4, "SpiritHawk talent count");
	check(t[0] == Talent::EAGLE_EYE, "SpiritHawk talent 0");
	check(t[1] == Talent::GO_FOR_THE_EYES, "SpiritHawk talent 1");
	check(t[2] == Talent::SWIFT_SPIRIT, "SpiritHawk talent 2");
	check(t[3] == Talent::HEROIC_ENERGY, "SpiritHawk talent 3");

	const spd::Ref<huntress::HawkAlly> hawk =
		spd::makeRef<huntress::HawkAlly>();
	checkStr(hawk->javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	         "huntress.SpiritHawk$HawkAlly",
	         "HawkAlly javaClassName");
	checkEq(hawk->HP, 10, "HawkAlly HP");
	checkEq(hawk->HT, 10, "HawkAlly HT");
	checkEq(hawk->defenseSkill_, 60, "HawkAlly defenseSkill");
	check(hawk->flying, "HawkAlly flies");
	checkEq(hawk->viewDistance, 6, "HawkAlly viewDistance without talents");
	checkBits(hawk->baseSpeed, 2.0f, "HawkAlly baseSpeed without talents");
	check(hawk->alignment == actors::Char::Alignment::ALLY,
	      "HawkAlly is an ALLY");
	check(hawk->intelligentAlly, "HawkAlly is an intelligent ally");
	checkEq(hawk->actPriority(), actors::Actor::MOB_PRIO + 1,
	        "HawkAlly act priority");
	check(hawk->state == hawk->WANDERING, "HawkAlly starts wandering");
	checkEq(hawk->attackSkill(nullptr), 60, "HawkAlly attackSkill");

	// With the hawk scheduled, the ability becomes free and prompts.
	actors::Actor::add(hawk);
	checkBits(ab->chargeUse(*h), 0.0f, "SpiritHawk charge with a hawk");
	check(!ab->targetingPrompt().isEmpty(),
	      "SpiritHawk prompt with a hawk");

	// The save keys: inject values, restore into a fresh hawk, re-store.
	spd::Bundle src;
	hawk->storeInBundle(src);
	src.putInt("dodges_used", 3);
	src.putFloat("time_remaining", 42.5f);
	src.putInt("defend_pos", 7);
	src.putBool("moving_to_defend", true);

	const spd::Ref<huntress::HawkAlly> copy =
		spd::makeRef<huntress::HawkAlly>();
	copy->restoreFromBundle(src);
	spd::Bundle out;
	copy->storeInBundle(out);
	checkEq(out.getInt("dodges_used"), 3, "HawkAlly dodges_used round-trip");
	checkBits(out.getFloat("time_remaining"), 42.5f,
	          "HawkAlly time_remaining round-trip");
	checkEq(out.getInt("defend_pos"), 7, "HawkAlly defend_pos round-trip");
	check(out.getBoolean("moving_to_defend"),
	      "HawkAlly moving_to_defend round-trip");
}

void testHawkAllyDodges() {
	const spd::Ref<Hero> h = makeHero();
	giveTalent(*h, Talent::SWIFT_SPIRIT, 2);
	const spd::Ref<huntress::HawkAlly> hawk =
		spd::makeRef<huntress::HawkAlly>();

	// 2 talent points = 4 guaranteed dodges; the first two are checked here
	// (a third call would fall through to Mob::defenseSkill, which needs a
	// real attacker).
	checkEq(hawk->defenseSkill(nullptr), actors::Char::INFINITE_EVASION,
	        "HawkAlly dodge 1");
	checkEq(hawk->defenseSkill(nullptr), actors::Char::INFINITE_EVASION,
	        "HawkAlly dodge 2");
}

void testHawkDescription() {
	const spd::Ref<Hero> h = makeHero();
	giveTalent(*h, Talent::SWIFT_SPIRIT, 1);
	const spd::Ref<huntress::HawkAlly> hawk =
		spd::makeRef<huntress::HawkAlly>();

	// Unscheduled: only the base description.
	const spd::String alone = hawk->description();
	check(alone.contains(spd::String("magical hawk")),
	      "HawkAlly desc text");

	actors::Actor::add(hawk);
	const spd::String scheduled = hawk->description();
	check(scheduled.contains(spd::String("Turns remaining: 100")),
	      "HawkAlly desc_remaining");
	check(scheduled.contains(
	          spd::String("Guaranteed dodges remaining: 2")),
	      "HawkAlly desc_dodges");
}

void testHawkDirect() {
	const spd::Ref<Hero> h = makeHero();
	const spd::Ref<testhero::TestLevel> level =
		testhero::makeOpenLevel(9, 9);
	h->pos = 40;
	level->heroFOV.assign(static_cast<size_t>(level->length()), 0);
	level->heroFOV[41] = 1;
	level->heroFOV[42] = 1;
	actors::Actor::add(h);

	const spd::Ref<huntress::HawkAlly> hawk =
		spd::makeRef<huntress::HawkAlly>();
	hawk->pos = 39;
	actors::Actor::add(hawk);

	// Empty cell: defend that position (DirectableAlly.directTocell).
	hawk->directTocell(41);
	{
		spd::Bundle b;
		hawk->storeInBundle(b);
		checkEq(b.getInt("defend_pos"), 41, "hawk defends an empty cell");
	}

	// The hero stands there: follow the hero, clearing the defend position.
	h->pos = 41;
	hawk->directTocell(41);
	{
		spd::Bundle b;
		hawk->storeInBundle(b);
		checkEq(b.getInt("defend_pos"), -1, "hawk follows the hero");
	}

	// An enemy stands there: target it.
	const spd::Ref<huntress::HawkAlly> enemy =
		spd::makeRef<huntress::HawkAlly>();
	enemy->pos = 42;
	enemy->alignment = actors::Char::Alignment::ENEMY;
	actors::Actor::add(enemy);
	hawk->directTocell(42);
	{
		spd::Bundle b;
		hawk->storeInBundle(b);
		checkEq(b.getInt("defend_pos"), -1, "hawk targets an enemy");
	}
	checkEq(hawk->target, 42, "hawk target cell");
}

// ---------------------------------------------------------------------------
// AscendedForm + AscendBuff
// ---------------------------------------------------------------------------

void testAscendedForm() {
	const spd::Ref<Hero> h = makeHero();
	const spd::Ref<cleric::AscendedForm> ab =
		spd::makeRef<cleric::AscendedForm>();

	checkStr(ab->javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	         "cleric.AscendedForm",
	         "AscendedForm javaClassName");
	checkStr(messages::Messages::get(ab->messageClass(), "name"),
	         "ascended form", "AscendedForm name message");

	const std::vector<Talent> t = ab->talents();
	checkEq(static_cast<long long>(t.size()), 4,
	        "AscendedForm talent count");
	check(t[0] == Talent::DIVINE_INTERVENTION, "AscendedForm talent 0");
	check(t[1] == Talent::JUDGEMENT, "AscendedForm talent 1");
	check(t[2] == Talent::FLASH, "AscendedForm talent 2");
	check(t[3] == Talent::HEROIC_ENERGY, "AscendedForm talent 3");

	checkBits(ab->chargeUse(*h), 50.0f, "AscendedForm base charge");

	const spd::Ref<cleric::AscendBuff> b =
		spd::makeRef<cleric::AscendBuff>();
	checkStr(b->javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	         "cleric.AscendedForm$AscendBuff",
	         "AscendBuff javaClassName");
	check(b->isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	          "ShieldBuff"),
	      "AscendBuff isInstanceOf ShieldBuff");
	check(b->type == buffs::Buff::buffType::POSITIVE,
	      "AscendBuff is POSITIVE");
	checkBits(cleric::AscendBuff::DURATION, 10.0f, "AscendBuff DURATION");
	checkEq(b->left, 10, "AscendBuff starts at 10 turns");

	check(b->attachTo(*h), "AscendBuff attaches");
	b->reset();
	checkEq(b->shielding(), 30, "AscendBuff reset shields 30");
	checkEq(b->left, 10, "AscendBuff reset turns");
	checkBits(b->iconFadePercent(), 0.0f, "AscendBuff fresh fade");
	b->extend(3);
	checkEq(b->left, 13, "AscendBuff extend");
	checkStr(b->iconTextDisplay(), "13", "AscendBuff icon text");
	check(b->desc().contains(spd::String("Turns remaining: 13")),
	      "AscendBuff desc carries the turns");

	checkEq(b->absorbDamage(10), 0, "AscendBuff absorbs 10");
	checkEq(b->shielding(), 20, "AscendBuff shield after 10");
	checkEq(b->absorbDamage(25), 5, "AscendBuff returns the leftover");
	checkEq(b->shielding(), 0, "AscendBuff shield drained");
	check(h->buff(b->javaClassName()) != nullptr,
	      "AscendBuff survives a zero shield (detachesAtZero = false)");

	b->spellCasts = 2;
	b->flashCasts = 1;
	b->divineInverventionCast = true;
	spd::Bundle src;
	b->storeInBundle(src);
	const spd::Ref<cleric::AscendBuff> copy =
		spd::makeRef<cleric::AscendBuff>();
	copy->restoreFromBundle(src);
	checkEq(copy->left, 13, "AscendBuff left round-trip");
	checkEq(copy->spellCasts, 2, "AscendBuff spell_casts round-trip");
	checkEq(copy->flashCasts, 1, "AscendBuff flash_casts round-trip");
	check(copy->divineInverventionCast,
	      "AscendBuff divine_intervention_cast round-trip");
	checkEq(copy->shielding(), 0, "AscendBuff shielding round-trip");
}

// ---------------------------------------------------------------------------
// PowerOfMany + PowerBuff + LightAlly
// ---------------------------------------------------------------------------

void testPowerOfMany() {
	const spd::Ref<Hero> h = makeHero();
	testhero::makeOpenLevel(9, 9);
	const spd::Ref<cleric::PowerOfMany> ab =
		spd::makeRef<cleric::PowerOfMany>();

	checkStr(ab->javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	         "cleric.PowerOfMany",
	         "PowerOfMany javaClassName");
	checkStr(messages::Messages::get(ab->messageClass(), "name"),
	         "power of many", "PowerOfMany name message");
	check(!ab->useTargeting(), "PowerOfMany never uses targeting");
	checkBits(ab->chargeUse(*h), 35.0f, "PowerOfMany base charge");
	checkStr(ab->targetingPrompt(), "Choose an ally or location",
	         "PowerOfMany default prompt");
	check(cleric::PowerOfMany::getPoweredAlly() == nullptr,
	      "no powered ally at start");

	const std::vector<Talent> t = ab->talents();
	checkEq(static_cast<long long>(t.size()), 4,
	        "PowerOfMany talent count");
	check(t[0] == Talent::BEAMING_RAY, "PowerOfMany talent 0");
	check(t[1] == Talent::LIFE_LINK, "PowerOfMany talent 1");
	check(t[2] == Talent::STASIS, "PowerOfMany talent 2");
	check(t[3] == Talent::HEROIC_ENERGY, "PowerOfMany talent 3");

	const spd::Ref<cleric::LightAlly> ally =
		spd::makeRef<cleric::LightAlly>(5);
	checkEq(ally->HP, 80, "LightAlly HP");
	checkEq(ally->HT, 80, "LightAlly HT");
	checkEq(ally->defenseSkill_, 9, "LightAlly defenseSkill = level + 4");
	check(ally->alignment == actors::Char::Alignment::ALLY,
	      "LightAlly is an ALLY");
	check(ally->intelligentAlly, "LightAlly is intelligent");
	check(actors::Char::hasProp(ally.get(),
	                            actors::Char::Property::INORGANIC),
	      "LightAlly is INORGANIC");
	checkEq(ally->attackSkill(nullptr), 14, "LightAlly attackSkill");
	checkEq(ally->actPriority(), actors::Actor::MOB_PRIO + 1,
	        "LightAlly act priority");
	for (int i = 0; i < 32; ++i) {
		const int32_t dmg = ally->damageRoll();
		check(dmg >= 5 && dmg <= 30, "LightAlly damageRoll in [5,30]");
	}
	check(ally->description().contains(spd::String("solid light")),
	      "LightAlly desc text");

	// Moves 2 tiles at a time when wandering back to a distant hero.
	h->pos = 40;
	ally->pos = 0;
	checkBits(ally->speed(), 2.0f, "LightAlly double speed far away");
	ally->pos = 40;
	checkBits(ally->speed(), 1.0f, "LightAlly normal speed adjacent");

	// Save format: DirectableAlly's keys then hero_cls/def_skill.
	spd::Bundle src;
	ally->storeInBundle(src);
	checkEq(src.getInt("def_skill"), 9, "LightAlly def_skill saved");
	checkStr(spd::String(src.getString("hero_cls")),
	         hero::heroClassName(ally->cls), "LightAlly hero_cls saved");
	src.putInt("def_skill", 42);
	src.putString("hero_cls", "CLERIC");
	const spd::Ref<cleric::LightAlly> copy =
		spd::makeRef<cleric::LightAlly>();
	copy->restoreFromBundle(src);
	checkEq(copy->defenseSkill_, 42, "LightAlly def_skill round-trip");
	check(copy->cls == hero::HeroClass::CLERIC,
	      "LightAlly hero_cls round-trip");

	const spd::Ref<cleric::PowerBuff> pb =
		spd::makeRef<cleric::PowerBuff>();
	checkStr(pb->javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	         "cleric.PowerOfMany$PowerBuff",
	         "PowerBuff javaClassName");
	check(pb->announced, "PowerBuff is announced");
	checkBits(cleric::PowerBuff::DURATION, 100.0f, "PowerBuff DURATION");
	check(pb->attachTo(*ally), "PowerBuff attaches");
	checkBits(pb->iconFadePercent(), 0.99f, "PowerBuff fresh fade");

	// A stand-in for the unported BeamingRay boost holds the timer.
	const spd::Ref<TestNamedBuff> ray = spd::makeRef<TestNamedBuff>(
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"BeamingRay$BeamingRayBoost");
	ray->attachTo(*ally);
	check(pb->act(), "PowerBuff act with a ray buff");
	check(ally->buff(pb->javaClassName()) != nullptr,
	      "PowerBuff stays while a ray buff exists");
	ray->detach();

	game::Dungeon::setObserveHookForTest(&noopObserve);
	check(pb->act(), "PowerBuff act without a spell buff");
	check(ally->buff(pb->javaClassName()) == nullptr,
	      "PowerBuff detaches by default");
	game::Dungeon::setObserveHookForTest(nullptr);

	// With the LightAlly empowered the ability is free and directs it.
	actors::Actor::add(ally);
	buffs::Buff::affect<cleric::PowerBuff>(ally->shared_from_this(),
	                                       pb->javaClassName());
	check(cleric::PowerOfMany::getPoweredAlly() == ally.get(),
	      "getPoweredAlly finds the buffed ally");
	checkBits(ab->chargeUse(*h), 0.0f,
	          "PowerOfMany is free for a LightAlly");
	checkStr(ab->targetingPrompt(), "Direct your light ally",
	         "PowerOfMany ally prompt");

	// Move the PowerBuff off the ally onto an empowered PrismaticGuard: the
	// prompt is null (the empty String) instead of the ally prompt.
	buffs::Buff::detach(ally, pb->javaClassName());
	check(cleric::PowerOfMany::getPoweredAlly() == nullptr,
	      "no powered ally after the PowerBuff is detached");
	const spd::Ref<buffs::PrismaticGuard> guard =
		buffs::Buff::affect<buffs::PrismaticGuard>(h, kPrismaticGuardName);
	const spd::Ref<mobs::npcs::PrismaticImage> image =
		spd::makeRef<mobs::npcs::PrismaticImage>();
	image->HP = 7;
	buffs::Buff::affect<cleric::PowerBuff>(image, pb->javaClassName(),
	                                      10.0f);
	guard->set(*image);
	check(guard->isEmpowered(),
	      "PrismaticGuard::set(PrismaticImage) copies the PowerBuff turns");
	check(ab->targetingPrompt().isEmpty(),
	      "an empowered guardian needs no target prompt");
}

// ---------------------------------------------------------------------------
// Trinity
// ---------------------------------------------------------------------------

void testTrinity() {
	const spd::Ref<Hero> h = makeHero();
	const spd::Ref<cleric::Trinity> ab = spd::makeRef<cleric::Trinity>();

	checkStr(ab->javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	         "cleric.Trinity",
	         "Trinity javaClassName");
	checkStr(messages::Messages::get(ab->messageClass(), "name"),
	         "trinity", "Trinity name message");

	const std::vector<Talent> t = ab->talents();
	checkEq(static_cast<long long>(t.size()), 4, "Trinity talent count");
	check(t[0] == Talent::BODY_FORM, "Trinity talent 0");
	check(t[1] == Talent::MIND_FORM, "Trinity talent 1");
	check(t[2] == Talent::SPIRIT_FORM, "Trinity talent 2");
	check(t[3] == Talent::HEROIC_ENERGY, "Trinity talent 3");

	checkBits(ab->chargeUse(*h), 25.0f, "Trinity base charge");

	// No form imbued: Java writes none of the three keys.
	spd::Bundle emptyBundle;
	ab->storeInBundle(emptyBundle);
	check(!emptyBundle.contains("body_form") &&
	          !emptyBundle.contains("mind_form") &&
	          !emptyBundle.contains("spirit_form"),
	      "Trinity writes no form key while empty");

	// A real registered Bundlable restores into a form slot, and the
	// conditional write stores it back. (A plain Hero: registered by the
	// main registry, unlike the test-only classes.)
	const spd::Ref<Hero> plain = spd::makeRef<Hero>();
	// A saved Hero always has the four talent tiers (HeroClass::initHero calls
	// this before any save); a bare Hero does not, and storeTalentsInBundle
	// indexes all four exactly like Java.
	hero::talent::initClassTalents(*plain);
	spd::Bundle src;
	src.putBundlable("body_form", plain.get());
	const spd::Ref<cleric::Trinity> copy = spd::makeRef<cleric::Trinity>();
	copy->restoreFromBundle(src);
	spd::Bundle out;
	copy->storeInBundle(out);
	check(out.contains("body_form"), "Trinity body_form round-trip");
	check(!out.contains("mind_form"), "Trinity mind_form stays null");
	check(!out.contains("spirit_form"), "Trinity spirit_form stays null");
}

// ---------------------------------------------------------------------------
// Challenge + DuelParticipant + EliminationMatchTracker + SpectatorFreeze
// ---------------------------------------------------------------------------

void testChallenge() {
	const spd::Ref<Hero> h = makeHero();
	testhero::makeOpenLevel(9, 9);
	const spd::Ref<duelist::Challenge> ab =
		spd::makeRef<duelist::Challenge>();

	checkStr(ab->javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	         "duelist.Challenge",
	         "Challenge javaClassName");
	checkStr(messages::Messages::get(ab->messageClass(), "name"),
	         "challenge", "Challenge name message");
	checkStr(ab->targetingPrompt(), "Choose an enemy to challenge",
	         "Challenge prompt");
	checkEq(ab->targetedPos(*h, 77), 77,
	        "Challenge targetedPos is the identity");

	const std::vector<Talent> t = ab->talents();
	checkEq(static_cast<long long>(t.size()), 4, "Challenge talent count");
	check(t[0] == Talent::CLOSE_THE_GAP, "Challenge talent 0");
	check(t[1] == Talent::INVIGORATING_VICTORY, "Challenge talent 1");
	check(t[2] == Talent::ELIMINATION_MATCH, "Challenge talent 2");
	check(t[3] == Talent::HEROIC_ENERGY, "Challenge talent 3");

	checkBits(ab->chargeUse(*h), 50.0f, "Challenge base charge");

	const spd::Ref<duelist::EliminationMatchTracker> tracker =
		spd::makeRef<duelist::EliminationMatchTracker>();
	checkStr(tracker->javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	         "duelist.Challenge$EliminationMatchTracker",
	         "EliminationMatchTracker javaClassName");
	check(tracker->isInstanceOf(kFlavourBuff),
	      "EliminationMatchTracker isInstanceOf FlavourBuff");

	// The Elimination Match discount: 50 * 0.84^points.
	giveTalent(*h, Talent::ELIMINATION_MATCH, 2);
	actors::Actor::add(h);
	buffs::Buff::affect<duelist::EliminationMatchTracker>(
		h->shared_from_this(), tracker->javaClassName(), 3.0f);
	const float want =
		static_cast<float>(50.0f * std::pow(0.84, 2.0));
	checkBits(ab->chargeUse(*h), want, "Challenge discounted charge");
}

void testDuelParticipant() {
	const spd::Ref<Hero> h = makeHero();
	testhero::makeOpenLevel(9, 9);
	h->HP = 10;
	h->HT = 20;
	actors::Actor::add(h);

	// AfterImage refuses every buff (Java: add() returns false), so it cannot
	// stand in for a foe that receives a DuelParticipant; a Rat accepts buffs.
	const spd::Ref<mobs::Rat> foe = spd::makeRef<mobs::Rat>();
	foe->alignment = actors::Char::Alignment::ENEMY;
	actors::Actor::add(foe);

	const spd::Ref<duelist::DuelParticipant> heroBuff =
		spd::makeRef<duelist::DuelParticipant>();
	checkStr(heroBuff->javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	         "duelist.Challenge$DuelParticipant",
	         "DuelParticipant javaClassName");
	checkBits(duelist::DuelParticipant::DURATION, 10.0f,
	          "DuelParticipant DURATION");
	checkStr(heroBuff->iconTextDisplay(), "10",
	         "DuelParticipant starts at 10");
	checkBits(heroBuff->iconFadePercent(), 0.0f,
	          "DuelParticipant fresh fade");
	check(heroBuff->attachTo(*h), "DuelParticipant attaches to the hero");

	const spd::Ref<duelist::DuelParticipant> foeBuff =
		spd::makeRef<duelist::DuelParticipant>();
	check(foeBuff->attachTo(*foe), "DuelParticipant attaches to the foe");

	heroBuff->addDamage(7);
	spd::Bundle saved;
	heroBuff->storeInBundle(saved);
	checkEq(saved.getInt("taken_dmg"), 7, "DuelParticipant taken_dmg saved");
	checkEq(saved.getInt("left"), 10, "DuelParticipant left saved");

	// Detaching the hero's buff clears the other participant too, and the
	// Elimination Match talent leaves its tracker behind.
	giveTalent(*h, Talent::ELIMINATION_MATCH, 1);
	heroBuff->detach();
	check(h->buff(heroBuff->javaClassName()) == nullptr,
	      "hero DuelParticipant detached");
	check(foe->buff(foeBuff->javaClassName()) == nullptr,
	      "other DuelParticipant detached by the cleanup loop");
	check(h->buff(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	          "duelist.Challenge$EliminationMatchTracker") != nullptr,
	      "EliminationMatchTracker left after a victory");

	// act() at one turn left detaches.
	const spd::Ref<duelist::DuelParticipant> ticking =
		spd::makeRef<duelist::DuelParticipant>();
	check(ticking->attachTo(*h), "ticking DuelParticipant attaches");
	spd::Bundle one;
	ticking->storeInBundle(one);
	one.putInt("left", 1);
	ticking->restoreFromBundle(one);
	check(ticking->act(), "DuelParticipant act returns true");
	check(h->buff(ticking->javaClassName()) == nullptr,
	      "DuelParticipant detaches at zero");

	// SpectatorFreeze gives the frozen time back on detach.
	const spd::Ref<duelist::SpectatorFreeze> freeze =
		buffs::Buff::affect<duelist::SpectatorFreeze>(
			h->shared_from_this(),
			"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
			"duelist.Challenge$SpectatorFreeze",
			5.0f);
	checkStr(freeze->javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	         "duelist.Challenge$SpectatorFreeze",
	         "SpectatorFreeze javaClassName");
	check(!freeze->immunities().isEmpty(),
	      "SpectatorFreeze carries BlobImmunity's immunities");
	const float before = h->cooldown();
	freeze->detach();
	checkBits(h->cooldown(), before - 5.0f,
	          "SpectatorFreeze refunds its frozen time");
}

// ---------------------------------------------------------------------------
// ElementalStrike + its trackers
// ---------------------------------------------------------------------------

void testElementalStrike() {
	const spd::Ref<Hero> h = makeHero();
	const spd::Ref<duelist::ElementalStrike> ab =
		spd::makeRef<duelist::ElementalStrike>();

	checkStr(ab->javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	         "duelist.ElementalStrike",
	         "ElementalStrike javaClassName");
	checkStr(messages::Messages::get(ab->messageClass(), "name"),
	         "elemental strike", "ElementalStrike name message");
	checkStr(ab->targetingPrompt(), "Choose a location to target",
	         "ElementalStrike prompt (ArmorAbility fallback)");
	checkEq(ab->targetedPos(*h, 33), 33,
	        "ElementalStrike targetedPos is the identity");

	const std::vector<Talent> t = ab->talents();
	checkEq(static_cast<long long>(t.size()), 4,
	        "ElementalStrike talent count");
	check(t[0] == Talent::ELEMENTAL_REACH, "ElementalStrike talent 0");
	check(t[1] == Talent::STRIKING_FORCE, "ElementalStrike talent 1");
	check(t[2] == Talent::DIRECTED_POWER, "ElementalStrike talent 2");
	check(t[3] == Talent::HEROIC_ENERGY, "ElementalStrike talent 3");

	checkBits(ab->chargeUse(*h), 25.0f, "ElementalStrike base charge");

	// No game scene: generic description plus the cost.
	const spd::String desc = ab->desc();
	check(desc.contains(
	          spd::String("An elemental strike with no enchantment")),
	      "ElementalStrike generic desc");
	check(desc.contains(spd::String("Charge cost: _25_")),
	      "ElementalStrike desc cost");

	const spd::Ref<duelist::DirectedPowerTracker> directed =
		spd::makeRef<duelist::DirectedPowerTracker>();
	checkStr(directed->javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	         "duelist.ElementalStrike$DirectedPowerTracker",
	         "DirectedPowerTracker javaClassName");
	checkBits(directed->enchBoost, 0.0f, "DirectedPowerTracker default");
	directed->enchBoost = 0.9f;
	checkBits(directed->enchBoost, 0.9f, "DirectedPowerTracker stores boost");
	check(directed->isInstanceOf(kFlavourBuff),
	      "DirectedPowerTracker isInstanceOf FlavourBuff");

	const spd::Ref<duelist::ElementalStrikeLuckyTracker> lucky =
		spd::makeRef<duelist::ElementalStrikeLuckyTracker>();
	checkStr(lucky->javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	         "duelist.ElementalStrike$ElementalStrikeLuckyTracker",
	         "ElementalStrikeLuckyTracker javaClassName");
	check(lucky->isInstanceOf(kBuff),
	      "ElementalStrikeLuckyTracker isInstanceOf Buff");

	const spd::Ref<duelist::ElementalStrikeFurrowCounter> furrow =
		spd::makeRef<duelist::ElementalStrikeFurrowCounter>();
	checkStr(furrow->javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	         "duelist.ElementalStrike$ElementalStrikeFurrowCounter",
	         "ElementalStrikeFurrowCounter javaClassName");
	check(furrow->revivePersists,
	      "ElementalStrikeFurrowCounter survives revival");
	furrow->countUp(4.0f);
	furrow->countUp(1.5f);
	checkBits(furrow->count(), 5.5f, "FurrowCounter countUp");
	furrow->countDown(2.0f);
	checkBits(furrow->count(), 3.5f, "FurrowCounter countDown");
}

// ---------------------------------------------------------------------------
// Feint + AfterImage + FeintConfusion
// ---------------------------------------------------------------------------

void testFeint() {
	const spd::Ref<Hero> h = makeHero();
	testhero::makeOpenLevel(9, 9);
	const spd::Ref<duelist::Feint> ab = spd::makeRef<duelist::Feint>();

	checkStr(ab->javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	         "duelist.Feint",
	         "Feint javaClassName");
	checkStr(messages::Messages::get(ab->messageClass(), "name"), "feint",
	         "Feint name message");
	check(!ab->useTargeting(), "Feint never uses targeting");
	checkStr(ab->targetingPrompt(), "Choose a location to dash to",
	         "Feint prompt");
	checkEq(ab->targetedPos(*h, 12), 12, "Feint targetedPos is the identity");

	const std::vector<Talent> t = ab->talents();
	checkEq(static_cast<long long>(t.size()), 4, "Feint talent count");
	check(t[0] == Talent::FEIGNED_RETREAT, "Feint talent 0");
	check(t[1] == Talent::EXPOSE_WEAKNESS, "Feint talent 1");
	check(t[2] == Talent::COUNTER_ABILITY, "Feint talent 2");
	check(t[3] == Talent::HEROIC_ENERGY, "Feint talent 3");

	checkBits(ab->chargeUse(*h), 35.0f, "Feint base charge");

	const spd::Ref<duelist::AfterImage> image =
		spd::makeRef<duelist::AfterImage>();
	checkStr(image->javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	         "duelist.Feint$AfterImage",
	         "AfterImage javaClassName");
	check(image->alignment == actors::Char::Alignment::ALLY,
	      "AfterImage is an ALLY");
	check(image->state == image->PASSIVE, "AfterImage is PASSIVE");
	checkEq(image->HP, 1, "AfterImage HP");
	checkEq(image->HT, 1, "AfterImage HT");
	checkEq(image->defenseSkill_, 0, "AfterImage defenseSkill");
	check(actors::Char::hasProp(image.get(),
	                            actors::Char::Property::IMMOVABLE),
	      "AfterImage is IMMOVABLE");
	checkEq(image->actPriority(), actors::Actor::HERO_PRIO + 1,
	        "AfterImage act priority");
	checkStr(spd::String(image->spriteClass),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	         "duelist.Feint$AfterImage$AfterImageSprite",
	         "AfterImage spriteClass name");
	check(image->name().isEmpty(), "AfterImage has no name");
	check(image->description().isEmpty(), "AfterImage has no description");
	check(!image->canInteract(nullptr), "AfterImage cannot be interacted");

	const spd::Ref<duelist::FeintConfusion> confusion =
		spd::makeRef<duelist::FeintConfusion>();
	checkStr(confusion->javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	         "duelist.Feint$AfterImage$FeintConfusion",
	         "FeintConfusion javaClassName");
	check(!image->add(confusion), "AfterImage refuses every buff");

	// An enemy attacking the afterimage gets confused and the image takes
	// no damage.
	// Same reason as the foe above: AfterImage refuses buffs, so the
	// confused attacker must be a char that accepts them.
	const spd::Ref<mobs::Rat> attacker = spd::makeRef<mobs::Rat>();
	attacker->alignment = actors::Char::Alignment::ENEMY;
	checkEq(image->defenseSkill(attacker.get()), 0,
	        "AfterImage defenseSkill returns 0");
	check(attacker->buff(confusion->javaClassName()) != nullptr,
	      "AfterImage confuses its attacker");

	image->damage(5, actors::Char::DamageSource(*h));
	checkEq(image->HP, 1, "AfterImage ignores damage");

	h->spend(5.0f);
	image->syncToHero(*h);
	checkBits(image->cooldown(), h->cooldown(),
	          "AfterImage syncs its time with the hero");
}

}  // namespace

int main() {
	testNaturesPower();
	testNaturesPowerTracker();
	testSpectralBlades();
	testSpiritHawk();
	testHawkAllyDodges();
	testHawkDescription();
	testHawkDirect();
	testAscendedForm();
	testPowerOfMany();
	testTrinity();
	testChallenge();
	testDuelParticipant();
	testElementalStrike();
	testFeint();

	std::printf("%d checks, %d failures\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
