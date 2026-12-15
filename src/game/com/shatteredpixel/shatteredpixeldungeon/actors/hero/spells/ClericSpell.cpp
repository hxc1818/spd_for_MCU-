// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. ClericSpell (SPN v4.0.3), implementation. ClericSpell.h owns the
// port's scope, its representation decisions and its TODOs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/ClericSpell.h"

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/AuraOfProtection.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/BeamingRay.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/BlessSpell.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/BodyForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Cleanse.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/DivineIntervention.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/DivineSense.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Flash.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/GuidingLight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/HallowedGround.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/HolyIntuition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/HolyLance.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/HolyWard.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/HolyWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace spells {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.ClericSpell";

const char* const kBarrier =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barrier";
const char* const kSatiatedSpellsTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"SatiatedSpellsTracker";
const char* const kAscendBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"AscendedForm$AscendBuff";
const char* const kHolyWepBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"HolyWeapon$HolyWepBuff";
const char* const kHolyArmBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"HolyWard$HolyArmBuff";
const char* const kPowerBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"PowerOfMany$PowerBuff";
const char* const kLifeLinkSpellBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"LifeLinkSpell$LifeLinkSpellBuff";

// Loud refusal for a dependency that has no port yet (same policy as the
// registry's unportedClass()).
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Java dereferences Dungeon.hero directly; the port keeps that NPE loud.
Hero& requireHero(const char* where) {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.hero is null", where);
	}
	return *Dungeon::hero;
}

// Buff::affect takes a Ref<Char> (Char is Ref-owned). An unmanaged Hero has
// no shared owner, so refuse first -- the FrostBomb.cpp convention.
spd::Ref<Char> charRef(Char& ch, const char* where) {
	spd::Ref<Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner, so Buff::affect cannot take a "
			"Ref<Char>",
			where, ch.javaClassName());
	}
	return ref;
}

// Java: PowerOfMany.getPoweredAlly() (PowerOfMany.java:192-199), reproduced
// because PowerOfMany is unported and the body only needs the PowerBuff name.
spd::Ref<Char> poweredAlly() {
	for (const spd::Ref<Actor>& a : Actor::chars()) {
		Char* const ch = a->asChar();
		if (ch != nullptr && ch->buff(kPowerBuff) != nullptr) {
			return charRef(*ch, "ClericSpell::onSpellCast(PowerOfMany)");
		}
	}
	return nullptr;
}

}  // namespace

// ---------------------------------------------------------------------------
// Defaults (:44-74).
// ---------------------------------------------------------------------------

// Java (:44-46).
float ClericSpell::chargeUse(Hero& hero) {
	(void)hero;
	return 1.0f;
}

// Java (:48-50).
bool ClericSpell::canCast(Hero& hero) {
	(void)hero;
	return true;
}

// Java (:52-54).
spd::String ClericSpell::name() {
	return messages::Messages::get(messageClass(), "name");
}

// Java (:56-58).
spd::String ClericSpell::shortDesc() {
	Hero& hero = requireHero("ClericSpell::shortDesc");
	return messages::Messages::get(messageClass(), "short_desc") + " " +
	       messages::Messages::get(
		       messageClass(), "charge_cost",
		       static_cast<int32_t>(chargeUse(hero)));
}

// Java (:60-62).
spd::String ClericSpell::desc() {
	Hero& hero = requireHero("ClericSpell::desc");
	return messages::Messages::get(messageClass(), "desc") + "\n\n" +
	       messages::Messages::get(
		       messageClass(), "charge_cost",
		       static_cast<int32_t>(chargeUse(hero)));
}

// Java (:64-66).
bool ClericSpell::usesTargeting() {
	return false;
}

// Java (:68-70): -1 for no targeting.
int32_t ClericSpell::targetingFlags() {
	return -1;
}

// Java (:72-74).
int32_t ClericSpell::icon() {
	return HERO_ICON_NONE;
}

// ---------------------------------------------------------------------------
// onSpellCast (:76-102).
// ---------------------------------------------------------------------------

