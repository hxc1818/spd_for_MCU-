// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero
// (SPN v4.0.3), HEADLESS CORE. See Hero.h.

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <optional>
#include <string>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {

namespace {

namespace utils = spd::game::com::watabou::utils;

// Loud refusal for a dependency with no port yet -- the same shape as
// items::unportedMethod (Item.cpp) and levels' file-local one (Level.cpp).
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// --- Java class names the guarded branches name ------------------------------
constexpr const char* kAscensionChallenge =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AscensionChallenge";
constexpr const char* kPotionOfExperience =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfExperience";

// --- Buff names the ported bodies query by class name (-fno-rtti rule) ------
// Only the presence is ever tested: when one is attached, the method that
// needed its unported members refuses.
constexpr const char* kAdrenalineSurge =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AdrenalineSurge";
constexpr const char* kAwareness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Awareness";
constexpr const char* kAlchemistsToolkitKitEnergy =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.AlchemistsToolkit$kitEnergy";
constexpr const char* kBerserk =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Berserk";
constexpr const char* kElixirHTBoost =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs.ElixirOfMight$HTBoost";
constexpr const char* kEndureTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.warrior.Endure$EndureTracker";
constexpr const char* kEtherealChainsChainsRecharge =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.EtherealChains$chainsRecharge";
constexpr const char* kForesight =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Foresight";
constexpr const char* kGreaterHaste =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.GreaterHaste";
constexpr const char* kHornOfPlentyHornRecharge =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.HornOfPlenty$hornRecharge";
constexpr const char* kLevitation =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Levitation";
constexpr const char* kMasterThievesArmbandThievery =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.MasterThievesArmband$Thievery";
constexpr const char* kMindVision =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MindVision";
constexpr const char* kMomentum =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Momentum";
constexpr const char* kNaturesPowerTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.huntress.NaturesPower$naturesPowerTracker";
constexpr const char* kTalismanForesight =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.TalismanOfForesight$Foresight";
constexpr const char* kWandPreservationCounter =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$WandPreservationCounter";

// --- the combat batch's class names -----------------------------------------
constexpr const char* kMonkUnarmedTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy$"
	"MonkAbility$UnarmedAbilityTracker";
constexpr const char* kMonkFocus =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy$"
	"MonkAbility$Focus$FocusBuff";
constexpr const char* kSwordDance =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Scimitar$"
	"SwordDance";
constexpr const char* kComboParryTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Combo$ParryTracker";
constexpr const char* kRoundShieldGuardTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.RoundShield$"
	"GuardTracker";
constexpr const char* kQuarterstaffDefensiveStance =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Quarterstaff$"
	"DefensiveStance";
constexpr const char* kLiquidAgilEVATracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"LiquidAgilEVATracker";
constexpr const char* kLethalMomentumTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"LethalMomentumTracker";
constexpr const char* kHoldFast =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.HoldFast";
constexpr const char* kBodyForm =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.BodyForm$"
	"BodyFormBuff";
constexpr const char* kHolyWep =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.HolyWeapon$"
	"HolyWepBuff";
constexpr const char* kSmiteTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.Smite$"
	"SmiteTracker";
constexpr const char* kHolyWard =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.HolyWard$"
	"HolyArmBuff";
constexpr const char* kRockArmor =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfLivingEarth$"
	"RockArmor";
constexpr const char* kAscendedForm =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"AscendedForm$AscendBuff";
constexpr const char* kFlail =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Flail";
constexpr const char* kWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";
constexpr const char* kMissileWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"MissileWeapon";

// --- the damage/death batch's class names -----------------------------------
constexpr const char* kAnkh =
	"com.shatteredpixel.shatteredpixeldungeon.items.Ankh";
constexpr const char* kTimekeepersHourglassTimeStasis =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TimekeepersHourglass$timeStasis";
constexpr const char* kTimeStasis =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.TimeStasis";
constexpr const char* kHunger =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hunger";
constexpr const char* kViscosityDeferedDamage =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs."
	"Viscosity$DeferedDamage";
constexpr const char* kDrowsy =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Drowsy";
constexpr const char* kChallengeArena =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfChallenge$ChallengeArena";
constexpr const char* kMeditateResistance =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy$"
	"MonkAbility$Meditate$MeditateResistance";
constexpr const char* kCapeOfThornsThorns =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"CapeOfThorns$Thorns";
constexpr const char* kWarriorFoodImmunity =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"WarriorFoodImmunity";
constexpr const char* kDuelParticipant =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist."
	"Challenge$DuelParticipant";
constexpr const char* kTenacity =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings."
	"RingOfTenacity$Tenacity";
constexpr const char* kMagicImmune =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
constexpr const char* kSpiritForm =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"SpiritForm$SpiritFormBuff";

// --- Save keys, Java's spelling (:294-304) ----------------------------------
constexpr const char* CLASS = "class";
constexpr const char* SUBCLASS = "subClass";
constexpr const char* ABILITY = "armorAbility";
constexpr const char* ATTACK = "attackSkill";
constexpr const char* DEFENSE = "defenseSkill";
constexpr const char* STRENGTH = "STR";
constexpr const char* STR_BONUS = "STR_BONUS";
constexpr const char* LEVEL = "lvl";
constexpr const char* EXPERIENCE = "exp";
constexpr const char* HTBOOST = "htboost";

// Java: Hero.class.getName() -- the registry key.
constexpr const char* kJavaClassName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";

// Java's `(int)Math.ceil(double)`: NaN -> 0, saturation at the int range,
// otherwise the ceiling. C++'s double->int conversion is UB out of range.
int32_t javaCeilToInt(double v) {
	if (std::isnan(v)) return 0;
	if (v >= 2147483647.0) return INT32_MAX;
	if (v <= -2147483648.0) return INT32_MIN;
	return static_cast<int32_t>(std::ceil(v));
}

const bool kHeroRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero", Hero);

}  // namespace

// ---------------------------------------------------------------------------
// Construction (:199-258).
// ---------------------------------------------------------------------------

Hero::Hero() : belongings(this) {
	// Java instance initializer (:199-203).
	actPriority_ = Actor::HERO_PRIO;
	alignment = Alignment::ALLY;

	// Java (:252-257).
	HP = HT = 20;
	STR_ = STARTING_STR;
}

const char* Hero::javaClassName() const {
	return kJavaClassName;
}

// ---------------------------------------------------------------------------
// Stats (:260-292).
// ---------------------------------------------------------------------------

// Java: public void updateHT(boolean boostHP) (:260-275).
//
// RingOfMight.HTMultiplier(this) is gear-dependent: with no ring equipped its
// factor is exactly 1, so Math.round(multiplier*HT) is HT. A non-null ring
// refuses. ElixirOfMight.HTBoost is a buff; a non-null one refuses because its
// boost() belongs to the unported class.
void Hero::updateHT(bool boostHP) {
	const int32_t curHT = HT;

	HT = 20 + 5 * (lvl - 1) + HTBoost;

	if (belongings.ring() != nullptr) {
		unportedMethod("Hero::updateHT(RingOfMight)", "RingOfMight");
	}

	if (buff(kElixirHTBoost) != nullptr) {
		unportedMethod("Hero::updateHT(ElixirOfMight)", "ElixirOfMight$HTBoost");
	}

	if (boostHP) {
		HP += std::max(HT - curHT, 0);
	}
	HP = std::min(HP, HT);
}

// Java: public int STR() (:277-292). RingOfMight's bonus needs a ring
// (refused when one exists) and AdrenalineSurge's boost is a buff (refused
// when attached); the STRONGMAN talent is real now and adds Java's exact
// floor(STR * (0.03 + 0.05*points)).
int32_t Hero::STR() const {
	int32_t strBonus = 0;

	if (belongings.ring() != nullptr) {
		unportedMethod("Hero::STR(RingOfMight)", "RingOfMight");
	}

	if (buff(kAdrenalineSurge) != nullptr) {
		unportedMethod("Hero::STR(AdrenalineSurge)", "AdrenalineSurge");
	}

	if (hasTalent(Talent::STRONGMAN)) {
		// Java: (int)Math.floor(STR * (0.03f + 0.05f*points)). The cast
		// saturates in Java; Math::toInt is the port's saturating conversion.
		strBonus += Math::toInt(Math::floor(
			static_cast<float>(STR_) *
			(0.03f +
			 0.05f * static_cast<float>(pointsInTalent(Talent::STRONGMAN)))));
	}

	return STR_ + strBonus;
}

