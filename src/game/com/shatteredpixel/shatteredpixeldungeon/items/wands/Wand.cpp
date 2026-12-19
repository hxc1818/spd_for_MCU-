// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand
// (SPN v4.0.3), implementation. Wand.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"

#include <algorithm>
#include <cstring>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Degrade.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Recharging.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Regeneration.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ScrollEmpower.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/SoulMark.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/DivineSense.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/GuidingLight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Flare.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/MagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/TalismanOfForesight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/MagicalHolster.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfEnergy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRecharging.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/ShardOfOblivion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/WondrousResin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/CursedWand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfMagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/QuickSlotButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "compat/java_math.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace wands {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kChargerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand$Charger";
const char* const kPlaceHolderName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand$PlaceHolder";
const char* const kHeroName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";
const char* const kMagicImmuneName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
const char* const kWildMagicTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.mage."
	"WildMagic$WildMagicTracker";
const char* const kEmpoweredStrikeTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"EmpoweredStrikeTracker";
const char* const kMagicChargeName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfMagicMissile$MagicCharge";
const char* const kScrollEmpowerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ScrollEmpower";
const char* const kDegradeName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Degrade";
const char* const kBarrierName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barrier";
const char* const kLingeringMagicTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"LingeringMagicTracker";
const char* const kDivineSenseTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"DivineSense$DivineSenseTracker";
const char* const kWandUseTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
	"ShardOfOblivion$WandUseTracker";
const char* const kLostInventoryName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LostInventory";
// Java: container instanceof MagicalHolster (:170).
const char* const kMagicalHolsterName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.MagicalHolster";

// Wand::wandProc (:209-244) looks these classes up by name.
const char* const kSoulMarkName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.SoulMark";
const char* const kBlindnessName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kCharAwarenessName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TalismanOfForesight$CharAwareness";
const char* const kIlluminatedName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"GuidingLight$Illuminated";
const char* const kSearingLightCooldownName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"SearingLightCooldown";
const char* const kGuidingLightName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.GuidingLight";

// The shared reference Java passed around freely: Buff::prolong takes a
// Ref<Char> while wandUsed holds a bare Hero*. An unmanaged char is outside the
// ownership contract and refuses loudly (Hero.cpp's refOf rule).
spd::Ref<actors::Char> refOf(actors::Char& c) {
	if (c.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Wand: an unmanaged Char (%s) cannot be passed where Java passed "
			"`this`; construct it with spd::makeRef",
			c.javaClassName());
	}
	return c.shared_from_this();
}

// Java (:80): private static final float TIME_TO_ZAP = 1f;
constexpr float kTimeToZap = 1.0f;

// Java's Charger constants (:803-807). NORMAL_SCALE_FACTOR is the field's
// default (scalingFactor = 0.875f, Wand.h).
constexpr float kBaseChargeDelay = 10.0f;
constexpr float kScalingChargeAddition = 40.0f;
constexpr float kChargeBuffBonus = 0.25f;
const char* const kRechargingName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Recharging";

// Java (:595-601): the save keys.
const char* const kUsesLeftToID = "uses_left_to_id";
const char* const kAvailableUses = "available_uses";
const char* const kCurCharges = "curCharges";
const char* const kCurChargeKnown = "curChargeKnown";
const char* const kPartialCharge = "partialCharge";
const char* const kCurseInfusionBonus = "curse_infusion_bonus";
const char* const kResinBonus = "resin_bonus";

}  // namespace

// Java (:99-103) and the field initializers (:82-97). maxCharges starts at the
// base initialCharges(); see the header's virtual-in-initializer note.
Wand::Wand() {
	defaultAction_ = spd::String(AC_ZAP);
	usesTargeting = true;
	bones = true;
}

// Java (:105-113).
spd::ArrayList<spd::String> Wand::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Item::actions(hero);
	if (curCharges > 0 || !curChargeKnown) {
		actions.add(spd::String(AC_ZAP));
	}
	return actions;
}

// Java (:129-136). A cursed, known wand always uses the magic-bolt profile;
// otherwise the wand's collisionProperties field decides.
int32_t Wand::targetingPos(actors::hero::Hero* user, int32_t dst) {
	if (user == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Wand::targetingPos: user is null (Java NPE'd at user.pos, "
			"Wand.java:131)");
	}
	if (cursed && cursedKnown) {
		const mechanics::Ballistica bolt(
			user->pos, dst, mechanics::Ballistica::MAGIC_BOLT);
		return *bolt.collisionPos;
	}
	const mechanics::Ballistica bolt(user->pos, dst, collisionProperties_);
	return *bolt.collisionPos;
}

// Java (:138). The effect seam. The Ballistica is threaded through: concrete
// wands override this signature.
void Wand::onZap(const mechanics::Ballistica& bolt) {
	(void)bolt;
	unportedMethod("Wand::onZap",
	               "the wand effect (no concrete wand is instantiated)");
}

// Java (:140). The effect seam.
void Wand::onHit(actors::Char* attacker, actors::Char* defender,
                 int32_t damage) {
	(void)attacker;
	(void)defender;
	(void)damage;
	unportedMethod("Wand::onHit", "the wand effect, MagesStaff and Char");
}

// Java (:142-148): not affected by enchantment proc chance changers.
float Wand::procChanceMultiplier(actors::Char& attacker) {
	if (attacker.buff(kEmpoweredStrikeTrackerName) != nullptr) {
		actors::hero::Hero* const hero = attacker.asHero();
		if (hero == nullptr) {
			spd::throwJavaException(
				"ClassCastException",
				"Wand::procChanceMultiplier: EmpoweredStrikeTracker on a "
				"non-Hero attacker (Java cast ((Hero)attacker), Wand.java:145)");
		}
		return 1.0f +
		       static_cast<float>(hero->pointsInTalent(
		           actors::hero::Talent::EMPOWERED_STRIKE)) /
		           2.0f;
	}
	return 1.0f;
}

