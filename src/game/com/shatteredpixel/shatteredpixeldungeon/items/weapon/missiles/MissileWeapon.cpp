// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.MissileWeapon (SPN v4.0.3), implementation. MissileWeapon.h owns
// the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"

#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Momentum.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/PinCushion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/RevealedArea.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/Bag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfSharpshooting.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/ParchmentScrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/ShardOfOblivion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/SpiritBow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Explosive.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Crystal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/EnchantmentProc.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/Bolas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/FishingSpear.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ForceCube.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/HeavyBoomerang.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/Javelin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/Kunai.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/Shuriken.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ThrowingClub.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ThrowingHammer.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ThrowingSpear.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/Tomahawk.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/Trident.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/InventoryPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/QuickSlotButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace missiles {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.MissileWeapon";
const char* const kPlaceHolderName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.MissileWeapon$PlaceHolder";
const char* const kHeroName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";
const char* const kDartName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts.Dart";
const char* const kMagicalHolsterName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.MagicalHolster";
const char* const kCrystalName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Crystal";
const char* const kExplosiveName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Explosive";
const char* const kMomentumName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Momentum";
const char* const kUpgradedSetTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"MissileWeapon$UpgradedSetTracker";
const char* const kProjectingName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Projecting";
const char* const kSpiritBowName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.SpiritBow";
const char* const kSpiritArrowName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.SpiritBow$"
	"SpiritArrow";
const char* const kMagicImmuneName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
const char* const kSeerShotCooldownName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"SeerShotCooldown";
const char* const kRevealedAreaName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.RevealedArea";
const char* const kCrystalRepairName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Crystal$CrystalRepair";
const char* const kThrownUseTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
	"ShardOfOblivion$ThrownUseTracker";
const char* const kPinCushionName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.PinCushion";
const char* const kVaultBossElementalName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultBossElemental";

// MagicalHolster.HOLSTER_DURABILITY_FACTOR (MagicalHolster.java:37). The bag
// class itself is not ported, so the constant is kept here with its source.
constexpr float kHolsterDurabilityFactor = 1.2f;

// Java (:746-750) save keys, private in Java.
const char* const SET_ID = "set_id";
const char* const SPAWNED = "spawned";
const char* const DURABILITY = "durability";
const char* const EXTRA_LEFT = "extra_left";

// Java (:761): private static boolean bundleRestoring = false. File-local:
// only this translation unit reads it.
bool gBundleRestoring = false;

// Java: owner instanceof Hero. Hero has no subclasses in the Java tree, so
// the exact-name compare is the same test (an instanceof stand-in).
bool isHero(const actors::Char* ch) {
	return ch != nullptr &&
	       std::strcmp(ch->javaClassName(), kHeroName) == 0;
}

// Class.getSimpleName(): the part after the last '.' or '$'.
const char* simpleName(const char* javaName) {
	const char* simple = javaName;
	for (const char* p = javaName; *p != '\0'; ++p) {
		if (*p == '.' || *p == '$') simple = p + 1;
	}
	return simple;
}

// Static-archive linkage anchors for the hand-ported missile weapons. The
// game references them only by their dotted registry names (Generator.cpp's
// item tables, saves), so without a real symbol reference the linker drops
// their translation units and SPD_REGISTER_CLASS never runs -- the
// ClassNotFoundException the registry lookup throws. The volatile read in the
// constructor below keeps these thunks (GrippingTrap.cpp's kLinkCripple
// pattern). The nested CircleBack/ShurikenInstantTracker registrations live
// in the same TUs as their outer classes, so they are covered too.
spd::Ref<Bolas> (*volatile const kLinkBolas)() = []() {
	return spd::makeRef<Bolas>();
};
spd::Ref<FishingSpear> (*volatile const kLinkFishingSpear)() = []() {
	return spd::makeRef<FishingSpear>();
};
spd::Ref<ForceCube> (*volatile const kLinkForceCube)() = []() {
	return spd::makeRef<ForceCube>();
};
spd::Ref<HeavyBoomerang> (*volatile const kLinkHeavyBoomerang)() = []() {
	return spd::makeRef<HeavyBoomerang>();
};
spd::Ref<Javelin> (*volatile const kLinkJavelin)() = []() {
	return spd::makeRef<Javelin>();
};
spd::Ref<Kunai> (*volatile const kLinkKunai)() = []() {
	return spd::makeRef<Kunai>();
};
spd::Ref<Shuriken> (*volatile const kLinkShuriken)() = []() {
	return spd::makeRef<Shuriken>();
};
spd::Ref<ThrowingClub> (*volatile const kLinkThrowingClub)() = []() {
	return spd::makeRef<ThrowingClub>();
};
spd::Ref<ThrowingHammer> (*volatile const kLinkThrowingHammer)() = []() {
	return spd::makeRef<ThrowingHammer>();
};
spd::Ref<ThrowingSpear> (*volatile const kLinkThrowingSpear)() = []() {
	return spd::makeRef<ThrowingSpear>();
};
spd::Ref<Tomahawk> (*volatile const kLinkTomahawk)() = []() {
	return spd::makeRef<Tomahawk>();
};
spd::Ref<Trident> (*volatile const kLinkTrident)() = []() {
	return spd::makeRef<Trident>();
};

}  // namespace

// ---------------------------------------------------------------------------
// Construction and stats (:65-145).
// ---------------------------------------------------------------------------