// ---------------------------------------------------------------------------
// Save (:294-352).
// ---------------------------------------------------------------------------

void Hero::storeInBundle(spd::Bundle& bundle) const {
	Char::storeInBundle(bundle);

	bundle.putEnum(CLASS, HERO_CLASS_NAMES, static_cast<int>(heroClass));
	bundle.putEnum(SUBCLASS, HERO_SUB_CLASS_NAMES, static_cast<int>(subClass));

	// Java: bundle.put(ABILITY, armorAbility); -- Bundle::put writes nothing
	// for a null Bundlable, exactly Java's org.json put(key, null).
	if (armorAbility != nullptr) {
		bundle.putBundlable(ABILITY, armorAbility.get());
	}

	// Java: Talent.storeTalentsInBundle(bundle, this) (:1146-1167). Java's
	// method clamps over-max points back into the hero's map; Bundlable's
	// store is const here, so the mutation is an explicit const_cast, not a
	// dropped side effect (Talent.cpp).
	talent::storeTalentsInBundle(bundle, const_cast<Hero&>(*this));

	bundle.putInt(ATTACK, attackSkill_);
	bundle.putInt(DEFENSE, defenseSkill_);

	bundle.putInt(STRENGTH, STR_);
	// Java (:320-321): the bonus is stored for previewing runs.
	bundle.putInt(STR_BONUS, STR() - STR_);

	bundle.putInt(LEVEL, lvl);
	bundle.putInt(EXPERIENCE, exp);

	bundle.putInt(HTBOOST, HTBoost);

	belongings.storeInBundle(bundle);
}

void Hero::restoreFromBundle(spd::Bundle& bundle) {
	// Java reads these three BEFORE super (:334-337).
	lvl = bundle.getInt(LEVEL);
	exp = bundle.getInt(EXPERIENCE);
	HTBoost = bundle.getInt(HTBOOST);

	Char::restoreFromBundle(bundle);

	heroClass = static_cast<HeroClass>(
		bundle.getEnum(CLASS, HERO_CLASS_NAMES, HERO_CLASS_COUNT));
	subClass = static_cast<HeroSubClass>(
		bundle.getEnum(SUBCLASS, HERO_SUB_CLASS_NAMES, HERO_SUB_CLASS_COUNT));

	// Java: armorAbility = (ArmorAbility)bundle.get(ABILITY); (:335). A real
	// ability object aborts in Bundle::get (the concrete class is unported);
	// a missing/null entry leaves the slot empty, exactly Java.
	if (bundle.contains(ABILITY)) {
		armorAbility = spd::Ref<abilities::ArmorAbility>(
			static_cast<abilities::ArmorAbility*>(bundle.get(ABILITY)));
	}

	// Java: Talent.restoreTalentsFromBundle(bundle, this) (:336).
	talent::restoreTalentsFromBundle(bundle, *this);

	attackSkill_ = bundle.getInt(ATTACK);
	defenseSkill_ = bundle.getInt(DEFENSE);

	STR_ = bundle.getInt(STRENGTH);

	belongings.restoreFromBundle(bundle);
}

// Java: public static void preview(GamesInProgress.Info info, Bundle bundle)
// (:354-365) -- LOUD STUB; GamesInProgress.Info is unported, so the parameter
// is reduced to the bundle.
void Hero::preview(spd::Bundle& bundle) {
	(void)bundle;
	unportedMethod("Hero::preview",
	               "GamesInProgress::Info, Char, HeroClass, HeroSubClass and "
	               "Belongings::preview");
}

// ---------------------------------------------------------------------------
// Talents (:367-420).
// ---------------------------------------------------------------------------

bool Hero::hasTalent(Talent talent) const {
	return pointsInTalent(talent) > 0;
}

// Java (:371-379): the first tier map that lists the talent wins.
int32_t Hero::pointsInTalent(Talent talent) const {
	for (int32_t i = 0; i < talents.size(); ++i) {
		const spd::LinkedHashMap<Talent, int32_t>& tier = talents.get(i);
		for (const Talent f : tier.keySet()) {
			if (f == talent) return tier.get(f);
		}
	}
	return 0;
}

// Java (:381-389): the Java loop increments the talent in EVERY tier that
// lists it (only one ever does), then runs the upgrade hook.
void Hero::upgradeTalent(Talent talent) {
	for (int32_t i = 0; i < talents.size(); ++i) {
		spd::LinkedHashMap<Talent, int32_t>& tier = talents.get(i);
		for (const Talent f : tier.keySet()) {
			if (f == talent) tier.put(talent, tier.get(talent) + 1);
		}
	}
	talent::onTalentUpgraded(*this, talent);
}

// Java (:391-397).
int32_t Hero::talentPointsSpent(int32_t tier) const {
	int32_t total = 0;
	for (const int32_t i : talents.get(tier - 1).values()) {
		total += i;
	}
	return total;
}

// Java (:399-407).
int32_t Hero::talentPointsAvailable(int32_t tier) const {
	const int32_t* const thresholds = talent::TALENT_TIER_LEVEL_THRESHOLDS;
	if (lvl < (thresholds[tier] - 1) ||
	    (tier == 3 && subClass == HeroSubClass::NONE) ||
	    (tier == 4 && armorAbility == nullptr)) {
		return 0;
	} else if (lvl >= thresholds[tier + 1]) {
		return thresholds[tier + 1] - thresholds[tier] -
		       talentPointsSpent(tier) + bonusTalentPoints(tier);
	} else {
		return 1 + lvl - thresholds[tier] - talentPointsSpent(tier) +
		       bonusTalentPoints(tier);
	}
}

// Java (:409-419). The Divine Inspiration tracker is unported: with one
// attached the isBoosted() read cannot be answered, so it refuses; otherwise
// Java's answer is 0.
int32_t Hero::bonusTalentPoints(int32_t tier) const {
	const int32_t* const thresholds = talent::TALENT_TIER_LEVEL_THRESHOLDS;
	if (lvl < (thresholds[tier] - 1) ||
	    (tier == 3 && subClass == HeroSubClass::NONE) ||
	    (tier == 4 && armorAbility == nullptr)) {
		return 0;
	}
	if (buff("com.shatteredpixel.shatteredpixeldungeon.items.potions."
	         "exotic.PotionOfDivineInspiration$DivineInspirationTracker") !=
	    nullptr) {
		unportedMethod("Hero::bonusTalentPoints",
		               "PotionOfDivineInspiration$DivineInspirationTracker");
	}
	return 0;
}

// ---------------------------------------------------------------------------
// Identity (:422-424).
// ---------------------------------------------------------------------------

spd::String Hero::className() const {
	// Java: subClass == null || subClass == NONE ? heroClass.title() :
	// subClass.title(). A C++ enum cannot be null; NONE is the rest.
	if (subClass == HeroSubClass::NONE) {
		return heroClassTitle(heroClass);
	}
	return heroSubClassTitle(subClass);
}

// ---------------------------------------------------------------------------
// Time (:822-842). Public shadows of Char's protected members, exactly like
// the Java overrides.
// ---------------------------------------------------------------------------

void Hero::spend(float time) {
	Char::spend(time);
}

void Hero::spendConstant(float time) {
	Char::spendConstant(time);
}

void Hero::spendAndNextConstant(float time) {
	busy();
	spendConstant(time);
	next();
}

void Hero::spendAndNext(float time) {
	busy();
	spend(time);
	next();
}

// ---------------------------------------------------------------------------
// The turn (:844-1041).
// ---------------------------------------------------------------------------

void Hero::busy() {
	ready_ = false;
}