// Java (:150-164).
bool Wand::tryToZap(actors::hero::Hero* owner, int32_t target) {
	(void)target;
	if (owner == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Wand::tryToZap: owner is null (Java NPE'd at owner.buff, "
			"Wand.java:152)");
	}
	if (owner->buff(kWildMagicTrackerName) == nullptr &&
	    owner->buff(kMagicImmuneName) != nullptr) {
		// GLog.w(Messages.get(this, "no_magic")) -- unported message log.
		return false;
	}
	if (owner->buff(kWildMagicTrackerName) != nullptr ||
	    curCharges >= chargesPerCast()) {
		return true;
	}
	// GLog.w(Messages.get(this, "fizzles")) -- unported message log.
	return false;
}

// Java (:166-179): a wand starts charging as soon as it lands in a container
// that has an owner; a MagicalHolster charges it more slowly.
bool Wand::collect(bags::Bag* container) {
	if (Item::collect(container)) {
		if (container->owner != nullptr) {
			if (container->isInstanceOf(kMagicalHolsterName)) {
				charge(container->owner,
				       bags::MagicalHolster::HOLSTER_SCALE_FACTOR);
			} else {
				charge(container->owner);
			}
		}
		return true;
	}
	return false;
}

// Java (:181-183).
void Wand::gainCharge(float amt) {
	gainCharge(amt, false);
}

// Java (:185-193).
void Wand::gainCharge(float amt, bool overcharge) {
	partialCharge += amt;
	while (partialCharge >= 1) {
		if (overcharge) {
			curCharges = std::min(maxCharges + static_cast<int>(amt),
			                      curCharges + 1);
		} else {
			curCharges = std::min(maxCharges, curCharges + 1);
		}
		partialCharge--;
		updateQuickslot();
	}
}

// Java (:195-198).
void Wand::charge(actors::Char* owner) {
	if (owner == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Wand::charge: owner is null (Java NPE'd at "
			"charger.attachTo, Wand.java:197)");
	}
	if (charger == nullptr) {
		charger = spd::makeRef<Charger>(*this);
	}
	charger->attachTo(*owner);
}

// Java (:200-203).
void Wand::charge(actors::Char* owner, float chargeScaleFactor) {
	charge(owner);
	charger->setScaleFactor(chargeScaleFactor);
}

// Java (:205-207).
void Wand::wandProc(actors::Char& target, int32_t chargesUsed) {
	wandProc(target, buffedLvl(), chargesUsed);
}

// Java (:209-244), the static body. Every dependency is a ported class:
// TalismanOfForesight.CharAwareness, SoulMark, GuidingLight.Illuminated,
// Talent.SearingLightCooldown and Blindness are all registered buffs.
void Wand::wandProc(actors::Char& target, int32_t wandLevel,
                    int32_t chargesUsed) {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Wand::wandProc: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.hasTalent, Wand.java:211)");
	}
	actors::hero::Hero& hero = *Dungeon::hero;

	if (hero.hasTalent(actors::hero::Talent::ARCANE_VISION)) {
		const int dur =
			5 + 5 * hero.pointsInTalent(actors::hero::Talent::ARCANE_VISION);
		actors::buffs::Buff::append<
			items::artifacts::TalismanOfForesight::CharAwareness>(
			refOf(hero), kCharAwarenessName, static_cast<float>(dur))
			->charID = target.id();
	}

	if (&target != &hero &&
	    hero.subClass == actors::hero::HeroSubClass::WARLOCK &&
	    // standard 1 - 0.92^x chance, plus 7%. Starts at 15%. The float
	    // literals widen to double exactly as Java's Math.pow(0.92f, ...) does.
	    com::watabou::utils::Random::Float() >
	        (spd::Math::pow(static_cast<double>(0.92f),
	                        static_cast<double>(wandLevel * chargesUsed + 1)) -
	         static_cast<double>(0.07f))) {
		actors::buffs::Buff::prolong<actors::buffs::SoulMark>(
			refOf(target), kSoulMarkName,
			actors::buffs::SoulMark::DURATION +
				static_cast<float>(wandLevel));
	}

	if (hero.subClass == actors::hero::HeroSubClass::PRIEST &&
	    target.buff(kIlluminatedName) != nullptr) {
		target.buff(kIlluminatedName)->detach();
		target.damage(hero.lvl + 5,
		              actors::Char::DamageSource(kGuidingLightName));
	}

	if (target.alignment != actors::Char::Alignment::ALLY &&
	    hero.heroClass != actors::hero::HeroClass::CLERIC &&
	    hero.hasTalent(actors::hero::Talent::SEARING_LIGHT) &&
	    hero.buff(kSearingLightCooldownName) == nullptr) {
		actors::buffs::Buff::affect<actors::hero::spells::GuidingLight::Illuminated>(
			refOf(target), kIlluminatedName);
		actors::buffs::Buff::affect<actors::hero::talent::SearingLightCooldown>(
			refOf(hero), kSearingLightCooldownName, 20.0f);
	}

	if (target.alignment != actors::Char::Alignment::ALLY &&
	    hero.heroClass != actors::hero::HeroClass::CLERIC &&
	    hero.hasTalent(actors::hero::Talent::SUNRAY)) {
		// 15/25% chance
		if (com::watabou::utils::Random::Int(20) <
		    1 + 2 * hero.pointsInTalent(actors::hero::Talent::SUNRAY)) {
			actors::buffs::Buff::prolong<actors::buffs::Blindness>(
				refOf(target), kBlindnessName, 4.0f);
		}
	}
}

