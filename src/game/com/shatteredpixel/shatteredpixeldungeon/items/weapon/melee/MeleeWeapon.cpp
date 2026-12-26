// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.MeleeWeapon (SPN v4.0.3), implementation. MeleeWeapon.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <memory>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/GreaterHaste.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MonkEnergy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Regeneration.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/HolyWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRecharging.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/generated_melee_weapons.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/AttackIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace melee {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MeleeWeapon";
const char* const kHeroName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";
// Nested class: Java's binary name ('$') is canonical everywhere.
const char* const kChargerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"MeleeWeapon$Charger";
// Java: this instanceof MagesStaff (MeleeWeapon.java:365).
const char* const kMagesStaffName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MagesStaff";
// HolyWeapon.HolyWepBuff.class (HolyWeapon.java:75).
const char* const kHolyWepBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"HolyWeapon$HolyWepBuff";
// The buffs Charger's act() queries by exact class name (-fno-rtti rule).
const char* const kBrawlersStanceName =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings."
	"RingOfForce$BrawlersStance";
const char* const kRechargingName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Recharging";
const char* const kArtifactRechargeName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ArtifactRecharge";

// The classes the ability hooks touch. Nested Talent classes keep their JVM
// binary names, like every registered ported class.
const char* const kBarrierName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barrier";
const char* const kGreaterHasteName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.GreaterHaste";
const char* const kMonkEnergyName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy";
const char* const kPreciseAssaultTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"PreciseAssaultTracker";
const char* const kVariedChargeTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"VariedChargeTracker";
const char* const kCombinedLethalityAbilityTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"CombinedLethalityAbilityTracker";
const char* const kCombinedEnergyAbilityTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"CombinedEnergyAbilityTracker";
const char* const kCounterAbilityTacker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"CounterAbilityTacker";
const char* const kSwiftEquipCooldown =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"SwiftEquipCooldown";

// Java passed `this` and the hero around freely; the port's Ref needs a
// shared owner (Item.h, Talent.cpp's refOf). An unmanaged object is outside
// the ownership contract and refuses loudly rather than fabricate a dangling
// reference.
spd::Ref<actors::Char> refOf(actors::Char& c) {
	if (c.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"MeleeWeapon: an unmanaged Char (%s) cannot be passed where Java "
			"passed `this`; construct it with spd::makeRef", c.javaClassName());
	}
	return c.shared_from_this();
}

spd::Ref<MeleeWeapon> weaponRefOf(MeleeWeapon& wep) {
	if (wep.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"MeleeWeapon: the weapon (%s) has no shared owner; Java's "
			"reference always existed, construct it with spd::makeRef",
			wep.javaClassName());
	}
	return spd::Ref<MeleeWeapon>(wep.shared_from_this(), &wep);
}

// Java: owner instanceof Hero. Hero has no subclasses in the Java tree, so
// the exact-name compare is the same test (an instanceof stand-in).
bool isHero(const actors::Char* ch) {
	return ch != nullptr &&
	       std::strcmp(ch->javaClassName(), kHeroName) == 0;
}

// Java: private static boolean evaluatingTwinUpgrades = false; (MeleeWeapon.java
// :269). Guards the recursive buffedLvl() query against itself.
bool g_evaluatingTwinUpgrades = false;

