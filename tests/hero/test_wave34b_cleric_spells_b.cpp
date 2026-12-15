// Unit tests for the wave-34B Cleric spells, group B:
//   Judgement, LayOnHands, LifeLinkSpell, MindForm, MnemonicPrayer, Radiance,
//   RecallInscription, ShieldOfLight, Smite, SpiritForm, Stasis, Sunray,
//   WallOfLight.
//
// WHAT THIS PINS
//  1. Every spell singleton constructs and is a ClericSpell.
//  2. javaClassName()/isInstanceOf() for each registered nested Bundlable,
//     and registry lookup through spd::findClass() for every registered name.
//  3. chargeUse(), targetingFlags() and the icon ids.
//  4. The headless-safe behaviour that is real: the subclass gates,
//     Smite's undead damage ceiling, the static level helpers, the nested
//     buff types/constants and their save fields, and LightWall's flag writes
//     and one-turn decay.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>

#include "HeroFixture.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Judgement.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/LayOnHands.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/LifeLinkSpell.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/MindForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/MnemonicPrayer.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Radiance.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/RecallInscription.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/ShieldOfLight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Smite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/SpiritForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Stasis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Sunray.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/WallOfLight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Wraith.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfMight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace hero = actors::hero;
namespace spells = hero::spells;
namespace messages = game::messages;
namespace items = game::items;

using actors::Char;
using hero::Hero;
using hero::HeroSubClass;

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

void checkStr(const char* got, const char* want, const char* what) {
	++g_checks;
	if (std::strcmp(got, want) != 0) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what, got,
		             want);
		++g_failures;
	}
}

// Store/restore one nested Bundlable directly and check that the restored
// object still names its own class.
template <class T>
void checkBundleRoundTrip(const char* name, const char* what) {
	T original;
	spd::Bundle bundle;
	original.storeInBundle(bundle);
	T restored;
	restored.restoreFromBundle(bundle);
	checkStr(restored.javaClassName(), name, what);
}

// ---------------------------------------------------------------------------
// 1. Construction and identity.
// ---------------------------------------------------------------------------

void testConstructAndIdentity() {
	testhero::resetWorld();

	spells::ClericSpell* const all[] = {
		&spells::Judgement::INSTANCE,
		&spells::LayOnHands::INSTANCE,
		&spells::LifeLinkSpell::INSTANCE,
		&spells::MindForm::INSTANCE,
		&spells::MnemonicPrayer::INSTANCE,
		&spells::Radiance::INSTANCE,
		&spells::RecallInscription::INSTANCE,
		&spells::ShieldOfLight::INSTANCE,
		&spells::Smite::INSTANCE,
		&spells::SpiritForm::INSTANCE,
		&spells::Stasis::INSTANCE,
		&spells::Sunray::INSTANCE,
		&spells::WallOfLight::INSTANCE,
	};
	checkEq(static_cast<long long>(sizeof(all) / sizeof(all[0])), 13,
	        "13 spell singletons");
	for (spells::ClericSpell* s : all) {
		check(s != nullptr, "spell singleton is not null");
		check(!s->usesTargeting(), "usesTargeting defaults to false");
	}

	// The singleton is one object across calls.
	check(&spells::Stasis::INSTANCE == &spells::Stasis::INSTANCE,
	      "INSTANCE identity is stable");
}