// Java (:246-249).
void Wand::onDetach() {
	stopCharging();
}

// Java (:251-256).
void Wand::stopCharging() {
	if (charger != nullptr) {
		charger->detach();
		charger = nullptr;
	}
}

// Java (:258-262).
Item& Wand::level(int32_t value) {
	Item::level(value);
	updateLevel();
	return *this;
}

// Java (:264-273).
Item& Wand::identify(bool byHero) {
	curChargeKnown = true;
	Item::identify(byHero);
	updateQuickslot();
	return *this;
}

// Java (:275-277).
void Wand::setIDReady() {
	usesLeftToID = -1;
}

// Java (:279-281).
bool Wand::readyToIdentify() {
	return !isIdentified() && usesLeftToID <= 0;
}

// Java (:283-289).
void Wand::onHeroGainExp(float levelPercent, actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Wand::onHeroGainExp: hero is null (Java NPE'd in "
			"Talent.itemIDSpeedFactor, Wand.java:284)");
	}
	levelPercent *= actors::hero::talent::itemIDSpeedFactor(*hero, *this);
	if (!isIdentified() && availableUsesToID <= 5.0f) {
		// Gains enough uses to ID over 1 level.
		availableUsesToID = std::min(5.0f, availableUsesToID + levelPercent * 5.0f);
	}
}

// Java (:291-314).
spd::String Wand::info() {
	spd::String desc = Item::info();

	desc = desc + spd::String("\n\n") + statsDesc();

	if (resinBonus == 1) {
		desc = desc + spd::String("\n\n") +
		       messages::Messages::get(staticMessageClass(), "resin_one");
	} else if (resinBonus > 1) {
		desc = desc +
		       spd::String("\n\n") +
		       messages::Messages::get(staticMessageClass(), "resin_many",
		                               resinBonus);
	}

	if (cursed && cursedKnown) {
		desc = desc + spd::String("\n\n") +
		       messages::Messages::get(staticMessageClass(), "cursed");
	} else if (!isIdentified() && cursedKnown) {
		desc = desc + spd::String("\n\n") +
		       messages::Messages::get(staticMessageClass(), "not_cursed");
	}

	if (Dungeon::hero != nullptr &&
	    Dungeon::hero->subClass == actors::hero::HeroSubClass::BATTLEMAGE) {
		desc = desc + spd::String("\n\n") +
		       messages::Messages::get(messageClass(), "bmage_desc");
	}
	return desc;
}

// Java (:316-318).
spd::String Wand::statsDesc() {
	return messages::Messages::get(messageClass(), "stats_desc");
}

// Java (:320-330).
spd::String Wand::upgradeStat1(int32_t level) {
	(void)level;
	return spd::String();
}

spd::String Wand::upgradeStat2(int32_t level) {
	(void)level;
	return spd::String();
}

spd::String Wand::upgradeStat3(int32_t level) {
	(void)level;
	return spd::String();
}

// Java (:332-335).
bool Wand::isIdentified() {
	return Item::isIdentified() && curChargeKnown;
}

// Java (:337-344).
spd::String Wand::status() {
	if (levelKnown) {
		return spd::String(curChargeKnown ? std::to_string(curCharges) : "?") +
		       "/" + spd::String(std::to_string(maxCharges));
	}
	return spd::String();
}

// Java (:346-356). Java's method mutates curseInfusionBonus; Item::level() is
// const in the port, so the reset happens through a documented const_cast.
int Wand::level() const {
	Wand* const self = const_cast<Wand*>(this);
	if (!cursed && curseInfusionBonus) {
		self->curseInfusionBonus = false;
		self->updateLevel();
	}
	int lvl = Item::level();
	if (curseInfusionBonus) {
		lvl += 1 + lvl / 6;
	}
	lvl += resinBonus;
	return lvl;
}

// Java (:358-376).
Item& Wand::upgrade() {
	Item::upgrade();
	if (com::watabou::utils::Random::Int(3) == 0) {
		cursed = false;
	}
	if (resinBonus > 0) {
		resinBonus--;
	}
	updateLevel();
	curCharges = std::min(curCharges + 1, maxCharges);
	updateQuickslot();
	return *this;
}

// Java (:378-386).
Item& Wand::degrade() {
	Item::degrade();
	updateLevel();
	updateQuickslot();
	return *this;
}

// Java (:388-426).
int Wand::buffedLvl() {
	int lvl = Item::buffedLvl();

	if (charger != nullptr && charger->target != nullptr) {
		actors::Char* const target = charger->target;

		// inside staff, still need to apply degradation
		if (Dungeon::hero != nullptr && target == Dungeon::hero.get() &&
		    !Dungeon::hero->belongings.contains(this) &&
		    target->buff(kDegradeName) != nullptr) {
			lvl = actors::buffs::Degrade::reduceLevel(lvl);
		}

		if (target->buff(kScrollEmpowerName) != nullptr) {
			lvl += 2;
		}

		if (curCharges == 1 &&
		    std::strcmp(target->javaClassName(), kHeroName) == 0 &&
		    static_cast<actors::hero::Hero*>(target)
		        ->hasTalent(actors::hero::Talent::DESPERATE_POWER)) {
			lvl += static_cast<actors::hero::Hero*>(target)
			           ->pointsInTalent(
			               actors::hero::Talent::DESPERATE_POWER);
		}

		if (target->buff(kWildMagicTrackerName) != nullptr) {
			actors::hero::Hero* const hero = target->asHero();
			if (hero == nullptr) {
				spd::throwJavaException(
					"ClassCastException",
					"Wand::buffedLvl: WildMagicTracker on a non-Hero target "
					"(Java cast ((Hero)charger.target), Wand.java:410)");
			}
			int bonus = 4 + hero->pointsInTalent(
			                    actors::hero::Talent::WILD_POWER);
			if (com::watabou::utils::Random::Int(2) == 0) bonus++;
			// +2/+2.5/+3/+3.5/+4 at 0/1/2/3/4 talent points (int division)
			bonus /= 2;

			const int maxBonusLevel =
				3 + hero->pointsInTalent(actors::hero::Talent::WILD_POWER);
			if (lvl < maxBonusLevel) {
				lvl = std::min(lvl + bonus, maxBonusLevel);
			}
		}

		const spd::Ref<actors::buffs::Buff> magicChargeBuff =
			target->buff(kMagicChargeName);
		if (magicChargeBuff != nullptr) {
			WandOfMagicMissile::MagicCharge* const magicCharge =
				static_cast<WandOfMagicMissile::MagicCharge*>(
					magicChargeBuff.get());
			if (magicCharge->level() > lvl) {
				return magicCharge->level();
			}
		}
	}
	return lvl;
}