// Static-archive linkage anchors (Armor.cpp/Food.cpp kLink* pattern): every
// melee weapon lives in its own TU whose only global effect is its
// SPD_REGISTER_CLASS initializer. A static library drops an archive member
// that no one references, and the registry then refuses the class by name.
// These never-called thunks supply the missing constructor references; the
// volatile reads in the MeleeWeapon constructor stop the optimiser from
// discarding them ([[maybe_unused]] or a plain (void) is dropped at -O2).
spd::Ref<AssassinsBlade> (*volatile const kLinkAssassinsBlade)() = []() {
	return spd::makeRef<AssassinsBlade>();
};
spd::Ref<BattleAxe> (*volatile const kLinkBattleAxe)() = []() {
	return spd::makeRef<BattleAxe>();
};
spd::Ref<Crossbow> (*volatile const kLinkCrossbow)() = []() {
	return spd::makeRef<Crossbow>();
};
spd::Ref<Cudgel> (*volatile const kLinkCudgel)() = []() {
	return spd::makeRef<Cudgel>();
};
spd::Ref<Dagger> (*volatile const kLinkDagger)() = []() {
	return spd::makeRef<Dagger>();
};
spd::Ref<Dirk> (*volatile const kLinkDirk)() = []() {
	return spd::makeRef<Dirk>();
};
spd::Ref<Flail> (*volatile const kLinkFlail)() = []() {
	return spd::makeRef<Flail>();
};
spd::Ref<Gauntlet> (*volatile const kLinkGauntlet)() = []() {
	return spd::makeRef<Gauntlet>();
};
spd::Ref<Glaive> (*volatile const kLinkGlaive)() = []() {
	return spd::makeRef<Glaive>();
};
spd::Ref<Gloves> (*volatile const kLinkGloves)() = []() {
	return spd::makeRef<Gloves>();
};
spd::Ref<Greataxe> (*volatile const kLinkGreataxe)() = []() {
	return spd::makeRef<Greataxe>();
};
spd::Ref<Greatshield> (*volatile const kLinkGreatshield)() = []() {
	return spd::makeRef<Greatshield>();
};
spd::Ref<Greatsword> (*volatile const kLinkGreatsword)() = []() {
	return spd::makeRef<Greatsword>();
};
spd::Ref<HandAxe> (*volatile const kLinkHandAxe)() = []() {
	return spd::makeRef<HandAxe>();
};
spd::Ref<Katana> (*volatile const kLinkKatana)() = []() {
	return spd::makeRef<Katana>();
};
spd::Ref<Longsword> (*volatile const kLinkLongsword)() = []() {
	return spd::makeRef<Longsword>();
};
spd::Ref<Mace> (*volatile const kLinkMace)() = []() {
	return spd::makeRef<Mace>();
};
spd::Ref<MagesStaff> (*volatile const kLinkMagesStaff)() = []() {
	return spd::makeRef<MagesStaff>();
};
spd::Ref<Quarterstaff> (*volatile const kLinkQuarterstaff)() = []() {
	return spd::makeRef<Quarterstaff>();
};
spd::Ref<Rapier> (*volatile const kLinkRapier)() = []() {
	return spd::makeRef<Rapier>();
};
spd::Ref<RoundShield> (*volatile const kLinkRoundShield)() = []() {
	return spd::makeRef<RoundShield>();
};
spd::Ref<RunicBlade> (*volatile const kLinkRunicBlade)() = []() {
	return spd::makeRef<RunicBlade>();
};
spd::Ref<Sai> (*volatile const kLinkSai)() = []() {
	return spd::makeRef<Sai>();
};
spd::Ref<Scimitar> (*volatile const kLinkScimitar)() = []() {
	return spd::makeRef<Scimitar>();
};
spd::Ref<Shortsword> (*volatile const kLinkShortsword)() = []() {
	return spd::makeRef<Shortsword>();
};
spd::Ref<Sickle> (*volatile const kLinkSickle)() = []() {
	return spd::makeRef<Sickle>();
};
spd::Ref<Spear> (*volatile const kLinkSpear)() = []() {
	return spd::makeRef<Spear>();
};
spd::Ref<Sword> (*volatile const kLinkSword)() = []() {
	return spd::makeRef<Sword>();
};
spd::Ref<WarHammer> (*volatile const kLinkWarHammer)() = []() {
	return spd::makeRef<WarHammer>();
};
spd::Ref<WarScythe> (*volatile const kLinkWarScythe)() = []() {
	return spd::makeRef<WarScythe>();
};
spd::Ref<Whip> (*volatile const kLinkWhip)() = []() {
	return spd::makeRef<Whip>();
};
spd::Ref<WornShortsword> (*volatile const kLinkWornShortsword)() = []() {
	return spd::makeRef<WornShortsword>();
};

}  // namespace

// C++-only: Java's implicit default constructor has no body to mirror. It
// exists to read the kLink* anchors above.
MeleeWeapon::MeleeWeapon() {
	// Linker anchors, not calls: see kLinkAssassinsBlade.
	(void)kLinkAssassinsBlade;
	(void)kLinkBattleAxe;
	(void)kLinkCrossbow;
	(void)kLinkCudgel;
	(void)kLinkDagger;
	(void)kLinkDirk;
	(void)kLinkFlail;
	(void)kLinkGauntlet;
	(void)kLinkGlaive;
	(void)kLinkGloves;
	(void)kLinkGreataxe;
	(void)kLinkGreatshield;
	(void)kLinkGreatsword;
	(void)kLinkHandAxe;
	(void)kLinkKatana;
	(void)kLinkLongsword;
	(void)kLinkMace;
	(void)kLinkMagesStaff;
	(void)kLinkQuarterstaff;
	(void)kLinkRapier;
	(void)kLinkRoundShield;
	(void)kLinkRunicBlade;
	(void)kLinkSai;
	(void)kLinkScimitar;
	(void)kLinkShortsword;
	(void)kLinkSickle;
	(void)kLinkSpear;
	(void)kLinkSword;
	(void)kLinkWarHammer;
	(void)kLinkWarScythe;
	(void)kLinkWhip;
	(void)kLinkWornShortsword;
}

// Java (:68-73). The Duelist branch attaches MeleeWeapon.Charger; every
// other class is exactly Java's no-op. This is Java's Buff.affect get-or-
// create, spelled with the direct factory (the registry also holds the name;
// ClassArmor::activate uses the same shape).
void MeleeWeapon::activate(actors::Char* ch) {
	KindOfWeapon::activate(ch);
	actors::hero::Hero* const hero = ch != nullptr ? ch->asHero() : nullptr;
	if (hero != nullptr && hero->heroClass == actors::hero::HeroClass::DUELIST &&
	    hero->buff(kChargerName) == nullptr) {
		spd::makeRef<Charger>()->attachTo(*hero);
	}
}

