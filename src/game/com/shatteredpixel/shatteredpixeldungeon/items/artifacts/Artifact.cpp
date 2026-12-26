// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// Artifact (SPN v4.0.3), implementation. Artifact.h owns the port's scope and
// its deliberate omissions.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/Artifact.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/generated_rings.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/VaultLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace artifacts {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.Artifact";
const char* const kArtifactBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"Artifact$ArtifactBuff";
// RingOfEnergy is unported; its Energy ring-buff name is what
// Ring::getBuffedBonus keys on (RingOfEnergy.java:33, :44).
const char* const kRingOfEnergyEnergy =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfEnergy$Energy";
// Java's MagicImmune.class in ArtifactBuff::isCursed() (:294).
const char* const kMagicImmune =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";

// Java (:303-305): private save keys.
const char* const EXP = "exp";
const char* const CHARGE = "charge";
const char* const PARTIALCHARGE = "partialcharge";

// Java Math.round(float) returns int and saturates on infinities / maps NaN
// to 0. spd::Math::round() is Java's floor(x+0.5) but its cast to int is UB
// for non-finite input, so the Java edge values are reproduced explicitly
// (only reachable for a bare Artifact with levelCap 0).
int32_t javaRoundToInt(float value) {
	if (std::isnan(value)) return 0;
	if (value >= static_cast<float>(std::numeric_limits<int32_t>::max())) {
		return std::numeric_limits<int32_t>::max();
	}
	if (value <= static_cast<float>(std::numeric_limits<int32_t>::min())) {
		return std::numeric_limits<int32_t>::min();
	}
	return spd::Math::round(value);
}

}  // namespace

Artifact::Artifact() = default;

// ---------------------------------------------------------------------------
// Equip/activate (:66-123).
// ---------------------------------------------------------------------------

// Java (:66-96).
bool Artifact::doEquip(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Artifact::doEquip: hero is null (Java NPE'd at hero.belongings, "
			"Artifact.java:69)");
	}

	// Java: (hero.belongings.artifact != null &&
	//         hero.belongings.artifact.getClass() == this.getClass())
	//        || (hero.belongings.misc != null &&
	//            hero.belongings.misc.getClass() == this.getClass())
	// getClass() is the JVM binary name; strcmp is the port's class identity
	// (Item::isSimilar's documented idiom), exact for every registered class.
	const bool cannotWearTwo =
		(hero->belongings.artifact_ != nullptr &&
		 std::strcmp(hero->belongings.artifact_->javaClassName(),
		             javaClassName()) == 0) ||
		(hero->belongings.misc_ != nullptr &&
		 std::strcmp(hero->belongings.misc_->javaClassName(),
		             javaClassName()) == 0);
	if (cannotWearTwo) {
		utils::GLog::w(
			messages::Messages::get(staticMessageClass(), "cannot_wear_two"));
		return false;
	}

	// Java: if (Dungeon.level instanceof VaultLevel && !unique) -- standard
	// artifacts cannot be equipped inside the vault. VaultLevel has no
	// subclasses, so the exact class-name test is the port's instanceof
	// (EscapeCrystal.cpp / Burning.cpp precedent); a null level is not a
	// vault, exactly like Java.
	if (Dungeon::level != nullptr &&
	    std::strcmp(Dungeon::level->javaClassName(),
	                levels::VaultLevel::JAVA_CLASS_NAME) == 0 &&
	    !unique) {
		utils::GLog::w(
			messages::Messages::get(staticMessageClass(), "cannot_wear_vault"));
		return false;
	}

	if (KindofMisc::doEquip(hero)) {
		identify();
		return true;
	}
	return false;
}

// Java (:98-105): replace the passive buff, then attach the fresh one.
void Artifact::activate(actors::Char* ch) {
	if (passiveBuff_ != nullptr) {
		// Keep the old buff alive across detach(): detach() drops the set's
		// reference, and the local is what Java's GC guaranteed.
		const spd::Ref<ArtifactBuff> old = passiveBuff_;
		if (old->target != nullptr) old->detach();
		passiveBuff_ = nullptr;
	}
	passiveBuff_ = passiveBuff();
	if (passiveBuff_ == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Artifact::activate: passiveBuff() returned null (Java NPE'd at "
			"passiveBuff.attachTo, Artifact.java:104)");
	}
	// Java's implicit outer reference for ArtifactBuff::isCursed().
	passiveBuff_->artifact_ = this;
	if (ch == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Artifact::activate: ch is null (Java NPE'd at "
			"passiveBuff.attachTo, Artifact.java:104)");
	}
	passiveBuff_->attachTo(*ch);
}

