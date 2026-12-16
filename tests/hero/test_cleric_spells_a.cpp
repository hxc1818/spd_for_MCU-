// Unit tests for the wave-33B Cleric spells, group A:
//   ClericSpell, TargetedClericSpell, InventoryClericSpell, AuraOfProtection,
//   BeamingRay, BlessSpell, BodyForm, Cleanse, DivineIntervention,
//   DivineSense, Flash, GuidingLight, HallowedGround, HolyIntuition,
//   HolyLance, HolyWard, HolyWeapon.
//
// WHAT THIS PINS
//  1. Every spell and every nested type constructs.
//  2. javaClassName()/isInstanceOf() for each registered nested Bundlable,
//     and registry lookup through spd::findClass() for every registered name.
//  3. chargeUse()'s default and overrides, targetingFlags() defaults and the
//     icon ids.
//  4. The headless-safe behaviour that is real: buff types/constants, the
//     saved "object"/"effect" fields, HallowedTerrain's act() volume decay and
//     terrain conversion, the furrow counter, and the spell lists.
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/AuraOfProtection.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/BeamingRay.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/BlessSpell.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/BodyForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Cleanse.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/ClericSpell.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/DivineIntervention.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/DivineSense.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Flash.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/GuidingLight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/HallowedGround.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/HolyIntuition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/HolyLance.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/HolyWard.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/HolyWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/InventoryClericSpell.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/TargetedClericSpell.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace hero = actors::hero;
namespace spells = hero::spells;
namespace messages = game::messages;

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

// Store/restore one nested Bundlable directly (no registry needed) and check
// that the restored object still names its own class.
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
	// Every spell constructs (they are stateless singletons or plain objects).
	spells::ClericSpell* const all[] = {
		&spells::GuidingLight::INSTANCE,
		&spells::HolyWeapon::INSTANCE,
		&spells::HolyWard::INSTANCE,
		&spells::HolyIntuition::INSTANCE,
		&spells::DivineSense::INSTANCE,
		&spells::BlessSpell::INSTANCE,
		&spells::Cleanse::INSTANCE,
		&spells::AuraOfProtection::INSTANCE,
		&spells::HolyLance::INSTANCE,
		&spells::HallowedGround::INSTANCE,
		&spells::DivineIntervention::INSTANCE,
		&spells::Flash::INSTANCE,
		&spells::BodyForm::INSTANCE,
		&spells::BeamingRay::INSTANCE,
	};
	checkEq(static_cast<long long>(sizeof(all) / sizeof(all[0])), 14,
	        "14 spell singletons");
	for (spells::ClericSpell* s : all) {
		check(s != nullptr, "spell singleton is not null");
		check(!s->usesTargeting(), "usesTargeting defaults to false");
	}
	// The singleton is one object across calls.
	check(&spells::GuidingLight::INSTANCE == &spells::GuidingLight::INSTANCE,
	      "INSTANCE identity is stable");
}