// Java (:76-83).
spd::String MeleeWeapon::defaultAction() {
	if (Dungeon::hero != nullptr &&
	    (Dungeon::hero->heroClass == actors::hero::HeroClass::DUELIST ||
	     Dungeon::hero->hasTalent(actors::hero::Talent::SWIFT_EQUIP))) {
		return spd::String(AC_ABILITY);
	}
	return KindOfWeapon::defaultAction();
}

// Java (:86-92).
spd::ArrayList<spd::String> MeleeWeapon::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Weapon::actions(hero);
	if (hero != nullptr && isEquipped(hero) &&
	    hero->heroClass == actors::hero::HeroClass::DUELIST) {
		actions.add(spd::String(AC_ABILITY));
	}
	return actions;
}

// Java (:95-101).
spd::String MeleeWeapon::actionName(const spd::String& action,
                                    actors::hero::Hero* hero) {
	if (action.equals(AC_ABILITY)) {
		return messages::Messages::upperCase(
			messages::Messages::get(messageClass(), "ability_name"));
	}
	return Weapon::actionName(action, hero);
}

// Java's anonymous CellSelector.Listener in execute(AC_ABILITY) (:133-146).
class MeleeWeapon::AbilitySelector : public scenes::CellSelector::Listener {
public:
	AbilitySelector(MeleeWeapon& weapon, actors::hero::Hero& hero)
		: weapon_(&weapon), hero_(&hero) {}

	void onSelect(std::optional<int32_t> cell) override {
		if (cell.has_value()) {
			weapon_->duelistAbility(hero_, *cell);
			weapon_->updateQuickslot();
		}
	}

	std::string prompt() override {
		return weapon_->targetingPrompt().str();
	}

private:
	MeleeWeapon* weapon_;
	actors::hero::Hero* hero_;
};

// Java (:104-150).
void MeleeWeapon::execute(actors::hero::Hero* hero,
                          const spd::String& action) {
	Weapon::execute(hero, action);
	if (action.equals(AC_ABILITY)) {
		usesTargeting = false;
		if (hero == nullptr) {
			// Java NPEs at isEquipped(hero) -> hero.belongings.
			spd::throwJavaException(
				"NullPointerException",
				"MeleeWeapon::execute(ABILITY): hero is null (Java NPE'd at "
				"isEquipped, MeleeWeapon.java:109)");
		}
		if (!isEquipped(hero)) {
			if (hero->hasTalent(actors::hero::Talent::SWIFT_EQUIP)) {
				const spd::Ref<actors::hero::talent::SwiftEquipCooldown>
					cooldown =
						std::static_pointer_cast<
							actors::hero::talent::SwiftEquipCooldown>(
							hero->buff(kSwiftEquipCooldown));
				if (cooldown == nullptr || cooldown->hasSecondUse()) {
					execute(hero, spd::String(AC_EQUIP));
				} else if (hero->heroClass ==
				           actors::hero::HeroClass::DUELIST) {
					utils::GLog::w(messages::Messages::get(
						messageClass(), "ability_need_equip"));
				}
			} else if (hero->heroClass == actors::hero::HeroClass::DUELIST) {
				utils::GLog::w(messages::Messages::get(
					messageClass(), "ability_need_equip"));
			}
		} else if (hero->heroClass != actors::hero::HeroClass::DUELIST) {
			// Do nothing.
		} else if (STRReq() > hero->STR()) {
			utils::GLog::w(
				messages::Messages::get(messageClass(), "ability_low_str"));
		} else if ((actors::buffs::Buff::affect<Charger>(refOf(*hero),
		                                                kChargerName)
			            ->charges +
		            actors::buffs::Buff::affect<Charger>(refOf(*hero),
		                                                kChargerName)
		                ->partialCharge) <
		           abilityChargeUse(hero, nullptr)) {
			utils::GLog::w(
				messages::Messages::get(messageClass(), "ability_no_charge"));
		} else {
			if (targetingPrompt().empty()) {
				duelistAbility(hero, hero->pos);
				updateQuickslot();
			} else {
				usesTargeting = useTargeting();
				scenes::GameScene::selectCell(
					spd::makeRef<AbilitySelector>(*this, *hero));
			}
		}
	}
}

// Java (:152-155). Java returns null; the port returns the empty string.
spd::String MeleeWeapon::targetingPrompt() {
	return spd::String();
}

// Java (:157-159).
bool MeleeWeapon::useTargeting() {
	return !targetingPrompt().empty();
}

// Java (:162-164): weapon abilities do not use projectile logic.
int32_t MeleeWeapon::targetingPos(actors::hero::Hero* user, int32_t dst) {
	(void)user;
	return dst;
}

// Java (:166-168).
void MeleeWeapon::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	(void)hero;
	(void)target;
}