void Hero::next() {
	// Java: @Override public void next() { if (isAlive()) super.next(); }
	// SHADOW: Actor::next() is not virtual, so calls through Actor* skip this
	// guard (see Hero.h).
	if (isAlive()) {
		Actor::next();
	}
}

bool Hero::isAlive() const {
	// Java (:2328-2338): a Berserk buff can keep a 0-HP hero alive. Berserk
	// is unported; a non-null one refuses, and with none the answer is
	// HP > 0 (Char::isAlive).
	if (HP <= 0) {
		if (buff(kBerserk) != nullptr) {
			unportedMethod("Hero::isAlive(Berserk)", "Berserk");
		}
		return false;
	}
	return Char::isAlive();
}

void Hero::interrupt() {
	if (isAlive() && curAction != nullptr &&
	    ((curAction->type() == HeroAction::Type::MOVE &&
	      static_cast<HeroAction::Move*>(curAction.get())->dst != pos) ||
	     curAction->type() == HeroAction::Type::LVL_TRANSITION)) {
		lastAction = curAction;
	}
	curAction = nullptr;
	// Java: GameScene.resetKeyHold(); -- UI input only, no headless state.
	resting = false;
}

void Hero::resume() {
	curAction = lastAction;
	lastAction = nullptr;
	damageInterrupt = false;
	next();
}

// Java: private void ready() (:948-994).
void Hero::ready() {
	// Java: if (sprite.looping()) sprite.idle(); -- CharSprite unported. The
	// headless no-sprite case skips the visual; a non-null sprite refuses.
	if (sprite != nullptr) {
		unportedMethod("Hero::ready(sprite)", "CharSprite");
	}
	curAction = nullptr;
	damageInterrupt = true;
	waitOrPickup = false;
	ready_ = true;
	canSelfTrample_ = true;

	// Java: AttackIndicator.updateState(); GameScene.ready(); -- UI-only,
	// no headless state.
	//
	// Java (:961-993): the VaultLevel injury warning needs VaultLevel,
	// SPDSettings, Statistics, WndOptions, ImpSprite and
	// ShatteredPixelDungeon. No VaultLevel can exist in this build (no level
	// subclass is ported), so the branch is unreachable and documented here
	// instead of half-ported.
}

bool Hero::act() {
	levels::Level& level = requireLevel();

	// Java: fieldOfView = Dungeon.level.heroFOV; (:848)
	fieldOfView = level.heroFOV;

	if (buff(kEndureTracker) != nullptr) {
		unportedMethod("Hero::act(Endure)", "Endure$EndureTracker");
	}

	if (!ready_) {
		// Java: a full observe unless resting with neither MindVision nor
		// Awareness.
		if (!resting || buff(kMindVision) != nullptr ||
		    buff(kAwareness) != nullptr) {
			Dungeon::observe();  // loud stub (Dungeon.cpp)
		} else {
			level.updateFieldOfView(*this, fieldOfView);
			// Java's fieldOfView IS Dungeon.level.heroFOV (one array); the
			// port's BoolArray is a value, so the write-back restores the
			// aliasing for every later reader of heroFOV.
			level.heroFOV = fieldOfView;
		}
	}

	checkVisibleMobs();

	if (buff(kTalismanForesight) != nullptr) {
		unportedMethod("Hero::act(TalismanOfForesight)",
		               "TalismanOfForesight$Foresight");
	}

	// Java: BuffIndicator.refreshHero(); BuffIndicator.refreshBoss(); --
	// rendering-only, no headless state.

	if (paralysed > 0) {
		curAction = nullptr;
		spendAndNext(Actor::TICK);
		return false;
	}

	bool actResult;
	if (curAction == nullptr) {
		if (resting) {
			spendConstant(TIME_TO_REST);
			next();
		} else {
			ready();
		}

		// Java (:889-896): process search buffs when the level just loaded.
		if (Actor::now() == 0.0f) {
			if (buff(kForesight) != nullptr) {
				search(false);
			} else if (buff(kTalismanForesight) != nullptr) {
				unportedMethod("Hero::act(load-time foresight)",
				               "TalismanOfForesight$Foresight");
			}
		}

		actResult = false;
	} else {
		resting = false;
		ready_ = false;

		switch (curAction->type()) {
		case HeroAction::Type::MOVE:
			actResult =
				actMove(*static_cast<HeroAction::Move*>(curAction.get()));
			break;
		case HeroAction::Type::INTERACT:
			actResult = actInteract(
				*static_cast<HeroAction::Interact*>(curAction.get()));
			break;
		case HeroAction::Type::BUY:
			actResult =
				actBuy(*static_cast<HeroAction::Buy*>(curAction.get()));
			break;
		case HeroAction::Type::PICKUP:
			actResult = actPickUp(
				*static_cast<HeroAction::PickUp*>(curAction.get()));
			break;
		case HeroAction::Type::OPEN_CHEST:
			actResult = actOpenChest(
				*static_cast<HeroAction::OpenChest*>(curAction.get()));
			break;
		case HeroAction::Type::UNLOCK:
			actResult =
				actUnlock(*static_cast<HeroAction::Unlock*>(curAction.get()));
			break;
		case HeroAction::Type::MINE:
			actResult =
				actMine(*static_cast<HeroAction::Mine*>(curAction.get()));
			break;
		case HeroAction::Type::LVL_TRANSITION:
			actResult = actTransition(
				*static_cast<HeroAction::LvlTransition*>(curAction.get()));
			break;
		case HeroAction::Type::ATTACK:
			actResult = actAttack(
				*static_cast<HeroAction::Attack*>(curAction.get()));
			break;
		case HeroAction::Type::ALCHEMY:
			actResult = actAlchemy(
				*static_cast<HeroAction::Alchemy*>(curAction.get()));
			break;
		default:
			// Java's trailing `else actResult = false;`
			actResult = false;
			break;
		}
	}

	return actResult;
}

// Java: public Char attackTarget() (:1512-1514).
Char* Hero::attackTarget() {
	return attackTarget_;
}

// Java: private boolean actMove(HeroAction.Move action) (:1025-1041).
bool Hero::actMove(HeroAction::Move& action) {
	if (getCloser(action.dst)) {
		canSelfTrample_ = false;
		return true;
	} else if (pos == action.dst && canSelfTrample()) {
		// Hero moves in place if there is grass to trample.
		canSelfTrample_ = false;
		requireLevel().pressCell(pos);
		spendAndNext(1.0f / speed());
		return false;
	} else {
		ready();
		return false;
	}
}

// Java: public boolean canSelfTrample() (:1015-1023).
bool Hero::canSelfTrample() {
	if (!canSelfTrample_ || rooted || flying) return false;
	levels::Level& level = requireLevel();
	return level.map[static_cast<size_t>(pos)] == levels::Terrain::HIGH_GRASS ||
	       (heroClass != HeroClass::HUNTRESS &&
	        level.map[static_cast<size_t>(pos)] ==
	            levels::Terrain::FURROWED_GRASS) ||
	       level.plants.get(pos) != nullptr;
}