// Java (:428-431).
void Wand::updateLevel() {
	maxCharges = std::min(initialCharges() + level(), 10);
	curCharges = std::min(curCharges, maxCharges);
}

// Java (:433-435).
int Wand::initialCharges() {
	return 2;
}

// Java (:437-439).
int Wand::chargesPerCast() {
	return 1;
}

// Java (:441-448).
void Wand::fx(const mechanics::Ballistica& bolt,
              const spd::Ref<com::watabou::utils::Callback>& callback) {
	fxBolt(effects::MagicMissile::MAGIC_MISSILE, bolt, callback,
	       Assets::Sounds::ZAP);
}

// Port-only reduced seam; see Wand.h.
void Wand::fx() {
	unportedMethod("Wand::fx()",
	               "the port-only no-argument seam (call fx(bolt, callback))");
}

// Java's MagicMissile.boltFromChar( curUser.sprite.parent, type,
// curUser.sprite, bolt.collisionPos, callback ) + Sample.INSTANCE.play(sound),
// shared by fx() and the wands that override it.
void Wand::fxBolt(int type, const mechanics::Ballistica& bolt,
                  const spd::Ref<com::watabou::utils::Callback>& callback,
                  const char* sound) {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Wand::fx: curUser is null (Java NPE'd at curUser.sprite, "
			"Wand.java:442)");
	}
	if (!bolt.collisionPos.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"Wand::fx: Ballistica.collisionPos is null (Java unboxed it, "
			"Wand.java:445)");
	}
	actors::sprites::CharSprite* const sprite = curUser->sprite;
	const bool canDrawBolt = sprite != nullptr && sprite->parent != nullptr;
	if (canDrawBolt) {
		effects::MagicMissile::boltFromChar(*sprite->parent, type, sprite,
		                                    *bolt.collisionPos, callback);
	}
	watabou::noosa::Sample::instance().play(sound);
	if (!canDrawBolt && callback != nullptr) {
		// No bolt animation can run: run the callback body now, like
		// CursedWand::FX does for its MagicMissile bolts.
		callback->call();
	}
}

// Java (:450-456).
void Wand::staffFx(weapon::melee::MagesStaff::StaffParticle& particle) {
	particle.color(0xFFFFFF);
	particle.am = 0.3f;
	particle.setLifespan(1.0f);
	particle.speed.polar(
		com::watabou::utils::Random::Float(com::watabou::utils::PointF::PI2),
		2.0f);
	particle.setSize(1.0f, 2.0f);
	particle.radiateXY(0.5f);
}