// Java (:170-189).
void MeleeWeapon::beforeAbilityUsed(actors::hero::Hero* hero,
                                    actors::Char* target) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MeleeWeapon::beforeAbilityUsed: hero is null (Java NPE'd at "
			"hero.belongings, MeleeWeapon.java:171)");
	}
	const spd::Ref<actors::Char> heroRef = refOf(*hero);

	hero->belongings.abilityWeapon = weaponRefOf(*this);
	const spd::Ref<Charger> charger =
		actors::buffs::Buff::affect<Charger>(heroRef, kChargerName);

	charger->partialCharge -= abilityChargeUse(hero, target);
	while (charger->partialCharge < 0 && charger->charges > 0) {
		charger->charges--;
		charger->partialCharge++;
	}

	if (hero->heroClass == actors::hero::HeroClass::DUELIST &&
	    hero->hasTalent(actors::hero::Talent::AGGRESSIVE_BARRIER) &&
	    (static_cast<float>(hero->HP) / static_cast<float>(hero->HT)) <= 0.5f) {
		const int shieldAmt =
			1 +
			2 * hero->pointsInTalent(
			        actors::hero::Talent::AGGRESSIVE_BARRIER);
		actors::buffs::Buff::affect<actors::buffs::Barrier>(heroRef,
		                                                   kBarrierName)
			->setShield(shieldAmt);
		// Java draws the shield amount on the hero's sprite; the headless
		// port has no sprite (Char.h), so that half is skipped.
		if (hero->sprite != nullptr) {
			hero->sprite->showStatusWithIcon(
				actors::sprites::CharSprite::POSITIVE,
				spd::String(std::to_string(shieldAmt)),
				effects::FloatingText::SHIELDING);
		}
	}

	updateQuickslot();
}

// Java (:191-230).
void MeleeWeapon::afterAbilityUsed(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MeleeWeapon::afterAbilityUsed: hero is null (Java NPE'd at "
			"hero.belongings, MeleeWeapon.java:192)");
	}
	const spd::Ref<actors::Char> heroRef = refOf(*hero);

	hero->belongings.abilityWeapon = nullptr;
	if (hero->hasTalent(actors::hero::Talent::PRECISE_ASSAULT)) {
		actors::buffs::Buff::prolong<actors::hero::talent::
		                                PreciseAssaultTracker>(
			heroRef, kPreciseAssaultTracker, hero->cooldown() + 4.0f);
	}
	if (hero->hasTalent(actors::hero::Talent::VARIED_CHARGE)) {
		const spd::Ref<actors::hero::talent::VariedChargeTracker> tracker =
			std::static_pointer_cast<
				actors::hero::talent::VariedChargeTracker>(
				hero->buff(kVariedChargeTracker));
		// Java: getClass(). The -fno-rtti port uses the registry entry for
		// this object's dotted name (ItemJournalButton's rule); every
		// concrete weapon is registered, so a miss is a wiring bug.
		const spd::Class* const weaponClass = spd::findClass(javaClassName());
		if (weaponClass == nullptr) {
			spd::throwJavaException(
				"IllegalStateException",
				"MeleeWeapon::afterAbilityUsed: the weapon class %s is not in "
				"the class registry, so Java's getClass() has no port answer",
				javaClassName());
		}
		if (tracker == nullptr || tracker->weapon == weaponClass ||
		    tracker->weapon == nullptr) {
			actors::buffs::Buff::affect<
				actors::hero::talent::VariedChargeTracker>(
				heroRef, kVariedChargeTracker)
				->weapon = weaponClass;
		} else {
			tracker->detach();
			actors::buffs::Buff::affect<Charger>(heroRef, kChargerName)
				->gainCharge(static_cast<float>(
				                 hero->pointsInTalent(
				                     actors::hero::Talent::VARIED_CHARGE)) /
				             6.0f);
			items::scrolls::ScrollOfRecharging::charge(*hero);
		}
	}
	if (hero->hasTalent(actors::hero::Talent::COMBINED_LETHALITY)) {
		const spd::Ref<
			actors::hero::talent::CombinedLethalityAbilityTracker>
			tracker = std::static_pointer_cast<
				actors::hero::talent::CombinedLethalityAbilityTracker>(
				hero->buff(kCombinedLethalityAbilityTracker));
		if (tracker == nullptr || tracker->weapon.get() == this ||
		    tracker->weapon == nullptr) {
			actors::buffs::Buff::affect<
				actors::hero::talent::CombinedLethalityAbilityTracker>(
				heroRef, kCombinedLethalityAbilityTracker,
				hero->cooldown())
				->weapon = weaponRefOf(*this);
		} else {
			// the second ability triggered the talent: remove the tracker
			tracker->detach();
		}
	}
	if (hero->hasTalent(actors::hero::Talent::COMBINED_ENERGY)) {
		const spd::Ref<actors::hero::talent::CombinedEnergyAbilityTracker>
			tracker = std::static_pointer_cast<
				actors::hero::talent::CombinedEnergyAbilityTracker>(
				hero->buff(kCombinedEnergyAbilityTracker));
		if (tracker == nullptr || !tracker->monkAbilused) {
			actors::buffs::Buff::prolong<
				actors::hero::talent::CombinedEnergyAbilityTracker>(
				heroRef, kCombinedEnergyAbilityTracker, 5.0f)
				->wepAbilUsed = true;
		} else {
			tracker->wepAbilUsed = true;
			actors::buffs::Buff::affect<actors::buffs::MonkEnergy>(
				heroRef, kMonkEnergyName)
				->processCombinedEnergy(*tracker);
		}
	}
	const spd::Ref<actors::buffs::Buff> counterTracker =
		hero->buff(kCounterAbilityTacker);
	if (counterTracker != nullptr) {
		actors::buffs::Buff::affect<Charger>(heroRef, kChargerName)
			->gainCharge(static_cast<float>(hero->pointsInTalent(
			                actors::hero::Talent::COUNTER_ABILITY)) *
			             0.375f);
		counterTracker->detach();
	}
}

