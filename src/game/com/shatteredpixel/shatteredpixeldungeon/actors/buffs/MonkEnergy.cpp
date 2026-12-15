// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// MonkEnergy (SPN v4.0.3), implementation. MonkEnergy.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MonkEnergy.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ArtifactRecharge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Healing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Recharging.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Regeneration.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/utils/GameMath.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

using GameMath = spd::game::com::watabou::utils::GameMath;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy";
const char* const kFocusBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"MonkEnergy$MonkAbility$Focus$FocusBuff";
const char* const kMeditateResistanceName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"MonkEnergy$MonkAbility$Meditate$MeditateResistance";
const char* const kUnarmedAbilityTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"MonkEnergy$MonkAbility$UnarmedAbilityTracker";
const char* const kFlurryEmpowerTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"MonkEnergy$MonkAbility$FlurryEmpowerTracker";
const char* const kFlurryCooldownTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"MonkEnergy$MonkAbility$FlurryCooldownTracker";
const char* const kCombinedEnergyTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero."
	"Talent$CombinedEnergyAbilityTracker";
const char* const kBrawlersStance =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings."
	"RingOfForce$BrawlersStance";
const char* const kMeleeWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MeleeWeapon";
const char* const kAllyBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AllyBuff";
const char* const kLostInventory =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LostInventory";

// Mob identities used by gainEnergy()'s energy table. Exact -fno-rtti names
// (DwarfKing's convention), with this tree's known subclasses spelled out.
const char* const kGhoul =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Ghoul";
const char* const kRipperDemon =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.RipperDemon";
const char* const kLarva =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogDzewa$Larva";
const char* const kWraith =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Wraith";
const char* const kTormentedSpirit =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.TormentedSpirit";

spd::Ref<Char> requireCharRef(Char& ch, const char* where) {
	spd::Ref<Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: the char is not Ref-owned; Java's GC always produced one",
			where);
	}
	return ref;
}

bool isMobOneOf(const mobs::Mob& m, const char* const* names, size_t count) {
	const char* const n = m.javaClassName();
	for (size_t i = 0; i < count; i++) {
		if (std::strcmp(n, names[i]) == 0) {
			return true;
		}
	}
	return false;
}

bool isWraith(const mobs::Mob& m) {
	static const char* const kNames[] = {kWraith, kTormentedSpirit};
	return isMobOneOf(m, kNames, 2);
}

}  // namespace

// Java's instance initializer (:62-64).
MonkEnergy::MonkEnergy() {
	type = buffType::POSITIVE;
}

// Java (:72-75): BuffIndicator.MONK_ENERGY (68) is not in the ported
// constants, and ui/BuffIndicator.h is read-only in this wave.
int32_t MonkEnergy::icon() {
	return ui::BuffIndicator::NONE;
}

// Java (:77-82).
void MonkEnergy::tintIcon(watabou::noosa::Image& icon) {
	if (cooldown > 0) {
		icon.hardlight(0.33f, 0.33f, 1.0f);
	} else {
		icon.resetColor();
	}
}

// Java (:84-87).
float MonkEnergy::iconFadePercent() {
	return GameMath::gate(
		0.0f, static_cast<float>(cooldown) / MAX_COOLDOWN, 1.0f);
}

// Java (:89-...).
spd::String MonkEnergy::iconTextDisplay() {
	if (cooldown > 0) {
		return spd::String(std::to_string(cooldown));
	} else {
		return spd::String("");
	}
}

// Java (:77-90).
bool MonkEnergy::act() {
	if (cooldown > 0) {
		cooldown--;
		if (cooldown == 0 && energy >= 1.0f) {
			// Java: ActionIndicator.setAction(this); -- unported UI.
		}
		// Java: BuffIndicator.refreshHero(); -- unported UI.
	}

	spend(TICK);
	return true;
}

// Java (:92-96).
void MonkEnergy::detach() {
	Buff::detach();
	// Java: ActionIndicator.clearAction(); -- unported UI.
}

// Java (:98-106).
spd::String MonkEnergy::desc() {
	spd::String desc = messages::Messages::get(
		messageClass(), "desc", spd::Math::toInt(energy), energyCap());
	if (cooldown > 0) {
		desc = desc + "\n\n" +
		       messages::Messages::get(messageClass(), "desc_cooldown",
		                               cooldown);
	}
	return desc;
}

// Java (:147-171).
void MonkEnergy::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putFloat(ENERGY, energy);
	bundle.putInt(COOLDOWN, cooldown);
}

