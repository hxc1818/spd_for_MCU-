// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfForce
// (SPN v4.0.3), implementation. RingOfForce.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfForce.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/SpiritForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/AttackIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace rings {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfForce";
const char* const kForceName =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfForce$Force";
const char* const kBrawlersName =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings."
	"RingOfForce$BrawlersStance";

const char* const kMeleeWeaponName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MeleeWeapon";
const char* const kMissileWeaponName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"MissileWeapon";

// Unported classes the Java body tests with instanceof / buff(Class). A class
// is its JVM binary name here, so the tests stay exact.
const char* const kSpiritFormBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"SpiritForm$SpiritFormBuff";
const char* const kMonkUnarmedTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy$"
	"MonkAbility$UnarmedAbilityTracker";
const char* const kFlurryEmpowerTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy$"
	"MonkAbility$FlurryEmpowerTracker";
const char* const kChargerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"MeleeWeapon$Charger";

// Java (:370-371): public static final String ACTIVE = "active";
// MIN_TURNS_LEFT = "min_turns_left";
const char* const kActive = "active";
const char* const kMinTurnsLeft = "min_turns_left";

// Java's superclass chain of a nested RingBuff:
//   Force -> Ring$RingBuff -> Buff -> Actor -> Object
// A RingBuff is an INNER class of Ring, not a Ring subclass, so Ring itself is
// not in this chain.
const messages::MessageClass* ringBuffParentChain() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kActorClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Actor",
		&kObjectClass};
	static const messages::MessageClass kBuffClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff",
		&kActorClass};
	static const messages::MessageClass kRingBuffClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring$RingBuff",
		&kBuffClass};
	return &kRingBuffClass;
}

// Java: Hero.heroDamageIntRange(min, max) (Hero.java:711-717). The first
// branch is the ThirteenLeafClover trinket, which is unported -- no instance
// can exist in this build, so its alterHeroDamageChance() is the no-branch and
// Random.NormalIntRange is exact (the WandOfWarding.cpp reduction).
int32_t heroDamageIntRange(int32_t min, int32_t max) {
	return com::watabou::utils::Random::NormalIntRange(min, max);
}

// Java (:93-100): private static float tier(int str).
float forceTier(int32_t str) {
	float tier = spd::Math::max(1.0f, static_cast<float>(str - 8) / 2.0f);
	// each str point after 20 is half as effective
	if (tier > 6.0f) {
		tier = 6.0f + (tier - 6.0f) / 2.0f;
	}
	return tier;
}

// Java (:130-137): same as an equivalent tier weapon.
int32_t forceMin(int32_t lvl, float tier) {
	if (lvl <= 0) tier = 1.0f;  // tier is forced to 1 if cursed
	return spd::Math::max(
		0, spd::Math::round(tier + static_cast<float>(lvl)));
}

// Java (:140-147).
int32_t forceMax(int32_t lvl, float tier) {
	if (lvl <= 0) tier = 1.0f;  // tier is forced to 1 if cursed
	return spd::Math::max(
		0, spd::Math::round(5.0f * (tier + 1.0f) +
		                    static_cast<float>(lvl) * (tier + 1.0f)));
}

// Buff.affect(target, Class) needs a Ref<Char>; this port's target is a
// borrowed Char& (the caller owns it), so the same two steps are performed
// directly: reuse the attached buff, else construct + attachTo.
template <class T>
spd::Ref<T> affectBuff(actors::Char& target, const char* buffName) {
	spd::Ref<T> buff = std::static_pointer_cast<T>(target.buff(buffName));
	if (buff == nullptr) {
		buff = spd::makeRef<T>();
		buff->attachTo(target);
	}
	return buff;
}

}  // namespace

// Java (:47-50): the instance initializer. icon is an unported asset id (see
// the header), so only the buffClass assignment is representable.
RingOfForce::RingOfForce() {
	icon = sprites::ItemSpriteSheet::Icons::RING_FORCE;
	buffClassName = kForceName;
}

// Java (:52-55).
spd::Ref<Ring::RingBuff> RingOfForce::buff() {
	return spd::makeRef<Force>();
}