// Java (:458-544). curUser stands in for Java's Dungeon.hero reads (they are
// the same hero in every ported call path); the sprite status and the Cleanse
// flare are skipped only when the headless world has no sprite.
void Wand::wandUsed() {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Wand::wandUsed: curUser is null (Java NPE'd at "
			"Dungeon.hero, Wand.java:460)");
	}
	if (!isIdentified()) {
		actors::hero::Hero& hero = *curUser;
		const float uses =
			std::min(availableUsesToID,
			         actors::hero::talent::itemIDSpeedFactor(hero, *this));
		availableUsesToID -= uses;
		usesLeftToID -= uses;
		if (usesLeftToID <= 0 ||
		    hero.pointsInTalent(actors::hero::Talent::SCHOLARS_INTUITION) == 2) {
			if (trinkets::ShardOfOblivion::passiveIDDisabled()) {
				if (usesLeftToID > -1) {
					utils::GLog::p(
						messages::Messages::get(
							trinkets::ShardOfOblivion::
								staticMessageClass(),
							"identify_ready"),
						name());
				}
				setIDReady();
			} else {
				identify();
				utils::GLog::p(
					messages::Messages::get(staticMessageClass(),
					                        "identify"));
				Badges::validateItemLevelAquired(*this);
			}
		}
		if (trinkets::ShardOfOblivion::passiveIDDisabled()) {
			actors::buffs::Buff::prolong<
				trinkets::ShardOfOblivion::WandUseTracker>(
				refOf(*curUser), kWandUseTrackerName,
				trinkets::ShardOfOblivion::WandUseTracker::DURATION);
		}
	}

	// Java (:480-487): the staff barrier branch.
	if (charger != nullptr && charger->target == curUser &&
	    !curUser->belongings.contains(this)) {
		if (curUser->hasTalent(actors::hero::Talent::EXCESS_CHARGE) &&
		    curCharges >= maxCharges) {
			const int shieldToGive = spd::Math::round(
				static_cast<float>(buffedLvl()) * 0.67f *
				static_cast<float>(curUser->pointsInTalent(
					actors::hero::Talent::EXCESS_CHARGE)));
			actors::buffs::Buff::affect<actors::buffs::Barrier>(
				refOf(*curUser), kBarrierName)
				->setShield(shieldToGive);
			if (curUser->sprite != nullptr) {
				curUser->sprite->showStatusWithIcon(
					actors::sprites::CharSprite::POSITIVE,
					spd::String(
						std::to_string(shieldToGive).c_str()),
					effects::FloatingText::SHIELDING);
			}
		}
	}

	curCharges -= cursed ? 1 : chargesPerCast();

	// Java (:491-504): remove magic charge at a higher priority, if we are
	// benefiting from it and it was not the wand that just applied it.
	const spd::Ref<actors::buffs::Buff> magicChargeBuff =
		curUser->buff(kMagicChargeName);
	WandOfMagicMissile::MagicCharge* const magicCharge =
		magicChargeBuff != nullptr
			? static_cast<WandOfMagicMissile::MagicCharge*>(
			      magicChargeBuff.get())
			: nullptr;
	if (magicCharge != nullptr && magicCharge->wandJustApplied() != this &&
	    magicCharge->level() == buffedLvl() &&
	    buffedLvl() > Item::buffedLvl()) {
		magicCharge->detach();
	} else {
		const spd::Ref<actors::buffs::Buff> empowerBuff =
			curUser->buff(kScrollEmpowerName);
		if (empowerBuff != nullptr) {
			static_cast<actors::buffs::ScrollEmpower*>(
				empowerBuff.get())
				->use();
		}
	}

	// Java (:506-512): If hero owns wand but it isn't in belongings it must
	// be in the staff.
	if (curUser->hasTalent(actors::hero::Talent::EMPOWERED_STRIKE) &&
	    charger != nullptr && charger->target == curUser &&
	    !curUser->belongings.contains(this)) {
		actors::buffs::Buff::prolong<
			actors::hero::talent::EmpoweredStrikeTracker>(
			refOf(*curUser), kEmpoweredStrikeTrackerName, 10.0f);
	}

	if (curUser->hasTalent(actors::hero::Talent::LINGERING_MAGIC) &&
	    charger != nullptr && charger->target == curUser) {
		actors::buffs::Buff::prolong<
			actors::hero::talent::LingeringMagicTracker>(
			refOf(*curUser), kLingeringMagicTrackerName, 5.0f);
	}

	if (curUser->heroClass != actors::hero::HeroClass::CLERIC &&
	    curUser->hasTalent(actors::hero::Talent::DIVINE_SENSE)) {
		actors::buffs::Buff::prolong<
			actors::hero::spells::DivineSense::DivineSenseTracker>(
			refOf(*curUser), kDivineSenseTrackerName,
			curUser->cooldown() + 1.0f);
	}

	// 10/20/30%
	if (curUser->heroClass != actors::hero::HeroClass::CLERIC &&
	    curUser->hasTalent(actors::hero::Talent::CLEANSE) &&
	    com::watabou::utils::Random::Int(10) <
	        curUser->pointsInTalent(actors::hero::Talent::CLEANSE)) {
		bool removed = false;
		// Java iterates Dungeon.hero.buffs(), which returns a COPY, so
		// detaching during the walk is safe (the port's buffs() copies too).
		for (const spd::Ref<actors::buffs::Buff>& b : curUser->buffs()) {
			if (b->type == actors::buffs::Buff::buffType::NEGATIVE &&
			    !b->isInstanceOf(kLostInventoryName)) {
				b->detach();
				removed = true;
			}
		}
		if (removed && curUser->sprite != nullptr &&
		    curUser->sprite->parent != nullptr) {
			spd::makeRef<effects::Flare>(6, 32)
				->color(0xFF4CD2, true)
				.show(*curUser->sprite->parent, *curUser->sprite,
				      2.0f);
		}
	}

	actors::buffs::Invisibility::dispel();
	updateQuickslot();
	curUser->spendAndNext(kTimeToZap);
}

// Java (:546-567).
Item& Wand::random() {
	// +0: 66.67% (2/3), +1: 26.67% (4/15), +2: 6.67% (1/15).
	int n = 0;
	if (com::watabou::utils::Random::Int(3) == 0) {
		n++;
		if (com::watabou::utils::Random::Int(5) == 0) {
			n++;
		}
	}
	level(n);
	curCharges += n;

	// 30% chance to be cursed.
	if (com::watabou::utils::Random::Float() < 0.3f) {
		cursed = true;
	}
	return *this;
}

// Java (:576-593).
int Wand::value() {
	int price = 75;
	if (cursed && cursedKnown) {
		price /= 2;
	}
	if (levelKnown) {
		if (level() > 0) {
			price *= (level() + 1);
		} else if (level() < 0) {
			price /= (1 - level());
		}
	}
	if (price < 1) {
		price = 1;
	}
	return price;
}

// Java (:603-613).
void Wand::storeInBundle(spd::Bundle& bundle) const {
	Item::storeInBundle(bundle);
	bundle.putFloat(kUsesLeftToID, usesLeftToID);
	bundle.putFloat(kAvailableUses, availableUsesToID);
	bundle.putInt(kCurCharges, curCharges);
	bundle.putBool(kCurChargeKnown, curChargeKnown);
	bundle.putFloat(kPartialCharge, partialCharge);
	bundle.putBool(kCurseInfusionBonus, curseInfusionBonus);
	bundle.putInt(kResinBonus, resinBonus);
}

// Java (:615-628).
void Wand::restoreFromBundle(spd::Bundle& bundle) {
	Item::restoreFromBundle(bundle);
	usesLeftToID = bundle.getFloat(kUsesLeftToID);
	// Java quirk, kept: availableUsesToID is stored as a float and read back
	// with getInt (Wand.java:618-619).
	availableUsesToID = static_cast<float>(bundle.getInt(kAvailableUses));
	curseInfusionBonus = bundle.getBoolean(kCurseInfusionBonus);
	resinBonus = bundle.getInt(kResinBonus);

	updateLevel();

	curCharges = bundle.getInt(kCurCharges);
	curChargeKnown = bundle.getBoolean(kCurChargeKnown);
	partialCharge = bundle.getFloat(kPartialCharge);
}