void ClericSpell::onSpellCast(items::artifacts::HolyTome& tome, Hero& hero) {
	// Java (:77): Invisibility.dispel();
	buffs::Invisibility::dispel();

	// Java (:78-86): the Satiated Spells barrier.
	if (hero.hasTalent(Talent::SATIATED_SPELLS) &&
	    hero.buff(kSatiatedSpellsTracker) != nullptr) {
		const int32_t amount =
			1 + 2 * hero.pointsInTalent(Talent::SATIATED_SPELLS);
		buffs::Buff::affect<buffs::Barrier>(
			charRef(hero, "ClericSpell::onSpellCast"), kBarrier)
			->setShield(amount);

		const spd::Ref<Char> ally = poweredAlly();
		if (ally != nullptr && ally->buff(kLifeLinkSpellBuff) != nullptr) {
			buffs::Buff::affect<buffs::Barrier>(ally, kBarrier)
				->setShield(amount);
		}

		hero.buff(kSatiatedSpellsTracker)->detach();
	}

	// Java (:87-88).
	tome.spendCharge(chargeUse(hero));
	talent::onArtifactUsed();

	// Java (:89-96): the Paladin refresh of the Holy Weapon/Holy Ward buffs.
	if (hero.subClass == HeroSubClass::PALADIN) {
		if (this != &HolyWeapon::INSTANCE &&
		    hero.buff(kHolyWepBuff) != nullptr) {
			// The name is HolyWepBuff's own, so the blind downcast is the
			// same unchecked cast Java's buff(Class) performed.
			std::static_pointer_cast<HolyWeapon::HolyWepBuff>(
				hero.buff(kHolyWepBuff))
				->extend(10 * chargeUse(hero));
		}
		if (this != &HolyWard::INSTANCE &&
		    hero.buff(kHolyArmBuff) != nullptr) {
			std::static_pointer_cast<HolyWard::HolyArmBuff>(
				hero.buff(kHolyArmBuff))
				->extend(10 * chargeUse(hero));
		}
	}

	// Java (:98-101).
	if (hero.buff(kAscendBuff) != nullptr) {
		unportedMethod("ClericSpell::onSpellCast(AscendBuff)",
		               "AscendedForm$AscendBuff");
	}
}

// ---------------------------------------------------------------------------
// The spell lists (:104-239).
// ---------------------------------------------------------------------------