MissileWeapon::MissileWeapon() {
	// Java's instance initialiser (:67-75).
	stackable = true;
	quantity(defaultQuantity());
	bones = true;
	defaultAction_ = AC_THROW;
	usesTargeting = true;

	// Java's Weapon field initialisers (:128-129) call usesToID(), and Java
	// dispatches that to this class's override (10) while the superclass is
	// still constructing. C++ cannot dispatch to a derived override from a
	// base constructor, so Weapon's constructor stored 20/10; re-apply the
	// values Java ends up with.
	usesLeftToID = static_cast<float>(usesToID());
	availableUsesToID = static_cast<float>(usesToID()) / 2.0f;

	// Java (:78): new SecureRandom().nextLong(). The port's game RNG stands in
	// for SecureRandom (the only RNG layer this build has).
	setID = watabou::utils::Random::Long();

	// Linker anchors, not calls: see the kLink* thunks above. The volatile
	// loads are what keep each missile TU (and its registrations) in a static
	// archive link.
	(void)kLinkBolas;
	(void)kLinkFishingSpear;
	(void)kLinkForceCube;
	(void)kLinkHeavyBoomerang;
	(void)kLinkJavelin;
	(void)kLinkKunai;
	(void)kLinkShuriken;
	(void)kLinkThrowingClub;
	(void)kLinkThrowingHammer;
	(void)kLinkThrowingSpear;
	(void)kLinkTomahawk;
	(void)kLinkTrident;
}

// Java (:96-98).
int MissileWeapon::usesToID() const {
	return 10;  // half of a melee weapon
}

// Java (:100-107).
int MissileWeapon::min() {
	if (Dungeon::hero != nullptr) {
		return spd::Math::max(
			0, min(buffedLvl() +
			       rings::RingOfSharpshooting::levelDamageBonus(*Dungeon::hero)));
	}
	return spd::Math::max(0, min(buffedLvl()));
}

// Java (:109-113).
int MissileWeapon::min(int32_t lvl) {
	return 2 * tier +  // base
	       lvl;        // level scaling
}

// Java (:115-122).
int MissileWeapon::max() {
	if (Dungeon::hero != nullptr) {
		return spd::Math::max(
			0, max(buffedLvl() +
			       rings::RingOfSharpshooting::levelDamageBonus(*Dungeon::hero)));
	}
	return spd::Math::max(0, max(buffedLvl()));
}

// Java (:124-128).
int MissileWeapon::max(int32_t lvl) {
	return 5 * tier +        // base
	       tier * lvl;       // level scaling
}

// Java (:130-136).
int MissileWeapon::STRReq(int32_t lvl) {
	int req = STRReq(tier, lvl) - 1;  // 1 less str than normal for their tier
	if (masteryPotionBonus) {
		req -= 2;
	}
	return req;
}

// Java (:138-145).
int MissileWeapon::buffedLvl() {
	if (parent != nullptr) {
		return parent->buffedLvl();
	}
	return Item::buffedLvl();
}

// Java (:147-161).
Item& MissileWeapon::upgrade(bool enchant) {
	if (!gBundleRestoring) {
		durability = MAX_DURABILITY;
		extraThrownLeft = false;
		quantity(defaultQuantity());
		// Java assumes Dungeon.hero is non-null (it NPEs otherwise); the port
		// keeps the existing null guard.
		if (Dungeon::hero != nullptr) {
			actors::buffs::Buff::affect<UpgradedSetTracker>(
				Dungeon::hero, kUpgradedSetTrackerName)
				->levelThresholds.put(setID, trueLevel() + 1);
		}
	}
	// thrown weapons don't get curse weakened
	const bool wasCursed = cursed;
	Weapon::upgrade(enchant);
	if (wasCursed && hasCurseEnchant()) {
		cursed = wasCursed;
	}
	return *this;
}

// Java (:163-172). super.upgrade() is Weapon's, which calls back into the
// boolean overload -- exactly as Java's virtual dispatch does.
Item& MissileWeapon::upgrade() {
	if (!gBundleRestoring) {
		durability = MAX_DURABILITY;
		extraThrownLeft = false;
		quantity(defaultQuantity());
		if (Dungeon::hero != nullptr) {
			actors::buffs::Buff::affect<UpgradedSetTracker>(
				Dungeon::hero, kUpgradedSetTrackerName)
				->levelThresholds.put(setID, trueLevel() + 1);
		}
	}
	return Weapon::upgrade();
}

// Java (:174-179).
spd::ArrayList<spd::String> MissileWeapon::actions(
	actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Weapon::actions(hero);
	actions.remove(spd::String(EquipableItem::AC_EQUIP));
	return actions;
}

// Java (:181-185).
bool MissileWeapon::collect(bags::Bag* container) {
	if (container != nullptr && container->isInstanceOf(kMagicalHolsterName)) {
		holster = true;
	}
	return Weapon::collect(container);
}

// Java (:187-189).
bool MissileWeapon::isSimilar(const Item& item) const {
	if (trueLevel() != item.trueLevel()) {
		return false;
	}
	if (std::strcmp(javaClassName(), item.javaClassName()) != 0) {
		return false;
	}
	// Exact class equality above proves the cast is safe (Java's blind
	// (MissileWeapon) cast).
	const MissileWeapon& other = static_cast<const MissileWeapon&>(item);
	return setID == other.setID;
}

// Java (:191-212). The Projecting bonus is real up to the ProcChanceMultiplier
// seam; SpiritBow is unported.
int32_t MissileWeapon::throwPos(actors::hero::Hero* user, int32_t dst) {
	if (user == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MissileWeapon::throwPos: user is null (Java NPE'd at user.pos, "
			"MissileWeapon.java:207)");
	}

	int projecting = 0;
	if (hasEnchant(kProjectingName, user)) {
		projecting += 4;
	}
	// The random draw happens in Java even with 0 talent points, so keep it.
	// Java: !(this instanceof SpiritBow.SpiritArrow) && Random.Int(3) <
	//       user.pointsInTalent(Talent.SHARED_ENCHANTMENT)
	if (!isInstanceOf(kSpiritArrowName) &&
	    watabou::utils::Random::Int(3) <
	        user->pointsInTalent(actors::hero::Talent::SHARED_ENCHANTMENT)) {
		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"MissileWeapon::throwPos: Dungeon.hero is null (Java NPE'd at "
				"Dungeon.hero.belongings, MissileWeapon.java:199)");
		}
		const spd::Ref<Item> bow =
			Dungeon::hero->belongings.getItem(kSpiritBowName);
		if (bow != nullptr &&
		    static_cast<SpiritBow&>(*bow).hasEnchant(kProjectingName, user)) {
			projecting += 4;
		}
	}

	if (projecting > 0 && Dungeon::level != nullptr &&
	    (Dungeon::level->passable[dst] || Dungeon::level->avoid[dst] ||
	     actors::Actor::findChar(dst) != nullptr) &&
	    Dungeon::level->distance(user->pos, dst) <=
	        spd::Math::round(
	            static_cast<float>(projecting) *
	            Enchantment::genericProcChanceMultiplier(*user))) {
		return dst;
	}
	return Item::throwPos(user, dst);
}

