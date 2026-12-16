// SPD-MCU -- Wave 39 lane D: hero powers.
//
// WHAT THIS PINS
//  * ClericSpell's spell lists: Java's full 27-entry getAllSpells() order and
//    the per-tier getSpellList() gating (talent and subclass branches).
//  * The AscendedForm$AscendBuff integration in the spells: Flash's charge
//    grows with flashCasts, DivineIntervention refuses a second cast while
//    divineInverventionCast is set.
//  * Armor charge spending in the armor abilities: ArmorAbility::use's
//    no-targeting branch reaches activate(), which now really subtracts
//    chargeUse from ClassArmor.charge and advances the hero's time.
//  * The talent icon tints (noosa Image is real now) and FOCUSED_MEAL's
//    Duelist MeleeWeapon$Charger branch.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>

#include "HeroFixture.h"
#include "TestLevel.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Haste.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Recharging.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/SwarmIntelTracker.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/cleric/AscendedForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/cleric/Trinity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/huntress/NaturesPower.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/warrior/Endure.h"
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/WarriorArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/watabou/noosa/Image.h"

namespace {

namespace game =
	spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace hero = actors::hero;
namespace abilities = hero::abilities;
namespace cleric = abilities::cleric;
namespace huntress = abilities::huntress;
namespace warrior = abilities::warrior;
namespace spells = hero::spells;
namespace buffs = actors::buffs;
namespace mobs = actors::mobs;
namespace talent = hero::talent;
namespace items = game::items;
namespace noosa = spd::game::com::watabou::noosa;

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

void giveTalent(Hero& h, Talent t, int32_t points) {
	if (h.talents.isEmpty()) {
		h.talents.add(spd::LinkedHashMap<Talent, int32_t>());
	}
	h.talents.get(0).put(t, points);
}

const char* const kAscendBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"AscendedForm$AscendBuff";

// ---------------------------------------------------------------------------
// 1. ClericSpell's spell lists.
// ---------------------------------------------------------------------------

bool hasSpell(const spd::ArrayList<spells::ClericSpell*>& list,
              spells::ClericSpell& spell) {
	for (spells::ClericSpell* s : list) {
		if (s == &spell) return true;
	}
	return false;
}

// The spell singletons are typed references; widen one for comparison with a
// ClericSpell* list entry.
spells::ClericSpell* asClericSpell(spells::ClericSpell& spell) {
	return &spell;
}

void testAllSpellsOrder() {
	const spd::Ref<Hero> h = makeHero();

	const spd::ArrayList<spells::ClericSpell*> all =
		spells::ClericSpell::getAllSpells();
	checkEq(all.size(), 27, "getAllSpells lists all 27 spells");

	// Java's getAllSpells() declaration order (ClericSpell.java:209-239).
	spells::ClericSpell* const want[] = {
		&spells::GuidingLight::INSTANCE,
		&spells::HolyWeapon::INSTANCE,
		&spells::HolyWard::INSTANCE,
		&spells::HolyIntuition::INSTANCE,
		&spells::ShieldOfLight::INSTANCE,
		&spells::RecallInscription::INSTANCE,
		&spells::Sunray::INSTANCE,
		&spells::DivineSense::INSTANCE,
		&spells::BlessSpell::INSTANCE,
		&spells::Cleanse::INSTANCE,
		&spells::Radiance::INSTANCE,
		&spells::Smite::INSTANCE,
		&spells::LayOnHands::INSTANCE,
		&spells::AuraOfProtection::INSTANCE,
		&spells::WallOfLight::INSTANCE,
		&spells::HolyLance::INSTANCE,
		&spells::HallowedGround::INSTANCE,
		&spells::MnemonicPrayer::INSTANCE,
		&spells::DivineIntervention::INSTANCE,
		&spells::Judgement::INSTANCE,
		&spells::Flash::INSTANCE,
		&spells::BodyForm::INSTANCE,
		&spells::MindForm::INSTANCE,
		&spells::SpiritForm::INSTANCE,
		&spells::BeamingRay::INSTANCE,
		&spells::LifeLinkSpell::INSTANCE,
		&spells::Stasis::INSTANCE,
	};
	for (int32_t i = 0; i < 27; ++i) {
		checkEq(reinterpret_cast<long long>(all.get(i)),
		        reinterpret_cast<long long>(want[i]),
		        "getAllSpells entry matches Java's order");
	}

	// Nothing is duplicated.
	for (int32_t i = 0; i < all.size(); ++i) {
		for (int32_t j = i + 1; j < all.size(); ++j) {
			check(all.get(i) != all.get(j),
			      "getAllSpells has no duplicate entries");
		}
	}
	(void)h;
}

void testSpellListTiers() {
	const spd::Ref<Hero> h = makeHero();

	// Tier 1 without talents: the three starting spells.
	checkEq(spells::ClericSpell::getSpellList(*h, 1).size(), 3,
	        "tier 1 without talents is GuidingLight/HolyWeapon/HolyWard");

	// Holy Intuition and Shield of Light are talent-gated.
	giveTalent(*h, Talent::HOLY_INTUITION, 1);
	giveTalent(*h, Talent::SHIELD_OF_LIGHT, 1);
	const spd::ArrayList<spells::ClericSpell*> tier1 =
		spells::ClericSpell::getSpellList(*h, 1);
	checkEq(tier1.size(), 5, "tier 1 with both talents has 5 spells");
	check(hasSpell(tier1, spells::HolyIntuition::INSTANCE),
	      "tier 1 includes HolyIntuition");
	check(hasSpell(tier1, spells::ShieldOfLight::INSTANCE),
	      "tier 1 includes ShieldOfLight");

	// Tier 2: Recall Inscription before Sunray, then Divine Sense and Bless.
	checkEq(spells::ClericSpell::getSpellList(*h, 2).size(), 0,
	        "tier 2 without talents is empty");
	giveTalent(*h, Talent::RECALL_INSCRIPTION, 1);
	giveTalent(*h, Talent::SUNRAY, 1);
	giveTalent(*h, Talent::DIVINE_SENSE, 1);
	giveTalent(*h, Talent::BLESS, 1);
	const spd::ArrayList<spells::ClericSpell*> tier2 =
		spells::ClericSpell::getSpellList(*h, 2);
	checkEq(tier2.size(), 4, "tier 2 with all talents has 4 spells");
	check(tier2.get(0) == asClericSpell(spells::RecallInscription::INSTANCE),
	      "tier 2 starts with RecallInscription");
	check(tier2.get(1) == asClericSpell(spells::Sunray::INSTANCE),
	      "tier 2 then Sunray");
	check(tier2.get(2) == asClericSpell(spells::DivineSense::INSTANCE),
	      "tier 2 then DivineSense");
	check(tier2.get(3) == asClericSpell(spells::BlessSpell::INSTANCE),
	      "tier 2 ends with BlessSpell");

	// Tier 3: the subclass spell comes first.
	h->subClass = hero::HeroSubClass::PRIEST;
	check(spells::ClericSpell::getSpellList(*h, 3).get(0) ==
	          asClericSpell(spells::Radiance::INSTANCE),
	      "Priest's tier 3 starts with Radiance");
	h->subClass = hero::HeroSubClass::PALADIN;
	check(spells::ClericSpell::getSpellList(*h, 3).get(0) ==
	          asClericSpell(spells::Smite::INSTANCE),
	      "Paladin's tier 3 starts with Smite");
	h->subClass = hero::HeroSubClass::NONE;
	checkEq(spells::ClericSpell::getSpellList(*h, 3).size(), 0,
	        "no-subclass tier 3 without talents is empty");

	// Tier 3 talents.
	giveTalent(*h, Talent::CLEANSE, 1);
	giveTalent(*h, Talent::HOLY_LANCE, 1);
	giveTalent(*h, Talent::HALLOWED_GROUND, 1);
	giveTalent(*h, Talent::MNEMONIC_PRAYER, 1);
	giveTalent(*h, Talent::LAY_ON_HANDS, 1);
	giveTalent(*h, Talent::AURA_OF_PROTECTION, 1);
	giveTalent(*h, Talent::WALL_OF_LIGHT, 1);
	giveTalent(*h, Talent::DIVINE_INTERVENTION, 1);
	giveTalent(*h, Talent::JUDGEMENT, 1);
	giveTalent(*h, Talent::FLASH, 1);
	giveTalent(*h, Talent::BODY_FORM, 1);
	giveTalent(*h, Talent::MIND_FORM, 1);
	giveTalent(*h, Talent::SPIRIT_FORM, 1);
	giveTalent(*h, Talent::BEAMING_RAY, 1);
	giveTalent(*h, Talent::LIFE_LINK, 1);
	giveTalent(*h, Talent::STASIS, 1);

	const spd::ArrayList<spells::ClericSpell*> tier3 =
		spells::ClericSpell::getSpellList(*h, 3);
	checkEq(tier3.size(), 7, "tier 3 with all talents has 7 spells");
	check(hasSpell(tier3, spells::MnemonicPrayer::INSTANCE),
	      "tier 3 includes MnemonicPrayer");
	check(hasSpell(tier3, spells::LayOnHands::INSTANCE),
	      "tier 3 includes LayOnHands");
	check(hasSpell(tier3, spells::WallOfLight::INSTANCE),
	      "tier 3 includes WallOfLight");

	const spd::ArrayList<spells::ClericSpell*> tier4 =
		spells::ClericSpell::getSpellList(*h, 4);
	checkEq(tier4.size(), 9, "tier 4 with all talents has 9 spells");
	check(hasSpell(tier4, spells::Judgement::INSTANCE),
	      "tier 4 includes Judgement");
	check(hasSpell(tier4, spells::MindForm::INSTANCE),
	      "tier 4 includes MindForm");
	check(hasSpell(tier4, spells::SpiritForm::INSTANCE),
	      "tier 4 includes SpiritForm");
	check(hasSpell(tier4, spells::LifeLinkSpell::INSTANCE),
	      "tier 4 includes LifeLinkSpell");
	check(hasSpell(tier4, spells::Stasis::INSTANCE),
	      "tier 4 includes Stasis");
}

// ---------------------------------------------------------------------------
// 2. AscendBuff integration in the spells.
// ---------------------------------------------------------------------------

void testAscendBuffIntegration() {
	const spd::Ref<Hero> h = makeHero();

	// Flash: charge is 2 plus flashCasts while Ascended Form is active.
	checkBits(spells::Flash::INSTANCE.chargeUse(*h), 2.0f,
	          "Flash costs 2 without AscendBuff");
	buffs::Buff::affect<cleric::AscendBuff>(h->shared_from_this(),
	                                        kAscendBuff);
	const spd::Ref<cleric::AscendBuff> ascend =
		std::static_pointer_cast<cleric::AscendBuff>(h->buff(kAscendBuff));
	check(ascend != nullptr, "AscendBuff attached");
	ascend->flashCasts = 3;
	checkBits(spells::Flash::INSTANCE.chargeUse(*h), 5.0f,
	          "Flash costs 2 + flashCasts with AscendBuff");

	// DivineIntervention cannot be cast twice per Ascended Form.
	giveTalent(*h, Talent::DIVINE_INTERVENTION, 1);
	ascend->divineInverventionCast = false;
	check(spells::DivineIntervention::INSTANCE.canCast(*h),
	      "DivineIntervention can cast before the flag");
	ascend->divineInverventionCast = true;
	check(!spells::DivineIntervention::INSTANCE.canCast(*h),
	      "DivineIntervention refuses after divineInverventionCast");
	ascend->divineInverventionCast = false;

	// Judgement's description folds spellCasts into the damage range.
	ascend->spellCasts = 3;
	giveTalent(*h, Talent::JUDGEMENT, 1);
	const spd::String desc = spells::Judgement::INSTANCE.desc();
	check(!desc.isEmpty(), "Judgement desc resolves");
	// base = 5 + 5*1 = 10; total = 10 + round(10*3/3) = 20.
	check(desc.contains(spd::String("20")),
	      "Judgement desc carries the spellCasts-boosted total");
}

// ---------------------------------------------------------------------------
// 3. Armor charge spending.
// ---------------------------------------------------------------------------

void testArmorChargeSpending() {
	const spd::Ref<Hero> h = makeHero();
	const spd::Ref<items::armor::WarriorArmor> armor =
		spd::makeRef<items::armor::WarriorArmor>();

	// Endure: Java charges 50 and spends 3 turns.
	armor->charge = 100.0f;
	const spd::Ref<warrior::Endure> endure = spd::makeRef<warrior::Endure>();
	endure->use(*armor, *h);
	checkBits(armor->charge, 50.0f, "Endure spends 50 charge");
	check(h->buff("com.shatteredpixel.shatteredpixeldungeon.actors.hero."
	              "abilities.warrior.Endure$EndureTracker") != nullptr,
	      "Endure attaches its tracker");
	checkBits(h->cooldown(), actors::Actor::TICK * 3.0f,
	          "Endure spends 3 turns");

	// Nature's Power: 35 charge and a fresh 2-extension tracker.
	armor->charge = 100.0f;
	const spd::Ref<huntress::NaturesPower> nature =
		spd::makeRef<huntress::NaturesPower>();
	nature->use(*armor, *h);
	checkBits(armor->charge, 65.0f, "NaturesPower spends 35 charge");
	const spd::Ref<huntress::naturesPowerTracker> tracker =
		std::static_pointer_cast<huntress::naturesPowerTracker>(
			h->buff("com.shatteredpixel.shatteredpixeldungeon.actors.hero."
			        "abilities.huntress.NaturesPower$naturesPowerTracker"));
	check(tracker != nullptr, "NaturesPower attaches its tracker");
	checkEq(tracker != nullptr ? tracker->extensionsLeft : -1, 2,
	        "NaturesPower resets extensionsLeft to 2");

	// Ascended Form: 50 charge, a fresh 30-point shield and one turn.
	armor->charge = 100.0f;
	const spd::Ref<cleric::AscendedForm> form =
		spd::makeRef<cleric::AscendedForm>();
	form->use(*armor, *h);
	checkBits(armor->charge, 50.0f, "AscendedForm spends 50 charge");
	const spd::Ref<cleric::AscendBuff> fresh =
		std::static_pointer_cast<cleric::AscendBuff>(h->buff(kAscendBuff));
	check(fresh != nullptr, "AscendedForm attaches AscendBuff");
	checkEq(fresh != nullptr ? fresh->shielding() : -1, 30,
	        "AscendedForm shields 30");
	checkEq(fresh != nullptr ? fresh->left : -1, 10,
	        "AscendedForm resets the duration");

	// Heroic Energy reduces the charge cost.
	giveTalent(*h, Talent::HEROIC_ENERGY, 4);
	const float use = endure->chargeUse(*h);
	checkBits(use, 50.0f * 0.6f, "Heroic Energy 4 reduces charge use by 40%");
}

// ---------------------------------------------------------------------------
// 4. Talent icon tints and the Duelist FOCUSED_MEAL branch.
// ---------------------------------------------------------------------------

void testTalentTints() {
	const spd::Ref<buffs::Haste> haste = spd::makeRef<buffs::Haste>();
	noosa::Image icon;
	haste->tintIcon(icon);
	checkBits(icon.rm, 1.0f, "Haste tint red");
	checkBits(icon.gm, 0.8f, "Haste tint green");
	checkBits(icon.bm, 0.0f, "Haste tint blue");

	const spd::Ref<buffs::Poison> poison = spd::makeRef<buffs::Poison>();
	noosa::Image poisonIcon;
	poison->tintIcon(poisonIcon);
	checkBits(poisonIcon.rm, 0.6f, "Poison tint red");
	checkBits(poisonIcon.gm, 0.2f, "Poison tint green");
	checkBits(poisonIcon.bm, 0.6f, "Poison tint blue");

	const spd::Ref<buffs::Recharging> recharging =
		spd::makeRef<buffs::Recharging>();
	noosa::Image rechargeIcon;
	recharging->tintIcon(rechargeIcon);
	checkBits(rechargeIcon.rm, 1.0f, "Recharging tint red");
	checkBits(rechargeIcon.gm, 1.0f, "Recharging tint green");
	checkBits(rechargeIcon.bm, 0.0f, "Recharging tint blue");

	const spd::Ref<talent::SwiftEquipCooldown> swift =
		spd::makeRef<talent::SwiftEquipCooldown>();
	noosa::Image swiftIcon;
	swift->tintIcon(swiftIcon);
	checkBits(swiftIcon.rm, 0.35f, "SwiftEquip first-use tint");
	swift->secondUse = true;
	noosa::Image swiftIcon2;
	swift->tintIcon(swiftIcon2);
	checkBits(swiftIcon2.rm, 0.85f, "SwiftEquip second-use tint");

	// SwarmIntelTracker dims with no alert range and restores otherwise.
	// alertRange is private, so it is set through its own save key.
	const spd::Ref<buffs::SwarmIntelTracker> swarm =
		spd::makeRef<buffs::SwarmIntelTracker>();
	noosa::Image swarmIcon;
	swarm->tintIcon(swarmIcon);
	checkBits(swarmIcon.rm, 0.5f, "SwarmIntel dims at range 0");
	spd::Bundle alert;
	swarm->storeInBundle(alert);
	alert.putInt(buffs::SwarmIntelTracker::ALERT_RANGE, 3);
	swarm->restoreFromBundle(alert);
	noosa::Image swarmIcon2;
	swarm->tintIcon(swarmIcon2);
	checkBits(swarmIcon2.rm, 1.0f, "SwarmIntel restores colour with range");
}

void testFocusedMealCharger() {
	const spd::Ref<Hero> h = makeHero();
	h->heroClass = hero::HeroClass::DUELIST;
	h->lvl = 10;  // Charger cap = min(8, 2 + (10-1)/3) = 5
	giveTalent(*h, Talent::FOCUSED_MEAL, 2);

	const spd::Ref<items::Item> food = spd::makeRef<items::Item>();
	talent::onFoodEaten(*h, 100.0f, *food);

	const spd::Ref<buffs::Buff> charger = h->buff(
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
		"MeleeWeapon$Charger");
	check(charger != nullptr, "FOCUSED_MEAL attaches MeleeWeapon$Charger");
	if (charger != nullptr) {
		// gainCharge((2+1)/3 = 1) turns one whole charge.
		spd::Bundle saved;
		charger->storeInBundle(saved);
		checkEq(saved.getInt("charges"), 3,
		        "FOCUSED_MEAL charged the warden's weapon once");
	}
}

// ---------------------------------------------------------------------------
// 5. The Sucker Punch talent branch (the Mob type test is decidable).
// ---------------------------------------------------------------------------

void testSuckerPunch() {
	const spd::Ref<Hero> h = makeHero();
	testhero::makeOpenLevel(9, 9);
	h->pos = 40;
	h->invisible = 1;  // surprisedBy() needs stealth or an unseen hero
	giveTalent(*h, Talent::SUCKER_PUNCH, 2);

	const spd::Ref<mobs::Rat> rat = spd::makeRef<mobs::Rat>();
	rat->pos = 41;
	actors::Actor::add(rat);

	// IntRange(2, 2) is always 2, so the bonus is exact.
	checkEq(talent::onAttackProc(*h, *rat, 5), 7,
	        "Sucker Punch adds its damage bonus");
	check(rat->buff(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	          "SuckerPunchTracker") != nullptr,
	      "Sucker Punch attaches its tracker");

	// The tracker blocks a second bonus on the same enemy.
	checkEq(talent::onAttackProc(*h, *rat, 5), 5,
	        "Sucker Punch does not stack");

	// Hero::heroDamageIntRange is real: without the clover it is
	// NormalIntRange over the bounds.
	for (int i = 0; i < 16; ++i) {
		const int32_t d = Hero::heroDamageIntRange(3, 5);
		check(d >= 3 && d <= 5, "heroDamageIntRange stays within bounds");
	}

	h->invisible = 0;
}

// ---------------------------------------------------------------------------
// 6. ArmorAbility::targetedPos is the Ballistica collision.
// ---------------------------------------------------------------------------

class TestArmorAbility : public abilities::ArmorAbility {
public:
	const char* javaClassName() const override {
		return "com.testwave39.TestArmorAbility";
	}
	std::vector<Talent> talents() override { return {Talent::HEROIC_ENERGY}; }

protected:
	void activate(items::armor::ClassArmor& armor, Hero& target,
	              int32_t cell) override {
		(void)armor;
		(void)target;
		(void)cell;
	}
};

void testArmorAbilityTargetedPos() {
	const spd::Ref<Hero> h = makeHero();
	const spd::Ref<testhero::TestLevel> level = testhero::makeOpenLevel(9, 9);
	h->pos = 40;  // row 4, column 4
	level->heroFOV.assign(static_cast<size_t>(level->length()), 0);

	const spd::Ref<TestArmorAbility> ab = spd::makeRef<TestArmorAbility>();
	// An open-cell target: the ray collides with the target itself.
	checkEq(ab->targetedPos(*h, 42), 42,
	        "targetedPos returns the Ballistica collision cell");

	// A wall at row 4 column 7 makes the ray collide with the cell before
	// it (Ballistica's STOP_SOLID rule).
	const char* const rows[9] = {
		".........", ".........", ".........", ".........", ".......#.",
		".........", ".........", ".........", ".........",
	};
	testhero::applyMap(*level, rows);
	level->heroFOV.assign(static_cast<size_t>(level->length()), 0);
	checkEq(ab->targetedPos(*h, 44), 42,
	        "targetedPos stops one cell before a wall");
}

}  // namespace

int main() {
	testAllSpellsOrder();
	testSpellListTiers();
	testAscendBuffIntegration();
	testArmorChargeSpending();
	testTalentTints();
	testFocusedMealCharger();
	testSuckerPunch();
	testArmorAbilityTargetedPos();

	std::printf("%d checks, %d failures\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