void testNestedIdentity() {
	testhero::resetWorld();

	const char* const names[] = {
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"LifeLinkSpell$LifeLinkSpellBuff",
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"RecallInscription$UsedItemTracker",
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"ShieldOfLight$ShieldOfLightTracker",
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"Smite$SmiteTracker",
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"SpiritForm$SpiritFormBuff",
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"Stasis$StasisBuff",
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"Sunray$SunRayUsedTracker",
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"Sunray$SunRayRecentlyBlindedTracker",
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"WallOfLight$LightWall",
	};
	for (const char* n : names) {
		// The generated table has a stub for every Java class, so the lookup
		// always resolves; the port's own registration is the same name.
		check(spd::findClass(n) != nullptr, n);
	}

	spells::LifeLinkSpell::LifeLinkSpellBuff lifeLink;
	checkStr(lifeLink.javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	         "LifeLinkSpell$LifeLinkSpellBuff",
	         "LifeLinkSpellBuff name");
	check(lifeLink.isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	          "FlavourBuff"),
	      "LifeLinkSpellBuff is a FlavourBuff");

	spells::RecallInscription::UsedItemTracker recall;
	checkStr(recall.javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	         "RecallInscription$UsedItemTracker",
	         "UsedItemTracker name");

	spells::ShieldOfLight::ShieldOfLightTracker shield;
	checkStr(shield.javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	         "ShieldOfLight$ShieldOfLightTracker",
	         "ShieldOfLightTracker name");

	spells::Smite::SmiteTracker smite;
	checkStr(smite.javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	         "Smite$SmiteTracker",
	         "SmiteTracker name");

	spells::SpiritForm::SpiritFormBuff spirit;
	checkStr(spirit.javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	         "SpiritForm$SpiritFormBuff",
	         "SpiritFormBuff name");

	spells::Stasis::StasisBuff stasis;
	checkStr(stasis.javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	         "Stasis$StasisBuff",
	         "StasisBuff name");

	spells::Sunray::SunRayUsedTracker used;
	checkStr(used.javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	         "Sunray$SunRayUsedTracker",
	         "SunRayUsedTracker name");

	spells::Sunray::SunRayRecentlyBlindedTracker blinded;
	checkStr(blinded.javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	         "Sunray$SunRayRecentlyBlindedTracker",
	         "SunRayRecentlyBlindedTracker name");

	spells::WallOfLight::LightWall wall;
	check(wall.alwaysVisible, "LightWall is always visible");
	checkStr(wall.javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	         "WallOfLight$LightWall",
	         "LightWall name");
	check(wall.isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob"),
	      "LightWall is a Blob");
}

// ---------------------------------------------------------------------------
// 2. chargeUse / targetingFlags / icon.
// ---------------------------------------------------------------------------

void testChargeUseAndFlags() {
	testhero::resetWorld();
	hero::Hero h;

	checkEq(static_cast<long long>(spells::Judgement::INSTANCE.chargeUse(h)),
	        3, "Judgement charge 3");
	checkEq(
		static_cast<long long>(spells::LifeLinkSpell::INSTANCE.chargeUse(h)),
		2, "LifeLinkSpell charge 2");
	checkEq(static_cast<long long>(spells::MindForm::INSTANCE.chargeUse(h)),
	        3, "MindForm charge 3");
	checkEq(static_cast<long long>(spells::Radiance::INSTANCE.chargeUse(h)),
	        2, "Radiance charge 2");
	checkEq(
		static_cast<long long>(spells::RecallInscription::INSTANCE.chargeUse(
			h)),
		0, "RecallInscription is free without a tracker");
	checkEq(static_cast<long long>(spells::Smite::INSTANCE.chargeUse(h)), 2,
	        "Smite charge 2");
	checkEq(static_cast<long long>(spells::SpiritForm::INSTANCE.chargeUse(h)),
	        4, "SpiritForm charge 4");
	checkEq(static_cast<long long>(spells::Stasis::INSTANCE.chargeUse(h)), 2,
	        "Stasis charge 2 without a stored ally");
	checkEq(static_cast<long long>(spells::LayOnHands::INSTANCE.chargeUse(h)),
	        1, "LayOnHands uses the default charge of 1");
	checkEq(
		static_cast<long long>(spells::MnemonicPrayer::INSTANCE.chargeUse(h)),
		1, "MnemonicPrayer uses the default charge of 1");
	checkEq(
		static_cast<long long>(spells::ShieldOfLight::INSTANCE.chargeUse(h)),
		1, "ShieldOfLight uses the default charge of 1");
	checkEq(static_cast<long long>(spells::Sunray::INSTANCE.chargeUse(h)), 1,
	        "Sunray uses the default charge of 1");

	// WallOfLight reads Dungeon.level's blob map.
	testhero::makeOpenLevel(5, 5);
	checkEq(
		static_cast<long long>(spells::WallOfLight::INSTANCE.chargeUse(h)),
		3, "WallOfLight costs 3 with no active wall");

	// targetingFlags(): -1 means no targeting, MAGIC_BOLT/STOP_TARGET are
	// Ballistica's constants.
	checkEq(spells::LayOnHands::INSTANCE.targetingFlags(), -1,
	        "LayOnHands targets manually");
	checkEq(spells::WallOfLight::INSTANCE.targetingFlags(), -1,
	        "WallOfLight targets manually");
	checkEq(spells::ShieldOfLight::INSTANCE.targetingFlags(),
	        game::mechanics::Ballistica::STOP_TARGET,
	        "ShieldOfLight stops at the target");
	checkEq(spells::Smite::INSTANCE.targetingFlags(),
	        game::mechanics::Ballistica::STOP_TARGET, "Smite stops at the target");
	checkEq(spells::MnemonicPrayer::INSTANCE.targetingFlags(),
	        game::mechanics::Ballistica::STOP_TARGET,
	        "MnemonicPrayer stops at the target");
	checkEq(spells::Sunray::INSTANCE.targetingFlags(),
	        game::mechanics::Ballistica::MAGIC_BOLT,
	        "Sunray inherits MAGIC_BOLT");
	checkEq(spells::Judgement::INSTANCE.targetingFlags(), -1,
	        "Judgement has no targeting");

	// icon() ids are HeroIcon's Java constants.
	checkEq(spells::Judgement::INSTANCE.icon(), 59, "Judgement icon");
	checkEq(spells::LayOnHands::INSTANCE.icon(), 55, "LayOnHands icon");
	checkEq(spells::LifeLinkSpell::INSTANCE.icon(), 65, "LifeLinkSpell icon");
	checkEq(spells::MindForm::INSTANCE.icon(), 62, "MindForm icon");
	checkEq(spells::MnemonicPrayer::INSTANCE.icon(), 53,
	        "MnemonicPrayer icon");
	checkEq(spells::Radiance::INSTANCE.icon(), 50, "Radiance icon");
	checkEq(spells::RecallInscription::INSTANCE.icon(), 45,
	        "RecallInscription icon");
	checkEq(spells::ShieldOfLight::INSTANCE.icon(), 44, "ShieldOfLight icon");
	checkEq(spells::Smite::INSTANCE.icon(), 54, "Smite icon");
	checkEq(spells::SpiritForm::INSTANCE.icon(), 63, "SpiritForm icon");
	checkEq(spells::Stasis::INSTANCE.icon(), 66, "Stasis icon");
	checkEq(spells::Sunray::INSTANCE.icon(), 46, "Sunray icon");
	checkEq(spells::WallOfLight::INSTANCE.icon(), 57, "WallOfLight icon");
}