// Java (:214-221).
float MissileWeapon::accuracyFactor(actors::Char* owner,
                                    actors::Char* target) {
	float accFactor = Weapon::accuracyFactor(owner, target);
	accFactor *= adjacentAccFactor(owner, target);
	return accFactor;
}

// Java (:223-233).
float MissileWeapon::adjacentAccFactor(actors::Char* owner,
                                       actors::Char* target) {
	if (owner == nullptr || target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MissileWeapon::adjacentAccFactor: owner/target is null (Java "
			"NPE'd at owner.pos, MissileWeapon.java:224)");
	}
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MissileWeapon::adjacentAccFactor: Dungeon.level is null (Java "
			"NPE'd at Dungeon.level.adjacent, MissileWeapon.java:224)");
	}
	if (Dungeon::level->adjacent(owner->pos, target->pos)) {
		if (isHero(owner)) {
			return 0.5f +
			       0.25f * static_cast<float>(
			                   static_cast<actors::hero::Hero*>(owner)
			                       ->pointsInTalent(actors::hero::Talent::POINT_BLANK));
		}
		return 0.5f;
	}
	return 1.5f;
}

namespace {

// Java's anonymous WndOptions subclass in doThrow() (:240-260): the "this is
// your last upgraded missile, throw it anyway?" confirmation. `hero` and the
// missile are the Java parameters the anonymous class captured (the missile as
// a Ref, the port of Java's outer reference); the qualified
// `missile_->Item::doThrow` is Java's `MissileWeapon.super.doThrow` (the
// nearest super implementation is Item's).
class BreakUpgradedOptions : public windows::WndOptions {
public:
	BreakUpgradedOptions(spd::Ref<watabou::noosa::Image> icon,
	                     const std::string& title,
	                     const std::string& message,
	                     const std::vector<std::string>& options,
	                     spd::Ref<Item> missile,
	                     actors::hero::Hero* hero)
	    : WndOptions(std::move(icon), title, message, options),
	      missile_(std::move(missile)), hero_(hero) {}

protected:
	void onSelect(int index) override {
		if (index == 0) {
			missile_->Item::doThrow(hero_);
		} else {
			ui::QuickSlotButton::cancel();
			ui::InventoryPane::cancelTargeting();
		}
	}

	void onBackPressed() override {
		WndOptions::onBackPressed();
		ui::QuickSlotButton::cancel();
		ui::InventoryPane::cancelTargeting();
	}

private:
	spd::Ref<Item> missile_;
	actors::hero::Hero* hero_;
};

}  // namespace

// Java (:235-265).
void MissileWeapon::doThrow(actors::hero::Hero* hero) {
	parent = nullptr;  // reset parent before throwing, just in case
	if (((levelKnown && level() > 0) || hasGoodEnchant() || masteryPotionBonus ||
	     enchantHardened) &&
	    !extraThrownLeft && quantity() == 1 &&
	    durabilityLeft() <= durabilityPerUse()) {
		scenes::GameScene::show(spd::makeRef<BreakUpgradedOptions>(
			spd::makeRef<sprites::ItemSprite>(this),
			messages::Messages::titleCase(title()).str(),
			messages::Messages::get(staticMessageClass(),
			                        "break_upgraded_warn_desc")
			    .str(),
			std::vector<std::string>{
				messages::Messages::get(staticMessageClass(),
				                        "break_upgraded_warn_yes")
				    .str(),
				messages::Messages::get(staticMessageClass(),
				                        "break_upgraded_warn_no")
				    .str()},
			selfRef(), hero));
	} else {
		Item::doThrow(hero);
	}
}

// Java (:267-295).
void MissileWeapon::onThrow(int32_t cell) {
	actors::Char* const enemy = actors::Actor::findChar(cell);
	if (enemy == nullptr || enemy == curUser) {
		parent = nullptr;

		// metamorphed seer shot logic
		if (curUser == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"MissileWeapon::onThrow: curUser is null (Java NPE'd at "
				"curUser.hasTalent, MissileWeapon.java:274)");
		}
		if (curUser->hasTalent(actors::hero::Talent::SEER_SHOT) &&
		    curUser->heroClass != actors::hero::HeroClass::HUNTRESS &&
		    curUser->buff(kSeerShotCooldownName) == nullptr) {
			if (actors::Actor::findChar(cell) == nullptr) {
				const spd::Ref<actors::Char> userRef =
					enchantments::refOf(*curUser);
				const spd::Ref<actors::buffs::RevealedArea> a =
					actors::buffs::Buff::affect<actors::buffs::RevealedArea>(
						userRef, kRevealedAreaName,
						5.0f * static_cast<float>(curUser->pointsInTalent(
						           actors::hero::Talent::SEER_SHOT)));
				a->depth = Dungeon::depth;
				a->pos = cell;
				actors::buffs::Buff::affect<actors::hero::talent::SeerShotCooldown>(
					userRef, kSeerShotCooldownName, 20.0f);
			}
		}

		if (!spawnedForEffect) Item::onThrow(cell);
	} else {
		if (!curUser->shoot(enemy, this)) {
			rangedMiss(cell);
		} else {
			rangedHit(enemy, cell);
		}
	}
}