// Java: private boolean getCloser(final int target) (:1819-1930).
//
// Headless port of the decision logic. Refused branches (each guarded, so the
// representable world is Java-exact): PixelScene.shake (rendering-only),
// walkingToVisibleTrapInFog (always false: handle() is unported), GreaterHaste,
// Chasm (pit), Levitation.detachesWithinDelay, Momentum, and the sprite move.
bool Hero::getCloser(int32_t target) {
	levels::Level& level = requireLevel();

	if (target == pos) return false;

	if (rooted) {
		// Java: PixelScene.shake(1, 1f); -- rendering-only.
		return false;
	}

	int32_t step = -1;

	if (level.adjacent(pos, target)) {
		path.clear();  // Java: path = null (empty is the port's null)

		if (Actor::findChar(target) == nullptr) {
			if (target < 0 || target >= level.length()) {
				// Java indexes passable[target] unchecked.
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"Hero::getCloser(): target %d is outside the level",
					target);
			}
			if (level.passable[static_cast<size_t>(target)] ||
			    level.avoid[static_cast<size_t>(target)]) {
				step = target;
			}
			if (walkingToVisibleTrapInFog &&
			    level.traps.get(target) != nullptr) {
				// Java reads trap.visible && trap.active; Trap is unported.
				unportedMethod("Hero::getCloser(visible trap)", "Trap");
			}
		}
	} else {
		bool newPath = false;
		if (path.isEmpty() || !level.adjacent(pos, path.getFirst())) {
			newPath = true;
		} else if (path.getLast() != target) {
			newPath = true;
		} else {
			const int32_t first = path.get(0);
			if (first < 0 || first >= level.length()) {
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"Hero::getCloser(): path cell %d is outside the level",
					first);
			}
			if (!level.passable[static_cast<size_t>(first)] ||
			    Actor::findChar(first) != nullptr) {
				newPath = true;
			}
		}

		if (newPath) {
			const int32_t len = level.length();
			const utils::BoolArray& p = level.passable;
			const utils::BoolArray& v = level.visited;
			const utils::BoolArray& m = level.mapped;
			utils::BoolArray passable(static_cast<size_t>(len), 0);
			for (int32_t i = 0; i < len; i++) {
				passable[static_cast<size_t>(i)] =
					p[static_cast<size_t>(i)] &&
					(v[static_cast<size_t>(i)] ||
					 m[static_cast<size_t>(i)]);
			}

			const std::optional<utils::PathFinder::Path> newpath =
				Dungeon::findPath(*this, target, passable, fieldOfView,
				                  true);
			if (newpath.has_value() && !path.isEmpty() &&
			    newpath->size() > 2 * path.size()) {
				path.clear();  // Java: path = null
			} else {
				path = newpath.value_or(utils::PathFinder::Path());
			}
		}

		if (path.isEmpty()) return false;  // Java: if (path == null)
		step = path.removeFirst();
	}

	if (step != -1) {
		// Java: GreaterHaste grants delay = 0 and is spent after the pit
		// check; the buff is unported, so a non-null one refuses.
		if (buff(kGreaterHaste) != nullptr) {
			unportedMethod("Hero::getCloser(GreaterHaste)", "GreaterHaste");
		}

		if (level.pit[static_cast<size_t>(step)] &&
		    !level.solid[static_cast<size_t>(step)]) {
			if (!flying) {
				// Java: Chasm.heroJump/heroFall.
				unportedMethod("Hero::getCloser(Chasm)", "Chasm");
			} else if (buff(kLevitation) != nullptr) {
				// Java: Levitation.detachesWithinDelay(delay / speed()).
				unportedMethod("Hero::getCloser(Levitation)",
				               "Levitation::detachesWithinDelay");
			}
		}

		if (subClass == HeroSubClass::FREERUNNER) {
			// Java: Buff.affect(this, Momentum.class).gainStack().
			unportedMethod("Hero::getCloser(Momentum)", "Momentum");
		}

		const int32_t oldPos = pos;
		move(step);
		// Java: sprite.move(oldPos, pos); -- CharSprite unported.
		if (sprite != nullptr) {
			unportedMethod("Hero::getCloser(sprite.move)", "CharSprite");
		}
		(void)oldPos;

		spend(1.0f / speed());

		search(false);

		return true;
	}

	return false;
}

// ---------------------------------------------------------------------------
// The remaining curAction handlers (:1043-1467) -- LOUD STUBS.
// ---------------------------------------------------------------------------

bool Hero::actInteract(HeroAction::Interact& action) {
	(void)action;
	unportedMethod("Hero::actInteract",
	               "Char::canInteract/canInteract, NPC dialogue and windows");
}

bool Hero::actBuy(HeroAction::Buy& action) {
	(void)action;
	unportedMethod("Hero::actBuy", "Heap, Item and WndTradeItem");
}

bool Hero::actPickUp(HeroAction::PickUp& action) {
	(void)action;
	unportedMethod("Hero::actPickUp", "Heap, Item and GameScene");
}

bool Hero::actOpenChest(HeroAction::OpenChest& action) {
	(void)action;
	unportedMethod("Hero::actOpenChest", "Heap, Item, keys and GameScene");
}

bool Hero::actUnlock(HeroAction::Unlock& action) {
	(void)action;
	unportedMethod("Hero::actUnlock", "keys, SkeletonKey, Level and GLog");
}

bool Hero::actMine(HeroAction::Mine& action) {
	(void)action;
	unportedMethod("Hero::actMine", "MiningLevel, Pickaxe, Level and GameScene");
}

bool Hero::actTransition(HeroAction::LvlTransition& action) {
	(void)action;
	unportedMethod("Hero::actTransition",
	               "LevelTransition, Level::activateTransition and "
	               "PixelScene");
}

bool Hero::actAttack(HeroAction::Attack& action) {
	(void)action;
	unportedMethod("Hero::actAttack",
	               "the combat family, Char::canAttack, talents, buffs and "
	               "CharSprite");
}

bool Hero::actAlchemy(HeroAction::Alchemy& action) {
	(void)action;
	unportedMethod("Hero::actAlchemy", "AlchemyScene and items");
}

// ---------------------------------------------------------------------------
// Visible enemies (:1726-1815).
// ---------------------------------------------------------------------------

int32_t Hero::visibleEnemies() const {
	return visibleEnemies_.size();
}

spd::Ref<mobs::Mob> Hero::visibleEnemy(int32_t index) const {
	const int32_t n = visibleEnemies_.size();
	if (n == 0) {
		// Java: index % 0 -> ArithmeticException.
		spd::throwJavaException("ArithmeticException",
		                        "Hero::visibleEnemy(): no visible enemies");
	}
	const int32_t i = index % n;
	if (i < 0 || i >= n) {
		spd::throwJavaException("IndexOutOfBoundsException",
		                        "Hero::visibleEnemy(%d), size %d", index, n);
	}
	return visibleEnemies_.get(i);
}

spd::ArrayList<spd::Ref<mobs::Mob>> Hero::getVisibleEnemies() const {
	return visibleEnemies_;
}

// Java: public void checkVisibleMobs() (:1726-1803).
//
// Ported for the representable state -- no mobs, or mobs outside the field of
// view. Every branch that needs an unported class refuses:
//   * a visible mob's target selection needs QuickSlotButton.autoAim or
//     Ballistica (:1744-1757), and it is entered for every visible enemy;
//   * a visible mob's landmark needs Notes (:1733-1735);
//   * blob landmarks need Blob (:1778-1802).
void Hero::checkVisibleMobs() {
	levels::Level& level = requireLevel();

	spd::ArrayList<spd::Ref<mobs::Mob>> visible;
	bool newMob = false;

	for (const spd::Ref<mobs::Mob>& m : level.mobs.toArray()) {
		if (fovAt(m->pos) && m->landmark() != nullptr) {
			unportedMethod("Hero::checkVisibleMobs(landmark)", "Notes");
		}

		if (fovAt(m->pos) && m->alignment == Alignment::ENEMY) {
			visible.add(m);
			if (!visibleEnemies_.contains(m)) {
				newMob = true;
			}

			// Java (:1744-1757): both sides of the target-selection
			// condition need unported classes (QuickSlotButton.autoAim
			// for a normally-seen mob, Ballistica for a mind-visioned
			// one), and the Snake/Document block follows it.
			unportedMethod(
				"Hero::checkVisibleMobs(target)",
				"QuickSlotButton, Ballistica, Snake and Document");
		}
	}

	// Java: Char lastTarget = QuickSlotButton.lastTarget; if (target != null
	// && ...) QuickSlotButton.target(target); -- the target branch above
	// never returns, so `target` is always null here, exactly as in Java.

	if (newMob) {
		if (resting) {
			Dungeon::observe();
		}
		interrupt();
	}

	visibleEnemies_ = visible;

	if (!level.blobs.isEmpty()) {
		unportedMethod("Hero::checkVisibleMobs(blob landmarks)", "Blob");
	}
}

// ---------------------------------------------------------------------------
// Experience (:2022-2128).
// ---------------------------------------------------------------------------