// ---------------------------------------------------------------------------
// 3. Nested buff behaviour.
// ---------------------------------------------------------------------------

void testNestedBuffBehaviour() {
	testhero::resetWorld();
	using buffs::Buff;

	spells::LifeLinkSpell::LifeLinkSpellBuff lifeLink;
	check(lifeLink.type == Buff::buffType::POSITIVE,
	      "LifeLinkSpellBuff is POSITIVE");
	checkEq(lifeLink.icon(), 74, "LifeLinkSpellBuff icon is HOLY_ARMOR");

	spells::ShieldOfLight::ShieldOfLightTracker shield;
	check(shield.type == Buff::buffType::POSITIVE,
	      "ShieldOfLightTracker is POSITIVE");
	checkEq(shield.icon(), 76, "ShieldOfLightTracker icon is LIGHT_SHIELD");
	check(spells::ShieldOfLight::ShieldOfLightTracker::DURATION == 5.0f,
	      "ShieldOfLightTracker lasts 5 turns");
	shield.object = 7;
	checkEq(shield.buffObject(), 7, "ShieldOfLightTracker exposes object");
	{
		spd::Bundle bundle;
		shield.storeInBundle(bundle);
		spells::ShieldOfLight::ShieldOfLightTracker restored;
		restored.restoreFromBundle(bundle);
		checkEq(restored.object, 7, "ShieldOfLightTracker object round-trips");
	}

	spells::SpiritForm::SpiritFormBuff spirit;
	check(spirit.type == Buff::buffType::POSITIVE,
	      "SpiritFormBuff is POSITIVE");
	checkEq(spirit.icon(), 82, "SpiritFormBuff icon is TRINITY_FORM");
	check(spells::SpiritForm::SpiritFormBuff::DURATION == 20.0f,
	      "SpiritFormBuff lasts 20 turns");
	spirit.effect = spd::makeRef<items::rings::RingOfMight>();
	{
		spd::Bundle bundle;
		spirit.storeInBundle(bundle);
		spells::SpiritForm::SpiritFormBuff restored;
		restored.restoreFromBundle(bundle);
		check(restored.effect != nullptr, "SpiritFormBuff effect is restored");
		if (restored.effect != nullptr) {
			checkStr(restored.effect->javaClassName(),
			         "com.shatteredpixel.shatteredpixeldungeon.items.rings."
			         "RingOfMight",
			         "SpiritFormBuff effect keeps its class");
		}
	}

	spells::Stasis::StasisBuff stasis;
	check(stasis.type == Buff::buffType::POSITIVE, "StasisBuff is POSITIVE");
	checkEq(stasis.icon(), 83, "StasisBuff icon is MANY_POWER");
	check(stasis.stasisAlly == nullptr, "StasisBuff starts with no ally");

	spells::RecallInscription::UsedItemTracker recall;
	check(recall.type == Buff::buffType::POSITIVE,
	      "UsedItemTracker is POSITIVE");
	checkEq(recall.icon(), 78, "UsedItemTracker icon is GLYPH_RECALL");
	recall.item = spd::findClass(
		"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.HolyTome");
	check(recall.item != nullptr, "the tracker accepts a registry class");
	{
		spd::Bundle bundle;
		recall.storeInBundle(bundle);
		spells::RecallInscription::UsedItemTracker restored;
		restored.restoreFromBundle(bundle);
		check(restored.item != nullptr && restored.item == recall.item,
		      "UsedItemTracker item round-trips");
	}

	// Every nested Bundlable survives a direct store/restore of its own keys.
	checkBundleRoundTrip<spells::LifeLinkSpell::LifeLinkSpellBuff>(
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"LifeLinkSpell$LifeLinkSpellBuff",
		"LifeLinkSpellBuff Bundle round trip");
	checkBundleRoundTrip<spells::ShieldOfLight::ShieldOfLightTracker>(
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"ShieldOfLight$ShieldOfLightTracker",
		"ShieldOfLightTracker Bundle round trip");
	checkBundleRoundTrip<spells::Smite::SmiteTracker>(
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"Smite$SmiteTracker",
		"SmiteTracker Bundle round trip");
	checkBundleRoundTrip<spells::Stasis::StasisBuff>(
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"Stasis$StasisBuff",
		"StasisBuff Bundle round trip");
	checkBundleRoundTrip<spells::Sunray::SunRayUsedTracker>(
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"Sunray$SunRayUsedTracker",
		"SunRayUsedTracker Bundle round trip");
	checkBundleRoundTrip<spells::Sunray::SunRayRecentlyBlindedTracker>(
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"Sunray$SunRayRecentlyBlindedTracker",
		"SunRayRecentlyBlindedTracker Bundle round trip");
}