// Java (:297-346).
int MissileWeapon::proc(actors::Char* attacker, actors::Char* defender,
                        int damage) {
	if (attacker == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MissileWeapon::proc: attacker is null (Java NPE'd at "
			"attacker == Dungeon.hero, MissileWeapon.java:299)");
	}
	if (Dungeon::hero != nullptr && attacker == Dungeon::hero.get() &&
	    watabou::utils::Random::Int(3) <
	        Dungeon::hero->pointsInTalent(
	            actors::hero::Talent::SHARED_ENCHANTMENT)) {
		const spd::Ref<Item> bowItem =
			Dungeon::hero->belongings.getItem(kSpiritBowName);
		if (bowItem != nullptr) {
			SpiritBow& bow = static_cast<SpiritBow&>(*bowItem);
			if (bow.enchantment != nullptr &&
			    Dungeon::hero->buff(kMagicImmuneName) == nullptr) {
				if (bow.enchantment->isInstanceOf(kCrystalName)) {
					// crystal specifically needs to proc on the bow, but it's
					// just based on dmg so it doesn't really matter
					damage = bow.enchantment->proc(bow, *attacker, *defender,
					                               damage);
				} else {
					damage = bow.enchantment->proc(*this, *attacker,
					                               *defender, damage);
				}
			}
		}
	}

	if ((cursed || hasCurseEnchant()) && !cursedKnown) {
		utils::GLog::n(messages::Messages::get(messageClass(),
		                                      "curse_discover"));
	}
	cursedKnown = true;
	if (parent != nullptr) parent->cursedKnown = true;

	// instant ID with the right talent
	if (Dungeon::hero != nullptr && attacker == Dungeon::hero.get() &&
	    Dungeon::hero->pointsInTalent(
	        actors::hero::Talent::SURVIVALISTS_INTUITION) == 2) {
		usesLeftToID = spd::Math::min(usesLeftToID, 0.0f);
		availableUsesToID = spd::Math::max(usesLeftToID, 0.0f);
	}

	const int result = Weapon::proc(attacker, defender, damage);

	// handle ID progress over parent/child
	if (parent != nullptr && parent->usesLeftToID > usesLeftToID) {
		const float diff = parent->usesLeftToID - usesLeftToID;
		parent->usesLeftToID -= diff;
		parent->availableUsesToID -= diff;
		if (usesLeftToID <= 0) {
			if (trinkets::ShardOfOblivion::passiveIDDisabled()) {
				parent->setIDReady();
			} else {
				static_cast<Item&>(*parent).identify();
			}
		}
	} else if (parent != nullptr && isIdentified() && !parent->isIdentified()) {
		static_cast<Item&>(*parent).identify();
	}

	if (Dungeon::hero != nullptr && attacker == Dungeon::hero.get() &&
	    !isIdentified() && trinkets::ShardOfOblivion::passiveIDDisabled()) {
		actors::buffs::Buff::prolong<
			trinkets::ShardOfOblivion::ThrownUseTracker>(
			Dungeon::hero, kThrownUseTrackerName, 50.0f);
	}

	return result;
}

// Java (:348-355).
spd::Ref<Item> MissileWeapon::virtualItem() {
	spd::Ref<Item> item = Item::virtualItem();
	if (item == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MissileWeapon::virtualItem: the registry could not build %s "
			"(Java NPE'd on the cast)",
			javaClassName());
	}
	static_cast<MissileWeapon*>(item.get())->setID = setID;
	return item;
}

// Java (:357-359).
int32_t MissileWeapon::defaultQuantity() {
	return 3;
}

// Java (:364-395): the same roll Weapon::random() makes, over this class's
// own enchant/curse tail.
Item& MissileWeapon::random() {
	// +0: 75% (3/4), +1: 20% (4/20), +2: 5% (1/20)
	int n = 0;
	if (watabou::utils::Random::Int(4) == 0) {
		n++;
		if (watabou::utils::Random::Int(5) == 0) {
			n++;
		}
	}
	level(n);

	// A separate RNG so parchment-scrap variance does not affect levelgen.
	watabou::utils::Random::pushGenerator(watabou::utils::Random::Long());

	// 30% chance to be cursed, 10% chance to be enchanted.
	const float effectRoll = watabou::utils::Random::Float();
	if (effectRoll < 0.3f * trinkets::ParchmentScrap::curseChanceMultiplier()) {
		enchant(Enchantment::randomCurse());
		cursed = true;
	} else if (effectRoll >=
	           1.0f - (0.1f *
	                   trinkets::ParchmentScrap::enchantChanceMultiplier())) {
		enchant();
	}

	watabou::utils::Random::popGenerator();

	return *this;
}

// Java (:397-400): show quantity even when it is 1.
spd::String MissileWeapon::status() {
	// Integer::toString is declared in compat/java_math.h but defined nowhere
	// in this tree (FlavourBuff.cpp documents the same gap); std::to_string
	// has the same decimal output for every in-range int.
	return spd::String(std::to_string(quantity()));
}

// Java (:402-409).
float MissileWeapon::castDelay(actors::Char* user, int32_t cell) {
	if (actors::Actor::findChar(cell) != nullptr &&
	    actors::Actor::findChar(cell) != user) {
		return delayFactor(user);
	}
	return Item::castDelay(user, cell);
}

