// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// MonkEnergy (SPN v4.0.3), implementation. MonkEnergy.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MonkEnergy.h"

#include <cstring>
#include <memory>
#include <utility>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ArtifactRecharge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Healing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Paralysis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Recharging.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Regeneration.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfBlastWave.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/Door.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndMonkAbilities.h"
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

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy";

// Java's nested class names, '$'-qualified like javaClassName() reports them.
const char* const kMonkAbility =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy$"
	"MonkAbility";
const char* const kFlurryName = "com.shatteredpixel.shatteredpixeldungeon."
                               "actors.buffs.MonkEnergy$MonkAbility$Flurry";
const char* const kFocusName = "com.shatteredpixel.shatteredpixeldungeon."
                               "actors.buffs.MonkEnergy$MonkAbility$Focus";
const char* const kDashName = "com.shatteredpixel.shatteredpixeldungeon."
                              "actors.buffs.MonkEnergy$MonkAbility$Dash";
const char* const kDragonKickName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy$"
	"MonkAbility$DragonKick";
const char* const kMeditateName = "com.shatteredpixel.shatteredpixeldungeon."
                                 "actors.buffs.MonkEnergy$MonkAbility$Meditate";

const char* const kUnarmedAbilityTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy$"
	"MonkAbility$UnarmedAbilityTracker";
const char* const kFlurryEmpowerTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy$"
	"MonkAbility$FlurryEmpowerTracker";
const char* const kFlurryCooldownTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy$"
	"MonkAbility$FlurryCooldownTracker";
const char* const kFocusBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy$"
	"MonkAbility$Focus$FocusBuff";
const char* const kMeditateResistance =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy$"
	"MonkAbility$Meditate$MeditateResistance";

// The registry names of the buffs this file creates.
const char* const kHealing =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Healing";
const char* const kRecharging =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Recharging";
const char* const kArtifactRecharge =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ArtifactRecharge";
const char* const kParalysis =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";
const char* const kCombinedEnergyTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"CombinedEnergyAbilityTracker";

// Buffs Meditate's cleanse must not remove.
const char* const kAllyBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AllyBuff";
const char* const kLostInventory =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LostInventory";

// The MeleeWeapon class check (a -fno-rtti isInstanceOf seam on Item).
const char* const kMeleeWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MeleeWeapon";

// The name of the file-local delayed Actor that models Meditate's anonymous
// inner Actor (MonkEnergy.java:655-668). It is never saved: it removes itself
// on its first act, a few turns after creation. Java's anonymous class is not
// in the generated registry either.
const char* const kDelayedRecharge =
	"com.spdtest.MonkEnergy$MonkAbility$Meditate$DelayedRecharge";

// Java's Dungeon.hero dereference; a null hero refuses like its NPE.
void requireHero(const char* where) {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MonkEnergy::%s: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero)",
			where);
	}
}

// Java's Dungeon.level dereference; a null level refuses like its NPE.
levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MonkEnergy::%s: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level)",
			where);
	}
	return *Dungeon::level;
}

// Java passed `this` into Buff::affect/Char::buff flows; the port passes the
// shared reference the ownership contract guarantees exists.
spd::Ref<Char> requireCharRef(Char& ch, const char* where) {
	spd::Ref<Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"MonkEnergy::%s: the char is not Ref-owned; Java's GC always "
			"produced one",
			where);
	}
	return ref;
}

spd::Ref<hero::Hero> requireHeroRef(hero::Hero& hero, const char* where) {
	// Hero inherits enable_shared_from_this<Char>: the weak ref is Char-typed.
	spd::Ref<hero::Hero> ref = std::static_pointer_cast<hero::Hero>(
		hero.weak_from_this().lock());
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"MonkEnergy::%s: the hero is not Ref-owned; Java's GC always "
			"produced one",
			where);
	}
	return ref;
}

// Java's `buff.target` dereference in Flurry::usable/Focus::usable.
Char& requireTarget(MonkEnergy& buff, const char* where) {
	if (buff.target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MonkEnergy::%s: the MonkEnergy has no target (Java NPE'd at "
			"buff.target)",
			where);
	}
	return *buff.target;
}

// The -fno-rtti `instanceof` checks of gainEnergy() (:161-165), exact names
// including this tree's Java subclasses.
bool isOneOf(const char* javaName, const char* const* names, size_t count) {
	for (size_t i = 0; i < count; i++) {
		if (std::strcmp(javaName, names[i]) == 0) {
			return true;
		}
	}
	return false;
}