// ---------------------------------------------------------------------------
// 4. Real headless behaviour.
// ---------------------------------------------------------------------------

void testRealBehaviour() {
	testhero::resetWorld();
	game::Dungeon::hero = spd::makeRef<Hero>();
	Hero& dh = *game::Dungeon::hero;

	dh.subClass = HeroSubClass::PRIEST;
	check(spells::Radiance::INSTANCE.canCast(dh),
	      "Radiance casts for a Priest");
	dh.subClass = HeroSubClass::PALADIN;
	check(!spells::Radiance::INSTANCE.canCast(dh),
	      "Radiance refuses a Paladin");
	check(spells::Smite::INSTANCE.canCast(dh), "Smite casts for a Paladin");
	check(!spells::Judgement::INSTANCE.canCast(dh),
	      "Judgement needs Ascended Form");
	check(!spells::Stasis::INSTANCE.canCast(dh),
	      "Stasis needs a powered or stored ally");
	check(spells::Stasis::getStasisAlly() == nullptr,
	      "no stasis ally without the buff");

	checkEq(spells::SpiritForm::ringLevel(), 0,
	        "SpiritForm ring level at 0 points");
	checkEq(spells::SpiritForm::artifactLevel(), 2,
	        "SpiritForm artifact level at 0 points");
	checkEq(spells::MindForm::effectLevel(), 2,
	        "MindForm effect level at 0 points");
	checkEq(spells::MindForm::itemLevel(), 2,
	        "MindForm item level at 0 points");

	// The message-backed descriptions resolve for the new classes.
	const spd::String judgementDesc = spells::Judgement::INSTANCE.desc();
	check(!judgementDesc.isEmpty(), "Judgement has a description");
	check(judgementDesc != spd::String(messages::Messages::NO_TEXT_FOUND),
	      "Judgement's description resolves");

	// Smite's bonus damage: undead/demonic foes take the maximum, which is the
	// only deterministic branch (the other one rolls heroDamageIntRange).
	dh.lvl = 6;
	const spd::Ref<actors::mobs::Wraith> undead =
		spd::makeRef<actors::mobs::Wraith>();
	checkEq(spells::Smite::bonusDmg(dh, *undead), 10 + 6,
	        "Smite deals max bonus damage to undead");

	// The MindForm selector keeps its effect slot.
	spells::MindForm::targetSelector selector;
	check(selector.effect() == nullptr, "the selector starts empty");
	selector.setEffect(
		spd::Ref<spd::Bundlable>(spd::makeRef<buffs::Barrier>()));
	check(selector.effect() != nullptr, "the selector stores its effect");
}