// Java (:411-431).
void MissileWeapon::rangedHit(actors::Char* enemy, int32_t cell) {
	decrementDurability();
	if (durability > 0 && !spawnedForEffect) {
		// ALL projectiles stick to the vault boss elemental, as it has custom
		// logic for it
		// Java's instanceof VaultBossElemental: the -fno-rtti exact-name test
		// (the class has no subclasses in the Java tree).
		const bool doesStick =
			sticky ||
			(enemy != nullptr &&
			 std::strcmp(enemy->javaClassName(), kVaultBossElementalName) == 0);
		// attempt to stick the missile weapon to the enemy, just drop it if we
		// can't.
		if (doesStick && enemy != nullptr && enemy->isActive() &&
		    enemy->alignment != actors::Char::Alignment::ALLY) {
			const spd::Ref<actors::Char> enemyRef =
				enchantments::refOf(*enemy);
			const spd::Ref<actors::buffs::PinCushion> p =
				actors::buffs::Buff::affect<actors::buffs::PinCushion>(
					enemyRef, kPinCushionName);
			if (p->target == enemy) {
				p->stick(std::static_pointer_cast<MissileWeapon>(selfRef()));
				return;
			}
		}
		if (Dungeon::level == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"MissileWeapon::rangedHit: Dungeon.level is null (Java NPE'd "
				"at Dungeon.level.drop, MissileWeapon.java:424)");
		}
		const spd::Ref<Heap> heap = Dungeon::level->drop(selfRef(), cell);
		if (heap->sprite != nullptr) {
			heap->sprite->drop();
		}
	}
}

// Java (:428-431).
void MissileWeapon::rangedMiss(int32_t cell) {
	parent = nullptr;
	if (!spawnedForEffect) {
		Item::onThrow(cell);
	}
}

// Java (:433-435).
float MissileWeapon::durabilityLeft() {
	return durability;
}

// Java (:437-440).
void MissileWeapon::repair(float amount) {
	durability += amount;
	durability = spd::Math::min(durability, MAX_DURABILITY);
}

// Java (:442-445): cannot break from doing this.
void MissileWeapon::damage(float amount) {
	durability -= amount;
	durability = spd::Math::max(durability, 1.0f);
}

// Java (:447-449): final in Java.
float MissileWeapon::durabilityPerUse() {
	return durabilityPerUse(level());
}

// Java (:454-487).
float MissileWeapon::durabilityPerUse(int32_t level) {
	// Java: baseUses * (float)(Math.pow(1.5f, level)) -- Math.pow is double.
	float usages = baseUses *
	               static_cast<float>(spd::Math::pow(
	                   1.5, static_cast<double>(level)));

	// +50%/75% durability
	if (Dungeon::hero != nullptr &&
	    Dungeon::hero->hasTalent(actors::hero::Talent::DURABLE_PROJECTILES)) {
		usages *= 1.25f +
		          0.25f * static_cast<float>(Dungeon::hero->pointsInTalent(
		                      actors::hero::Talent::DURABLE_PROJECTILES));
	}
	if (holster) {
		usages *= kHolsterDurabilityFactor;
	}

	// +50% durability on speed aug, -33% durability on damage aug
	usages /= augment.delayFactor(1.0f);

	if (Dungeon::hero != nullptr) {
		usages *= rings::RingOfSharpshooting::durabilityMultiplier(
			*Dungeon::hero);
	}

	if (enchantment != nullptr &&
	    enchantment->isInstanceOf(kCrystalName)) {
		// cannot exceed 30 uses with crystal enchant
		usages = spd::Math::min(usages / 2.0f, 30.0f);
	}

	// at 100 uses, items just last forever.
	if (usages >= 100.0f) {
		return 0.0f;
	}

	if (useRoundingInDurabilityCalc) {
		usages = static_cast<float>(spd::Math::round(usages));
		// add a tiny amount to account for rounding error (e.g. 1/3)
		return (MAX_DURABILITY / usages) + 0.001f;
	}
	// rounding can be disabled for classes that override durabilityPerUse
	return MAX_DURABILITY / usages;
}

// Java (:489-504). Weapon::enchant is not virtual in the C++ base, so this
// hides it (the using-declaration in the header keeps enchant()).
Weapon& MissileWeapon::enchant(spd::Ref<Enchantment> ench) {
	if (ench != nullptr && ench->isInstanceOf(kCrystalName)) {
		static_cast<enchantments::Crystal&>(*ench).setThrownWep();
		// start repairing if the thrown weapon was already damaged
		if (durability < MAX_DURABILITY) {
			if (Dungeon::hero == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"MissileWeapon::enchant: Dungeon.hero is null (Java NPE'd "
					"at Buff.affect, MissileWeapon.java:495)");
			}
			actors::buffs::Buff::affect<enchantments::Crystal::CrystalRepair>(
				Dungeon::hero, kCrystalRepairName);
		}
	}
	// Java assumes Dungeon.hero is non-null (it NPEs otherwise); the port
	// keeps the existing null guard. Java's ench.getClass() is the registry
	// entry of the same dotted name.
	if (Dungeon::hero != nullptr) {
		spd::Ref<UpgradedSetTracker> tracker =
			actors::buffs::Buff::affect<UpgradedSetTracker>(
				Dungeon::hero, kUpgradedSetTrackerName);
		if (ench == nullptr) {
			tracker->appliedEnchants.remove(setID);
		} else {
			tracker->appliedEnchants.put(
				setID, spd::findClass(ench->javaClassName()));
		}
	}
	return Weapon::enchant(ench);
}

// Java (:506-532). The durability arithmetic is real; the GLog messages are
// skipped because GLog is not ported (the Waterskin precedent).
void MissileWeapon::decrementDurability() {
	// if this weapon was thrown from a source stack, degrade that stack,
	// unless a weapon is about to break, then break the one being thrown.
	if (parent != nullptr) {
		if (parent->durability <= parent->durabilityPerUse()) {
			durability = 0;
			parent->durability = MAX_DURABILITY;
			parent->extraThrownLeft = false;
			if (parent->durabilityPerUse() < 100.0f) {
				utils::GLog::n(
					messages::Messages::get(messageClass(), "has_broken"));
			}
		} else {
			parent->durability -= parent->durabilityPerUse();
			if (parent->durability > 0 &&
			    parent->durability <= parent->durabilityPerUse()) {
				utils::GLog::w(messages::Messages::get(messageClass(),
				                                      "about_to_break"));
			}
		}
		parent = nullptr;
	} else {
		durability -= durabilityPerUse();
		if (durability > 0 && durability <= durabilityPerUse()) {
			utils::GLog::w(
				messages::Messages::get(messageClass(), "about_to_break"));
		} else if (durabilityPerUse() < 100.0f && durability <= 0) {
			utils::GLog::n(
				messages::Messages::get(messageClass(), "has_broken"));
		}
	}
}