// Java (:232-237).
void MeleeWeapon::onAbilityKill(actors::hero::Hero* hero,
                                actors::Char* killed) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MeleeWeapon::onAbilityKill: hero is null (Java NPE'd at "
			"hero.hasTalent, MeleeWeapon.java:233)");
	}
	if (killed == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MeleeWeapon::onAbilityKill: killed is null (Java NPE'd at "
			"killed.alignment, MeleeWeapon.java:233)");
	}
	if (killed->alignment == actors::Char::Alignment::ENEMY &&
	    hero->hasTalent(actors::hero::Talent::LETHAL_HASTE)) {
		// effectively 3/5 turns of greater haste
		actors::buffs::Buff::affect<actors::buffs::GreaterHaste>(
			refOf(*hero), kGreaterHasteName)
			->set(2 + 2 * hero->pointsInTalent(
			              actors::hero::Talent::LETHAL_HASTE));
	}
}

// Java (:239-245).
int MeleeWeapon::baseChargeUse(actors::hero::Hero* hero,
                               actors::Char* target) {
	(void)hero;
	(void)target;
	return 1;
}

float MeleeWeapon::abilityChargeUse(actors::hero::Hero* hero,
                                    actors::Char* target) {
	return static_cast<float>(baseChargeUse(hero, target));
}

// Java (:249-259).
int MeleeWeapon::min(int32_t lvl) {
	return tier + lvl;
}

int MeleeWeapon::max(int32_t lvl) {
	return 5 * (tier + 1) + lvl * (tier + 1);
}

// Java (:261-267).
int MeleeWeapon::STRReq(int32_t lvl) {
	int req = STRReq(tier, lvl);
	if (masteryPotionBonus) {
		req -= 2;
	}
	return req;
}

// Java (:269-291).
int MeleeWeapon::buffedLvl() {
	if (!g_evaluatingTwinUpgrades && Dungeon::hero != nullptr &&
	    isEquipped(Dungeon::hero.get()) &&
	    Dungeon::hero->hasTalent(actors::hero::Talent::TWIN_UPGRADES)) {
		spd::Ref<items::KindOfWeapon> other;
		if (Dungeon::hero->belongings.weapon().get() != this) {
			other = Dungeon::hero->belongings.weapon();
		}
		if (Dungeon::hero->belongings.secondWep().get() != this) {
			other = Dungeon::hero->belongings.secondWep();
		}

		if (other != nullptr && other->isInstanceOf(kName)) {
			g_evaluatingTwinUpgrades = true;
			const int otherLevel = other->buffedLvl();
			g_evaluatingTwinUpgrades = false;

			// weaker weapon needs to be 2/1/0 tiers lower, based on talent level
			if ((tier + (3 - Dungeon::hero->pointsInTalent(
			                      actors::hero::Talent::TWIN_UPGRADES))) <=
			        static_cast<MeleeWeapon&>(*other).tier &&
			    otherLevel > Item::buffedLvl()) {
				return otherLevel;
			}
		}
	}
	return Item::buffedLvl();
}

// Java (:293-304).
int MeleeWeapon::damageRoll(actors::Char* owner) {
	int damage = augment.damageFactor(KindOfWeapon::damageRoll(owner));
	if (isHero(owner)) {
		const int exStr =
			static_cast<actors::hero::Hero*>(owner)->STR() - STRReq();
		if (exStr > 0) {
			damage += actors::hero::Hero::heroDamageIntRange(0, exStr);
		}
	}
	return damage;
}