bool isGhoul(const char* n) {
	static const char* const kNames[] = {
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Ghoul",
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$"
		"DKGhoul",
	};
	return isOneOf(n, kNames, 2);
}

bool isRipperDemon(const char* n) {
	static const char* const kNames[] = {
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.RipperDemon",
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogDzewa$"
		"YogRipper",
	};
	return isOneOf(n, kNames, 2);
}

bool isWraith(const char* n) {
	static const char* const kNames[] = {
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Wraith",
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
		"TormentedSpirit",
	};
	return isOneOf(n, kNames, 2);
}

bool isYogLarva(const char* n) {
	return std::strcmp(
	           n,
	           "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogDzewa$"
	           "Larva") == 0;
}

// Java: Actor.addDelayed(new Actor(){...}, hero.cooldown()-1) in Meditate
// (:655-668): after the delay, grant Recharging 8 and extend ArtifactRecharge
// by 8, then remove itself. The hero Ref is what Java's anonymous class
// captured.
class DelayedRecharge : public Actor,
                        public std::enable_shared_from_this<DelayedRecharge> {
public:
	explicit DelayedRecharge(spd::Ref<hero::Hero> hero)
		: hero_(std::move(hero)) {
		// Java's instance initializer: actPriority = VFX_PRIO.
		actPriority_ = Actor::VFX_PRIO;
	}

	bool act() override {
		Buff::affect<Recharging>(hero_, kRecharging, 8.0f);
		Buff::affect<ArtifactRecharge>(hero_, kArtifactRecharge)
			->extend(8.0f)
			.ignoreHornOfPlenty = false;
		Actor::remove(shared_from_this());
		return true;
	}

	const char* javaClassName() const override { return kDelayedRecharge; }

private:
	spd::Ref<hero::Hero> hero_;
};

}  // namespace

// Java's instance initializer (:62-64).
MonkEnergy::MonkEnergy() {
	type = buffType::POSITIVE;
}

// Java (:71-74): BuffIndicator.MONK_ENERGY is not in the ported constants, and
// ui/BuffIndicator.h is read-only in this wave.
int32_t MonkEnergy::icon() {
	return ui::BuffIndicator::NONE;
}

// Java (:76-83).
void MonkEnergy::tintIcon(watabou::noosa::Image& icon) {
	if (cooldown > 0) {
		icon.hardlight(0.33f, 0.33f, 1.0f);
	} else {
		icon.resetColor();
	}
}

// Java (:85-88).
float MonkEnergy::iconFadePercent() {
	return spd::game::com::watabou::utils::GameMath::gate(
		0.0f, static_cast<float>(cooldown) / MAX_COOLDOWN, 1.0f);
}

// Java (:90-97). Integer::toString is declared but not linked (the
// FlavourBuff.cpp precedent): std::to_string gives the same decimal digits.
spd::String MonkEnergy::iconTextDisplay() {
	if (cooldown > 0) {
		return spd::String(std::to_string(cooldown));
	}
	return spd::String("");
}

// Java (:99-111).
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

// Java (:113-117).
void MonkEnergy::detach() {
	Buff::detach();
	// Java: ActionIndicator.clearAction(); -- unported UI.
}

// Java (:119-126).
spd::String MonkEnergy::desc() {
	spd::String result = messages::Messages::get(
		messageClass(), "desc", static_cast<int32_t>(energy), energyCap());
	if (cooldown > 0) {
		result = result + "\n\n" +
		         messages::Messages::get(messageClass(), "desc_cooldown",
		                                 cooldown);
	}
	return result;
}

// Java (:131-136).
void MonkEnergy::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putFloat(ENERGY, energy);
	bundle.putInt(COOLDOWN, cooldown);
}

// Java (:138-147).
void MonkEnergy::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	energy = bundle.getFloat(ENERGY);
	cooldown = bundle.getInt(COOLDOWN);
	if (energy >= 1.0f && cooldown == 0) {
		// Java: ActionIndicator.setAction(this); -- unported UI.
	}
}