void MonkEnergy::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	energy = bundle.getFloat(ENERGY);
	cooldown = bundle.getInt(COOLDOWN);

	if (energy >= 1.0f && cooldown == 0) {
		// Java: ActionIndicator.setAction(this); -- unported UI.
	}
}

// Java (:173-...).
void MonkEnergy::gainEnergy(mobs::Mob& enemy) {
	if (target == nullptr) {
		return;
	}

	if (!Regeneration::regenOn()) {
		return;  // to prevent farming boss minions
	}

	float energyGain;

	// bosses and minibosses give extra energy, certain enemies give half,
	// otherwise give 1
	if (Char::hasProp(&enemy, Char::Property::BOSS)) {
		energyGain = 5.0f;
	} else if (Char::hasProp(&enemy, Char::Property::MINIBOSS)) {
		energyGain = 3.0f;
	} else if (std::strcmp(enemy.javaClassName(), kGhoul) == 0) {
		energyGain = 0.5f;
	} else if (std::strcmp(enemy.javaClassName(), kRipperDemon) == 0) {
		energyGain = 0.5f;
	} else if (std::strcmp(enemy.javaClassName(), kLarva) == 0) {
		energyGain = 0.5f;
	} else if (isWraith(enemy)) {
		energyGain = 0.5f;
	} else {
		energyGain = 1.0f;
	}

	float enGainMulti = 1.0f;
	hero::Hero* const heroChar = target->asHero();
	if (heroChar != nullptr) {
		if (heroChar->hasTalent(hero::Talent::UNENCUMBERED_SPIRIT)) {
			const int32_t points =
				heroChar->pointsInTalent(hero::Talent::UNENCUMBERED_SPIRIT);

			if (heroChar->belongings.armor() != nullptr) {
				const int32_t tier = heroChar->belongings.armor()->tier;
				if (tier <= 1 && points >= 3) {
					enGainMulti += 1.00f;
				} else if (tier <= 2 && points >= 2) {
					enGainMulti += 0.75f;
				} else if (tier <= 3 && points >= 1) {
					enGainMulti += 0.50f;
				}
			}

			const spd::Ref<items::KindOfWeapon> weapon =
				heroChar->belongings.weapon();
			if (weapon != nullptr &&
			    weapon->isInstanceOf(kMeleeWeapon)) {
				if (heroChar->buff(kBrawlersStance) != nullptr) {
					// RingOfForce.BrawlersStance.active is unported.
					spd::throwJavaException(
						"UnsupportedOperationException",
						"MonkEnergy::gainEnergy: RingOfForce$BrawlersStance "
						"is not ported (MonkEnergy.java:225)");
				}
				const int32_t tier = static_cast<items::weapon::melee::
				                              MeleeWeapon*>(weapon.get())
					                    ->tier;
				if (tier <= 1 && points >= 3) {
					enGainMulti += 1.00f;
				} else if (tier <= 2 && points >= 2) {
					enGainMulti += 0.75f;
				} else if (tier <= 3 && points >= 1) {
					enGainMulti += 0.50f;
				}
			}
		}
	}
	energyGain *= enGainMulti;

	energy += energyGain;
	// if we kill while using an ability, don't apply the cap yet; it is
	// enforced after spending
	if (target->buff(kUnarmedAbilityTrackerName) == nullptr) {
		energy = spd::Math::min(energy, static_cast<float>(energyCap()));
	}

	if (energy >= 1.0f && cooldown == 0) {
		// Java: ActionIndicator.setAction(this); -- unported UI.
	}
	// Java: BuffIndicator.refreshHero(); -- unported UI.
}

// Java (:248-251): 10 at base, 20 at level 30.
int32_t MonkEnergy::energyCap() {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MonkEnergy::energyCap: Dungeon.hero is null (Java NPE'd at "
			"hero.lvl, MonkEnergy.java:250)");
	}
	return spd::Math::max(10, 5 + Dungeon::hero->lvl / 2);
}

