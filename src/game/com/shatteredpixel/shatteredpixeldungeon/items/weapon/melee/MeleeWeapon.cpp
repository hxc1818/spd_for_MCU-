// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.MeleeWeapon (SPN v4.0.3), implementation. MeleeWeapon.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/generated_melee_weapons.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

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

// Java: owner instanceof Hero. Hero has no subclasses in the Java tree, so
// the exact-name compare is the same test (an instanceof stand-in).
bool isHero(const actors::Char* ch) {
	return ch != nullptr &&
	       std::strcmp(ch->javaClassName(), kHeroName) == 0;
}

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

// Java (:68-73). The Duelist branch attaches Wand.Charger, which needs a Wand
// outer instance the port cannot synthesize (Java's reflection-based
// Buff.affect would need one too); it is skipped with a TODO, so activating a
// weapon for any other class is exactly Java's no-op.
void MeleeWeapon::activate(actors::Char* ch) {
	KindOfWeapon::activate(ch);
	actors::hero::Hero* const hero = ch != nullptr ? ch->asHero() : nullptr;
	if (hero != nullptr && hero->heroClass == actors::hero::HeroClass::DUELIST) {
		// TODO: Buff::affect(ch, Wand.Charger.class) once the port has a
		// representable Charger factory (Charger needs a Wand outer instance).
	}
}

// Java (:76-83).
spd::String MeleeWeapon::defaultAction() {
	if (Dungeon::hero != nullptr) {
		unportedMethod("MeleeWeapon::defaultAction", "HeroClass and Talent");
	}
	return KindOfWeapon::defaultAction();
}

// Java (:86-92). Any real hero aborts: isEquipped() needs Belongings.
spd::ArrayList<spd::String> MeleeWeapon::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Weapon::actions(hero);
	if (hero != nullptr && isEquipped(hero)) {
		// Java then reads hero.heroClass; unreachable without Hero.
		unportedMethod("MeleeWeapon::actions", "Hero and HeroClass");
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

// Java (:104-150).
void MeleeWeapon::execute(actors::hero::Hero* hero,
                          const spd::String& action) {
	Weapon::execute(hero, action);
	if (action.equals(AC_ABILITY)) {
		unportedMethod("MeleeWeapon::execute(ABILITY)",
		               "Hero, Talent, Buff, GLog, CellSelector and GameScene");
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
	(void)hero;
	(void)target;
	unportedMethod("MeleeWeapon::beforeAbilityUsed",
	               "Hero, Belongings, Charger, Talent, Barrier, CharSprite and "
	               "FloatingText");
}

// Java (:191-230).
void MeleeWeapon::afterAbilityUsed(actors::hero::Hero* hero) {
	(void)hero;
	unportedMethod("MeleeWeapon::afterAbilityUsed",
	               "Hero, Talent, Buff, Charger, ScrollOfRecharging and "
	               "MonkEnergy");
}

// Java (:232-237).
void MeleeWeapon::onAbilityKill(actors::hero::Hero* hero,
                                actors::Char* killed) {
	(void)hero;
	(void)killed;
	unportedMethod("MeleeWeapon::onAbilityKill", "Hero, Char and GreaterHaste");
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
	if (Dungeon::hero != nullptr) {
		unportedMethod("MeleeWeapon::buffedLvl", "Hero, Belongings and Talent");
	}
	return Item::buffedLvl();
}

// Java (:293-304).
int MeleeWeapon::damageRoll(actors::Char* owner) {
	const int damage =
		augment.damageFactor(KindOfWeapon::damageRoll(owner));
	if (isHero(owner)) {
		unportedMethod("MeleeWeapon::damageRoll(Hero)",
		               "Hero::STR and heroDamageIntRange");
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
			unportedMethod("MeleeWeapon::info(stats_known)", "Hero::STR");
		}
	} else {
		info = info + "\n\n" +
		       messages::Messages::get(staticMessageClass(), "stats_unknown",
		                               tier, min(0), max(0), STRReq(0));
		if (Dungeon::hero != nullptr) {
			unportedMethod("MeleeWeapon::info(stats_unknown)", "Hero::STR");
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

	if (Dungeon::hero != nullptr) {
		unportedMethod("MeleeWeapon::info(holy enchant)",
		               "Hero, Belongings, HolyWeapon and HeroSubClass");
	}
	if (enchantment != nullptr) {
		unportedMethod("MeleeWeapon::info(enchantment)", "Enchantment");
	}
	if (enchantHardened) {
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

	if (Dungeon::hero != nullptr) {
		unportedMethod("MeleeWeapon::info(duelist ability)", "Hero and MagesStaff");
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
	if (Dungeon::hero != nullptr) {
		unportedMethod("MeleeWeapon::status", "Hero and the Charger buff");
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

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MeleeWeapon",
	MeleeWeapon);

}  // namespace

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