// Java (:149-209).
void MonkEnergy::gainEnergy(mobs::Mob& enemy) {
	if (target == nullptr) {
		return;
	}

	if (!Regeneration::regenOn()) {
		return;  // to prevent farming boss minions
	}

	// Bosses and minibosses give extra energy, certain enemies give half,
	// otherwise give 1.
	float energyGain;
	const char* const enemyName = enemy.javaClassName();
	if (Char::hasProp(&enemy, Char::Property::BOSS)) {
		energyGain = 5.0f;
	} else if (Char::hasProp(&enemy, Char::Property::MINIBOSS)) {
		energyGain = 3.0f;
	} else if (isGhoul(enemyName) || isRipperDemon(enemyName) ||
	           isYogLarva(enemyName) || isWraith(enemyName)) {
		energyGain = 0.5f;
	} else {
		energyGain = 1.0f;
	}

	float enGainMulti = 1.0f;
	hero::Hero* const hero = target->asHero();
	if (hero != nullptr) {
		if (hero->hasTalent(hero::Talent::UNENCUMBERED_SPIRIT)) {
			const int32_t points =
				hero->pointsInTalent(hero::Talent::UNENCUMBERED_SPIRIT);

			const spd::Ref<items::armor::Armor> armor =
				hero->belongings.armor();
			if (armor != nullptr) {
				if (armor->tier <= 1 && points >= 3) {
					enGainMulti += 1.00f;
				} else if (armor->tier <= 2 && points >= 2) {
					enGainMulti += 0.75f;
				} else if (armor->tier <= 3 && points >= 1) {
					enGainMulti += 0.50f;
				}
			}

			// SEAM: RingOfForce.BrawlersStance is unported, so no such buff
			// can exist and Java's `stance == null || !stance.active` is
			// true (the weapon branch is taken).
			const spd::Ref<items::KindOfWeapon> weapon =
				hero->belongings.weapon();
			if (weapon != nullptr && weapon->isInstanceOf(kMeleeWeapon)) {
				const spd::Ref<items::weapon::melee::MeleeWeapon> melee =
					std::static_pointer_cast<
						items::weapon::melee::MeleeWeapon>(weapon);
				if (melee->tier <= 1 && points >= 3) {
					enGainMulti += 1.00f;
				} else if (melee->tier <= 2 && points >= 2) {
					enGainMulti += 0.75f;
				} else if (melee->tier <= 3 && points >= 1) {
					enGainMulti += 0.50f;
				}
			}
		}
	}
	energyGain *= enGainMulti;

	energy += energyGain;
	// If we kill while using an ability, don't apply the cap yet; it is
	// enforced after spending.
	if (target->buff(kUnarmedAbilityTracker) == nullptr) {
		energy = spd::Math::min(energy,
		                        static_cast<float>(energyCap()));
	}

	if (energy >= 1.0f && cooldown == 0) {
		// Java: ActionIndicator.setAction(this); -- unported UI.
	}
	// Java: BuffIndicator.refreshHero(); -- unported UI.
}

// Java (:211-214): 10 at base, 20 at level 30.
int32_t MonkEnergy::energyCap() {
	requireHero("energyCap");
	return spd::Math::max(10, 5 + Dungeon::hero->lvl / 2);
}

// Java (:216-237).
void MonkEnergy::abilityUsed(MonkAbility& abil) {
	energy -= static_cast<float>(abil.energyCost());
	energy = spd::Math::min(energy, static_cast<float>(energyCap()));

	hero::Hero* const hero = target != nullptr ? target->asHero() : nullptr;
	if (hero != nullptr && hero->hasTalent(hero::Talent::COMBINED_ENERGY) &&
	    abil.energyCost() >=
	        5 - hero->pointsInTalent(hero::Talent::COMBINED_ENERGY)) {
		const spd::Ref<Buff> trackerBuff =
			target->buff(kCombinedEnergyTracker);
		hero::talent::CombinedEnergyAbilityTracker* const tracker =
			static_cast<hero::talent::CombinedEnergyAbilityTracker*>(
				trackerBuff.get());
		if (tracker == nullptr || !tracker->wepAbilUsed) {
			Buff::prolong<hero::talent::CombinedEnergyAbilityTracker>(
				requireCharRef(*target, "abilityUsed"),
				kCombinedEnergyTracker, 5.0f)
				->monkAbilused = true;
		} else {
			tracker->monkAbilused = true;
			processCombinedEnergy(*tracker);
		}
	}

	if (cooldown > 0 || energy < 1.0f) {
		// Java: ActionIndicator.clearAction(this); -- unported UI.
	} else {
		// Java: ActionIndicator.refresh(); -- unported UI.
	}
	// Java: BuffIndicator.refreshHero(); -- unported UI.
}

// Java (:239-242): 100%/80%/60% energy at +1/+2/+3.
bool MonkEnergy::abilitiesEmpowered(hero::Hero& hero) {
	return energy / static_cast<float>(energyCap()) >=
	       1.2f - 0.2f * static_cast<float>(
	                        hero.pointsInTalent(
	                            hero::Talent::MONASTIC_VIGOR));
}