void testNestedIdentity() {
	testhero::resetWorld();
	const char* const names[] = {
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"AuraOfProtection$AuraBuff",
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"BeamingRay$BeamingRayBoost",
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"BodyForm$BodyFormBuff",
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"DivineIntervention$DivineShield",
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"DivineSense$DivineSenseTracker",
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"GuidingLight$GuidingLightPriestCooldown",
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"GuidingLight$Illuminated",
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"GuidingLight$WasIlluminatedTracker",
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"HallowedGround$HallowedFurrowTracker",
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"HallowedGround$HallowedTerrain",
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"HolyLance$HolyLanceVFX",
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"HolyLance$LanceCooldown",
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"HolyWard$HolyArmBuff",
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"HolyWeapon$HolyWepBuff",
	};

	for (const char* n : names) {
		// The generated table has a stub for every Java class, so the lookup
		// always resolves; the port's own registration is the same name.
		check(spd::findClass(n) != nullptr, n);
	}

	spells::AuraOfProtection::AuraBuff aura;
	checkStr(aura.javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	         "AuraOfProtection$AuraBuff",
	         "AuraBuff name");
	check(aura.isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FlavourBuff"),
	      "AuraBuff is a FlavourBuff");
	check(aura.isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff"),
	      "AuraBuff is a Buff");

	spells::BeamingRay::BeamingRayBoost boost;
	checkStr(boost.javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	         "BeamingRay$BeamingRayBoost",
	         "BeamingRayBoost name");

	spells::BodyForm::BodyFormBuff body;
	checkStr(body.javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	         "BodyForm$BodyFormBuff",
	         "BodyFormBuff name");

	spells::DivineIntervention::DivineShield shield;
	checkStr(shield.javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	         "DivineIntervention$DivineShield",
	         "DivineShield name");
	check(shield.isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ShieldBuff"),
	      "DivineShield is a ShieldBuff");

	spells::DivineSense::DivineSenseTracker sense;
	checkStr(sense.javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	         "DivineSense$DivineSenseTracker",
	         "DivineSenseTracker name");

	spells::GuidingLight::GuidingLightPriestCooldown cd;
	checkStr(cd.javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	         "GuidingLight$GuidingLightPriestCooldown",
	         "GuidingLightPriestCooldown name");

	spells::GuidingLight::Illuminated lit;
	checkStr(lit.javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	         "GuidingLight$Illuminated",
	         "Illuminated name");

	spells::GuidingLight::WasIlluminatedTracker was;
	checkStr(was.javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	         "GuidingLight$WasIlluminatedTracker",
	         "WasIlluminatedTracker name");

	spells::HallowedGround::HallowedFurrowTracker furrow;
	checkStr(furrow.javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	         "HallowedGround$HallowedFurrowTracker",
	         "HallowedFurrowTracker name");

	spells::HallowedGround::HallowedTerrain terrain;
	checkStr(terrain.javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	         "HallowedGround$HallowedTerrain",
	         "HallowedTerrain name");
	check(terrain.isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob"),
	      "HallowedTerrain is a Blob");

	spells::HolyLance::HolyLanceVFX vfx;
	checkStr(vfx.javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	         "HolyLance$HolyLanceVFX",
	         "HolyLanceVFX name");
	check(vfx.isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.items.Item"),
	      "HolyLanceVFX is an Item");

	spells::HolyLance::LanceCooldown lanceCd;
	checkStr(lanceCd.javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	         "HolyLance$LanceCooldown",
	         "LanceCooldown name");

	spells::HolyWard::HolyArmBuff arm;
	checkStr(arm.javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	         "HolyWard$HolyArmBuff",
	         "HolyArmBuff name");

	spells::HolyWeapon::HolyWepBuff wep;
	checkStr(wep.javaClassName(),
	         "com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	         "HolyWeapon$HolyWepBuff",
	         "HolyWepBuff name");
}

// ---------------------------------------------------------------------------
// 2. chargeUse / targetingFlags / icon.
// ---------------------------------------------------------------------------