// Java (:104-207). Every entry that exists in this worktree is added; the
// ones that do not are TODO comments at the exact Java branch.
spd::ArrayList<ClericSpell*> ClericSpell::getSpellList(Hero& cleric,
                                                      int32_t tier) {
	spd::ArrayList<ClericSpell*> spells;

	if (tier == 1) {
		spells.add(&GuidingLight::INSTANCE);
		spells.add(&HolyWeapon::INSTANCE);
		spells.add(&HolyWard::INSTANCE);

		if (cleric.hasTalent(Talent::HOLY_INTUITION)) {
			spells.add(&HolyIntuition::INSTANCE);
		}

		if (cleric.hasTalent(Talent::SHIELD_OF_LIGHT)) {
			// TODO(ShieldOfLight): not ported at this commit.
		}

	} else if (tier == 2) {
		if (cleric.hasTalent(Talent::RECALL_INSCRIPTION)) {
			// TODO(RecallInscription): not ported at this commit.
		}

		if (cleric.hasTalent(Talent::SUNRAY)) {
			// TODO(Sunray): not ported at this commit.
		}

		if (cleric.hasTalent(Talent::DIVINE_SENSE)) {
			spells.add(&DivineSense::INSTANCE);
		}

		if (cleric.hasTalent(Talent::BLESS)) {
			spells.add(&BlessSpell::INSTANCE);
		}

	} else if (tier == 3) {
		if (cleric.subClass == HeroSubClass::PRIEST) {
			// TODO(Radiance): not ported at this commit.
		} else if (cleric.subClass == HeroSubClass::PALADIN) {
			// TODO(Smite): not ported at this commit.
		}

		if (cleric.hasTalent(Talent::CLEANSE)) {
			spells.add(&Cleanse::INSTANCE);
		}

		if (cleric.hasTalent(Talent::HOLY_LANCE)) {
			spells.add(&HolyLance::INSTANCE);
		}
		if (cleric.hasTalent(Talent::HALLOWED_GROUND)) {
			spells.add(&HallowedGround::INSTANCE);
		}
		if (cleric.hasTalent(Talent::MNEMONIC_PRAYER)) {
			// TODO(MnemonicPrayer): not ported at this commit.
		}

		if (cleric.hasTalent(Talent::LAY_ON_HANDS)) {
			// TODO(LayOnHands): not ported at this commit.
		}
		if (cleric.hasTalent(Talent::AURA_OF_PROTECTION)) {
			spells.add(&AuraOfProtection::INSTANCE);
		}
		if (cleric.hasTalent(Talent::WALL_OF_LIGHT)) {
			// TODO(WallOfLight): not ported at this commit.
		}

	} else if (tier == 4) {
		if (cleric.hasTalent(Talent::DIVINE_INTERVENTION)) {
			spells.add(&DivineIntervention::INSTANCE);
		}
		if (cleric.hasTalent(Talent::JUDGEMENT)) {
			// TODO(Judgement): not ported at this commit.
		}
		if (cleric.hasTalent(Talent::FLASH)) {
			spells.add(&Flash::INSTANCE);
		}

		if (cleric.hasTalent(Talent::BODY_FORM)) {
			spells.add(&BodyForm::INSTANCE);
		}
		if (cleric.hasTalent(Talent::MIND_FORM)) {
			// TODO(MindForm): not ported at this commit.
		}
		if (cleric.hasTalent(Talent::SPIRIT_FORM)) {
			// TODO(SpiritForm): not ported at this commit.
		}

		if (cleric.hasTalent(Talent::BEAMING_RAY)) {
			spells.add(&BeamingRay::INSTANCE);
		}
		if (cleric.hasTalent(Talent::LIFE_LINK)) {
			// TODO(LifeLinkSpell): not ported at this commit.
		}
		if (cleric.hasTalent(Talent::STASIS)) {
			// TODO(Stasis): not ported at this commit.
		}
	}

	return spells;
}

// Java (:209-239).
spd::ArrayList<ClericSpell*> ClericSpell::getAllSpells() {
	spd::ArrayList<ClericSpell*> spells;
	spells.add(&GuidingLight::INSTANCE);
	spells.add(&HolyWeapon::INSTANCE);
	spells.add(&HolyWard::INSTANCE);
	spells.add(&HolyIntuition::INSTANCE);
	// TODO(ShieldOfLight): not ported at this commit.
	// TODO(RecallInscription): not ported at this commit.
	// TODO(Sunray): not ported at this commit.
	spells.add(&DivineSense::INSTANCE);
	spells.add(&BlessSpell::INSTANCE);
	spells.add(&Cleanse::INSTANCE);
	// TODO(Radiance): not ported at this commit.
	// TODO(Smite): not ported at this commit.
	// TODO(LayOnHands): not ported at this commit.
	spells.add(&AuraOfProtection::INSTANCE);
	// TODO(WallOfLight): not ported at this commit.
	spells.add(&HolyLance::INSTANCE);
	spells.add(&HallowedGround::INSTANCE);
	// TODO(MnemonicPrayer): not ported at this commit.
	spells.add(&DivineIntervention::INSTANCE);
	// TODO(Judgement): not ported at this commit.
	spells.add(&Flash::INSTANCE);
	spells.add(&BodyForm::INSTANCE);
	// TODO(MindForm): not ported at this commit.
	// TODO(SpiritForm): not ported at this commit.
	spells.add(&BeamingRay::INSTANCE);
	// TODO(LifeLinkSpell): not ported at this commit.
	// TODO(Stasis): not ported at this commit.
	return spells;
}

// ---------------------------------------------------------------------------
// Messages seam.
// ---------------------------------------------------------------------------

// Java chain: ClericSpell -> java.lang.Object.
const messages::MessageClass* ClericSpell::messageClass() const {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                 nullptr};
	static const messages::MessageClass kClericSpellClass{kName,
	                                                      &kObjectClass};
	return &kClericSpellClass;
}

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