// Java: public void earnExp(int exp, Class source) (:2022-2120).
//
// The exp/level loop is real. The buff tails, the talent furrow counters and
// the level-up UI tail refuse when their unported dependency would be touched.
void Hero::earnExp(int32_t amount, const char* sourceClassName) {
	// xp granted by the ascension challenge is only for on-exp gain effects
	if (sourceClassName == nullptr ||
	    std::strcmp(sourceClassName, kAscensionChallenge) != 0) {
		exp += amount;
	}
	const float percent =
		static_cast<float>(amount) / static_cast<float>(maxExp());

	// Java (:2030-2043): artifact/buff charge gains.
	if (buff(kEtherealChainsChainsRecharge) != nullptr) {
		unportedMethod("Hero::earnExp(EtherealChains)",
		               "EtherealChains$chainsRecharge");
	}
	if (buff(kHornOfPlentyHornRecharge) != nullptr) {
		unportedMethod("Hero::earnExp(HornOfPlenty)",
		               "HornOfPlenty$hornRecharge");
	}
	if (buff(kAlchemistsToolkitKitEnergy) != nullptr) {
		unportedMethod("Hero::earnExp(AlchemistsToolkit)",
		               "AlchemistsToolkit$kitEnergy");
	}
	if (buff(kMasterThievesArmbandThievery) != nullptr) {
		unportedMethod("Hero::earnExp(MasterThievesArmband)",
		               "MasterThievesArmband$Thievery");
	}
	if (buff(kBerserk) != nullptr) {
		unportedMethod("Hero::earnExp(Berserk)", "Berserk");
	}

	if (sourceClassName == nullptr ||
	    std::strcmp(sourceClassName, kPotionOfExperience) != 0) {
		// Java (:2046-2048): every carried item gains the exp share. Fully
		// ported -- Item::onHeroGainExp is a virtual with its base no-op.
		for (Belongings::ItemIterator it = belongings.iterator();
		     it.hasNext();) {
			it.next()->onHeroGainExp(percent, this);
		}
		// Java (:2049-2066): three talent furrow counters.
		// Java (:2049-2055): the rejuvenating-steps furrow counter is ported
		// (Talent.h), so this part is real.
		if (buff("com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
		         "RejuvenatingStepsFurrow") != nullptr) {
			const spd::Ref<buffs::Buff> furrow = buff(
				"com.shatteredpixel.shatteredpixeldungeon.actors.hero."
				"Talent$RejuvenatingStepsFurrow");
			const spd::Ref<talent::RejuvenatingStepsFurrow> counter =
				std::static_pointer_cast<talent::RejuvenatingStepsFurrow>(
					furrow);
			counter->countDown(percent * 200.0f);
			if (counter->count() <= 0.0f) {
				counter->detach();
			}
		}
		if (buff("com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist.ElementalStrike$ElementalStrikeFurrowCounter") !=
		    nullptr) {
			unportedMethod("Hero::earnExp(ElementalStrikeFurrowCounter)",
			               "ElementalStrike$ElementalStrikeFurrowCounter");
		}
		if (buff("com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.HallowedGround$HallowedFurrowTracker") !=
		    nullptr) {
			unportedMethod("Hero::earnExp(HallowedFurrowTracker)",
			               "HallowedGround$HallowedFurrowTracker");
		}
	}

	bool levelUp = false;
	while (exp >= maxExp()) {
		exp -= maxExp();

		// Java (:2073-2076): the counter is detached only at WAND_PRESERVATION
		// level 2; the talent state is real now.
		if (buff(kWandPreservationCounter) != nullptr &&
		    pointsInTalent(Talent::WAND_PRESERVATION) == 2) {
			buff(kWandPreservationCounter)->detach();
		}

		if (lvl < MAX_LEVEL) {
			lvl++;
			levelUp = true;

			if (buff(kElixirHTBoost) != nullptr) {
				unportedMethod("Hero::earnExp(ElixirOfMight)",
				               "ElixirOfMight$HTBoost");
			}

			updateHT(true);
			attackSkill_++;
			defenseSkill_++;
		} else {
			// Java: Buff.prolong(Bless), exp = 0, GLog, Sample.
			exp = 0;
			unportedMethod("Hero::earnExp(level cap)",
			               "Bless, GLog and Sample");
		}
	}

	if (levelUp) {
		// Java (:2103-2114): the GLog/CharSprite block runs only with a
		// sprite; headless it is skipped exactly like Java's null check.
		if (sprite != nullptr) {
			unportedMethod("Hero::earnExp(level-up sprite)",
			               "CharSprite, GLog, StatusPane and WndHero");
		}
		items::Item::updateQuickslot();
		unportedMethod("Hero::earnExp(level-up tail)",
		               "Badges::validateLevelReached");
	}
}

int32_t Hero::maxExp() const {
	return maxExp(lvl);
}

int32_t Hero::maxExp(int32_t lvl) {
	return 5 + lvl * 5;
}

// ---------------------------------------------------------------------------
// Char overrides that are LOUD STUBS (see Hero.h).
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Char overrides (see Hero.h): the representable part of each Java body is
// ported; the gear/talent branches refuse loudly when they would contribute.
// ---------------------------------------------------------------------------

// Java: RingOfForce.fightingUnarmed(Hero) (RingOfForce.java:285-...).
// Exact for the no-weapon case (the port's only fully representable gear
// state); the weapon tables are unported, so any attacking weapon that is not
// a monk ability or a thrown/ability weapon refuses.
bool Hero::fightingUnarmed() {
	if (belongings.attackingWeapon() == nullptr) {
		return true;
	}
	if (buff(kMonkUnarmedTracker) != nullptr) {
		return true;
	}
	if (belongings.thrownWeapon != nullptr || belongings.abilityWeapon != nullptr) {
		return false;
	}
	unportedMethod("Hero::fightingUnarmed()",
	               "RingOfForce::fightingUnarmed's weapon-type table");
}

// Java: public int attackSkill(Char target) (:515-570).
// PORTED with no ring/talent/Scimitar/buff attached: accuracy is 1 and the
// result is max(1, round(attackSkill * accuracy [* wep.accuracyFactor])).
int32_t Hero::attackSkill(Char* target) {
	const spd::Ref<items::KindOfWeapon> wep = belongings.attackingWeapon();

	float accuracy = 1.0f;
	// RingOfAccuracy.accuracyMultiplier(this): no ring slot contents exist.
	if (belongings.ring() != nullptr) {
		unportedMethod("Hero::attackSkill(RingOfAccuracy)", "RingOfAccuracy");
	}

	if (wep == nullptr || !wep->isInstanceOf(kMissileWeapon)) {
		// PRECISE_ASSAULT / LIQUID_AGILITY block: hasTalent is exactly false
		// in this build, so nothing runs (and the Flail/Crossbow/tracker
		// reads inside are never reached).
	} else {
		// Momentum.freerunning() needs the unported Momentum buff.
		if (buff(kMomentum) != nullptr) {
			unportedMethod("Hero::attackSkill(Momentum)", "Momentum");
		}
	}

	if (buff(kSwordDance) != nullptr) {
		unportedMethod("Hero::attackSkill(SwordDance)",
		               "Scimitar.SwordDance");
	}

	if (!fightingUnarmed()) {
		return spd::Math::max(
			1, spd::Math::round(static_cast<float>(attackSkill_) * accuracy *
			                    wep->accuracyFactor(this, target)));
	} else {
		return spd::Math::max(
			1, spd::Math::round(static_cast<float>(attackSkill_) * accuracy));
	}
}