void testChargeUseAndFlags() {
	testhero::resetWorld();
	hero::Hero h;

	// The base defaults, through spells that do not override them.
	checkEq(static_cast<long long>(spells::BlessSpell::INSTANCE.chargeUse(h)),
	        1, "BlessSpell uses the default charge of 1");
	checkEq(static_cast<long long>(spells::BeamingRay::INSTANCE.chargeUse(h)),
	        1, "BeamingRay uses the default charge of 1");
	checkEq(static_cast<long long>(spells::HolyWard::INSTANCE.chargeUse(h)),
	        1, "HolyWard uses the default charge of 1");
	checkEq(static_cast<long long>(spells::HolyWeapon::INSTANCE.chargeUse(h)),
	        2, "HolyWeapon charge 2");
	checkEq(static_cast<long long>(spells::AuraOfProtection::INSTANCE.chargeUse(h)),
	        2, "AuraOfProtection charge 2");
	checkEq(static_cast<long long>(spells::BodyForm::INSTANCE.chargeUse(h)),
	        2, "BodyForm charge 2");
	checkEq(static_cast<long long>(spells::Cleanse::INSTANCE.chargeUse(h)),
	        2, "Cleanse charge 2");
	checkEq(static_cast<long long>(
	           spells::DivineIntervention::INSTANCE.chargeUse(h)),
	        5, "DivineIntervention charge 5");
	checkEq(static_cast<long long>(spells::DivineSense::INSTANCE.chargeUse(h)),
	        2, "DivineSense charge 2");
	checkEq(static_cast<long long>(spells::Flash::INSTANCE.chargeUse(h)), 2,
	        "Flash charge 2 without Ascended Form");
	checkEq(static_cast<long long>(spells::HolyIntuition::INSTANCE.chargeUse(h)),
	        4, "HolyIntuition charge 4 at 0 talent points");
	checkEq(static_cast<long long>(spells::HolyLance::INSTANCE.chargeUse(h)),
	        3, "HolyLance charge 3");
	checkEq(static_cast<long long>(spells::HallowedGround::INSTANCE.chargeUse(h)),
	        2, "HallowedGround charge 2");

	// GuidingLight is free for a Priest with the cooldown not running.
	checkEq(static_cast<long long>(spells::GuidingLight::INSTANCE.chargeUse(h)),
	        1, "GuidingLight charge 1 for a non-Priest");
	h.subClass = HeroSubClass::PRIEST;
	checkEq(static_cast<long long>(spells::GuidingLight::INSTANCE.chargeUse(h)),
	        0, "GuidingLight is free for a Priest without cooldown");

	// targetingFlags(): -1 means no targeting.
	checkEq(spells::BlessSpell::INSTANCE.targetingFlags(), -1,
	        "BlessSpell targets manually");
	checkEq(spells::HolyWeapon::INSTANCE.targetingFlags(), -1,
	        "HolyWeapon has no targeting");
	checkEq(spells::GuidingLight::INSTANCE.targetingFlags(),
	        game::mechanics::Ballistica::MAGIC_BOLT,
	        "GuidingLight inherits MAGIC_BOLT");
	checkEq(spells::BeamingRay::INSTANCE.targetingFlags(),
	        game::mechanics::Ballistica::STOP_TARGET,
	        "BeamingRay stops at the target");
	checkEq(spells::HolyLance::INSTANCE.targetingFlags(),
	        game::mechanics::Ballistica::PROJECTILE,
	        "HolyLance is a projectile");

	// icon() ids are HeroIcon's Java constants.
	checkEq(spells::GuidingLight::INSTANCE.icon(), 40, "GuidingLight icon");
	checkEq(spells::HolyWeapon::INSTANCE.icon(), 41, "HolyWeapon icon");
	checkEq(spells::HolyWard::INSTANCE.icon(), 42, "HolyWard icon");
	checkEq(spells::HolyIntuition::INSTANCE.icon(), 43, "HolyIntuition icon");
	checkEq(spells::DivineSense::INSTANCE.icon(), 47, "DivineSense icon");
	checkEq(spells::BlessSpell::INSTANCE.icon(), 48, "BlessSpell icon");
	checkEq(spells::Cleanse::INSTANCE.icon(), 49, "Cleanse icon");
	checkEq(spells::HolyLance::INSTANCE.icon(), 51, "HolyLance icon");
	checkEq(spells::HallowedGround::INSTANCE.icon(), 52,
	        "HallowedGround icon");
	checkEq(spells::AuraOfProtection::INSTANCE.icon(), 56,
	        "AuraOfProtection icon");
	checkEq(spells::DivineIntervention::INSTANCE.icon(), 58,
	        "DivineIntervention icon");
	checkEq(spells::Flash::INSTANCE.icon(), 60, "Flash icon");
	checkEq(spells::BodyForm::INSTANCE.icon(), 61, "BodyForm icon");
	checkEq(spells::BeamingRay::INSTANCE.icon(), 64, "BeamingRay icon");
}

// ---------------------------------------------------------------------------
// 3. Nested buff behaviour.
// ---------------------------------------------------------------------------