// Java (:253-273).
void MonkEnergy::abilityUsed(MonkAbility& abil) {
	energy -= static_cast<float>(abil.energyCost());
	energy = spd::Math::min(energy, static_cast<float>(energyCap()));

	hero::Hero* const heroChar =
		target == nullptr ? nullptr : target->asHero();
	if (heroChar != nullptr &&
	    heroChar->hasTalent(hero::Talent::COMBINED_ENERGY) &&
	    abil.energyCost() >=
	        5 - heroChar->pointsInTalent(hero::Talent::COMBINED_ENERGY)) {
		const spd::Ref<Buff> tracker = target->buff(kCombinedEnergyTracker);
		if (tracker == nullptr ||
		    !static_cast<hero::talent::CombinedEnergyAbilityTracker*>(
		         tracker.get())
		         ->wepAbilUsed) {
			Buff::prolong<hero::talent::CombinedEnergyAbilityTracker>(
				requireCharRef(*target, "MonkEnergy::abilityUsed"),
				kCombinedEnergyTracker, 5.0f)
				->monkAbilused = true;
		} else {
			hero::talent::CombinedEnergyAbilityTracker* const t =
				static_cast<hero::talent::CombinedEnergyAbilityTracker*>(
					tracker.get());
			t->monkAbilused = true;
			processCombinedEnergy(*t);
		}
	}

	if (cooldown > 0 || energy < 1.0f) {
		// Java: ActionIndicator.clearAction(this); -- unported UI.
	} else {
		// Java: ActionIndicator.refresh(); -- unported UI.
	}
	// Java: BuffIndicator.refreshHero(); -- unported UI.
}

// Java (:275-279): 100%/80%/60% energy at +1/+2/+3.
bool MonkEnergy::abilitiesEmpowered(hero::Hero& hero) {
	return energy / static_cast<float>(energyCap()) >=
	       1.2f - 0.2f * static_cast<float>(
	                       hero.pointsInTalent(hero::Talent::MONASTIC_VIGOR));
}

// Java (:281-288).
void MonkEnergy::processCombinedEnergy(
	hero::talent::CombinedEnergyAbilityTracker& tracker) {
	energy = spd::Math::min(energy + 1.0f, static_cast<float>(energyCap()));
	tracker.detach();
	if (energy >= 1.0f) {
		// Java: ActionIndicator.setAction(this); -- unported UI.
	}
	// Java: BuffIndicator.refreshHero(); -- unported UI.
}

const char* MonkEnergy::javaClassName() const {
	return kName;
}

bool MonkEnergy::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* MonkEnergy::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// MonkAbility (:174-330).
// ---------------------------------------------------------------------------

// Java (:196-198).
bool MonkEnergy::MonkAbility::usable(MonkEnergy& buff) {
	return buff.energy >= static_cast<float>(energyCost());
}

// The three plain tracker buffs (:320-322).
const char* MonkEnergy::MonkAbility::UnarmedAbilityTracker::javaClassName()
	const {
	return kUnarmedAbilityTrackerName;
}

bool MonkEnergy::MonkAbility::UnarmedAbilityTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kUnarmedAbilityTrackerName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass*
MonkEnergy::MonkAbility::UnarmedAbilityTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kUnarmedAbilityTrackerName, FlavourBuff::messageClass()};
	return &kChain;
}

const char* MonkEnergy::MonkAbility::FlurryEmpowerTracker::javaClassName()
	const {
	return kFlurryEmpowerTrackerName;
}

bool MonkEnergy::MonkAbility::FlurryEmpowerTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kFlurryEmpowerTrackerName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass*
MonkEnergy::MonkAbility::FlurryEmpowerTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kFlurryEmpowerTrackerName, FlavourBuff::messageClass()};
	return &kChain;
}

const char* MonkEnergy::MonkAbility::FlurryCooldownTracker::javaClassName()
	const {
	return kFlurryCooldownTrackerName;
}

bool MonkEnergy::MonkAbility::FlurryCooldownTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kFlurryCooldownTrackerName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass*
MonkEnergy::MonkAbility::FlurryCooldownTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kFlurryCooldownTrackerName, FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// MonkAbility$Flurry (:330-363).
// ---------------------------------------------------------------------------

// Java (:335-337).
int32_t MonkEnergy::MonkAbility::Flurry::energyCost() {
	return 1;
}

// Java (:340-343).
bool MonkEnergy::MonkAbility::Flurry::usable(MonkEnergy& buff) {
	if (buff.target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MonkAbility$Flurry::usable: target is null (Java NPE'd at "
			"buff.target.buff, MonkEnergy.java:342)");
	}
	return MonkEnergy::MonkAbility::usable(buff) &&
	       buff.target->buff(kFlurryCooldownTrackerName) == nullptr;
}

// Java (:345-...). The attack sequence is driven by two sprite-animation
// callbacks (AttackIndicator, hero.sprite.attack) and GLog messages; none is
// representable headless.
void MonkEnergy::MonkAbility::Flurry::doAbility(hero::Hero& hero,
                                               std::optional<int32_t> target) {
	(void)hero;
	(void)target;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"MonkAbility$Flurry::doAbility: AttackIndicator, CharSprite attack "
		"callbacks and GLog are not ported (MonkEnergy.java:345-362)");
}