// Java (:630-635).
void Wand::reset() {
	Item::reset();
	usesLeftToID = 10.0f;
	availableUsesToID = 5.0f;
}

// Java (:637-640).
int Wand::collisionProperties(int32_t target) {
	(void)target;
	if (cursed) {
		return mechanics::Ballistica::MAGIC_BOLT;
	}
	return collisionProperties_;
}

// ---------------------------------------------------------------------------
// zapper (:663-799)
// ---------------------------------------------------------------------------

namespace {

// Java: curWand.wandUsed() -- the afterZap callback of CursedWand.cursedZap
// in the cursed branch and of the zap callback in the non-cursed one.
class WandUsedCallback : public com::watabou::utils::Callback {
public:
	explicit WandUsedCallback(Wand& wand) : wand_(&wand) {}
	void call() override { wand_->wandUsed(); }

private:
	Wand* wand_;
};

// Java's anonymous Callback in the resin branch:
//   WondrousResin.forcePositive = false;
//   curWand.wandUsed();
class ResetResinCallback : public com::watabou::utils::Callback {
public:
	explicit ResetResinCallback(Wand& wand) : wand_(&wand) {}
	void call() override {
		items::trinkets::WondrousResin::forcePositive = false;
		wand_->wandUsed();
	}

private:
	Wand* wand_;
};

// Java's anonymous Callback passed to curWand.fx(shot, ...) in the non-cursed
// branch: onZap, then the WondrousResin extra-curse roll, then wandUsed.
class ZapCallback : public com::watabou::utils::Callback {
public:
	ZapCallback(Wand& wand, actors::hero::Hero& user,
	            const mechanics::Ballistica& shot, int32_t target)
		: wand_(&wand), user_(&user), shot_(shot), target_(target) {}

	void call() override {
		wand_->onZap(shot_);
		if (com::watabou::utils::Random::Float() <
		    items::trinkets::WondrousResin::extraCurseEffectChance()) {
			items::trinkets::WondrousResin::forcePositive = true;
			CursedWand::cursedZap(
				wand_, user_,
				mechanics::Ballistica(
					user_->pos, target_,
					mechanics::Ballistica::MAGIC_BOLT),
				spd::makeRef<ResetResinCallback>(*wand_));
		} else {
			wand_->wandUsed();
		}
	}

private:
	Wand* wand_;
	actors::hero::Hero* user_;
	mechanics::Ballistica shot_;
	int32_t target_;
};

// Java: curUser.belongings.getAllItems(Wand.class) (Belongings.java:269-283):
// walk the belongings in Java's order and keep Wand instances, honouring the
// lost-inventory filter.
std::vector<spd::Ref<items::Item>> getAllWands(actors::hero::Hero& hero) {
	std::vector<spd::Ref<items::Item>> result;
	const bool lostInvent = hero.belongings.lostInventory();
	actors::hero::Belongings::ItemIterator it = hero.belongings.iterator();
	while (it.hasNext()) {
		const spd::Ref<items::Item> item = it.next();
		if (item->isInstanceOf(
			    "com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand")) {
			if (!lostInvent || item->keptThroughLostInventory()) {
				result.push_back(item);
			}
		}
	}
	return result;
}

}  // namespace