// Java: public int defenseSkill(Char enemy) (:572-616).
// PORTED with no Combo/RoundShield/Quarterstaff buff, no ring, no armor:
// max(1, round(evasion)) with the paralysed halving.
int32_t Hero::defenseSkill(Char* enemy) {
	(void)enemy;

	if (buff(kComboParryTracker) != nullptr) {
		unportedMethod("Hero::defenseSkill(Combo)", "Combo$ParryTracker");
	}
	if (buff(kRoundShieldGuardTracker) != nullptr) {
		unportedMethod("Hero::defenseSkill(RoundShield)",
		               "RoundShield$GuardTracker");
	}

	float evasion = static_cast<float>(defenseSkill_);

	// RingOfEvasion.evasionMultiplier(this): no ring contents exist.
	if (belongings.ring() != nullptr) {
		unportedMethod("Hero::defenseSkill(RingOfEvasion)", "RingOfEvasion");
	}

	if (buff(kLiquidAgilEVATracker) != nullptr) {
		unportedMethod("Hero::defenseSkill(LiquidAgility)",
		               "Talent$LiquidAgilEVATracker");
	}

	if (buff(kQuarterstaffDefensiveStance) != nullptr) {
		unportedMethod("Hero::defenseSkill(Quarterstaff)",
		               "Quarterstaff$DefensiveStance");
	}

	if (paralysed > 0) {
		evasion /= 2.0f;
	}

	if (belongings.armor() != nullptr) {
		evasion = belongings.armor()->evasionFactor(*this, evasion);
		// The Stone glyph's guaranteed-hit override reads Stone's static
		// test flag; Armor::evasionFactor already refuses for a Hero, so
		// this point is unreachable until that is ported.
	}

	return spd::Math::max(1, spd::Math::round(evasion));
}

// Java: public int drRoll() (:647-671).
// PORTED: super (Barkskin 0 with its two draws), the armor DR branch, with all
// the ring/weapon/HoldFast factors guarded.
int32_t Hero::drRoll() {
	int dr = Char::drRoll();

	if (belongings.armor() != nullptr) {
		int armDr = spd::game::com::watabou::utils::Random::NormalIntRange(
			belongings.armor()->DRMin(), belongings.armor()->DRMax());
		if (STR() < belongings.armor()->STRReq()) {
			armDr -= 2 * (belongings.armor()->STRReq() - STR());
		}
		if (armDr > 0) dr += armDr;
	}
	if (belongings.weapon() != nullptr) {
		// Java: !RingOfForce.fightingUnarmed(this) then the weapon's
		// defenseFactor and STRReq. RingOfForce is unported.
		unportedMethod("Hero::drRoll(weapon)",
		               "RingOfForce::fightingUnarmed and Weapon::defenseFactor");
	}

	if (buff(kHoldFast) != nullptr) {
		unportedMethod("Hero::drRoll(HoldFast)", "HoldFast::armorBonus");
	}

	return dr;
}

// Java: public int damageRoll() (:673-717) -- LOUD STUB: every path goes
// through RingOfForce (unarmed) or RingOfForce.armedDamageBonus + the weapon
// augment; none of those is ported.
int32_t Hero::damageRoll() {
	unportedMethod("Hero::damageRoll",
	               "KindOfWeapon, RingOfForce, MeleeWeapon, PhysicalEmpower, "
	               "talents and Recharging");
}

// Java: public int attackProc(Char enemy, int damage) (:1534-1594).
// PORTED for the unarmed, no-buff case: super's proc, then the (empty)
// talent/weapon branches. A weapon refuses (RingOfForce's selection), as do
// BodyForm/HolyWeapon/Smite trackers.
int32_t Hero::attackProc(Char* enemy, int32_t damage) {
	damage = Char::attackProc(enemy, damage);

	if (belongings.attackingWeapon() != nullptr) {
		unportedMethod("Hero::attackProc(weapon)",
		               "RingOfForce::fightingUnarmed/unarmedGetsWeaponEnchantment "
		               "and KindOfWeapon::proc");
	}
	// Talent.onAttackProc: no talent state exists in this build, so the
	// damage is unchanged.

	// wep is null here (unarmed, no weapon enchantment).
	if (buff(kBodyForm) != nullptr) {
		unportedMethod("Hero::attackProc(BodyForm)", "BodyForm$BodyFormBuff");
	}
	if (enemy != nullptr && enemy->isAlive() && buff(kHolyWep) != nullptr) {
		unportedMethod("Hero::attackProc(HolyWeapon)", "HolyWeapon$HolyWepBuff");
	}
	if (enemy != nullptr && enemy->isAlive() && buff(kSmiteTracker) != nullptr) {
		unportedMethod("Hero::attackProc(Smite)", "Smite$SmiteTracker");
	}

	// The SNIPER branch needs a missile weapon; wep is null here.

	return damage;
}

// Java: public int defenseProc(Char enemy, int damage) (:1596-1623).
int32_t Hero::defenseProc(Char* enemy, int32_t damage) {
	if (damage > 0 && subClass == HeroSubClass::BERSERKER) {
		unportedMethod("Hero::defenseProc(Berserk)", "Berserk");
	}

	if (belongings.armor() != nullptr) {
		damage = belongings.armor()->proc(enemy, this, damage);
	} else {
		if (buff(kBodyForm) != nullptr) {
			unportedMethod("Hero::defenseProc(BodyForm)",
			               "BodyForm$BodyFormBuff");
		}
		if (buff(kHolyWard) != nullptr) {
			unportedMethod("Hero::defenseProc(HolyWard)",
			               "HolyWard$HolyArmBuff");
		}
	}

	if (buff(kRockArmor) != nullptr) {
		unportedMethod("Hero::defenseProc(RockArmor)",
		               "WandOfLivingEarth$RockArmor");
	}

	return Char::defenseProc(enemy, damage);
}

// Java: public boolean canSurpriseAttack() (:752-760).
bool Hero::canSurpriseAttack() {
	const spd::Ref<items::KindOfWeapon> w = belongings.attackingWeapon();
	if (w == nullptr) return true;
	if (!w->isInstanceOf(kWeapon)) return true;
	if (fightingUnarmed()) return true;
	if (STR() < static_cast<items::weapon::Weapon*>(w.get())->STRReq()) {
		return false;
	}
	if (w->isInstanceOf(kFlail)) return false;

	return Char::canSurpriseAttack();
}

// Java: public boolean canAttack(Char enemy) (:751-...). Java reads
// Dungeon.hero.belongings; this IS the hero in every representable flow (the
// port has one Hero and no second-hero state), so belongings is read here.
bool Hero::canAttack(Char* enemy) {
	if (enemy == nullptr || pos == enemy->pos) {
		return false;
	}
	bool inChars = false;
	for (const spd::Ref<Actor>& a : Actor::chars()) {
		if (a->asChar() == enemy) {
			inChars = true;
			break;
		}
	}
	if (!inChars) {
		return false;
	}

	levels::Level& level = requireLevel();
	if (level.adjacent(pos, enemy->pos)) {
		return true;
	}

	const spd::Ref<items::KindOfWeapon> wep = belongings.attackingWeapon();
	if (wep != nullptr) {
		return wep->canReach(this, enemy->pos);
	} else if (buff(kAscendedForm) != nullptr) {
		unportedMethod("Hero::canAttack(AscendedForm)",
		               "AscendedForm$AscendBuff");
	} else {
		return false;
	}
}

// Java: public float speed() (:721-749).
//
// SEAM, not a blind stub: every unported factor is guarded, and with no ring,
// no armor and none of the buffs attached the result is Java's exactly.
float Hero::speed() {
	float speed = Char::speed();

	// Java: speed *= RingOfHaste.speedMultiplier(this); -- with no ring the
	// multiplier is exactly 1.
	if (belongings.ring() != nullptr) {
		unportedMethod("Hero::speed(RingOfHaste)", "RingOfHaste");
	}

	if (belongings.armor() != nullptr) {
		unportedMethod("Hero::speed(armor)", "Armor::speedFactor");
	}

	// Java (:732-738): Momentum also drives HeroSprite.sprint.
	if (buff(kMomentum) != nullptr) {
		unportedMethod("Hero::speed(Momentum)", "Momentum and HeroSprite");
	}

	if (buff(kNaturesPowerTracker) != nullptr) {
		unportedMethod("Hero::speed(NaturesPower)",
		               "NaturesPower$naturesPowerTracker");
	}

	// Java: AscensionChallenge.modifyHeroSpeed(speed) -- identity when the
	// challenge buff is absent.
	if (buff(kAscensionChallenge) != nullptr) {
		unportedMethod("Hero::speed(AscensionChallenge)",
		               "AscensionChallenge::modifyHeroSpeed");
	}

	return speed;
}