// Java (:244-251).
void MonkEnergy::processCombinedEnergy(
	hero::talent::CombinedEnergyAbilityTracker& tracker) {
	energy = spd::Math::min(energy + 1.0f,
	                        static_cast<float>(energyCap()));
	tracker.detach();
	if (energy >= 1.0f) {
		// Java: ActionIndicator.setAction(this); -- unported UI.
	}
	// Java: BuffIndicator.refreshHero(); -- unported UI.
}

// Java (:253-256).
spd::String MonkEnergy::actionName() {
	return messages::Messages::get(messageClass(), "action");
}

// Java (:258-261): HeroIcon.MONK_ABILITIES is unported with HeroIcon; the
// action bar is the only consumer.
int32_t MonkEnergy::actionIcon() {
	return 0;
}

// Java (:272-279).
int32_t MonkEnergy::indicatorColor() {
	requireHero("indicatorColor");
	if (abilitiesEmpowered(*Dungeon::hero)) {
		return 0xAAEE22;
	}
	return 0xA08840;
}

// Java (:281-284): GameScene.show(new WndMonkAbilities(this)) -- the window is
// unported UI.
void MonkEnergy::doAction() {
	scenes::GameScene::show(spd::makeRef<windows::WndMonkAbilities>(*this));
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
// MonkAbility (:286-682).
// ---------------------------------------------------------------------------

// Java (:288-294): the five stateless singletons, in Java's array order.
const spd::ArrayList<MonkEnergy::MonkAbility*>&
MonkEnergy::MonkAbility::abilities() {
	static Flurry flurry;
	static Focus focus;
	static Dash dash;
	static DragonKick dragonKick;
	static Meditate meditate;
	static const spd::ArrayList<MonkAbility*> kAbilities = {
		&flurry, &focus, &dash, &dragonKick, &meditate};
	return kAbilities;
}

// Java's Messages.get(this, ...) chain: MonkAbility -> java.lang.Object.
const messages::MessageClass* MonkEnergy::MonkAbility::messageClass() const {
	static const messages::MessageClass kObject{"java.lang.Object",
	                                             nullptr};
	static const messages::MessageClass kChain{kMonkAbility, &kObject};
	return &kChain;
}

// Java (:296-298).
spd::String MonkEnergy::MonkAbility::name() {
	return messages::Messages::get(messageClass(), "name");
}

// Java (:300-306).
spd::String MonkEnergy::MonkAbility::desc() {
	requireHero("MonkAbility::desc");
	if (Buff::affect<MonkEnergy>(Dungeon::hero, kName)
	        ->abilitiesEmpowered(*Dungeon::hero)) {
		return messages::Messages::get(messageClass(), "empower_desc");
	}
	return messages::Messages::get(messageClass(), "desc");
}

// Java (:310-312).
bool MonkEnergy::MonkAbility::usable(MonkEnergy& buff) {
	return buff.energy >= static_cast<float>(energyCost());
}

// Java (:314-316): null means "no targeting"; the port returns the EMPTY
// String (the Buff.h convention).
spd::String MonkEnergy::MonkAbility::targetingPrompt() {
	return spd::String("");
}

// ---------------------------------------------------------------------------
// Tracker buffs (:320-324).
// ---------------------------------------------------------------------------

const char* MonkEnergy::MonkAbility::UnarmedAbilityTracker::javaClassName()
	const {
	return kUnarmedAbilityTracker;
}

bool MonkEnergy::MonkAbility::UnarmedAbilityTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kUnarmedAbilityTracker) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass*
MonkEnergy::MonkAbility::UnarmedAbilityTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kUnarmedAbilityTracker, FlavourBuff::messageClass()};
	return &kChain;
}

const char* MonkEnergy::MonkAbility::FlurryEmpowerTracker::javaClassName()
	const {
	return kFlurryEmpowerTracker;
}

bool MonkEnergy::MonkAbility::FlurryEmpowerTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kFlurryEmpowerTracker) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass*
MonkEnergy::MonkAbility::FlurryEmpowerTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kFlurryEmpowerTracker, FlavourBuff::messageClass()};
	return &kChain;
}

const char* MonkEnergy::MonkAbility::FlurryCooldownTracker::javaClassName()
	const {
	return kFlurryCooldownTracker;
}

bool MonkEnergy::MonkAbility::FlurryCooldownTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kFlurryCooldownTracker) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass*
MonkEnergy::MonkAbility::FlurryCooldownTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kFlurryCooldownTracker, FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// Flurry (:326-415).
// ---------------------------------------------------------------------------