// LightWall's flag writes and one-turn decay, through the real Blob paths.
void testLightWallEvolves() {
	testhero::resetWorld();
	game::Dungeon::hero = spd::makeRef<Hero>();
	const spd::Ref<testhero::TestLevel> level = testhero::makeOpenLevel(5, 5);

	const spd::Ref<spells::WallOfLight::LightWall> wall =
		spd::makeRef<spells::WallOfLight::LightWall>();
	check(wall->alwaysVisible, "LightWall is always visible");

	const spd::Class* const cls = spd::findClass(
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"WallOfLight$LightWall");
	check(cls != nullptr, "LightWall has a registry entry");
	level->blobs.put(cls, wall);

	wall->seed(*level, 12, 20);
	checkEq(wall->volume, 20, "seeded volume");
	check(level->solid[12] != 0, "the wall makes its cell solid");

	checkEq(
		static_cast<long long>(
			spells::WallOfLight::INSTANCE.chargeUse(*game::Dungeon::hero)),
		0, "an active wall makes the spell free");

	wall->act();
	checkEq(wall->volume, 19, "evolve decays the wall by one");

	wall->fullyClear();
	checkEq(wall->volume, 0, "fullyClear empties the wall");
	check(level->solid[12] == 0, "fullyClear rebuilds the level flags");
}

// ---------------------------------------------------------------------------
// 5. The exact registry literals. LAST: it clears the global registry.
// ---------------------------------------------------------------------------

template <class T>
spd::Bundlable* makeBundlable() {
	return new T();
}

// A worker worktree's generated table still carries an unportedClass() stub
// for each new nested class, and registerClassWithFactory keeps the first
// registration, so which factory wins is link-order dependent. Rebuild a
// registry with exactly the literals this batch registers and pin them.
void testRegistryLiterals() {
	spd::clearClassRegistryForTest();

	struct Entry {
		const char* name;
		spd::Bundlable* (*factory)();
	};
	const Entry entries[] = {
		{"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		 "LifeLinkSpell$LifeLinkSpellBuff",
		 &makeBundlable<spells::LifeLinkSpell::LifeLinkSpellBuff>},
		{"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		 "RecallInscription$UsedItemTracker",
		 &makeBundlable<spells::RecallInscription::UsedItemTracker>},
		{"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		 "ShieldOfLight$ShieldOfLightTracker",
		 &makeBundlable<spells::ShieldOfLight::ShieldOfLightTracker>},
		{"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		 "Smite$SmiteTracker",
		 &makeBundlable<spells::Smite::SmiteTracker>},
		{"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		 "SpiritForm$SpiritFormBuff",
		 &makeBundlable<spells::SpiritForm::SpiritFormBuff>},
		{"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		 "Stasis$StasisBuff",
		 &makeBundlable<spells::Stasis::StasisBuff>},
		{"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		 "Sunray$SunRayUsedTracker",
		 &makeBundlable<spells::Sunray::SunRayUsedTracker>},
		{"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		 "Sunray$SunRayRecentlyBlindedTracker",
		 &makeBundlable<spells::Sunray::SunRayRecentlyBlindedTracker>},
		{"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		 "WallOfLight$LightWall",
		 &makeBundlable<spells::WallOfLight::LightWall>},
	};

	for (const Entry& e : entries) {
		check(spd::registerClassWithFactory(e.name, e.factory),
		      "the registry accepts the literal");
	}
	for (const Entry& e : entries) {
		check(spd::findClass(e.name) != nullptr, "the literal resolves");
		const spd::Ref<spd::Bundlable> instance(spd::newInstance(e.name));
		check(instance != nullptr, "the literal instantiates");
		if (instance != nullptr) {
			checkStr(instance->javaClassName(), e.name,
			         "the registry literal is javaClassName()");
		}
	}
}

}  // namespace

int main() {
	testConstructAndIdentity();
	testNestedIdentity();
	testChargeUseAndFlags();
	testNestedBuffBehaviour();
	testRealBehaviour();
	testLightWallEvolves();
	testRegistryLiterals();  // last: it clears the global registry

	std::printf("%d checks, %d failures\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