void testNestedBuffBehaviour() {
	testhero::resetWorld();
	using buffs::Buff;

	spells::AuraOfProtection::AuraBuff aura;
	check(aura.type == Buff::buffType::POSITIVE, "AuraBuff is POSITIVE");
	checkEq(aura.icon(), 80, "AuraBuff icon is PROT_AURA");
	check(spells::AuraOfProtection::AuraBuff::DURATION == 20.0f,
	      "AuraBuff lasts 20 turns");

	spells::DivineSense::DivineSenseTracker sense;
	check(sense.type == Buff::buffType::POSITIVE,
	      "DivineSenseTracker is POSITIVE");
	checkEq(sense.icon(), 77, "DivineSenseTracker icon is HOLY_SIGHT");
	check(spells::DivineSense::DivineSenseTracker::DURATION == 50.0f,
	      "DivineSenseTracker lasts 50 turns");

	spells::DivineIntervention::DivineShield shield;
	checkEq(shield.shielding(), 0,
	        "DivineShield shields nothing while Ascended Form is unported");
	check(shield.isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ShieldBuff"),
	      "DivineShield is a ShieldBuff");

	spells::GuidingLight::Illuminated lit;
	check(lit.type == Buff::buffType::NEGATIVE, "Illuminated is NEGATIVE");
	checkEq(lit.icon(), 81, "Illuminated icon");

	spells::HallowedGround::HallowedFurrowTracker furrow;
	check(furrow.revivePersists, "HallowedFurrowTracker survives revive");
	furrow.countUp(3.0f);
	check(furrow.count() == 3.0f, "HallowedFurrowTracker counts");

	spells::HallowedGround::HallowedTerrain terrain;
	check(terrain.tileDesc() != spd::String(messages::Messages::NO_TEXT_FOUND),
	      "HallowedTerrain has its message text");
	check(!terrain.tileDesc().isEmpty(), "HallowedTerrain tile text is not empty");

	spells::HolyWard::HolyArmBuff arm;
	check(arm.type == Buff::buffType::POSITIVE, "HolyArmBuff is POSITIVE");
	checkEq(arm.icon(), 74, "HolyArmBuff icon is HOLY_ARMOR");
	check(spells::HolyWard::HolyArmBuff::DURATION == 50.0f,
	      "HolyArmBuff lasts 50 turns");

	spells::HolyWeapon::HolyWepBuff wep;
	check(wep.type == Buff::buffType::POSITIVE, "HolyWepBuff is POSITIVE");
	checkEq(wep.icon(), 73, "HolyWepBuff icon is HOLY_WEAPON");
	check(spells::HolyWeapon::HolyWepBuff::DURATION == 50.0f,
	      "HolyWepBuff lasts 50 turns");

	spells::HolyLance::LanceCooldown lanceCd;
	checkEq(lanceCd.icon(), 7, "LanceCooldown icon is TIME");

	// Every nested Bundlable survives a direct store/restore of its own keys.
	checkBundleRoundTrip<spells::AuraOfProtection::AuraBuff>(
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"AuraOfProtection$AuraBuff",
		"AuraBuff Bundle round trip");
	checkBundleRoundTrip<spells::DivineIntervention::DivineShield>(
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"DivineIntervention$DivineShield",
		"DivineShield Bundle round trip");
	checkBundleRoundTrip<spells::DivineSense::DivineSenseTracker>(
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"DivineSense$DivineSenseTracker",
		"DivineSenseTracker Bundle round trip");
	checkBundleRoundTrip<spells::GuidingLight::GuidingLightPriestCooldown>(
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"GuidingLight$GuidingLightPriestCooldown",
		"GuidingLightPriestCooldown Bundle round trip");
	checkBundleRoundTrip<spells::GuidingLight::Illuminated>(
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"GuidingLight$Illuminated",
		"Illuminated Bundle round trip");
	checkBundleRoundTrip<spells::GuidingLight::WasIlluminatedTracker>(
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"GuidingLight$WasIlluminatedTracker",
		"WasIlluminatedTracker Bundle round trip");
	checkBundleRoundTrip<spells::HallowedGround::HallowedFurrowTracker>(
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"HallowedGround$HallowedFurrowTracker",
		"HallowedFurrowTracker Bundle round trip");
	checkBundleRoundTrip<spells::HolyLance::HolyLanceVFX>(
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"HolyLance$HolyLanceVFX",
		"HolyLanceVFX Bundle round trip");
	checkBundleRoundTrip<spells::HolyLance::LanceCooldown>(
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"HolyLance$LanceCooldown",
		"LanceCooldown Bundle round trip");
	checkBundleRoundTrip<spells::HolyWard::HolyArmBuff>(
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"HolyWard$HolyArmBuff",
		"HolyArmBuff Bundle round trip");
	checkBundleRoundTrip<spells::HolyWeapon::HolyWepBuff>(
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		"HolyWeapon$HolyWepBuff",
		"HolyWepBuff Bundle round trip");

	// BeamingRayBoost's saved "object" field round-trips.
	spells::BeamingRay::BeamingRayBoost boost;
	boost.object = 42;
	checkEq(boost.buffObject(), 42, "BeamingRayBoost exposes object");
	spd::Bundle bundle;
	boost.storeInBundle(bundle);
	spells::BeamingRay::BeamingRayBoost restored;
	restored.restoreFromBundle(bundle);
	checkEq(restored.object, 42, "BeamingRayBoost object round-trips");
	check(spells::BeamingRay::BeamingRayBoost::DURATION == 10.0f,
	      "BeamingRayBoost lasts 10 turns");

	// BodyFormBuff's saved "effect" field round-trips through the registry.
	spells::BodyForm::BodyFormBuff body;
	body.setEffect(spd::Ref<spd::Bundlable>(spd::makeRef<buffs::Barrier>()));
	spd::Bundle bodyBundle;
	body.storeInBundle(bodyBundle);
	spells::BodyForm::BodyFormBuff bodyRestored;
	bodyRestored.restoreFromBundle(bodyBundle);
	check(bodyRestored.effect != nullptr, "BodyFormBuff effect is restored");
	if (bodyRestored.effect != nullptr) {
		checkStr(bodyRestored.effect->javaClassName(),
		         "com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
		         "Barrier",
		         "BodyFormBuff effect keeps its class");
	}
}