// Java (:306-370).
spd::String MeleeWeapon::info() {
	spd::String info = Item::info();

	if (levelKnown) {
		info = info + "\n\n" +
		       messages::Messages::get(staticMessageClass(), "stats_known",
		                               tier, augment.damageFactor(min()),
		                               augment.damageFactor(max()), STRReq());
		if (Dungeon::hero != nullptr) {
			if (STRReq() > Dungeon::hero->STR()) {
				info = info + " " +
				       messages::Messages::get(Weapon::staticMessageClass(),
				                               "too_heavy");
			} else if (Dungeon::hero->STR() > STRReq()) {
				info = info + " " +
				       messages::Messages::get(Weapon::staticMessageClass(),
				                               "excess_str",
				                               Dungeon::hero->STR() - STRReq());
			}
		}
	} else {
		info = info + "\n\n" +
		       messages::Messages::get(staticMessageClass(), "stats_unknown",
		                               tier, min(0), max(0), STRReq(0));
		if (Dungeon::hero != nullptr && STRReq(0) > Dungeon::hero->STR()) {
			info = info + " " +
			       messages::Messages::get(staticMessageClass(),
			                               "probably_too_heavy");
		}
	}

	const spd::String stats = statsInfo();
	if (!stats.equals("")) {
		info = info + "\n\n" + stats;
	}

	if (augment == Augment::SPEED) {
		info = info + " " +
		       messages::Messages::get(Weapon::staticMessageClass(), "faster");
	} else if (augment == Augment::DAMAGE) {
		info = info + " " +
		       messages::Messages::get(Weapon::staticMessageClass(), "stronger");
	}

	// Java's chain: the holy-enchant text, else the enchantment text, else the
	// hardened-without-enchant note.
	if (isEquipped(Dungeon::hero.get()) && !hasCurseEnchant() &&
	    Dungeon::hero->buff(kHolyWepBuffName) != nullptr &&
	    (Dungeon::hero->subClass != actors::hero::HeroSubClass::PALADIN ||
	     enchantment == nullptr)) {
		info = info + "\n\n" +
		       messages::Messages::capitalize(messages::Messages::get(
		           Weapon::staticMessageClass(), "enchanted",
		           messages::Messages::get(
		               actors::hero::spells::HolyWeapon::INSTANCE.messageClass(),
		               "ench_name",
		               messages::Messages::get(
		                   Weapon::Enchantment::staticMessageClass(),
		                   "enchant"))));
		info = info + " " +
		       messages::Messages::get(
		           actors::hero::spells::HolyWeapon::INSTANCE.messageClass(),
		           "ench_desc");
	} else if (enchantment != nullptr &&
	           (cursedKnown || !enchantment->curse())) {
		info = info + "\n\n" +
		       messages::Messages::capitalize(messages::Messages::get(
		           Weapon::staticMessageClass(), "enchanted",
		           enchantment->name()));
		if (enchantHardened) {
			info = info + " " +
			       messages::Messages::get(Weapon::staticMessageClass(),
			                               "enchant_hardened");
		}
		info = info + " " + enchantment->desc();
	} else if (enchantHardened) {
		info = info + "\n\n" +
		       messages::Messages::get(Weapon::staticMessageClass(),
		                               "hardened_no_enchant");
	}

	if (cursed && isEquipped(Dungeon::hero.get())) {
		info = info + "\n\n" +
		       messages::Messages::get(Weapon::staticMessageClass(),
		                               "cursed_worn");
	} else if (cursedKnown && cursed) {
		info = info + "\n\n" +
		       messages::Messages::get(Weapon::staticMessageClass(), "cursed");
	} else if (!isIdentified() && cursedKnown) {
		if (enchantment != nullptr && enchantment->curse()) {
			info = info + "\n\n" +
			       messages::Messages::get(Weapon::staticMessageClass(),
			                               "weak_cursed");
		} else {
			info = info + "\n\n" +
			       messages::Messages::get(Weapon::staticMessageClass(),
			                               "not_cursed");
		}
	}

	// The mage's staff has no ability as it can only be gained by the mage.
	if (Dungeon::hero != nullptr &&
	    Dungeon::hero->heroClass == actors::hero::HeroClass::DUELIST &&
	    !isInstanceOf(kMagesStaffName)) {
		info = info + "\n\n" + abilityInfo();
	}

	return info;
}

// Java (:372-374).
spd::String MeleeWeapon::statsInfo() {
	return messages::Messages::get(messageClass(), "stats_desc");
}

// Java (:376-378).
spd::String MeleeWeapon::abilityInfo() {
	return messages::Messages::get(messageClass(), "ability_desc");
}

// Java (:380-382): returns null in Java; the empty string here.
spd::String MeleeWeapon::upgradeAbilityStat(int32_t level) {
	(void)level;
	return spd::String();
}

// Java (:384-393).
spd::String MeleeWeapon::status() {
	// Java: isEquipped(Dungeon.hero). KindOfWeapon::isEquipped is still a
	// loud stub in this build (it names Hero::belongings), so its exact Java
	// body (KindOfWeapon.java:94-97) is inlined here to keep status callable.
	const bool equipped =
		Dungeon::hero != nullptr &&
		(Dungeon::hero->belongings.weapon().get() == this ||
		 Dungeon::hero->belongings.secondWep().get() == this);
	if (equipped) {
		const spd::Ref<actors::buffs::Buff> buff =
			Dungeon::hero->buff(kChargerName);
		if (buff != nullptr) {
			// buff(name) is an exact-class query, so the object is a
			// Charger.
			Charger* const charger = static_cast<Charger*>(buff.get());
			return spd::String(std::to_string(charger->charges) + "/" +
			                   std::to_string(charger->chargeCap()));
		}
	}
	return Item::status();
}