// Java (:663): protected static CellSelector.Listener zapper = new ... { }.
class Wand::Zapper : public scenes::CellSelector::Listener {
public:
	void onSelect(std::optional<int32_t> targetOpt) override {
		if (!targetOpt.has_value()) {
			return;  // Java: if (target != null)
		}
		const int32_t target = *targetOpt;

		// FIXME this safety check shouldn't be necessary
		// it would be better to eliminate the curItem static variable.
		if (curItem == nullptr || !curItem->isInstanceOf(kName)) {
			return;
		}
		Wand* const curWand = static_cast<Wand*>(curItem.get());

		if (curUser == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Wand$Zapper::onSelect: curUser is null (Java NPE'd at "
				"curUser.pos, Wand.java:679)");
		}

		const mechanics::Ballistica shot(
			curUser->pos, target, curWand->collisionProperties(target));
		if (!shot.collisionPos.has_value()) {
			spd::throwJavaException(
				"NullPointerException",
				"Wand$Zapper::onSelect: Ballistica.collisionPos is null "
				"(Java unboxed it, Wand.java:680)");
		}
		const int32_t cell = *shot.collisionPos;

		if (target == curUser->pos || cell == curUser->pos) {
			if (target == curUser->pos &&
			    curUser->hasTalent(actors::hero::Talent::SHIELD_BATTERY)) {
				if (curUser->buff(kMagicImmuneName) != nullptr) {
					utils::GLog::w(messages::Messages::get(
						Wand::staticMessageClass(), "no_magic"));
					return;
				}

				if (curWand->curCharges == 0) {
					utils::GLog::w(messages::Messages::get(
						Wand::staticMessageClass(), "fizzles"));
					return;
				}

				float shield = static_cast<float>(curUser->HT) *
				               (0.04f *
				                static_cast<float>(curWand->curCharges));
				if (curUser->pointsInTalent(
				        actors::hero::Talent::SHIELD_BATTERY) == 2) {
					shield *= 1.5f;
				}
				const int roundedShield = spd::Math::round(shield);
				actors::buffs::Buff::affect<actors::buffs::Barrier>(
					refOf(*curUser), kBarrierName)
					->setShield(roundedShield);
				if (curUser->sprite != nullptr) {
					curUser->sprite->showStatusWithIcon(
						actors::sprites::CharSprite::POSITIVE,
						spd::String(
							std::to_string(roundedShield).c_str()),
						effects::FloatingText::SHIELDING);
				}
				curWand->curCharges = 0;
				if (curUser->sprite != nullptr) {
					curUser->sprite->operate(curUser->pos);
				}
				watabou::noosa::Sample::instance().play(
					Assets::Sounds::CHARGEUP);
				items::scrolls::ScrollOfRecharging::charge(*curUser);
				Wand::updateQuickslot();
				curUser->spendAndNext(actors::Actor::TICK);
				return;
			}
			utils::GLog::i(messages::Messages::get(
				Wand::staticMessageClass(), "self_target"));
			return;
		}

		if (curUser->sprite != nullptr) {
			curUser->sprite->zap(cell);
		}

		// attempts to target the cell aimed at if something is there,
		// otherwise targets the collision pos.
		if (actors::Actor::findChar(target) != nullptr) {
			ui::QuickSlotButton::target(actors::Actor::findChar(target));
		} else {
			ui::QuickSlotButton::target(actors::Actor::findChar(cell));
		}

		if (curWand->tryToZap(curUser, target)) {
			curUser->busy();

			// backup barrier logic
			// This triggers before the wand zap, mostly so the barrier helps
			// vs skeletons.
			if (curUser->hasTalent(
			        actors::hero::Talent::BACKUP_BARRIER) &&
			    curWand->curCharges == curWand->chargesPerCast() &&
			    curWand->charger != nullptr &&
			    curWand->charger->target == curUser) {
				// regular. If hero owns wand but it isn't in belongings it
				// must be in the staff.
				if (curUser->heroClass ==
				        actors::hero::HeroClass::MAGE &&
				    !curUser->belongings.contains(curWand)) {
					// grants 3/5 shielding
					backupBarrierShield();
				// metamorphed. Triggers if wand is highest level hero has.
				} else if (curUser->heroClass !=
				           actors::hero::HeroClass::MAGE) {
					bool highest = true;
					for (const spd::Ref<items::Item>& i :
					     getAllWands(*curUser)) {
						if (i->level() > curWand->level()) {
							highest = false;
						}
					}
					if (highest) {
						// grants 3/5 shielding
						backupBarrierShield();
					}
				}
			}

			if (curWand->cursed) {
				if (!curWand->cursedKnown) {
					utils::GLog::n(messages::Messages::get(
						Wand::staticMessageClass(), "curse_discover",
						curWand->name()));
				}
				CursedWand::cursedZap(
					curWand, curUser,
					mechanics::Ballistica(
						curUser->pos, target,
						mechanics::Ballistica::MAGIC_BOLT),
					spd::makeRef<WandUsedCallback>(*curWand));
			} else {
				curWand->fx(
					shot,
					spd::makeRef<ZapCallback>(*curWand, *curUser, shot,
					                          target));
			}
			curWand->cursedKnown = true;
		}
	}

	std::string prompt() override {
		return messages::Messages::get(Wand::staticMessageClass(),
		                               "prompt")
			.str();
	}

private:
	// Java: int shieldToGive = 1 + 2 * Dungeon.hero.pointsInTalent(
	//     Talent.BACKUP_BARRIER);
	// Buff.affect(Dungeon.hero, Barrier.class).setShield(shieldToGive);
	// Dungeon.hero.sprite.showStatusWithIcon(...);
	static void backupBarrierShield() {
		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Wand$Zapper::onSelect: Dungeon.hero is null (Java NPE'd "
				"at Dungeon.hero.pointsInTalent, Wand.java:732)");
		}
		const int32_t shieldToGive =
			1 + 2 * Dungeon::hero->pointsInTalent(
				        actors::hero::Talent::BACKUP_BARRIER);
		actors::buffs::Buff::affect<actors::buffs::Barrier>(
			refOf(*Dungeon::hero), kBarrierName)
			->setShield(shieldToGive);
		if (Dungeon::hero->sprite != nullptr) {
			Dungeon::hero->sprite->showStatusWithIcon(
				actors::sprites::CharSprite::POSITIVE,
				spd::String(std::to_string(shieldToGive).c_str()),
				effects::FloatingText::SHIELDING);
		}
	}
};

spd::Ref<Wand::Zapper> Wand::zapper() {
	static spd::Ref<Zapper> instance = spd::makeRef<Zapper>();
	return instance;
}

// Java (:115-127). Defined here, after Zapper, so the Ref<Zapper> -> 
// Ref<CellSelector::Listener> conversion sees the complete class.
void Wand::execute(actors::hero::Hero* hero, const spd::String& action) {
	Item::execute(hero, action);
	if (action.equals(AC_ZAP)) {
		curUser = hero;
		curItem = selfRef();
		scenes::GameScene::selectCell(zapper());
	}
}

// ---------------------------------------------------------------------------
// PlaceHolder (:642-661)
// ---------------------------------------------------------------------------

// Java (:644-646): `{ image = ItemSpriteSheet.WAND_HOLDER; }`.
Wand::PlaceHolder::PlaceHolder() {
	// image = ItemSpriteSheet.WAND_HOLDER -- unported asset id.
}

// Java (:648-651).
bool Wand::PlaceHolder::isSimilar(const Item& item) const {
	return item.isInstanceOf(kName);
}

// Java (:653-654).
void Wand::PlaceHolder::onZap(const mechanics::Ballistica& bolt) {
	(void)bolt;
}

void Wand::PlaceHolder::onHit(actors::Char* attacker, actors::Char* defender,
                              int32_t damage) {
	(void)attacker;
	(void)defender;
	(void)damage;
}