int32_t MonkEnergy::MonkAbility::Flurry::energyCost() {
	return 1;
}

// Java (:333-336).
bool MonkEnergy::MonkAbility::Flurry::usable(MonkEnergy& buff) {
	return MonkAbility::usable(buff) &&
	       requireTarget(buff, "Flurry::usable").buff(kFlurryCooldownTracker) ==
	           nullptr;
}

// Java (:338-348).
spd::String MonkEnergy::MonkAbility::Flurry::desc() {
	requireHero("Flurry::desc");
	const bool empowered =
		Buff::affect<MonkEnergy>(Dungeon::hero, kName)
			->abilitiesEmpowered(*Dungeon::hero);
	// 1.5x hero unarmed damage (rounds the result).
	const int32_t maxDmg = spd::Math::round(
		1.5f * static_cast<float>(Dungeon::hero->STR() - 8));
	if (empowered) {
		return messages::Messages::get(messageClass(), "empower_desc", 2,
		                               maxDmg);
	}
	return messages::Messages::get(messageClass(), "desc", 2, maxDmg);
}

// Java (:350-353).
spd::String MonkEnergy::MonkAbility::Flurry::targetingPrompt() {
	return messages::Messages::get(
		items::weapon::melee::MeleeWeapon::staticMessageClass(), "prompt");
}

// Java (:355-414). The sprite-attack callbacks run inline (the documented
// reduction, see the header).
void MonkEnergy::MonkAbility::Flurry::doAbility(
	hero::Hero& hero, std::optional<int32_t> target) {
	if (!target.has_value() || *target == -1) {
		return;
	}

	const spd::Ref<hero::Hero> heroRef = requireHeroRef(hero, "Flurry");
	Char* const enemy = Actor::findChar(*target);
	if (enemy == nullptr || enemy == &hero ||
	    hero.isCharmedBy(*enemy) ||
	    !requireLevel("Flurry").heroFOV[static_cast<size_t>(*target)]) {
		utils::GLog::w(messages::Messages::get(
			items::weapon::melee::MeleeWeapon::staticMessageClass(),
			"ability_no_target"));
		return;
	}

	if (Buff::affect<MonkEnergy>(heroRef, kName)->abilitiesEmpowered(hero)) {
		Buff::affect<FlurryEmpowerTracker>(heroRef, kFlurryEmpowerTracker,
		                                  0.0f);
	}

	const spd::Ref<UnarmedAbilityTracker> tracker =
		Buff::affect<UnarmedAbilityTracker>(heroRef, kUnarmedAbilityTracker);
	if (!hero.canAttack(enemy)) {
		utils::GLog::w(messages::Messages::get(
			items::weapon::melee::MeleeWeapon::staticMessageClass(),
			"ability_target_range"));
		tracker->detach();
		if (hero.buff(kFlurryEmpowerTracker) != nullptr) {
			hero.buff(kFlurryEmpowerTracker)->detach();
		}
		return;
	}

	// Java: hero.sprite.attack(enemy.pos, callback { ...
	//           AttackIndicator.target(enemy);
	hero.attack(enemy, 1.5f, 0.0f, Char::INFINITE_ACCURACY);
	if (enemy->isAlive()) {
		// Java: hero.sprite.attack(enemy.pos, callback { ...
		hero.attack(enemy, 1.5f, 0.0f, Char::INFINITE_ACCURACY);
	}
	Invisibility::dispel();
	hero.next();
	tracker->detach();
	Buff::affect<MonkEnergy>(heroRef, kName)->abilityUsed(*this);
	if (hero.buff(kFlurryEmpowerTracker) != nullptr) {
		hero.buff(kFlurryEmpowerTracker)->detach();
	}
	Buff::affect<FlurryCooldownTracker>(heroRef, kFlurryCooldownTracker,
	                                   0.0f);
}