// Java (:59-76).
int32_t RingOfForce::armedDamageBonus(actors::Char& ch, KindOfWeapon* wep) {
	const int32_t level = Ring::getBuffedBonus(ch, kForceName);
	const int32_t lo = level;
	int32_t hi = level;
	// scales from 1-1 to 1-3 bonus dmg per lvl, based on weapon tier
	if (wep != nullptr && wep->isInstanceOf(kMeleeWeaponName)) {
		const int32_t wepTier =
			static_cast<weapon::melee::MeleeWeapon*>(wep)->tier;
		hi = spd::Math::toInt(
			static_cast<float>(level * (wepTier + 1)) / 2.0f);
	} else if (wep != nullptr && wep->isInstanceOf(kMissileWeaponName)) {
		const int32_t wepTier =
			static_cast<weapon::missiles::MissileWeapon*>(wep)->tier;
		hi = spd::Math::toInt(
			static_cast<float>(level * (wepTier + 1)) / 2.0f);
	}

	if (hi >= lo) {
		return com::watabou::utils::Random::NormalIntRange(lo, hi);
	} else {
		// cursed, negative numbers, so max is lower
		return com::watabou::utils::Random::NormalIntRange(hi, lo);
	}
}

// Java (:78-89). super.doUnequip is Ring's (it detaches the buff too).
bool RingOfForce::doUnequip(actors::hero::Hero* hero, bool collect,
                           bool single) {
	if (Ring::doUnequip(hero, collect, single)) {
		if (hero->buff(kBrawlersName) != nullptr &&
		    hero->buff(kForceName) == nullptr) {
			// clear brawler's stance if no ring of force is equipped
			static_cast<BrawlersStance*>(hero->buff(kBrawlersName).get())
				->active = false;
		}
		return true;
	}
	return false;
}

// Java (:102-127).
int32_t RingOfForce::damageRoll(actors::hero::Hero& hero) {
	// level can be 0 while still using a ring, so we specifically check for
	// the presence of a ring of force
	bool usingForce = hero.buff(kForceName) != nullptr;
	if (hero.buff(kSpiritFormBuffName) != nullptr) {
		// Java: hero.buff(SpiritFormBuff.class).ring() instanceof RingOfForce
		actors::hero::spells::SpiritForm::SpiritFormBuff& form =
			static_cast<actors::hero::spells::SpiritForm::SpiritFormBuff&>(
				*hero.buff(kSpiritFormBuffName));
		items::rings::Ring* const ring = form.ring();
		if (ring != nullptr && ring->isInstanceOf(kName)) {
			usingForce = true;
		}
	}
	// and ignore that presence if using monk abilities
	if (hero.buff(kMonkUnarmedTrackerName) != nullptr) {
		usingForce = false;
	}
	if (usingForce) {
		const int32_t level = Ring::getBuffedBonus(hero, kForceName);
		const float tier = forceTier(hero.STR());
		int32_t dmg = heroDamageIntRange(forceMin(level, tier),
		                                 forceMax(level, tier));
		if (hero.buff(kBrawlersName) != nullptr) {
			const BrawlersStance* const stance =
				static_cast<BrawlersStance*>(hero.buff(kBrawlersName).get());
			if (stance->active) {
				// 3+tier base dmg, roughly +60%->45% dmg at T1->5
				// lvl*((4+2*tier)/8) scaling, +50% dmg
				dmg += spd::Math::round(
					3.0f + tier +
					(static_cast<float>(level) *
					 ((4.0f + 2.0f * tier) / 8.0f)));
			}
		}
		return dmg;
	} else {
		// attack without any ring of force influence
		return heroDamageIntRange(1, spd::Math::max(hero.STR() - 8, 1));
	}
}