void Hero::onAttackComplete() {
	unportedMethod("Hero::onAttackComplete",
	               "attack, AttackIndicator, Mimic, Invisibility, Combo, Sai "
	               "and attackDelay");
}

void Hero::onOperateComplete() {
	unportedMethod("Hero::onOperateComplete",
	               "keys, Notes, Level::set, SkeletonKey, GLog and buffs");
}

// Java: public boolean search(boolean intentional) (:2502-2651) -- LOUD STUB.
bool Hero::search(bool intentional) {
	(void)intentional;
	unportedMethod("Hero::search",
	               "talents, Foresight/TalismanOfForesight, traps, GameScene "
	               "and ScrollOfMagicMapping");
}

// Java: @Override public void die(Object cause) (:2183-2249).
//
// PORTED: curAction = null, the ankh scan over belongings, Actor.fixTime(),
// super.die() and the call into reallyDie(). REFUSED: any ankh (Ankh itself,
// WndResurrect and the blessed-ankh tail are unported). The cause Object is
// gone with Char's parameterless die(); reallyDie receives nullptr.
void Hero::die() {
	curAction = nullptr;

	// Java (:2187-2194): look for ankhs, blessed ones preferred. The port's
	// bag-wide walk is Belongings::ItemIterator (getAllItems' traversal).
	bool hasAnkh = false;
	for (Belongings::ItemIterator it = belongings.iterator(); it.hasNext();) {
		const spd::Ref<items::Item> item = it.next();
		if (item->isInstanceOf(kAnkh)) {
			hasAnkh = true;
			break;
		}
	}

	if (hasAnkh) {
		// Java (:2196-2246): interrupt, then either the blessed-ankh revive
		// (PotionOfHealing, Invulnerability, SpellSprite, GameScene, Sample,
		// GLog, Statistics/Catalog, detach, DriedRose.GhostHero) or the
		// WndResurrect window (+ Hero.Doom, SacrificialFire.Marked).
		unportedMethod(
			"Hero::die(Ankh)",
			"Ankh, WndResurrect, PotionOfHealing, Invulnerability, "
			"SpellSprite, GameScene, Sample, Statistics/Catalog, "
			"DriedRose::GhostHero and SacrificialFire::Marked "
			"(Hero.java:2196-2246)");
	}

	Actor::fixTime();
	Char::die();
	reallyDie(nullptr);
}

// Java: public static void reallyDie(Object cause) (:2253-2327).
//
// PORTED: the "reveal every discoverable cell, discover secrets" loop.
// REFUSED: Bones.leave, Dungeon.observe, GameScene.updateFog,
// belongings.identify, the item scatter (Heap.drop), DriedRose's GhostHero,
// Game.runOnRenderThread (GameScene.gameOver + Sample), the Doom cause and
// Dungeon.deleteGame (GamesInProgress/Rankings).
void Hero::reallyDie(const char* causeClassName) {
	(void)causeClassName;  // the cause Object is gone; Hero.Doom is refused below

	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"Hero::reallyDie(): Dungeon.level is null (Java NPEs at "
			"Dungeon.level.length, Hero.java:2255)");
	}
	levels::Level& level = *Dungeon::level;
	const int length = level.length();
	// Java reads the three arrays unchecked: a null array is an NPE and a
	// short one an AIOOBE. The port refuses with the Java exception name.
	if (static_cast<int>(level.map.size()) < length ||
	    level.visited.size() < static_cast<size_t>(length) ||
	    level.discoverable.size() < static_cast<size_t>(length)) {
		if (level.discoverable.empty()) {
			spd::throwJavaException(
				"NullPointerException",
				"Hero::reallyDie(): Dungeon.level.discoverable is null (it "
				"is allocated by cleanWalls; Hero.java:2258)");
		}
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Hero::reallyDie(): Dungeon.level's map/visited/discoverable "
			"arrays are shorter than level.length() (Hero.java:2255-2270)");
	}
	for (int i = 0; i < length; i++) {
		const int32_t terr = level.map[static_cast<size_t>(i)];
		if (!level.discoverable[static_cast<size_t>(i)]) continue;
		level.visited[static_cast<size_t>(i)] = 1;
		if (terr < 0 || terr >= 256) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"Hero::reallyDie(): terrain id %d (Terrain.flags has 256 "
				"entries, Hero.java:2267)",
				static_cast<int>(terr));
		}
		if ((levels::Terrain::flags[static_cast<size_t>(terr)] &
		     levels::Terrain::SECRET) != 0) {
			level.discover(i);
		}
	}

	unportedMethod("Hero::reallyDie",
	               "Bones::leave, Dungeon::observe, GameScene, "
	               "Belongings::identify, the Heap-drop item scatter, "
	               "DriedRose::GhostHero, Hero::Doom and Dungeon::deleteGame "
	               "(GamesInProgress/Rankings) (Hero.java:2273-2320)");
}

void Hero::resurrect() {
	unportedMethod("Hero::resurrect",
	               "live(), MagicalHolster, LostInventory, Invisibility and "
	               "item activation");
}

void Hero::live() {
	unportedMethod("Hero::live", "Regeneration, Hunger and Buff::detach");
}

// ---------------------------------------------------------------------------
// Methods Hero.java overrides on Char members the port has no base
// declaration for -- LOUD STUBS with reduced signatures.
// ---------------------------------------------------------------------------

int32_t Hero::glyphLevel(const char* glyphClassName) {
	if (belongings.armor() != nullptr &&
	    belongings.armor()->hasGlyph(glyphClassName, this)) {
		return spd::Math::max(Char::glyphLevel(glyphClassName),
		                      belongings.armor()->buffedLvl());
	} else if (buff(kBodyForm) != nullptr) {
		unportedMethod("Hero::glyphLevel(BodyForm)", "BodyForm$BodyFormBuff");
	} else {
		return Char::glyphLevel(glyphClassName);
	}
}