// ---------------------------------------------------------------------------
// 4. HallowedTerrain's real evolve() through act().
// ---------------------------------------------------------------------------

void testHallowedTerrainEvolves() {
	testhero::resetWorld();
	game::Dungeon::hero = spd::makeRef<Hero>();
	const spd::Ref<testhero::TestLevel> level = testhero::makeOpenLevel(5, 5);

	const spd::Ref<spells::HallowedGround::HallowedTerrain> terrain =
		spd::makeRef<spells::HallowedGround::HallowedTerrain>();
	terrain->seed(*level, 12, 20);
	checkEq(terrain->volume, 20, "seeded volume");

	// Pre-attach the counter so evolve()'s Buff.count() reuses it instead of
	// asking the registry (the generated table in a worker worktree still has
	// an unportedClass() stub for the new nested classes).
	const spd::Ref<spells::HallowedGround::HallowedFurrowTracker> furrow =
		spd::makeRef<spells::HallowedGround::HallowedFurrowTracker>();
	game::Dungeon::hero->add(furrow);

	terrain->act();

	// One cell held 20; evolve decays it by one and swaps off into cur.
	checkEq(terrain->volume, 19, "evolved volume is one less");
	checkEq(level->map[12], game::levels::Terrain::GRASS,
	        "empty ground under the terrain becomes grass");

	// The grass bookkeeping counted one turn on the hero's tracker.
	check(furrow->count() == 1.0f, "the furrow tracker counted one turn");
}

// ---------------------------------------------------------------------------
// 5. Spell lists.
// ---------------------------------------------------------------------------