// Java (:656-660).
spd::String Wand::PlaceHolder::info() {
	return spd::String();
}

const char* Wand::PlaceHolder::javaClassName() const {
	return kPlaceHolderName;
}

const messages::MessageClass* Wand::PlaceHolder::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kWandClass{kName, &kItemClass};
	static const messages::MessageClass kPlaceHolderClass{kPlaceHolderName,
	                                                      &kWandClass};
	return &kPlaceHolderClass;
}

const messages::MessageClass* Wand::PlaceHolder::messageClass() const {
	return staticMessageClass();
}

bool Wand::PlaceHolder::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kPlaceHolderName) == 0 ||
	       Wand::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// Charger (:801-892)
// ---------------------------------------------------------------------------

// Java (:803-809): the constants and scalingFactor's default are in the header.
Wand::Charger::Charger(Wand& wand) : wand_(&wand) {}

// Java (:811-821).
bool Wand::Charger::attachTo(actors::Char& target) {
	if (actors::buffs::Buff::attachTo(target)) {
		// if loading in and the hero has partially spent a turn, delay 1 turn.
		if (std::strcmp(target.javaClassName(), kHeroName) == 0 && Dungeon::hero == nullptr &&
		    cooldown() == 0 && target.cooldown() > 0) {
			spend(TICK);
		}
		return true;
	}
	return false;
}

// Java (:823-841).
bool Wand::Charger::act() {
	Wand& w = *wand_;
	if (w.curCharges < w.maxCharges &&
	    target != nullptr && target->buff(kMagicImmuneName) == nullptr) {
		recharge();
	}
	while (w.partialCharge >= 1 && w.curCharges < w.maxCharges) {
		w.partialCharge--;
		w.curCharges++;
		Wand::updateQuickslot();
	}
	if (w.curCharges == w.maxCharges) {
		w.partialCharge = 0;
	}
	spend(TICK);
	return true;
}

// Java (:843-868).
void Wand::Charger::recharge() {
	Wand& w = *wand_;
	int missingCharges = w.maxCharges - w.curCharges;
	missingCharges = std::max(0, missingCharges);

	// Java casts the double expression to float:
	//   (float)(BASE_CHARGE_DELAY
	//           + (SCALING_CHARGE_ADDITION * Math.pow(scalingFactor, missing)))
	const float turnsToCharge = static_cast<float>(
		kBaseChargeDelay +
		(kScalingChargeAddition *
		 spd::Math::pow(static_cast<double>(scalingFactor), missingCharges)));

	if (actors::buffs::Regeneration::regenOn()) {
		float chargeToGain = 1.0f / turnsToCharge;
		chargeToGain *=
			items::rings::RingOfEnergy::rechargeSpeedMultiplier(*target);

		if (std::strcmp(target->javaClassName(), kHeroName) == 0) {
			actors::hero::Hero* const hero =
				static_cast<actors::hero::Hero*>(target);
			if (hero->heroClass != actors::hero::HeroClass::CLERIC &&
			    hero->hasTalent(
			        actors::hero::Talent::LIGHT_READING)) {
				chargeToGain *=
					1.0f +
					(0.2f *
					 static_cast<float>(hero->pointsInTalent(
						 actors::hero::Talent::LIGHT_READING)) /
					 3.0f);
			}
		}

		w.partialCharge += chargeToGain;
	}

	for (const spd::Ref<actors::buffs::Buff>& bonus :
	     target->buffs(kRechargingName)) {
		actors::buffs::Recharging* const recharging =
			static_cast<actors::buffs::Recharging*>(bonus.get());
		if (recharging != nullptr && recharging->remainder() > 0.0f) {
			w.partialCharge += kChargeBuffBonus * recharging->remainder();
		}
	}
}

// Java (:870-872).
Wand& Wand::Charger::wand() {
	return *wand_;
}

// Java (:874-887).
void Wand::Charger::gainCharge(float charge) {
	Wand& w = *wand_;
	if (w.curCharges < w.maxCharges) {
		w.partialCharge += charge;
		while (w.partialCharge >= 1.0f) {
			w.curCharges++;
			w.partialCharge--;
		}
		if (w.curCharges >= w.maxCharges) {
			w.partialCharge = 0;
			w.curCharges = w.maxCharges;
		}
		Wand::updateQuickslot();
	}
}

// Java (:889-891).
void Wand::Charger::setScaleFactor(float value) {
	scalingFactor = value;
}

// The -fno-rtti identity: Java's Wand.Charger.class lookups (Char::buffs,
// Char::buff) match through these. The save registry still cannot construct a
// Charger without its enclosing Wand (see Wand.h), so none is registered.
const char* Wand::Charger::javaClassName() const {
	return kChargerName;
}

bool Wand::Charger::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kChargerName) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Wand::Charger::messageClass() const {
	static const messages::MessageClass kChain{
		kChargerName, actors::buffs::Buff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Wand::javaClassName() const {
	return kName;
}

const messages::MessageClass* Wand::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kWandClass{kName, &kItemClass};
	return &kWandClass;
}

const messages::MessageClass* Wand::messageClass() const {
	return staticMessageClass();
}

bool Wand::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py). Charger is NOT
// registered: it needs its enclosing Wand to construct, so the registry
// cannot build it (a save holding one refuses, documented in Wand.h). It does
// carry its -fno-rtti identity (javaClassName/isInstanceOf above), so
// Char::buffs("...Wand$Charger") finds an attached one like Java's
// buffs(Wand.Charger.class) does.
namespace {

const bool kRegisteredWand = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand", Wand);
const bool kRegisteredPlaceHolder = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand$PlaceHolder",
	Wand::PlaceHolder);

}  // namespace

}  // namespace wands
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