// Java (:395-414).
int MeleeWeapon::value() {
	int price = 20 * tier;
	if (hasGoodEnchant()) {
		price = static_cast<int>(price * 1.5f);
		if (enchantment->isInstanceOf(
		        "com.shatteredpixel.shatteredpixeldungeon.items.weapon."
		        "enchantments.Crystal")) {
			price *= 3;
		}
	}
	if (cursedKnown && (cursed || hasCurseEnchant())) {
		price /= 2;
	}
	if (levelKnown && level() > 0) {
		price *= (level() + 1);
	}
	if (price < 1) {
		price = 1;
	}
	return price;
}

// ---------------------------------------------------------------------------
// Charger (:416-585).
// ---------------------------------------------------------------------------

// Java's instance initializer (:418-421): so that the duelist keeps weapon
// charge on ankh revive.
MeleeWeapon::Charger::Charger() {
	revivePersists = true;
}

// Java (:426-467).
bool MeleeWeapon::Charger::act() {
	actors::hero::Hero* const hero =
		target != nullptr ? target->asHero() : nullptr;
	if (hero == nullptr) {
		// Java: ((Hero)target) -- a ClassCastException (or NPE) otherwise.
		spd::throwJavaException(
			"ClassCastException",
			"MeleeWeapon$Charger::act: target is not a Hero (Java cast "
			"((Hero)target), MeleeWeapon.java:446)");
	}

	if (charges < chargeCap()) {
		if (actors::buffs::Regeneration::regenOn()) {
			// 60 to 45 turns per charge.
			float chargeToGain =
				1.0f / (60.0f -
				        1.5f * static_cast<float>(chargeCap() - charges));

			// 40 to 30 turns per charge for champion.
			if (hero->subClass == actors::hero::HeroSubClass::CHAMPION) {
				chargeToGain *= 1.5f;
			}

			// 50% slower charge gain with brawler's stance enabled, even if
			// the buff is inactive.
			if (hero->buff(kBrawlersStanceName) != nullptr) {
				chargeToGain *= 0.50f;
			}

			partialCharge += chargeToGain;
		}

		const int points =
			hero->pointsInTalent(actors::hero::Talent::WEAPON_RECHARGING);
		// Java's precedence is `(points > 0 && recharging) || artifact`.
		if ((points > 0 && hero->buff(kRechargingName) != nullptr) ||
		    hero->buff(kArtifactRechargeName) != nullptr) {
			// 1 every 15 turns at +1, 10 turns at +2.
			partialCharge +=
				1.0f / (20.0f - 5.0f * static_cast<float>(points));
		}

		if (partialCharge >= 1.0f) {
			charges++;
			partialCharge--;
			Item::updateQuickslot();
		}
	} else {
		partialCharge = 0.0f;
	}

	if (ui::ActionIndicator::action != actionRef() &&
	    hero->subClass == actors::hero::HeroSubClass::CHAMPION) {
		ui::ActionIndicator::setAction(actionRef());
	}

	spend(TICK);
	return true;
}

// Java (:469-474).
void MeleeWeapon::Charger::fx(bool on) {
	if (on && Dungeon::hero != nullptr &&
	    Dungeon::hero->subClass == actors::hero::HeroSubClass::CHAMPION) {
		ui::ActionIndicator::setAction(actionRef());
	}
}

// Java (:476-480).
void MeleeWeapon::Charger::detach() {
	// Pin the aliasing Ref BEFORE detach: afterwards the buff may have no
	// other owner, and shared_from_this() needs one.
	const spd::Ref<ui::ActionIndicator::Action> self = actionRef();
	actors::buffs::Buff::detach();
	ui::ActionIndicator::clearAction(self);
}

// Java (:482-489). Caps at level 19 with 8 or 10 charges.
int MeleeWeapon::Charger::chargeCap() {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MeleeWeapon$Charger::chargeCap: Dungeon.hero is null (Java "
			"NPE'd at Dungeon.hero.subClass, MeleeWeapon.java:484)");
	}
	if (Dungeon::hero->subClass == actors::hero::HeroSubClass::CHAMPION) {
		return std::min<int32_t>(10, 4 + (Dungeon::hero->lvl - 1) / 3);
	}
	return std::min<int32_t>(8, 2 + (Dungeon::hero->lvl - 1) / 3);
}

// Java (:491-504).
void MeleeWeapon::Charger::gainCharge(float charge) {
	if (charges < chargeCap()) {
		partialCharge += charge;
		while (partialCharge >= 1.0f) {
			charges++;
			partialCharge--;
		}
		if (charges >= chargeCap()) {
			partialCharge = 0.0f;
			charges = chargeCap();
		}
		Item::updateQuickslot();
	}
}

// Java (:509-514).
void MeleeWeapon::Charger::storeInBundle(spd::Bundle& bundle) const {
	actors::buffs::Buff::storeInBundle(bundle);
	bundle.putInt(CHARGES, charges);
	bundle.putFloat(PARTIALCHARGE, partialCharge);
}

// Java (:516-521).
void MeleeWeapon::Charger::restoreFromBundle(spd::Bundle& bundle) {
	actors::buffs::Buff::restoreFromBundle(bundle);
	charges = bundle.getInt(CHARGES);
	partialCharge = bundle.getFloat(PARTIALCHARGE);
}