// ---------------------------------------------------------------------------
// MonkAbility$Focus (:365-460).
// ---------------------------------------------------------------------------

// Java (:370-372).
int32_t MonkEnergy::MonkAbility::Focus::energyCost() {
	return 2;
}

// Java (:375-378).
bool MonkEnergy::MonkAbility::Focus::usable(MonkEnergy& buff) {
	if (buff.target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MonkAbility$Focus::usable: target is null (Java NPE'd at "
			"buff.target.buff, MonkEnergy.java:377)");
	}
	return MonkEnergy::MonkAbility::usable(buff) &&
	       buff.target->buff(kFocusBuffName) == nullptr;
}

// Java (:381-393).
void MonkEnergy::MonkAbility::Focus::doAbility(hero::Hero& hero,
                                              std::optional<int32_t> target) {
	(void)target;
	const spd::Ref<Char> heroRef =
		requireCharRef(hero, "MonkAbility$Focus::doAbility");
	Buff::affect<FocusBuff>(heroRef, kFocusBuffName);

	if (Buff::affect<MonkEnergy>(heroRef, kName)->abilitiesEmpowered(hero)) {
		hero.next();
	} else {
		hero.spendAndNext(1.0f);
	}
	Buff::affect<MonkEnergy>(heroRef, kName)->abilityUsed(*this);
}

// Java (:441-460): FocusBuff.
MonkEnergy::MonkAbility::Focus::FocusBuff::FocusBuff() {
	type = buffType::POSITIVE;
	announced = true;
}

// Java (:450-453).
int32_t MonkEnergy::MonkAbility::Focus::FocusBuff::icon() {
	return ui::BuffIndicator::MIND_VISION;
}

// Java (:455-458).
void MonkEnergy::MonkAbility::Focus::FocusBuff::tintIcon(
	watabou::noosa::Image& icon) {
	icon.hardlight(0.25f, 1.5f, 1.0f);
}

const char* MonkEnergy::MonkAbility::Focus::FocusBuff::javaClassName() const {
	return kFocusBuffName;
}

bool MonkEnergy::MonkAbility::Focus::FocusBuff::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kFocusBuffName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass*
MonkEnergy::MonkAbility::Focus::FocusBuff::messageClass() const {
	static const messages::MessageClass kChain{kFocusBuffName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// MonkAbility$Dash (:462-519).
// ---------------------------------------------------------------------------

// Java (:467-469).
int32_t MonkEnergy::MonkAbility::Dash::energyCost() {
	return 3;
}

// Java (:495-518). The leap is an animated sprite jump with a callback; the
// cell selection, GLog and PixelScene shake are unported.
void MonkEnergy::MonkAbility::Dash::doAbility(hero::Hero& hero,
                                             std::optional<int32_t> target) {
	(void)hero;
	(void)target;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"MonkAbility$Dash::doAbility: CharSprite jump/animation, GLog and "
		"PixelScene are not ported (MonkEnergy.java:495-518)");
}

// ---------------------------------------------------------------------------
// MonkAbility$DragonKick (:521-583).
// ---------------------------------------------------------------------------

// Java (:526-528).
int32_t MonkEnergy::MonkAbility::DragonKick::energyCost() {
	return 4;
}

// Java (:560-582). The kick runs inside a sprite-attack callback with
// AttackIndicator, sounds and GLog.
void MonkEnergy::MonkAbility::DragonKick::doAbility(
	hero::Hero& hero, std::optional<int32_t> target) {
	(void)hero;
	(void)target;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"MonkAbility$DragonKick::doAbility: AttackIndicator, CharSprite "
		"attack callback, Sample and GLog are not ported "
		"(MonkEnergy.java:560-582)");
}

// ---------------------------------------------------------------------------
// MonkAbility$Meditate (:585-683).
// ---------------------------------------------------------------------------

// Java (:590-592).
int32_t MonkEnergy::MonkAbility::Meditate::energyCost() {
	return 5;
}