// Java (:107-123). super.doUnequip is KindofMisc's, which reaches the ported
// EquipableItem::doUnequip (Wave 58) and clears the artifact/misc/ring slot.
bool Artifact::doUnequip(actors::hero::Hero* hero, bool collect, bool single) {
	if (KindofMisc::doUnequip(hero, collect, single)) {
		if (passiveBuff_ != nullptr) {
			const spd::Ref<ArtifactBuff> old = passiveBuff_;
			if (old->target != nullptr) old->detach();
			passiveBuff_ = nullptr;
		}
		return true;
	}
	return false;
}

// ---------------------------------------------------------------------------
// Level (:125-144).
// ---------------------------------------------------------------------------

// Java (:125-128).
bool Artifact::isUpgradable() {
	return false;
}

// Java (:130-133): the 0..10 display scale, not the raw level.
int Artifact::visiblyUpgraded() {
	if (!levelKnown) return 0;
	return javaRoundToInt((level() * 10) / static_cast<float>(levelCap));
}

// Java (:135-138).
int Artifact::buffedVisiblyUpgraded() {
	return visiblyUpgraded();
}

// Java (:140-144): level isn't affected by buffs/debuffs.
int Artifact::buffedLvl() {
	return level();
}

// Java (:146-149): upgrade(Math.round((transferLvl*levelCap)/10f)).
void Artifact::transferUpgrade(int transferLvl) {
	upgrade(javaRoundToInt(static_cast<float>(transferLvl * levelCap) /
	                       10.0f));
}

// Java (:151-156): Trinity's spirit-form reset.
void Artifact::resetForTrinity(int visibleLevel) {
	level(javaRoundToInt(static_cast<float>(visibleLevel * levelCap) /
	                     10.0f));
	// Integer.MIN_VALUE: ensures no levelling.
	exp = std::numeric_limits<int32_t>::min();
	charge_ = chargeCap;
	cooldown = 0;
}

// ---------------------------------------------------------------------------
// Buff factories and charge (:251-273).
// ---------------------------------------------------------------------------

// Java (:251-253): null by default; a concrete artifact overrides.
spd::Ref<Artifact::ArtifactBuff> Artifact::passiveBuff() {
	return nullptr;
}

// Java (:254-255).
spd::Ref<Artifact::ArtifactBuff> Artifact::activeBuff() {
	return nullptr;
}

// Java (:257-259): do nothing by default.
void Artifact::charge(actors::hero::Hero* target, float amount) {
	(void)target;
	(void)amount;
}

// Java (:261-273).
float Artifact::rechargeSpeedMultiplier(actors::Char& target) {
	float multiplier = 1.0f;

	// Java: RingOfEnergy.rechargeSpeedMultiplier(target), whose complete body
	// is (float)Math.pow(CHRG_FACTOR, getBuffedBonus(target, Energy.class))
	// (RingOfEnergy.java:37-45). The generated RingOfEnergy has the constant
	// but not the static helper (no C++ caller), and Ring::getBuffedBonus IS
	// ported, so the formula is evaluated here. The double pow then float
	// narrowing is Java's exact arithmetic.
	const int32_t energyBonus = rings::Ring::getBuffedBonus(
		target, kRingOfEnergyEnergy);
	multiplier *= static_cast<float>(spd::Math::pow(
		static_cast<double>(rings::RingOfEnergy::CHRG_FACTOR),
		static_cast<double>(energyBonus)));

	// Java (:266-270): a non-Rogue hero's Light Cloak talent.
	if (target.asHero() != nullptr) {
		actors::hero::Hero& hero = *target.asHero();
		if (hero.heroClass != actors::hero::HeroClass::ROGUE &&
		    hero.hasTalent(actors::hero::Talent::LIGHT_CLOAK)) {
			multiplier *=
				1.0f +
				(0.2f *
				 hero.pointsInTalent(actors::hero::Talent::LIGHT_CLOAK) /
				 3.0f);
		}
	}

	return multiplier;
}

// ---------------------------------------------------------------------------
// Status (:196-223).
// ---------------------------------------------------------------------------