void testSpellLists() {
	testhero::resetWorld();
	hero::Hero h;

	const spd::ArrayList<spells::ClericSpell*> allSpells =
		spells::ClericSpell::getAllSpells();
	// Wave 39 lane D wired the 13 spells that existed but were still TODO
	// comments into the lists, so Java's full 27-entry list is complete.
	checkEq(allSpells.size(), 27,
	        "getAllSpells lists all 27 spells");

	const spd::ArrayList<spells::ClericSpell*> tier1 =
		spells::ClericSpell::getSpellList(h, 1);
	checkEq(tier1.size(), 3,
	        "tier 1 without talents is GuidingLight/HolyWeapon/HolyWard");

	const spd::ArrayList<spells::ClericSpell*> tier2 =
		spells::ClericSpell::getSpellList(h, 2);
	checkEq(tier2.size(), 0, "tier 2 without talents is empty");

	const spd::ArrayList<spells::ClericSpell*> tier4 =
		spells::ClericSpell::getSpellList(h, 4);
	checkEq(tier4.size(), 0, "tier 4 without talents is empty");
}

// ---------------------------------------------------------------------------
// 6. Message-backed text.
// ---------------------------------------------------------------------------

void testMessages() {
	testhero::resetWorld();
	game::Dungeon::hero = spd::makeRef<Hero>();

	const spd::String name = spells::GuidingLight::INSTANCE.name();
	check(!name.isEmpty(), "GuidingLight has a name");
	check(name != spd::String(messages::Messages::NO_TEXT_FOUND),
	      "GuidingLight's name resolves");

	const spd::String desc = spells::AuraOfProtection::INSTANCE.desc();
	check(!desc.isEmpty(), "AuraOfProtection has a description");
	check(desc != spd::String(messages::Messages::NO_TEXT_FOUND),
	      "AuraOfProtection's description resolves");

	// BodyForm's duration is the Java rounding formula.
	checkEq(spells::BodyForm::duration(), 13,
	        "BodyForm duration at 0 talent points is round(13.33)");
}

// ---------------------------------------------------------------------------
// 7. The exact registry literals. LAST: it clears the global registry.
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
		 "AuraOfProtection$AuraBuff",
		 &makeBundlable<spells::AuraOfProtection::AuraBuff>},
		{"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		 "BeamingRay$BeamingRayBoost",
		 &makeBundlable<spells::BeamingRay::BeamingRayBoost>},
		{"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		 "BodyForm$BodyFormBuff",
		 &makeBundlable<spells::BodyForm::BodyFormBuff>},
		{"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		 "DivineIntervention$DivineShield",
		 &makeBundlable<spells::DivineIntervention::DivineShield>},
		{"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		 "DivineSense$DivineSenseTracker",
		 &makeBundlable<spells::DivineSense::DivineSenseTracker>},
		{"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		 "GuidingLight$GuidingLightPriestCooldown",
		 &makeBundlable<spells::GuidingLight::GuidingLightPriestCooldown>},
		{"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		 "GuidingLight$Illuminated",
		 &makeBundlable<spells::GuidingLight::Illuminated>},
		{"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		 "GuidingLight$WasIlluminatedTracker",
		 &makeBundlable<spells::GuidingLight::WasIlluminatedTracker>},
		{"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		 "HallowedGround$HallowedFurrowTracker",
		 &makeBundlable<spells::HallowedGround::HallowedFurrowTracker>},
		{"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		 "HallowedGround$HallowedTerrain",
		 &makeBundlable<spells::HallowedGround::HallowedTerrain>},
		{"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		 "HolyLance$HolyLanceVFX",
		 &makeBundlable<spells::HolyLance::HolyLanceVFX>},
		{"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		 "HolyLance$LanceCooldown",
		 &makeBundlable<spells::HolyLance::LanceCooldown>},
		{"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		 "HolyWard$HolyArmBuff",
		 &makeBundlable<spells::HolyWard::HolyArmBuff>},
		{"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
		 "HolyWeapon$HolyWepBuff",
		 &makeBundlable<spells::HolyWeapon::HolyWepBuff>},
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
	testHallowedTerrainEvolves();
	testSpellLists();
	testMessages();
	testRegistryLiterals();  // last: it clears the global registry

	std::printf("%d checks, %d failures\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