// Java (:534-549).
int MissileWeapon::damageRoll(actors::Char* owner) {
	int damage = augment.damageFactor(KindOfWeapon::damageRoll(owner));

	if (isHero(owner)) {
		actors::hero::Hero* hero = static_cast<actors::hero::Hero*>(owner);
		const int exStr = hero->STR() - STRReq();
		if (exStr > 0) {
			damage += actors::hero::Hero::heroDamageIntRange(0, exStr);
		}
		const spd::Ref<actors::buffs::Buff> momentum =
			owner->buff(kMomentumName);
		if (momentum != nullptr &&
		    static_cast<actors::buffs::Momentum&>(*momentum).freerunning()) {
			damage = spd::Math::round(
				static_cast<float>(damage) *
				(1.0f + 0.15f * static_cast<float>(hero->pointsInTalent(
					                actors::hero::Talent::PROJECTILE_MOMENTUM))));
		}
	}

	return damage;
}

// Java (:551-555).
void MissileWeapon::reset() {
	Item::reset();
	durability = MAX_DURABILITY;
}

// Java (:557-609).
Item& MissileWeapon::merge(Item& other) {
	Weapon::merge(other);
	if (isSimilar(other)) {
		MissileWeapon& mw = static_cast<MissileWeapon&>(other);
		extraThrownLeft = false;

		durability += mw.durability;
		durability -= MAX_DURABILITY;
		while (durability <= 0) {
			quantity(quantity() - 1);
			durability += MAX_DURABILITY;
		}

		// hashcode check is for pre-3.2 saves, 0 check is for darts
		if (quantity() > defaultQuantity() && setID != 0 &&
		    setID != spd::String(simpleName(javaClassName())).hashCode()) {
			quantity(defaultQuantity());
			durability = MAX_DURABILITY;
		}

		levelKnown = levelKnown || other.levelKnown;
		cursedKnown = cursedKnown || other.cursedKnown;
		if (static_cast<Weapon&>(other).readyToIdentify()) {
			setIDReady();
		}

		masteryPotionBonus = masteryPotionBonus || mw.masteryPotionBonus;
		enchantHardened = enchantHardened || mw.enchantHardened;

		// if other has a curse/enchant status that's a higher priority, copy
		// it: curse infused > enchanted > nothing > cursed.
		if (!curseInfusionBonus && mw.curseInfusionBonus &&
		    mw.hasCurseEnchant()) {
			enchantment = mw.enchantment;
			curseInfusionBonus = true;
			cursed = cursed || other.cursed;
		} else if (!curseInfusionBonus && !hasGoodEnchant() &&
		           mw.hasGoodEnchant()) {
			enchantment = mw.enchantment;
			cursed = other.cursed;
		} else if (!curseInfusionBonus && hasCurseEnchant() &&
		           !mw.hasCurseEnchant()) {
			enchantment = mw.enchantment;
			cursed = other.cursed;
		}

		// special case for explosive, as it tracks a variable
		if (mw.enchantment != nullptr &&
		    mw.enchantment->isInstanceOf(kExplosiveName) &&
		    enchantment != nullptr &&
		    enchantment->isInstanceOf(kExplosiveName)) {
			static_cast<curses::Explosive&>(*enchantment).merge(
				static_cast<curses::Explosive&>(*mw.enchantment));
		}
	}
	return *this;
}

// Java (:611-632).
spd::Ref<Item> MissileWeapon::split(int32_t amount) {
	gBundleRestoring = true;
	spd::Ref<Item> split = Item::split(amount);
	gBundleRestoring = false;

	// unless the thrown weapon will break, split off a max durability item
	// and have it reduce the durability of the main stack.
	if (split != nullptr) {
		MissileWeapon* const m = static_cast<MissileWeapon*>(split.get());
		m->durability = MAX_DURABILITY;
		m->parent = std::static_pointer_cast<MissileWeapon>(selfRef());
		extraThrownLeft = m->extraThrownLeft = true;

		// explosive durability is tracked only in the parent
		if (m->enchantment != nullptr &&
		    m->enchantment->isInstanceOf(kExplosiveName)) {
			static_cast<curses::Explosive&>(*m->enchantment).clear();
		}
	}
	return split;
}

// Java (:634-648). The dust branch is real; the accepted path ends in Item's
// own doPickUp stub. Java has no null-hero check (it would NPE in
// pickupValid); the port keeps the existing lenient guard.
bool MissileWeapon::doPickUp(actors::hero::Hero* hero, int32_t pos) {
	parent = nullptr;
	if (hero == nullptr) {
		extraThrownLeft = false;
		return Item::doPickUp(hero, pos);
	}
	if (!UpgradedSetTracker::pickupValid(*hero, *this)) {
		// Java: Sample.INSTANCE.play(Assets.Sounds.ITEM);
		watabou::noosa::Sample::instance().play(Assets::Sounds::ITEM);
		hero->spendAndNext(pickupDelay());
		utils::GLog::w(messages::Messages::get(messageClass(), "dust"));
		quantity(0);
		return true;
	}
	extraThrownLeft = false;
	UpgradedSetTracker::filterEnchantOnPickup(*hero, *this);
	return Item::doPickUp(hero, pos);
}

// Java (:650-653).
bool MissileWeapon::isIdentified() {
	return levelKnown && cursedKnown;
}