// Java (:523-526).
std::string MeleeWeapon::Charger::actionName() {
	return messages::Messages::get(MeleeWeapon::staticMessageClass(), "swap")
		.str();
}

// Java (:528-531).
int MeleeWeapon::Charger::actionIcon() {
	return ui::HeroIcon::WEAPON_SWAP;
}

// Java (:533-543).
spd::Ref<watabou::noosa::Visual> MeleeWeapon::Charger::primaryVisual() {
	spd::Ref<watabou::noosa::Visual> ico;
	if (Dungeon::hero == nullptr || Dungeon::hero->belongings.weapon_ == nullptr) {
		// Java: new HeroIcon(this); the Action overload is blocked in this
		// port, and HeroIcon(Action) is exactly HeroIcon(action.actionIcon()).
		ico = spd::makeRef<ui::HeroIcon>(actionIcon());
	} else {
		ico = spd::makeRef<sprites::ItemSprite>(
			Dungeon::hero->belongings.weapon_.get());
	}
	ico->width += 4;  // shift slightly to the left to separate from smaller icon
	return ico;
}

// Java (:545-556).
spd::Ref<watabou::noosa::Visual> MeleeWeapon::Charger::secondaryVisual() {
	spd::Ref<watabou::noosa::Visual> ico;
	if (Dungeon::hero == nullptr ||
	    Dungeon::hero->belongings.secondWep_ == nullptr) {
		ico = spd::makeRef<ui::HeroIcon>(actionIcon());
	} else {
		ico = spd::makeRef<sprites::ItemSprite>(
			Dungeon::hero->belongings.secondWep_.get());
	}
	ico->scale.set(scenes::PixelScene::align(0.51f));
	ico->brightness(0.6f);
	return ico;
}

// Java (:558-561).
int MeleeWeapon::Charger::indicatorColor() {
	return 0x5500BB;
}

// Java (:563-584).
void MeleeWeapon::Charger::doAction() {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MeleeWeapon$Charger::doAction: Dungeon.hero is null (Java "
			"NPE'd at Dungeon.hero.subClass, MeleeWeapon.java:565)");
	}

	if (Dungeon::hero->subClass != actors::hero::HeroSubClass::CHAMPION) {
		return;
	}

	if (Dungeon::hero->belongings.secondWep_ == nullptr &&
	    Dungeon::hero->belongings.backpack.items.size() >=
	        static_cast<size_t>(Dungeon::hero->belongings.backpack.capacity())) {
		utils::GLog::w(messages::Messages::get(
			MeleeWeapon::staticMessageClass(), "swap_full"));
		return;
	}

	const spd::Ref<items::KindOfWeapon> temp =
		Dungeon::hero->belongings.weapon_;
	Dungeon::hero->belongings.weapon_ =
		Dungeon::hero->belongings.secondWep_;
	Dungeon::hero->belongings.secondWep_ = temp;

	if (Dungeon::hero->sprite != nullptr) {
		Dungeon::hero->sprite->operate(Dungeon::hero->pos);
	}
	// Java: Sample.INSTANCE.play(Assets.Sounds.UNLOCK); -- audio only.

	ui::ActionIndicator::setAction(actionRef());
	Item::updateQuickslot();
	ui::AttackIndicator::updateState();
}

// Java's `this` in ActionIndicator.setAction/clearAction. The aliasing Ref
// shares this buff's control block and points at the Action subobject.
spd::Ref<ui::ActionIndicator::Action> MeleeWeapon::Charger::actionRef() {
	if (weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"MeleeWeapon$Charger::actionRef: this Charger has no shared "
			"owner; construct it with spd::makeRef or the class registry");
	}
	return spd::Ref<ui::ActionIndicator::Action>(
		shared_from_this(),
		static_cast<ui::ActionIndicator::Action*>(this));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* MeleeWeapon::javaClassName() const {
	return kName;
}

const messages::MessageClass* MeleeWeapon::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kEquipableClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem",
		&kItemClass};
	static const messages::MessageClass kKindOfWeaponClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.KindOfWeapon",
		&kEquipableClass};
	static const messages::MessageClass kWeaponClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon",
		&kKindOfWeaponClass};
	static const messages::MessageClass kMeleeWeaponClass{kName,
	                                                      &kWeaponClass};
	return &kMeleeWeaponClass;
}

const messages::MessageClass* MeleeWeapon::messageClass() const {
	return staticMessageClass();
}

bool MeleeWeapon::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Weapon::isInstanceOf(javaClassName);
}

const char* MeleeWeapon::Charger::javaClassName() const {
	return kChargerName;
}

bool MeleeWeapon::Charger::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kChargerName) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* MeleeWeapon::Charger::messageClass() const {
	static const messages::MessageClass kChain{
		kChargerName, actors::buffs::Buff::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for each name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MeleeWeapon",
	MeleeWeapon);

const bool kRegisteredCharger = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"MeleeWeapon$Charger",
	MeleeWeapon::Charger);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