// Java (:149-174).
spd::String RingOfForce::statsInfo() {
	const float tier =
		forceTier(Dungeon::hero != nullptr ? Dungeon::hero->STR() : 10);
	if (isIdentified()) {
		int32_t level = soloBuffedBonus();
		// if cursed, we allow a negative to be at the start of the bonus dmg
		// range, but use abs to prevent it at the end
		spd::String info = messages::Messages::get(
			messageClass(), "stats", forceMin(level, tier),
			forceMax(level, tier), level, spd::Math::abs(level), level,
			spd::Math::abs(3 * level));

		if (isEquipped(Dungeon::hero.get()) &&
		    soloBuffedBonus() != combinedBuffedBonus(*Dungeon::hero)) {
			level = combinedBuffedBonus(*Dungeon::hero);
			info = info + spd::String("\n\n") +
			       messages::Messages::get(
					   messageClass(), "combined_stats",
					   forceMin(level, tier), forceMax(level, tier), level,
					   spd::Math::abs(level), level,
					   spd::Math::abs(3 * level));
		}
		return info;
	} else {
		return messages::Messages::get(
			messageClass(), "typical_stats", forceMin(1, tier),
			forceMax(1, tier), 1, 1, 1, 3);
	}
}

// Java (:176-181).
spd::String RingOfForce::upgradeStat1(int32_t level) {
	if (cursed && cursedKnown) level = spd::Math::min(-1, level - 3);
	const float tier =
		forceTier(Dungeon::hero != nullptr ? Dungeon::hero->STR() : 10);
	return spd::String(std::to_string(forceMin(level + 1, tier))) +
	       spd::String("-") +
	       spd::String(std::to_string(forceMax(level + 1, tier)));
}

// Java (:183-187).
spd::String RingOfForce::upgradeStat2(int32_t level) {
	if (cursed && cursedKnown) level = spd::Math::min(-1, level - 3);
	return spd::String(std::to_string(level + 1)) + spd::String("-") +
	       spd::String(std::to_string(spd::Math::abs(level + 1))) +
	       spd::String("/") + spd::String(std::to_string(level + 1)) +
	       spd::String("-") +
	       spd::String(std::to_string(3 * spd::Math::abs(level + 1)));
}

// Java (:189-199): the Duelist-only ability damage line; null (the empty
// String here) for every other class.
spd::String RingOfForce::upgradeStat3(int32_t level) {
	if (cursed && cursedKnown) level = spd::Math::min(-1, level - 3);
	if (Dungeon::hero != nullptr &&
	    Dungeon::hero->heroClass == actors::hero::HeroClass::DUELIST) {
		const float tier = forceTier(
			Dungeon::hero != nullptr ? Dungeon::hero->STR() : 10);
		const int32_t bonus = spd::Math::round(
			3.0f + tier +
			(static_cast<float>(level) * ((4.0f + 2.0f * tier) / 8.0f)));
		return spd::String(std::to_string(forceMin(level + 1, tier) + bonus)) +
		       spd::String("-") +
		       spd::String(std::to_string(forceMax(level + 1, tier) + bonus));
	}
	return spd::String();
}

// Java (:205-211).
void RingOfForce::activate(actors::Char* ch) {
	Ring::activate(ch);
	if (ch == nullptr) {
		return;
	}
	if (actors::hero::Hero* const hero = ch->asHero()) {
		if (hero->heroClass == actors::hero::HeroClass::DUELIST) {
			// Java: Buff.affect(ch, MeleeWeapon.Charger.class);
			affectBuff<weapon::melee::MeleeWeapon::Charger>(*hero, kChargerName);
		}
	}
}

// Java (:213-220).
spd::String RingOfForce::defaultAction() {
	if (Dungeon::hero != nullptr &&
	    Dungeon::hero->heroClass == actors::hero::HeroClass::DUELIST) {
		return spd::String(AC_ABILITY);
	}
	return Ring::defaultAction();
}

// Java (:222-229).
spd::ArrayList<spd::String> RingOfForce::actions(
	actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> result = Ring::actions(hero);
	if (isEquipped(hero) && hero != nullptr &&
	    hero->heroClass == actors::hero::HeroClass::DUELIST) {
		result.add(spd::String(AC_ABILITY));
	}
	return result;
}

// Java (:231-238).
spd::String RingOfForce::actionName(const spd::String& action,
                                   actors::hero::Hero* hero) {
	if (action.equals(AC_ABILITY)) {
		return messages::Messages::upperCase(
			messages::Messages::get(messageClass(), "ability_name"));
	}
	return Ring::actionName(action, hero);
}