// Java (:655-722).
spd::String MissileWeapon::info() {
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

	if (enchantment != nullptr && (cursedKnown || !enchantment->curse())) {
		info = info + "\n\n" +
		       messages::Messages::capitalize(
		           messages::Messages::get(Weapon::staticMessageClass(),
		                                   "enchanted", enchantment->name()));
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

	if (cursedKnown && cursed) {
		info = info + "\n\n" +
		       messages::Messages::get(Weapon::staticMessageClass(), "cursed");
	} else if (!isIdentified() && cursedKnown) {
		info = info + "\n\n" +
		       messages::Messages::get(Weapon::staticMessageClass(),
		                               "not_cursed");
	}

	info = info + "\n\n";
	const spd::String stats = statsInfo();
	if (!stats.equals("")) {
		info = info + stats + " ";
	}
	info = info + messages::Messages::get(staticMessageClass(), "distance");

	if (augment == Augment::SPEED) {
		info = info + " " +
		       messages::Messages::get(Weapon::staticMessageClass(), "faster");
	} else if (augment == Augment::DAMAGE) {
		info = info + " " +
		       messages::Messages::get(Weapon::staticMessageClass(), "stronger");
	}

	if (levelKnown) {
		if (durabilityPerUse() > 0) {
			info = info + "\n\n" +
			       messages::Messages::get(
			           messageClass(), "uses_left",
			           spd::Math::toInt(
			               spd::Math::ceil(durability / durabilityPerUse())),
			           spd::Math::toInt(spd::Math::ceil(
			               MAX_DURABILITY / durabilityPerUse())));
		} else {
			info = info + "\n\n" +
			       messages::Messages::get(messageClass(), "unlimited_uses");
		}
	} else {
		if (durabilityPerUse(0) > 0) {
			info = info + "\n\n" +
			       messages::Messages::get(
			           messageClass(), "unknown_uses",
			           spd::Math::toInt(spd::Math::ceil(
			               MAX_DURABILITY / durabilityPerUse(0))));
		} else {
			info = info + "\n\n" +
			       messages::Messages::get(messageClass(), "unlimited_uses");
		}
	}

	return info;
}

// Java (:724-726).
spd::String MissileWeapon::statsInfo() {
	return messages::Messages::get(messageClass(), "stats_desc");
}

// Java (:728-744).
int MissileWeapon::value() {
	int price = 5 * tier * quantity();
	if (hasGoodEnchant()) {
		price = static_cast<int>(static_cast<float>(price) * 1.5f);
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
// Save format (:746-790).
// ---------------------------------------------------------------------------

// Java (:752-759).
void MissileWeapon::storeInBundle(spd::Bundle& bundle) const {
	Weapon::storeInBundle(bundle);
	bundle.putLong(SET_ID, setID);
	bundle.putBool(SPAWNED, spawnedForEffect);
	bundle.putFloat(DURABILITY, durability);
	bundle.putBool(EXTRA_LEFT, extraThrownLeft);
}

// Java (:763-790). bundleRestoring makes Item's restore-time upgrade() skip
// the durability/quantity reset, exactly like Java.
void MissileWeapon::restoreFromBundle(spd::Bundle& bundle) {
	gBundleRestoring = true;
	Weapon::restoreFromBundle(bundle);
	gBundleRestoring = false;

	if (bundle.contains(SET_ID)) {
		setID = bundle.getLong(SET_ID);
		// pre v3.2.0 logic
	} else {
		// if we have a higher than 0 level, assume that this was a solitary
		// thrown wep upgrade; turn it into a set of full quantity
		if (level() > 0) {
			// set ID will be a random long
			quantity(defaultQuantity());
			// otherwise treat all currently spawned thrown weapons of the
			// same class as if they are part of the same set. Darts already
			// do this though and need no conversion.
		} else if (!isInstanceOf(kDartName)) {
			levelKnown = cursedKnown = true;
			setID = spd::String(simpleName(javaClassName())).hashCode();
		}
	}

	spawnedForEffect = bundle.getBoolean(SPAWNED);
	durability = bundle.getFloat(DURABILITY);
	extraThrownLeft = bundle.getBoolean(EXTRA_LEFT);
}

// ---------------------------------------------------------------------------
// PlaceHolder (:792-813).
// ---------------------------------------------------------------------------

MissileWeapon::PlaceHolder::PlaceHolder() {
	image_ = sprites::ItemSpriteSheet::MISSILE_HOLDER;
}

bool MissileWeapon::PlaceHolder::isSimilar(const Item& item) const {
	// yes, even though it uses a dart outline
	return item.isInstanceOf(kName) && !item.isInstanceOf(kDartName);
}

// Java returns null; C++ has no null String, so the empty string (the
// Buff::heroMessage convention).
spd::String MissileWeapon::PlaceHolder::status() {
	return spd::String();
}

spd::String MissileWeapon::PlaceHolder::info() {
	return spd::String();
}

// ---------------------------------------------------------------------------
// UpgradedSetTracker (:816-903).
// ---------------------------------------------------------------------------

// Java's instance initializer (:818-820): survives an ankh revive.
MissileWeapon::UpgradedSetTracker::UpgradedSetTracker() {
	revivePersists = true;
}

// Java (:825-834).
bool MissileWeapon::UpgradedSetTracker::pickupValid(actors::hero::Hero& h,
                                                    MissileWeapon& w) {
	spd::Ref<actors::buffs::Buff> buff = h.buff(kUpgradedSetTrackerName);
	if (buff != nullptr) {
		UpgradedSetTracker* const tracker =
			static_cast<UpgradedSetTracker*>(buff.get());
		// Java: levelThresholds.get(...) after containsKey -- the port's
		// HashMap.get returns 0 for an absent key, so the containsKey test
		// above is the one that matters.
		if (tracker->levelThresholds.containsKey(w.setID)) {
			return w.trueLevel() >= tracker->levelThresholds.get(w.setID);
		}
		return true;
	}
	return true;
}

// Java (:838-846).
void MissileWeapon::UpgradedSetTracker::filterEnchantOnPickup(
	actors::hero::Hero& h, MissileWeapon& w) {
	spd::Ref<actors::buffs::Buff> buff = h.buff(kUpgradedSetTrackerName);
	if (buff != nullptr) {
		UpgradedSetTracker* const tracker =
			static_cast<UpgradedSetTracker*>(buff.get());
		// Java: Class<? extends Enchantment> enchantCLS =
		//   appliedEnchants.get(w.setID); -- null when absent.
		const spd::Class* const enchantCLS =
			tracker->appliedEnchants.get(w.setID);
		if (enchantCLS != nullptr && w.enchantment != nullptr &&
		    spd::findClass(w.enchantment->javaClassName()) != enchantCLS) {
			w.enchantment = nullptr;
			w.curseInfusionBonus = false;  // must be false as no enchantment
		}
	}
}

// Java (:854-878).
void MissileWeapon::UpgradedSetTracker::storeInBundle(
	spd::Bundle& bundle) const {
	actors::buffs::Buff::storeInBundle(bundle);

	std::vector<int64_t> ids;
	std::vector<int> levels;
	for (const auto& entry : levelThresholds) {
		ids.push_back(entry.key);
		levels.push_back(entry.value);
	}
	bundle.putLongArray(SET_IDS, ids.data(), ids.size());
	bundle.putIntArray(SET_LEVELS, levels);

	ids.clear();
	std::vector<const spd::Class*> enchants;
	for (const auto& entry : appliedEnchants) {
		if (entry.value == nullptr) {
			// Java's map cannot hold null here (ench.getClass()), and its
			// Class[] writer NPEs on one; refuse the same way instead of a
			// null dereference.
			spd::throwJavaException(
				"NullPointerException",
				"MissileWeapon$UpgradedSetTracker::storeInBundle: no registry "
				"entry for the enchantment class recorded for set %lld (Java "
				"NPE'd at Class.getName())",
				static_cast<long long>(entry.key));
		}
		ids.push_back(entry.key);
		enchants.push_back(entry.value);
	}
	bundle.putLongArray(SET_IDS_ENCHANTS, ids.data(), ids.size());
	bundle.putClassArray(SET_ENCHANTS, enchants.data(), enchants.size());
}

// Java (:880-902). Array lengths are parallel by construction; a short array
// is Java's ArrayIndexOutOfBoundsException, reported here.
void MissileWeapon::UpgradedSetTracker::restoreFromBundle(
	spd::Bundle& bundle) {
	actors::buffs::Buff::restoreFromBundle(bundle);

	std::vector<int64_t> ids = bundle.getLongArray(SET_IDS);
	const std::vector<int> levels = bundle.getIntArray(SET_LEVELS);
	if (levels.size() < ids.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"MissileWeapon$UpgradedSetTracker::restoreFromBundle: %d set ids "
			"but %d levels (Java read levels[i], MissileWeapon.java:887)",
			static_cast<int>(ids.size()), static_cast<int>(levels.size()));
	}
	levelThresholds.clear();
	for (size_t i = 0; i < ids.size(); ++i) {
		levelThresholds.put(ids[i], levels[i]);
	}

	// pre-v4.0.0 saves
	if (!bundle.contains(SET_IDS_ENCHANTS)) {
		appliedEnchants = spd::HashMap<int64_t, const spd::Class*>();
	} else {
		ids = bundle.getLongArray(SET_IDS_ENCHANTS);
		const std::vector<spd::Class*> enchants =
			bundle.getClassArray(SET_ENCHANTS);
		if (enchants.size() < ids.size()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"MissileWeapon$UpgradedSetTracker::restoreFromBundle: %d "
				"enchant ids but %d enchant classes (Java read enchants[i], "
				"MissileWeapon.java:898)",
				static_cast<int>(ids.size()),
				static_cast<int>(enchants.size()));
		}
		appliedEnchants.clear();
		for (size_t i = 0; i < ids.size(); ++i) {
			appliedEnchants.put(ids[i], enchants[i]);
		}
	}
}

const char* MissileWeapon::UpgradedSetTracker::javaClassName() const {
	return kUpgradedSetTrackerName;
}

bool MissileWeapon::UpgradedSetTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kUpgradedSetTrackerName) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass*
MissileWeapon::UpgradedSetTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kUpgradedSetTrackerName, actors::buffs::Buff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* MissileWeapon::javaClassName() const {
	return kName;
}