// Java (:595-669).
void MonkEnergy::MonkAbility::Meditate::doAbility(
	hero::Hero& hero, std::optional<int32_t> target) {
	(void)target;

	// Java: hero.sprite.operate(hero.pos); GameScene.flash(0x88000000,
	// false); Sample.INSTANCE.play(...); -- visual/audio only.

	// Detach every negative buff except AllyBuff and LostInventory.
	for (const spd::Ref<Buff>& b : hero.buffs()) {
		if (b->type == buffType::NEGATIVE &&
		    !b->isInstanceOf(kAllyBuff) &&
		    !b->isInstanceOf(kLostInventory)) {
			b->detach();
		}
	}

	// We process this as 5x wait actions instead of one 5-tick action to
	// prevent effects like time freeze from eating the whole duration.
	for (int32_t i = 0; i < 5; i++) {
		hero.spendConstant(Actor::TICK);
	}

	const spd::Ref<Char> heroRef =
		requireCharRef(hero, "MonkAbility$Meditate::doAbility");
	const spd::Ref<hero::Hero> heroSelf =
		std::static_pointer_cast<hero::Hero>(heroRef);
	if (Buff::affect<MonkEnergy>(heroRef, kName)->abilitiesEmpowered(hero)) {
		const int32_t toHeal = spd::Math::round(
			static_cast<float>(hero.HT - hero.HP) / 5.0f);
		if (toHeal > 0) {
			Buff::affect<Healing>(heroRef,
			                      "com.shatteredpixel.shatteredpixeldungeon."
			                      "actors.buffs.Healing")
				->setHeal(toHeal, 0.0f, 1);
		}
		Buff::affect<MeditateResistance>(heroRef,
		                                 kMeditateResistanceName,
		                                 hero.cooldown());
	}

	const spd::Ref<DelayedRecharge> delayed =
		spd::makeRef<DelayedRecharge>(heroSelf);
	delayed->self = std::static_pointer_cast<Actor>(delayed);
	Actor::addDelayed(std::static_pointer_cast<Actor>(delayed),
	                  hero.cooldown() - 1.0f);

	hero.next();
	hero.busy();
	Buff::affect<MonkEnergy>(heroRef, kName)->abilityUsed(*this);
}

// Java (:675-680): ends just before the hero acts.
MonkEnergy::MonkAbility::Meditate::MeditateResistance::
	MeditateResistance() {
	actPriority_ = HERO_PRIO + 1;
}

const char* MonkEnergy::MonkAbility::Meditate::MeditateResistance::
	javaClassName() const {
	return kMeditateResistanceName;
}

bool MonkEnergy::MonkAbility::Meditate::MeditateResistance::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kMeditateResistanceName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass*
MonkEnergy::MonkAbility::Meditate::MeditateResistance::messageClass() const {
	static const messages::MessageClass kChain{
		kMeditateResistanceName, FlavourBuff::messageClass()};
	return &kChain;
}

// Java (:648-662): the anonymous Actor that recharges after a delay.
MonkEnergy::MonkAbility::Meditate::DelayedRecharge::DelayedRecharge(
	const spd::Ref<hero::Hero>& hero)
	: hero_(hero) {
	actPriority_ = VFX_PRIO;
}

bool MonkEnergy::MonkAbility::Meditate::DelayedRecharge::act() {
	Buff::affect<Recharging>(
		hero_, "com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
		       "Recharging",
		8.0f);
	Buff::affect<ArtifactRecharge>(
		hero_, "com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
		       "ArtifactRecharge")
		->extend(8.0f)
		.ignoreHornOfPlenty = false;
	const spd::Ref<Actor> selfRef = self.lock();
	if (selfRef == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"Meditate$DelayedRecharge::act: no Ref to itself; Java's "
			"Actor.remove(this) always had one");
	}
	Actor::remove(selfRef);
	return true;
}

const char* MonkEnergy::MonkAbility::Meditate::DelayedRecharge::
	javaClassName() const {
	// Java's anonymous class has no registry entry; this name is only for
	// diagnostics.
	return "com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	       "MonkEnergy$MonkAbility$Meditate$1";
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy",
	MonkEnergy);
const bool kUnarmedRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"MonkEnergy$MonkAbility$UnarmedAbilityTracker",
	MonkEnergy::MonkAbility::UnarmedAbilityTracker);
const bool kFlurryEmpowerRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"MonkEnergy$MonkAbility$FlurryEmpowerTracker",
	MonkEnergy::MonkAbility::FlurryEmpowerTracker);
const bool kFlurryCooldownRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"MonkEnergy$MonkAbility$FlurryCooldownTracker",
	MonkEnergy::MonkAbility::FlurryCooldownTracker);
const bool kFocusBuffRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"MonkEnergy$MonkAbility$Focus$FocusBuff",
	MonkEnergy::MonkAbility::Focus::FocusBuff);
const bool kMeditateResistanceRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"MonkEnergy$MonkAbility$Meditate$MeditateResistance",
	MonkEnergy::MonkAbility::Meditate::MeditateResistance);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