// Java: public void damage(int dmg, Object src) (:1639-1724).
//
// PORTED: the interrupt gate (src instanceof Hunger/Viscosity.DeferedDamage
// by class name), the HP/shield bookkeeping and the flash-threshold test.
// REFUSED when an unported buff/ring would contribute (timeStasis/TimeStasis,
// Drowsy, Endure, ScrollOfChallenge, Meditate, CapeOfThorns, WarriorFoodImmunity,
// RingOfTenacity, DuelParticipant) or when the hit would flash the screen
// (GameScene/Sample).
void Hero::damage(int32_t dmg, const Char::DamageSource& src) {
	if (buff(kTimekeepersHourglassTimeStasis) != nullptr ||
	    buff(kTimeStasis) != nullptr) {
		unportedMethod("Hero::damage(TimeStasis)",
		               "TimekeepersHourglass$timeStasis and TimeStasis "
		               "(Hero.java:1640-1643)");
	}

	// regular damage interrupt, triggers on any damage except specific mild
	// DOT effects
	const bool srcIsHunger = src.isInstanceOf(kHunger);
	const bool srcIsDeferredDamage = src.isInstanceOf(kViscosityDeferedDamage);
	if (!(srcIsHunger || srcIsDeferredDamage) && damageInterrupt) {
		interrupt();
	}

	if (buff(kDrowsy) != nullptr) {
		unportedMethod("Hero::damage(Drowsy)",
		               "Drowsy::detach and GLog (Hero.java:1651-1654)");
	}

	// temporarily assign to a float to avoid rounding a bunch
	float damage = static_cast<float>(dmg);

	if (src.character == nullptr) {
		// reduce damage here if it isn't coming from a character (if it is we
		// already reduced it)
		if (buff(kEndureTracker) != nullptr) {
			unportedMethod("Hero::damage(Endure)",
			               "Endure$EndureTracker::adjustDamageTaken "
			               "(Hero.java:1659-1664)");
		}
		// the same also applies to challenge scroll damage reduction
		if (buff(kChallengeArena) != nullptr) {
			unportedMethod("Hero::damage(ScrollOfChallenge)",
			               "ScrollOfChallenge$ChallengeArena "
			               "(Hero.java:1666-1668)");
		}
		// and to monk meditate damage reduction
		if (buff(kMeditateResistance) != nullptr) {
			unportedMethod("Hero::damage(Meditate)",
			               "MonkEnergy$MonkAbility$Meditate$MeditateResistance "
			               "(Hero.java:1670-1672)");
		}
	}

	if (buff(kCapeOfThornsThorns) != nullptr) {
		unportedMethod("Hero::damage(CapeOfThorns)",
		               "CapeOfThorns$Thorns::proc (Hero.java:1676-1679)");
	}

	if (buff(kWarriorFoodImmunity) != nullptr) {
		unportedMethod("Hero::damage(WarriorFoodImmunity)",
		               "Talent$WarriorFoodImmunity and IRON_STOMACH "
		               "(Hero.java:1681-1684)");
	}

	dmg = spd::Math::round(damage);

	// RingOfTenacity.effectiveDamageMultiplier(this) is
	// Math.pow(MAX_DMG_FACTOR, bonus * missingHPPercent); with no Tenacity
	// buff (and no MagicImmune/SpiritForm, which Ring.getBuffedBonus also
	// consults) the bonus is 0, so the exponent is 0*missingHPPercent: exactly
	// 1 for an ordinary HP fraction, and NaN when HT is 0 (0*NaN), which
	// Java's (int)Math.ceil turns into 0.
	if (!buffs(kTenacity).isEmpty() || buff(kMagicImmune) != nullptr ||
	    buff(kSpiritForm) != nullptr) {
		unportedMethod("Hero::damage(RingOfTenacity)",
		               "RingOfTenacity::effectiveDamageMultiplier "
		               "(Hero.java:1689)");
	}
	const float missingHPPercent =
		static_cast<float>(HT - HP) / static_cast<float>(HT);
	const float tenacityExponent = 0.0f * missingHPPercent;
	const float tenacityMultiplier =
		std::isnan(tenacityExponent)
			? std::numeric_limits<float>::quiet_NaN()
			: 1.0f;
	dmg = javaCeilToInt(
		static_cast<double>(static_cast<float>(dmg) * tenacityMultiplier));

	int preHP = HP + shielding();
	if (srcIsHunger) preHP -= shielding();
	Char::damage(dmg, src);
	int postHP = HP + shielding();
	if (srcIsHunger) postHP -= shielding();
	const int effectiveDamage = preHP - postHP;

	if (effectiveDamage <= 0) return;

	if (buff(kDuelParticipant) != nullptr) {
		unportedMethod("Hero::damage(DuelParticipant)",
		               "Challenge$DuelParticipant::addDamage "
		               "(Hero.java:1700-1702)");
	}

	// flash red when hit for serious damage
	const float percentDMG =
		static_cast<float>(effectiveDamage) / static_cast<float>(preHP);
	const float percentHP =
		1.0f - (static_cast<float>(HT - postHP) / static_cast<float>(HT));
	// The flash intensity increases primarily based on damage taken and
	// secondarily on missing HP.
	const float flashIntensity =
		0.25f * (percentDMG * percentDMG) / percentHP;
	// if the intensity is very low don't flash at all
	if (flashIntensity >= 0.05f) {
		unportedMethod("Hero::damage(flash)",
		               "GameScene::flash, Assets/Sample sounds and interrupt "
		               "(Hero.java:1710-1723)");
	}
}

// Java: public String defenseVerb() (:617-644).
spd::String Hero::defenseVerb() {
	if (buff(kComboParryTracker) != nullptr) {
		unportedMethod("Hero::defenseVerb(Combo)", "Combo$ParryTracker");
	}
	if (buff(kRoundShieldGuardTracker) != nullptr) {
		unportedMethod("Hero::defenseVerb(RoundShield)",
		               "RoundShield$GuardTracker");
	}
	if (buff(kMonkFocus) != nullptr) {
		unportedMethod("Hero::defenseVerb(Monk)", "MonkEnergy$FocusBuff");
	}
	return Char::defenseVerb();
}

void Hero::hitSound(float pitch) {
	(void)pitch;
	unportedMethod("Hero::hitSound", "RingOfForce, KindOfWeapon and Sample");
}

bool Hero::blockSound(float pitch) {
	(void)pitch;
	unportedMethod("Hero::blockSound",
	               "Belongings weapon, Armor::defenseFactor and Sample");
}

// Java: public float attackDelay() (:790-820).
// PORTED unarmed with no ring/buff: 1f. A weapon refuses through
// fightingUnarmed() (RingOfForce's tables).
float Hero::attackDelay() {
	if (buff(kLethalMomentumTracker) != nullptr) {
		unportedMethod("Hero::attackDelay(LethalMomentum)",
		               "Talent$LethalMomentumTracker");
	}

	const float delay = 1.0f;

	if (!fightingUnarmed()) {
		return delay * belongings.attackingWeapon()->delayFactor(this);
	} else {
		float speed = 1.0f;
		// RingOfFuror.attackSpeedMultiplier(this): no ring contents exist.
		if (belongings.ring() != nullptr) {
			unportedMethod("Hero::attackDelay(RingOfFuror)", "RingOfFuror");
		}

		if (buff(kSwordDance) != nullptr) {
			unportedMethod("Hero::attackDelay(SwordDance)",
			               "Scimitar$SwordDance");
		}

		// RingOfForce.unarmedGetsWeaponAugment(this): no ring -> false.

		return delay / speed;
	}
}

bool Hero::shoot(Char* enemy, items::KindOfWeapon* wep) {
	(void)enemy;
	(void)wep;
	unportedMethod("Hero::shoot",
	               "MissileWeapon (reduced to KindOfWeapon), attack, "
	               "Invisibility, Combo and Sai");
}

// ---------------------------------------------------------------------------
// Rest (:1516-1532).
// ---------------------------------------------------------------------------

void Hero::rest(bool fullRest) {
	spendAndNextConstant(TIME_TO_REST);

	// Java: the HOLD_FAST and PATIENT_STRIKE talent blocks.
	if (hasTalent(Talent::HOLD_FAST)) {
		// Java: if (heroClass != WARRIOR || buff(WarriorShield) != null)
		// Buff.affect(this, HoldFast.class).pos = pos;
		unportedMethod("Hero::rest(HOLD_FAST)", "HoldFast and BrokenSeal");
	}
	if (hasTalent(Talent::PATIENT_STRIKE)) {
		// Java: Buff.affect(Dungeon.hero, PatientStrikeTracker.class).pos =
		// Dungeon.hero.pos; -- the tracker is ported (Talent.h), Dungeon.hero
		// is Java's dereference (NPE when absent).
		if (!Dungeon::hero) {
			spd::throwJavaException(
				"NullPointerException",
				"Hero::rest(): Dungeon.hero is null (Java NPEs at "
				"Dungeon.hero.pos, Hero.java:1524)");
		}
		buffs::Buff::affect<talent::PatientStrikeTracker>(
			Dungeon::hero, "com.shatteredpixel.shatteredpixeldungeon.actors."
		                   "hero.Talent$PatientStrikeTracker")
			->pos = Dungeon::hero->pos;
	}

	if (!fullRest) {
		if (sprite != nullptr) {
			unportedMethod("Hero::rest(wait status)", "CharSprite");
		}
	}
	resting = fullRest;
}

// ---------------------------------------------------------------------------
// Helpers.
// ---------------------------------------------------------------------------

levels::Level& Hero::requireLevel() {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "Hero::requireLevel(): Dungeon.level is null");
	}
	return *Dungeon::level;
}

bool Hero::fovAt(int32_t cell) const {
	if (cell < 0 || static_cast<size_t>(cell) >= fieldOfView.size()) {
		// Java would AIOOBE (or NPE on a null array).
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Hero::fovAt(%d): fieldOfView has %d entries", cell,
			static_cast<int>(fieldOfView.size()));
	}
	return fieldOfView[static_cast<size_t>(cell)] != 0;
}

}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