const char* MissileWeapon::PlaceHolder::javaClassName() const {
	return kPlaceHolderName;
}

const messages::MessageClass* MissileWeapon::staticMessageClass() {
	static const messages::MessageClass kMissileWeaponClass{
		kName, Weapon::staticMessageClass()};
	return &kMissileWeaponClass;
}

const messages::MessageClass* MissileWeapon::messageClass() const {
	return staticMessageClass();
}

bool MissileWeapon::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Weapon::isInstanceOf(javaClassName);
}

const messages::MessageClass* MissileWeapon::PlaceHolder::staticMessageClass() {
	static const messages::MessageClass kPlaceHolderClass{
		kPlaceHolderName, MissileWeapon::staticMessageClass()};
	return &kPlaceHolderClass;
}

const messages::MessageClass* MissileWeapon::PlaceHolder::messageClass() const {
	return staticMessageClass();
}

bool MissileWeapon::PlaceHolder::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kPlaceHolderName) == 0 ||
	       MissileWeapon::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py). MissileWeapon itself is
// abstract in Java and is deliberately not registered.
namespace {

const bool kRegisteredPlaceHolder = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"MissileWeapon$PlaceHolder",
	MissileWeapon::PlaceHolder);

const bool kRegisteredUpgradedSetTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"MissileWeapon$UpgradedSetTracker",
	MissileWeapon::UpgradedSetTracker);

}  // namespace

}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