const messages::MessageClass*
MonkEnergy::MonkAbility::Flurry::messageClass() const {
	static const messages::MessageClass kChain{
		kFlurryName, MonkAbility::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// Focus (:417-460).
// ---------------------------------------------------------------------------

int32_t MonkEnergy::MonkAbility::Focus::energyCost() {
	return 2;
}

// Java (:424-427).
bool MonkEnergy::MonkAbility::Focus::usable(MonkEnergy& buff) {
	return MonkAbility::usable(buff) &&
	       requireTarget(buff, "Focus::usable").buff(kFocusBuff) == nullptr;
}

// Java (:429-439).
void MonkEnergy::MonkAbility::Focus::doAbility(
	hero::Hero& hero, std::optional<int32_t> target) {
	(void)target;
	const spd::Ref<hero::Hero> heroRef = requireHeroRef(hero, "Focus");
	Buff::affect<FocusBuff>(heroRef, kFocusBuff);

	if (Buff::affect<MonkEnergy>(heroRef, kName)->abilitiesEmpowered(hero)) {
		hero.next();
	} else {
		hero.spendAndNext(1.0f);
	}
	Buff::affect<MonkEnergy>(heroRef, kName)->abilityUsed(*this);
}

const messages::MessageClass*
MonkEnergy::MonkAbility::Focus::messageClass() const {
	static const messages::MessageClass kChain{
		kFocusName, MonkAbility::messageClass()};
	return &kChain;
}

// Java (:443-446).
MonkEnergy::MonkAbility::Focus::FocusBuff::FocusBuff() {
	type = buffType::POSITIVE;
	announced = true;
}

// Java (:448-451).
int32_t MonkEnergy::MonkAbility::Focus::FocusBuff::icon() {
	return ui::BuffIndicator::MIND_VISION;
}

// Java (:453-456).
void MonkEnergy::MonkAbility::Focus::FocusBuff::tintIcon(
	watabou::noosa::Image& icon) {
	icon.hardlight(0.25f, 1.5f, 1.0f);
}

const char*
MonkEnergy::MonkAbility::Focus::FocusBuff::javaClassName() const {
	return kFocusBuff;
}

bool MonkEnergy::MonkAbility::Focus::FocusBuff::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kFocusBuff) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass*
MonkEnergy::MonkAbility::Focus::FocusBuff::messageClass() const {
	static const messages::MessageClass kChain{kFocusBuff,
	                                            Buff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// Dash (:462-526).
// ---------------------------------------------------------------------------

int32_t MonkEnergy::MonkAbility::Dash::energyCost() {
	return 3;
}

// Java (:470-473).
spd::String MonkEnergy::MonkAbility::Dash::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:475-525). The sprite jump callback runs inline.
void MonkEnergy::MonkAbility::Dash::doAbility(
	hero::Hero& hero, std::optional<int32_t> target) {
	if (!target.has_value() || *target == -1) {
		return;
	}

	const spd::Ref<hero::Hero> heroRef = requireHeroRef(hero, "Dash");
	int32_t range = 4;
	if (Buff::affect<MonkEnergy>(heroRef, kName)->abilitiesEmpowered(hero)) {
		range += 4;
	}

	requireHero("Dash");
	if (Dungeon::hero->rooted) {
		scenes::PixelScene::shake(1.0f, 1.0f);
		utils::GLog::w(messages::Messages::get(
			items::weapon::melee::MeleeWeapon::staticMessageClass(),
			"ability_target_range"));
		return;
	}

	levels::Level& level = requireLevel("Dash");
	if (level.distance(hero.pos, *target) > range) {
		utils::GLog::w(messages::Messages::get(
			items::weapon::melee::MeleeWeapon::staticMessageClass(),
			"ability_target_range"));
		return;
	}

	if (Actor::findChar(*target) != nullptr) {
		utils::GLog::w(messages::Messages::get(
			items::weapon::melee::MeleeWeapon::staticMessageClass(),
			"ability_occupied"));
		return;
	}

	const mechanics::Ballistica dash(hero.pos, *target,
	                                 mechanics::Ballistica::PROJECTILE);

	if (dash.collisionPos != target ||
	    (level.solid[static_cast<size_t>(*target)] &&
	     !level.passable[static_cast<size_t>(*target)])) {
		utils::GLog::w(messages::Messages::get(
			items::weapon::melee::MeleeWeapon::staticMessageClass(),
			"ability_target_range"));
		return;
	}

	hero.busy();
	// Java: Sample.INSTANCE.play(Assets.Sounds.MISS);
	//       hero.sprite.emitter().start(...); -- sprite/audio, unported.
	// Java: hero.sprite.jump(hero.pos, target, 0, 0.1f, callback { ...
	if (level.map[static_cast<size_t>(hero.pos)] ==
	    levels::Terrain::OPEN_DOOR) {
		levels::features::Door::leave(hero.pos);
	}
	hero.pos = *target;
	level.occupyCell(hero);
	hero.next();
	// });

	Buff::affect<MonkEnergy>(heroRef, kName)->abilityUsed(*this);
}

const messages::MessageClass*
MonkEnergy::MonkAbility::Dash::messageClass() const {
	static const messages::MessageClass kChain{
		kDashName, MonkAbility::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// DragonKick (:528-619).
// ---------------------------------------------------------------------------

int32_t MonkEnergy::MonkAbility::DragonKick::energyCost() {
	return 4;
}

// Java (:535-544).
spd::String MonkEnergy::MonkAbility::DragonKick::desc() {
	requireHero("DragonKick::desc");
	const bool empowered =
		Buff::affect<MonkEnergy>(Dungeon::hero, kName)
			->abilitiesEmpowered(*Dungeon::hero);
	const int32_t str = Dungeon::hero->STR() - 8;
	if (empowered) {
		// 9x hero unarmed damage.
		return messages::Messages::get(messageClass(), "empower_desc", 9,
		                               9 * str);
	}
	// 6x hero unarmed damage.
	return messages::Messages::get(messageClass(), "desc", 6, 6 * str);
}

// Java (:546-549).
spd::String MonkEnergy::MonkAbility::DragonKick::targetingPrompt() {
	return messages::Messages::get(
		items::weapon::melee::MeleeWeapon::staticMessageClass(), "prompt");
}

// Java (:551-618). The sprite callback runs inline.
void MonkEnergy::MonkAbility::DragonKick::doAbility(
	hero::Hero& hero, std::optional<int32_t> target) {
	if (!target.has_value() || *target == -1) {
		return;
	}

	const spd::Ref<hero::Hero> heroRef =
		requireHeroRef(hero, "DragonKick");
	Char* const enemy = Actor::findChar(*target);
	if (enemy == nullptr || enemy == &hero ||
	    hero.isCharmedBy(*enemy) ||
	    !requireLevel("DragonKick")
	         .heroFOV[static_cast<size_t>(*target)]) {
		utils::GLog::w(messages::Messages::get(
			items::weapon::melee::MeleeWeapon::staticMessageClass(),
			"ability_no_target"));
		return;
	}

	const spd::Ref<UnarmedAbilityTracker> tracker =
		Buff::affect<UnarmedAbilityTracker>(heroRef, kUnarmedAbilityTracker);
	if (!hero.canAttack(enemy)) {
		utils::GLog::w(messages::Messages::get(
			items::weapon::melee::MeleeWeapon::staticMessageClass(),
			"ability_target_range"));
		tracker->detach();
		return;
	}

	// Java: hero.sprite.attack(enemy.pos, callback { ...
	//           AttackIndicator.target(enemy);
	const bool empowered =
		Buff::affect<MonkEnergy>(heroRef, kName)->abilitiesEmpowered(hero);

	const int32_t oldPos = enemy->pos;
	// Java: Sample.INSTANCE.play(Assets.Sounds.HIT_STRONG) on a hit -- audio.
	hero.attack(enemy, empowered ? 9.0f : 6.0f, 0.0f,
	            Char::INFINITE_ACCURACY);

	if (oldPos == enemy->pos) {
		// Trace a ballistica to our target (which will also extend past
		// them), then trim it to just the part that goes past them.
		mechanics::Ballistica trajectory(hero.pos, enemy->pos,
		                                mechanics::Ballistica::STOP_TARGET);
		trajectory = mechanics::Ballistica(
			trajectory.collisionPos.value(),
			trajectory.path.get(trajectory.path.size() - 1),
			mechanics::Ballistica::PROJECTILE);
		items::wands::WandOfBlastWave::throwChar(*enemy, trajectory, 6,
		                                        true, false, &hero);

		if (trajectory.dist > 0 && enemy->isActive()) {
			Buff::affect<Paralysis>(
				requireCharRef(*enemy, "DragonKick"),
				kParalysis,
				static_cast<float>(
					spd::Math::min(6, trajectory.dist)));
		}
	}
	Invisibility::dispel();
	hero.spendAndNext(hero.attackDelay());
	tracker->detach();
	Buff::affect<MonkEnergy>(heroRef, kName)->abilityUsed(*this);

	if (empowered) {
		for (const spd::Ref<Actor>& actorRef : Actor::chars()) {
			Char* const ch = actorRef->asChar();
			if (ch == nullptr || ch == enemy ||
			    ch->alignment != Char::Alignment::ENEMY) {
				continue;
			}
			if (!requireLevel("DragonKick").adjacent(ch->pos, hero.pos)) {
				continue;
			}
			// Same trajectory trim and knock-back as above.
			mechanics::Ballistica aoeTrajectory(
				hero.pos, ch->pos, mechanics::Ballistica::STOP_TARGET);
			aoeTrajectory = mechanics::Ballistica(
				aoeTrajectory.collisionPos.value(),
				aoeTrajectory.path.get(
					aoeTrajectory.path.size() - 1),
				mechanics::Ballistica::PROJECTILE);
			items::wands::WandOfBlastWave::throwChar(
				*ch, aoeTrajectory, 6, true, false, &hero);

			if (aoeTrajectory.dist > 0 && enemy->isActive()) {
				// Java reads enemy.isActive() here too (:610).
				Buff::affect<Paralysis>(
					requireCharRef(*ch, "DragonKick"),
					kParalysis,
					static_cast<float>(
						spd::Math::min(6, aoeTrajectory.dist)));
			}
		}
	}
	// });
}

const messages::MessageClass*
MonkEnergy::MonkAbility::DragonKick::messageClass() const {
	static const messages::MessageClass kChain{
		kDragonKickName, MonkAbility::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// Meditate (:621-680).
// ---------------------------------------------------------------------------

int32_t MonkEnergy::MonkAbility::Meditate::energyCost() {
	return 5;
}

// Java (:628-673).
void MonkEnergy::MonkAbility::Meditate::doAbility(
	hero::Hero& hero, std::optional<int32_t> target) {
	(void)target;
	const spd::Ref<hero::Hero> heroRef = requireHeroRef(hero, "Meditate");

	// Java: hero.sprite.operate(hero.pos);
	//       GameScene.flash(0x88000000, false);
	//       Sample.INSTANCE.play(Assets.Sounds.SCAN);
	// -- sprite/audio/visual, unported.

	for (const spd::Ref<Buff>& b : hero.buffs()) {
		if (b->type == buffType::NEGATIVE &&
		    !b->isInstanceOf(kAllyBuff) &&
		    !b->isInstanceOf(kLostInventory)) {
			b->detach();
		}
	}

	// Five wait actions instead of one 5-tick action, so time-freeze-like
	// effects cannot eat the whole duration.
	for (int32_t i = 0; i < 5; i++) {
		hero.spendConstant(Actor::TICK);
	}

	if (Buff::affect<MonkEnergy>(heroRef, kName)->abilitiesEmpowered(hero)) {
		const int32_t toHeal = spd::Math::round(
			static_cast<float>(hero.HT - hero.HP) / 5.0f);
		if (toHeal > 0) {
			Buff::affect<Healing>(heroRef, kHealing)
				->setHeal(toHeal, 0.0f, 1);
		}
		Buff::affect<MeditateResistance>(heroRef, kMeditateResistance,
		                                 hero.cooldown());
	}

	Actor::addDelayed(spd::makeRef<DelayedRecharge>(heroRef),
	                  hero.cooldown() - 1.0f);

	hero.next();
	hero.busy();
	Buff::affect<MonkEnergy>(heroRef, kName)->abilityUsed(*this);
}

const messages::MessageClass*
MonkEnergy::MonkAbility::Meditate::messageClass() const {
	static const messages::MessageClass kChain{
		kMeditateName, MonkAbility::messageClass()};
	return &kChain;
}

// Java (:677): actPriority = HERO_PRIO+1; ends just before the hero acts.
MonkEnergy::MonkAbility::Meditate::MeditateResistance::MeditateResistance() {
	actPriority_ = Actor::HERO_PRIO + 1;
}

const char*
MonkEnergy::MonkAbility::Meditate::MeditateResistance::javaClassName() const {
	return kMeditateResistance;
}

bool MonkEnergy::MonkAbility::Meditate::MeditateResistance::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kMeditateResistance) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass*
MonkEnergy::MonkAbility::Meditate::MeditateResistance::messageClass() const {
	static const messages::MessageClass kChain{
		kMeditateResistance, FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy",
	MonkEnergy);

const bool kUnarmedRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy$"
	"MonkAbility$UnarmedAbilityTracker",
	MonkEnergy::MonkAbility::UnarmedAbilityTracker);

const bool kFlurryEmpowerRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy$"
	"MonkAbility$FlurryEmpowerTracker",
	MonkEnergy::MonkAbility::FlurryEmpowerTracker);

const bool kFlurryCooldownRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy$"
	"MonkAbility$FlurryCooldownTracker",
	MonkEnergy::MonkAbility::FlurryCooldownTracker);

const bool kFocusBuffRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy$"
	"MonkAbility$Focus$FocusBuff",
	MonkEnergy::MonkAbility::Focus::FocusBuff);

const bool kMeditateResistanceRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy$"
	"MonkAbility$Meditate$MeditateResistance",
	MonkEnergy::MonkAbility::Meditate::MeditateResistance);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