// Java's null returns become the empty String (Item::status's convention).
spd::String Artifact::status() {
	// if the artifact isn't IDed, or is cursed, don't display anything
	if (!isIdentified() || cursed) {
		return spd::String();
	}

	// display the current cooldown
	if (cooldown != 0) {
		return messages::Messages::format("%d", cooldown);
	}

	// display as percent
	if (chargeCap == 100) {
		return messages::Messages::format("%d%%", charge_);
	}

	// display as #/#
	if (chargeCap > 0) {
		return messages::Messages::format("%d/%d", charge_, chargeCap);
	}

	// if there's no cap - but there is charge anyway, display that charge
	if (charge_ != 0) {
		return messages::Messages::format("%d", charge_);
	}

	// otherwise, if there's no charge, return null.
	return spd::String();
}

// ---------------------------------------------------------------------------
// Save (:303-322).
// ---------------------------------------------------------------------------

// Java (:307-313): Item's keys first, then exp/charge/partialcharge.
void Artifact::storeInBundle(spd::Bundle& bundle) const {
	Item::storeInBundle(bundle);
	bundle.putInt(EXP, exp);
	bundle.putInt(CHARGE, charge_);
	bundle.putFloat(PARTIALCHARGE, partialCharge);
}

// Java (:315-322). Item's restore runs the virtual upgrade() first, so a
// CloakOfShadows rebuilds its chargeCap from the saved level before the
// charge below is clamped to it.
void Artifact::restoreFromBundle(spd::Bundle& bundle) {
	Item::restoreFromBundle(bundle);
	exp = bundle.getInt(EXP);
	if (chargeCap > 0) {
		charge_ = std::min<int32_t>(chargeCap, bundle.getInt(CHARGE));
	} else {
		charge_ = bundle.getInt(CHARGE);
	}
	partialCharge = bundle.getFloat(PARTIALCHARGE);
}

// ---------------------------------------------------------------------------
// ArtifactBuff (:275-301).
// ---------------------------------------------------------------------------

// Java (:277-287): the super attach, then one turn of delay when loading in
// with a partially spent turn.
bool Artifact::ArtifactBuff::attachTo(actors::Char& target) {
	if (actors::buffs::Buff::attachTo(target)) {
		if (target.asHero() != nullptr && Dungeon::hero == nullptr &&
		    cooldown() == 0.0f && target.cooldown() > 0.0f) {
			spend(TICK);
		}
		return true;
	}
	return false;
}

// Java (:293-295): target.buff(MagicImmune.class) == null && cursed.
// `cursed` is the enclosing Artifact's Item.cursed (Java's implicit outer
// reference), reached here through artifact_.
bool Artifact::ArtifactBuff::isCursed() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ArtifactBuff::isCursed: target is null (Java NPE'd at "
			"target.buff, Artifact.java:294)");
	}
	if (artifact_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"ArtifactBuff::isCursed: this %s has no Artifact owner; Java's "
			"inner class always had one. Construct it through the "
			"artifact's passiveBuff()/activeBuff() and Artifact::activate()",
			javaClassName());
	}
	return target->buff(kMagicImmune) == nullptr && artifact_->cursed;
}

// Java (:297-299): forwards to the enclosing Artifact::charge(Hero, float).
void Artifact::ArtifactBuff::charge(actors::hero::Hero* heroTarget,
                                    float amount) {
	if (artifact_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"ArtifactBuff::charge: this %s has no Artifact owner; Java's "
			"inner class always had one. Construct it through the "
			"artifact's passiveBuff()/activeBuff() and Artifact::activate()",
			javaClassName());
	}
	artifact_->charge(heroTarget, amount);
}

const char* Artifact::ArtifactBuff::javaClassName() const {
	return kArtifactBuffName;
}

bool Artifact::ArtifactBuff::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kArtifactBuffName) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Artifact::ArtifactBuff::messageClass() const {
	static const messages::MessageClass kChain{
		kArtifactBuffName, actors::buffs::Buff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Artifact::javaClassName() const {
	return kName;
}

const messages::MessageClass* Artifact::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, KindofMisc::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* Artifact::messageClass() const {
	return staticMessageClass();
}

bool Artifact::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       KindofMisc::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.Artifact",
	Artifact);

}  // namespace

}  // namespace artifacts
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