// Java (:240-263).
void RingOfForce::execute(actors::hero::Hero* hero,
                          const spd::String& action) {
	if (action.equals(AC_ABILITY)) {
		if (!isEquipped(hero)) {
			utils::GLog::w(messages::Messages::get(
				weapon::melee::MeleeWeapon::staticMessageClass(),
				"ability_need_equip"));
		} else if (hero->buff(kBrawlersName) != nullptr) {
			BrawlersStance* const stance =
				static_cast<BrawlersStance*>(hero->buff(kBrawlersName).get());
			if (!stance->active) {
				stance->reset();
			} else {
				stance->active = false;
			}
			ui::BuffIndicator::refreshHero();
			ui::AttackIndicator::updateState();
			if (hero->sprite != nullptr) {
				hero->sprite->operate(hero->pos);
			}
		} else {
			affectBuff<BrawlersStance>(*hero, kBrawlersName)->reset();
			ui::AttackIndicator::updateState();
			if (hero->sprite != nullptr) {
				hero->sprite->operate(hero->pos);
			}
		}
	} else {
		Ring::execute(hero, action);
	}
}

// Java (:265-283).
spd::String RingOfForce::info() {
	spd::String info = Ring::info();

	if (Dungeon::hero != nullptr &&
	    Dungeon::hero->heroClass == actors::hero::HeroClass::DUELIST &&
	    (anonymous || isIdentified() || isEquipped(Dungeon::hero.get()))) {
		// 0 if unidentified, solo level if unequipped, combined level if
		// equipped
		const int32_t level =
			isIdentified()
				? (isEquipped(Dungeon::hero.get())
					   ? Ring::getBuffedBonus(*Dungeon::hero, kForceName)
					   : soloBuffedBonus())
				: 0;
		const float tier = forceTier(Dungeon::hero->STR());
		const int32_t dmgBoost = spd::Math::round(
			3.0f + tier +
			(static_cast<float>(level) * ((4.0f + 2.0f * tier) / 8.0f)));
		if (isIdentified()) {
			info = info + spd::String("\n\n") +
			       messages::Messages::get(messageClass(), "ability_desc",
			                               forceMin(level, tier) + dmgBoost,
			                               forceMax(level, tier) + dmgBoost);
		} else {
			info = info + spd::String("\n\n") +
			       messages::Messages::get(
					   messageClass(), "typical_ability_desc",
					   forceMin(level, tier) + dmgBoost,
					   forceMax(level, tier) + dmgBoost);
		}
	}

	return info;
}

// Java (:285-305).
bool RingOfForce::fightingUnarmed(actors::hero::Hero& hero) {
	if (hero.belongings.attackingWeapon() == nullptr ||
	    hero.buff(kMonkUnarmedTrackerName) != nullptr) {
		return true;
	}
	if (hero.belongings.thrownWeapon != nullptr ||
	    hero.belongings.abilityWeapon != nullptr) {
		return false;
	}
	const spd::Ref<actors::buffs::Buff> stanceBuff =
		hero.buff(kBrawlersName);
	if (stanceBuff != nullptr) {
		BrawlersStance* const stance =
			static_cast<BrawlersStance*>(stanceBuff.get());
		if (stance->active) {
			// clear the buff if no ring of force is equipped
			if (hero.buff(kForceName) == nullptr) {
				stance->active = false;
				// Java: AttackIndicator.updateState() -- UI-only.
				return false;
			} else {
				return true;
			}
		}
	}
	return false;
}

// Java (:307-319).
bool RingOfForce::unarmedGetsWeaponEnchantment(actors::hero::Hero& hero) {
	if (hero.belongings.attackingWeapon() == nullptr) {
		return false;
	}
	if (hero.buff(kMonkUnarmedTrackerName) != nullptr) {
		return hero.buff(kFlurryEmpowerTrackerName) != nullptr;
	}
	const spd::Ref<actors::buffs::Buff> stanceBuff =
		hero.buff(kBrawlersName);
	if (stanceBuff != nullptr) {
		const BrawlersStance* const stance =
			static_cast<BrawlersStance*>(stanceBuff.get());
		if (stance->active) {
			return true;
		}
	}
	return false;
}

// Java (:321-331).
bool RingOfForce::unarmedGetsWeaponAugment(actors::hero::Hero& hero) {
	if (hero.belongings.attackingWeapon() == nullptr ||
	    hero.buff(kMonkUnarmedTrackerName) != nullptr) {
		return false;
	}
	const spd::Ref<actors::buffs::Buff> stanceBuff =
		hero.buff(kBrawlersName);
	if (stanceBuff != nullptr) {
		const BrawlersStance* const stance =
			static_cast<BrawlersStance*>(stanceBuff.get());
		if (stance->active) {
			return true;
		}
	}
	return false;
}

// ---------------------------------------------------------------------------
// BrawlersStance (:333-386)
// ---------------------------------------------------------------------------

// Java (:335-338): the instance initializer sets announced/type.
RingOfForce::BrawlersStance::BrawlersStance() {
	announced = true;
	type = buffType::POSITIVE;
}

// Java (:344-351). The state updates are Java's; the announcement needs the
// unported sprite.
void RingOfForce::BrawlersStance::reset() {
	const bool announce = !active;
	active = true;
	minTurnsLeft = 50;
	if (announce) {
		// Java: target.sprite.showStatus(CharSprite.POSITIVE,
		//                               Messages.titleCase(name()));
		if (target != nullptr && target->sprite != nullptr) {
			target->sprite->showStatus(
				actors::sprites::CharSprite::POSITIVE,
				messages::Messages::titleCase(name()));
		}
	}
}

// Java (:353-356).
int32_t RingOfForce::BrawlersStance::icon() {
	if (active) {
		return ui::BuffIndicator::DUEL_BRAWL;
	}
	return ui::BuffIndicator::NONE;
}

// Java (:358-368).
bool RingOfForce::BrawlersStance::act() {
	minTurnsLeft--;

	if (!active && minTurnsLeft <= 0) {
		detach();
	}

	spend(TICK);
	return true;
}

// Java (:373-378).
void RingOfForce::BrawlersStance::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putBool(kActive, active);
	bundle.putInt(kMinTurnsLeft, minTurnsLeft);
}

// Java (:380-385).
void RingOfForce::BrawlersStance::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	active = bundle.getBoolean(kActive);
	minTurnsLeft = bundle.getInt(kMinTurnsLeft);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* RingOfForce::Force::javaClassName() const {
	return kForceName;
}

const messages::MessageClass* RingOfForce::Force::staticMessageClass() {
	static const messages::MessageClass kChain{kForceName,
	                                           ringBuffParentChain()};
	return &kChain;
}

const messages::MessageClass* RingOfForce::Force::messageClass() const {
	return staticMessageClass();
}

bool RingOfForce::Force::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kForceName) == 0 ||
	       Ring::RingBuff::isInstanceOf(javaClassName);
}

const char* RingOfForce::BrawlersStance::javaClassName() const {
	return kBrawlersName;
}

const messages::MessageClass* RingOfForce::BrawlersStance::messageClass() const {
	static const messages::MessageClass kChain{kBrawlersName,
	                                           Buff::messageClass()};
	return &kChain;
}

bool RingOfForce::BrawlersStance::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kBrawlersName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const char* RingOfForce::javaClassName() const {
	return kName;
}

const messages::MessageClass* RingOfForce::staticMessageClass() {
	static const messages::MessageClass kChain{kName,
	                                           Ring::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* RingOfForce::messageClass() const {
	return staticMessageClass();
}

bool RingOfForce::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Ring::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredRingOfForce = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfForce",
	RingOfForce);
const bool kRegisteredRingOfForceForce = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfForce$Force",
	RingOfForce::Force);
const bool kRegisteredRingOfForceBrawlers = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.rings."
	"RingOfForce$BrawlersStance",
	RingOfForce::BrawlersStance);

}  // namespace

// Static-archive linkage anchor: Ring::Ring() references it (Ring.cpp), so
// this translation unit -- which otherwise holds only static registration
// objects -- survives the linker.
spd::Ref<RingOfForce> (*volatile const kLinkRingOfForce)() = []() {
	return spd::Ref<RingOfForce>(new RingOfForce());
};

}  // namespace rings
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
