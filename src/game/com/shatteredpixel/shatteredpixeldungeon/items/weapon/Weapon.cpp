// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// Weapon (SPN v4.0.3), implementation. Weapon.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"

#include <algorithm>
#include <cstring>

#include "compat/Bundle.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/HolyWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfArcana.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfForce.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfFuror.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/ParchmentScrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/ShardOfOblivion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Annoying.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Dazzling.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Displacing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Explosive.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Friendly.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Polarized.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Pressurized.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Sacrificial.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Wayward.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Wondrous.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Blazing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Blocking.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Blooming.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Chilling.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Corrupting.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Crystal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Elastic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Eldritch.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Grim.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Kinetic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Lucky.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Projecting.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Shocking.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Unstable.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Vampiric.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Venomous.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Vorpal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/RunicBlade.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Berserk.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/duelist/ElementalStrike.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/BodyForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Smite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";
// Nested class: Java's binary name ('$') is canonical everywhere.
const char* const kEnchantmentName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon$Enchantment";
const char* const kHeroName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";
const char* const kWaywardBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Wayward$WaywardBuff";
const char* const kWaywardName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Wayward";
// Scimitar.SwordDance.class (Scimitar.java:73-89).
const char* const kSwordDanceName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"Scimitar$SwordDance";
const char* const kMagicImmuneName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
const char* const kBodyFormBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.BodyForm$BodyFormBuff";
const char* const kProjectingName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Projecting";
// Crystal.class, tested by upgrade(boolean)'s repair branch.
const char* const kCrystalName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Crystal";
const char* const kMissileWeaponName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.MissileWeapon";
const char* const kMeleeWeaponName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MeleeWeapon";
// The two non-hero classes proc() lets use the hero's BodyForm enchantment
// (Weapon.java:143). Both compare by exact runtime class name -- the
// FloatingText::weaponSource instanceof stand-in; neither has subclasses.
const char* const kMirrorImageName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.MirrorImage";
const char* const kShadowAllyName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.rogue."
	"ShadowClone$ShadowAlly";
// HolyWeapon.HolyWepBuff.class (HolyWeapon.java:75).
const char* const kHolyWepBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"HolyWeapon$HolyWepBuff";
// AscendedForm.AscendBuff.class (:342).
const char* const kAscendBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"AscendedForm$AscendBuff";
// The buff classes genericProcChanceMultiplier reads (Weapon.java:548-579).
const char* const kBerserkName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Berserk";
const char* const kRunicSlashTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"RunicBlade$RunicSlashTracker";
const char* const kSmiteTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"Smite$SmiteTracker";
const char* const kDirectedPowerTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist."
	"ElementalStrike$DirectedPowerTracker";
const char* const kSpiritBladesTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"SpiritBladesTracker";
const char* const kStrikingWaveTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"StrikingWaveTracker";

// Java (:218-224) save keys, private in Java.
const char* const USES_LEFT_TO_ID = "uses_left_to_id";
const char* const AVAILABLE_USES = "available_uses";
const char* const ENCHANTMENT = "enchantment";
const char* const ENCHANT_HARDENED = "enchant_hardened";
const char* const CURSE_INFUSION_BONUS = "curse_infusion_bonus";
const char* const MASTERY_POTION_BONUS = "mastery_potion_bonus";
const char* const AUGMENT = "augment";

// Augment declaration order (:97-100), for the save enum.
const char* const AUGMENT_NAMES[] = {"SPEED", "DAMAGE", "NONE"};

// Java (:518-540): Enchantment's content tables, in declaration order. A
// Class[] is the -fno-rtti dotted JVM name here (rare() is the one public
// reader; the port keeps the others file-local until something needs them).
const std::vector<const char*>& commonEnchantments() {
	static const std::vector<const char*> kCommon = {
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Blazing",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Chilling",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Kinetic",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Shocking",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Venomous"};
	return kCommon;
}

const std::vector<const char*>& uncommonEnchantments() {
	static const std::vector<const char*> kUncommon = {
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Blocking",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Blooming",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Eldritch",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Elastic",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Lucky",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Projecting",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Unstable",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Vorpal"};
	return kUncommon;
}

const std::vector<const char*>& rareEnchantments() {
	static const std::vector<const char*> kRare = {
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Corrupting",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Crystal",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Grim",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Vampiric"};
	return kRare;
}

const std::vector<const char*>& curseEnchantments() {
	static const std::vector<const char*> kCurses = {
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
		"Annoying",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
		"Displacing",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
		"Dazzling",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
		"Explosive",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
		"Friendly",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
		"Polarized",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
		"Pressurized",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
		"Sacrificial",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
		"Wayward",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
		"Wondrous"};
	return kCurses;
}

// Java (:531-535): typeChances = {50, 40, 10} -- 10% each common, 5% each
// uncommon, 2.5% each rare.
const std::vector<float>& enchantTypeChances() {
	static const std::vector<float> kChances = {50.0f, 40.0f, 10.0f};
	return kChances;
}

// Java: owner instanceof Hero. Hero has no subclasses in the Java tree, so
// the exact-name compare is the same test (an instanceof stand-in, documented).
bool isHero(const actors::Char* ch) {
	return ch != nullptr &&
	       std::strcmp(ch->javaClassName(), kHeroName) == 0;
}

}  // namespace

// ---------------------------------------------------------------------------
// Augment (:97-121).
// ---------------------------------------------------------------------------

// Java's `2/3f` is an integer literal divided by a float literal.
const Weapon::Augment Weapon::Augment::SPEED{"SPEED", 0.7f, 2 / 3.0f};
const Weapon::Augment Weapon::Augment::DAMAGE{"DAMAGE", 1.5f, 5 / 3.0f};
const Weapon::Augment Weapon::Augment::NONE{"NONE", 1.0f, 1.0f};

int Weapon::Augment::damageFactor(int dmg) const {
	return spd::Math::round(static_cast<float>(dmg) * damageFactor_);
}

float Weapon::Augment::damageFactor(float dmg) const {
	return dmg * damageFactor_;
}

float Weapon::Augment::delayFactor(float dly) const {
	return dly * delayFactor_;
}

bool Weapon::Augment::operator==(const Augment& o) const {
	return this == &o || std::strcmp(name, o.name) == 0;
}

// ---------------------------------------------------------------------------
// Weapon core.
// ---------------------------------------------------------------------------

Weapon::Weapon() {
	usesLeftToID = static_cast<float>(usesToID());
	availableUsesToID = usesToID() / 2.0f;
}

// Java (:125-127).
int Weapon::usesToID() const {
	return 20;
}

// Java (:136-207). The whole body is ported: the MagicImmune gate, the
// BodyForm "trinity" enchantment, the HolyWeapon branch, the Smite bonus, the
// missile-weapon ID handoff and the ID-progress tail.
int Weapon::proc(actors::Char* attacker, actors::Char* defender,
                 int damage) {
	if (attacker == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Weapon::proc: attacker is null (Java NPE'd at attacker.buff, "
			"Weapon.java:139)");
	}
	if (defender == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Weapon::proc: defender is null (Java NPE'd at defender.isAlive, "
			"Weapon.java:156)");
	}

	if (attacker->buff(kMagicImmuneName) == nullptr) {
		// Java's local reference: the BodyFormBuff's effect field owns it, so
		// this stays a borrow.
		Enchantment* trinityEnchant = nullptr;
		// only when it's the hero or a char that uses the hero's weapon
		if (Dungeon::hero == nullptr) {
			// Java dereferences Dungeon.hero unconditionally here.
			spd::throwJavaException(
				"NullPointerException",
				"Weapon::proc: Dungeon.hero is null (Java NPE'd at "
				"Dungeon.hero.buff, Weapon.java:142)");
		}
		if (Dungeon::hero->buff(kBodyFormBuffName) != nullptr &&
		    isInstanceOf(kMeleeWeaponName) &&
		    (attacker == Dungeon::hero.get() ||
		     std::strcmp(attacker->javaClassName(), kMirrorImageName) == 0 ||
		     std::strcmp(attacker->javaClassName(), kShadowAllyName) == 0)) {
			trinityEnchant =
				std::static_pointer_cast<
					actors::hero::spells::BodyForm::BodyFormBuff>(
					Dungeon::hero->buff(kBodyFormBuffName))
					->enchant();
			// Java compares getClass() identity; the binary name is the
			// -fno-rtti class identity.
			if (enchantment != nullptr && trinityEnchant != nullptr &&
			    std::strcmp(trinityEnchant->javaClassName(),
			                enchantment->javaClassName()) == 0) {
				trinityEnchant = nullptr;
			}
		}

		actors::hero::Hero* const heroAttacker = attacker->asHero();
		if (heroAttacker != nullptr && isEquipped(heroAttacker) &&
		    attacker->buff(kHolyWepBuffName) != nullptr) {
			if (enchantment != nullptr &&
			    (heroAttacker->subClass ==
			         actors::hero::HeroSubClass::PALADIN ||
			     hasCurseEnchant())) {
				damage =
					enchantment->proc(*this, *attacker, *defender, damage);
			}
			if (defender->isAlive() && trinityEnchant != nullptr) {
				damage = trinityEnchant->proc(*this, *attacker, *defender,
				                              damage);
			}
			if (defender->isAlive()) {
				const int32_t dmg =
					heroAttacker->subClass ==
					        actors::hero::HeroSubClass::PALADIN
					    ? 6
					    : 2;
				// Java passes HolyWeapon.INSTANCE (a ClericSpell, neither a
				// Char nor a Buff): the DamageSource token carries its class
				// name, like the Hero::attackProc Smite branch.
				defender->damage(
					spd::Math::round(
						static_cast<float>(dmg) *
						Enchantment::genericProcChanceMultiplier(
							*attacker)),
					actors::Char::DamageSource(
						"com.shatteredpixel.shatteredpixeldungeon.actors."
						"hero.spells.HolyWeapon"));
			}
		} else {
			if (enchantment != nullptr) {
				damage =
					enchantment->proc(*this, *attacker, *defender, damage);
			}
			if (defender->isAlive() && trinityEnchant != nullptr) {
				damage = trinityEnchant->proc(*this, *attacker, *defender,
				                              damage);
			}
		}

		if (heroAttacker != nullptr && isEquipped(heroAttacker) &&
		    attacker->buff(kSmiteTrackerName) != nullptr &&
		    defender->isAlive()) {
			defender->damage(
				actors::hero::spells::Smite::bonusDmg(*heroAttacker,
				                                     *defender),
				actors::Char::DamageSource(
					"com.shatteredpixel.shatteredpixeldungeon.actors.hero."
					"spells.Smite"));
		}
	}

	// do not progress toward ID in the specific case of a missile weapon with
	// no parent using up its last shot, as in this case there's nothing left
	// to ID anyway
	if (isInstanceOf(kMissileWeaponName)) {
		missiles::MissileWeapon* const missile =
			static_cast<missiles::MissileWeapon*>(this);
		if (missile->durabilityLeft() <= missile->durabilityPerUse() &&
		    missile->parent == nullptr) {
			return damage;
		}
	}

	if (!levelKnown && attacker == Dungeon::hero.get()) {
		const float uses = spd::Math::min(
			availableUsesToID,
			actors::hero::talent::itemIDSpeedFactor(*Dungeon::hero, *this));
		availableUsesToID -= uses;
		usesLeftToID -= uses;
		if (usesLeftToID <= 0) {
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
				// Weapon::identify(bool) hides Item::identify(); Java's final
				// Item.identify() delegates to the virtual identify(true),
				// which also records an attached enchantment in the Catalog
				// and Statistics.
				Item::identify();
				utils::GLog::p(messages::Messages::get(staticMessageClass(),
				                                      "identify"));
				Badges::validateItemLevelAquired(*this);
			}
		}
	}

	return damage;
}

// Java (:209-216).
void Weapon::onHeroGainExp(float levelPercent, actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Weapon::onHeroGainExp: hero is null (Java NPE'd in "
			"Talent.itemIDSpeedFactor, Weapon.java:210)");
	}
	levelPercent *= actors::hero::talent::itemIDSpeedFactor(*hero, *this);
	if (!levelKnown && (isEquipped(hero) || isInstanceOf(kMissileWeaponName)) &&
	    availableUsesToID <= usesToID() / 2.0f) {
		// gains enough uses to ID over 0.5 levels
		availableUsesToID =
			spd::Math::min(static_cast<float>(usesToID()) / 2.0f,
			               availableUsesToID +
			                   levelPercent * static_cast<float>(usesToID()));
	}
}

// Java (:226-249).
void Weapon::storeInBundle(spd::Bundle& bundle) const {
	KindOfWeapon::storeInBundle(bundle);
	bundle.putFloat(USES_LEFT_TO_ID, usesLeftToID);
	bundle.putFloat(AVAILABLE_USES, availableUsesToID);
	bundle.putBundlable(ENCHANTMENT, enchantment.get());
	bundle.putBool(ENCHANT_HARDENED, enchantHardened);
	bundle.putBool(CURSE_INFUSION_BONUS, curseInfusionBonus);
	bundle.putBool(MASTERY_POTION_BONUS, masteryPotionBonus);
	bundle.putEnum(AUGMENT, augment.name);
}

// Java (:238-249). The enchantment downcast is Java's blind `(Enchantment)`
// cast: the registry built the object from the name the save stored.
void Weapon::restoreFromBundle(spd::Bundle& bundle) {
	KindOfWeapon::restoreFromBundle(bundle);
	usesLeftToID = bundle.getFloat(USES_LEFT_TO_ID);
	availableUsesToID = bundle.getFloat(AVAILABLE_USES);

	spd::Bundlable* const raw = bundle.get(ENCHANTMENT);
	if (raw != nullptr) {
		enchantment = spd::Ref<Enchantment>(static_cast<Enchantment*>(raw));
	}

	enchantHardened = bundle.getBoolean(ENCHANT_HARDENED);
	curseInfusionBonus = bundle.getBoolean(CURSE_INFUSION_BONUS);
	masteryPotionBonus = bundle.getBoolean(MASTERY_POTION_BONUS);

	switch (bundle.getEnum(AUGMENT, AUGMENT_NAMES, 3)) {
	case 0:
		augment = Augment::SPEED;
		break;
	case 1:
		augment = Augment::DAMAGE;
		break;
	default:
		augment = Augment::NONE;
		break;
	}
}

// Java (:251-256).
void Weapon::reset() {
	Item::reset();
	usesLeftToID = static_cast<float>(usesToID());
	availableUsesToID = usesToID() / 2.0f;
}

// Java (:258-269).
bool Weapon::collect(bags::Bag* container) {
	if (Item::collect(container)) {
		if (Dungeon::hero != nullptr && Dungeon::hero->isAlive() &&
		    isIdentified() && enchantment != nullptr) {
			// Java: Catalog.setSeen(enchantment.getClass()) and
			// Statistics.itemTypesDiscovered.add(enchantment.getClass()).
			// The Class object is the registry entry in this port
			// (-fno-rtti); a missing entry can only mean the registry was
			// cleared, so it is guarded and reported like
			// Weapon::identify's lookup.
			const spd::Class* const cls =
				spd::findClass(enchantment->javaClassName());
			if (cls == nullptr) {
				spd::javaLog(
					"Weapon::collect: no C++ class registered for %s",
					enchantment->javaClassName());
			} else {
				journal::Catalog::setSeen(cls);
				Statistics::itemTypesDiscovered.add(cls);
			}
		}
		return true;
	}
	return false;
}

// Java (:271-278).
Item& Weapon::identify(bool byHero) {
	if (enchantment != nullptr && byHero && Dungeon::hero != nullptr &&
	    Dungeon::hero->isAlive()) {
		// Java: Catalog.setSeen(enchantment.getClass()) and
		// Statistics.itemTypesDiscovered.add(enchantment.getClass()). The
		// Class object is the registry entry in this port (-fno-rtti); a
		// missing entry can only mean the registry was cleared, so it is
		// guarded and reported like Ring::setKnown's lookup.
		const spd::Class* const cls =
			spd::findClass(enchantment->javaClassName());
		if (cls == nullptr) {
			spd::javaLog(
				"Weapon::identify: no C++ class registered for %s",
				enchantment->javaClassName());
		} else {
			journal::Catalog::setSeen(cls);
			Statistics::itemTypesDiscovered.add(cls);
		}
	}
	return Item::identify(byHero);
}

// Java (:280-286).
void Weapon::setIDReady() {
	usesLeftToID = -1;
}

bool Weapon::readyToIdentify() {
	return !isIdentified() && usesLeftToID <= 0;
}

// Java (:288-304). Fully ported: the Hero encumbrance reads Hero::STR().
float Weapon::accuracyFactor(actors::Char* owner, actors::Char* target) {
	(void)target;
	if (owner == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Weapon::accuracyFactor: owner is null (Java NPE'd at owner.buff, "
			"Weapon.java:299)");
	}

	int encumbrance = 0;
	if (isHero(owner)) {
		encumbrance =
			STRReq() - static_cast<actors::hero::Hero*>(owner)->STR();
	}

	// Java shadows the field with a local `ACC`.
	float acc = ACC;
	if (owner->buff(kWaywardBuffName) != nullptr && enchantment != nullptr &&
	    enchantment->isInstanceOf(kWaywardName)) {
		acc /= 5.0f;
	}

	// Java divides in double ((float)(ACC / Math.pow(1.5, encumbrance))).
	if (encumbrance > 0) {
		return static_cast<float>(
			static_cast<double>(acc) /
			spd::Math::pow(1.5, static_cast<double>(encumbrance)));
	}
	return acc;
}

// Java (:307-309).
float Weapon::delayFactor(actors::Char* owner) {
	return baseDelay(owner) * (1.0f / speedMultiplier(owner));
}

// Java (:311-321). Fully ported: the Hero encumbrance reads Hero::STR().
float Weapon::baseDelay(actors::Char* owner) {
	float delay = augment.delayFactor(DLY);
	if (isHero(owner)) {
		const int encumbrance =
			STRReq() - static_cast<actors::hero::Hero*>(owner)->STR();
		if (encumbrance > 0) {
			// Java: delay *= Math.pow(1.2, encumbrance); -- the float is
			// promoted to double, multiplied, then narrowed on assignment.
			delay = static_cast<float>(
				static_cast<double>(delay) *
				spd::Math::pow(1.2, static_cast<double>(encumbrance)));
		}
	}
	return delay;
}

// Java (:323-331).
float Weapon::speedMultiplier(actors::Char* owner) {
	if (owner == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Weapon::speedMultiplier: owner is null (Java NPE'd at "
			"owner.buff, Weapon.java:326)");
	}
	float multi = items::rings::RingOfFuror::attackSpeedMultiplier(*owner);
	if (owner->buff(kSwordDanceName) != nullptr) {
		multi += 0.6f;
	}
	return multi;
}

// Java (:333-350).
int Weapon::reachFactor(actors::Char* owner) {
	int reach = RCH;
	if (isHero(owner)) {
		actors::hero::Hero* const hero =
			static_cast<actors::hero::Hero*>(owner);
		if (items::rings::RingOfForce::fightingUnarmed(*hero)) {
			// Brawler's stance benefits from enchantments, but not innate
			// reach.
			reach = 1;
			if (!items::rings::RingOfForce::unarmedGetsWeaponEnchantment(*hero)) {
				return reach;
			}
		}
		if (owner->buff(kAscendBuffName) != nullptr) {
			reach += 2;
		}
	}
	if (hasEnchant(kProjectingName, owner)) {
		return reach + spd::Math::round(
		                  Enchantment::genericProcChanceMultiplier(*owner));
	}
	return reach;
}

// Java (:352-363).
int Weapon::STRReq() {
	return STRReq(level());
}

int Weapon::STRReq(int32_t tier, int32_t lvl) {
	lvl = spd::Math::max(0, lvl);
	// strength req decreases at +1,+3,+6,+10,etc.
	return (8 + tier * 2) -
	       static_cast<int>(spd::Math::sqrt(8.0 * lvl + 1) - 1) / 2;
}

// Java (:365-370).
int Weapon::level() const {
	int lvl = KindOfWeapon::level();
	if (curseInfusionBonus) lvl += 1 + lvl / 6;
	return lvl;
}

// Java (:372-408).
Item& Weapon::upgrade() {
	return upgrade(false);
}

// Java (:377-408). The parameter is Java's `enchant`; C++ cannot have a
// parameter with the same name as a member function it calls, so it is
// `enchant_` here (the signature is unchanged).
Item& Weapon::upgrade(bool enchant_) {
	if (enchant_) {
		if (enchantment == nullptr) {
			enchant(Enchantment::random());
		}
	} else if (enchantment != nullptr) {
		// chance to lose harden buff is 10/20/40/80/100% when upgrading from
		// +6/7/8/9/10
		if (enchantHardened) {
			if (level() >= 6 &&
			    com::watabou::utils::Random::Float(10) <
			        spd::Math::pow(2.0, static_cast<double>(level() - 6))) {
				enchantHardened = false;
			}

		// chance to remove curse is a static 33%
		} else if (hasCurseEnchant()) {
			if (com::watabou::utils::Random::Int(3) == 0) {
				enchant(spd::Ref<Enchantment>());
			}

		// otherwise chance to lose enchant is 10/20/40/80/100% when upgrading
		// from +4/5/6/7/8
		} else if (level() >= 4 &&
		           com::watabou::utils::Random::Float(10) <
		               spd::Math::pow(2.0,
		                              static_cast<double>(level() - 4))) {
			enchant(spd::Ref<Enchantment>());
		}

		// if we still have a crystal enchant, repair it (just like thrown
		// weapon repair). Java re-reads the field: a branch above may have
		// cleared it.
		if (enchantment != nullptr &&
		    enchantment->isInstanceOf(kCrystalName)) {
			static_cast<enchantments::Crystal*>(enchantment.get())
				->repair(*this, false, 100);
		}
	}

	cursed = false;

	return Item::upgrade();
}

// Java (:410-419):
//   if (isEquipped(Dungeon.hero) && !hasCurseEnchant()
//       && Dungeon.hero.buff(HolyWeapon.HolyWepBuff.class) != null
//       && (Dungeon.hero.subClass != HeroSubClass.PALADIN || enchantment == null))
//       return Messages.get(HolyWeapon.class, "ench_name", super.name());
//   return enchantment != null && (cursedKnown || !enchantment.curse())
//       ? enchantment.name(super.name()) : super.name();
// super.name() is Item::name() (KindOfWeapon does not override it); calling it
// qualified keeps the virtual dispatch from re-entering Weapon::name.
spd::String Weapon::name() {
	actors::hero::Hero* const hero = Dungeon::hero.get();
	if (isEquipped(hero) && !hasCurseEnchant() &&
	    hero->buff(kHolyWepBuffName) != nullptr &&
	    (hero->subClass != actors::hero::HeroSubClass::PALADIN ||
	     enchantment == nullptr)) {
		return messages::Messages::get(
			actors::hero::spells::HolyWeapon::INSTANCE.messageClass(),
			"ench_name", Item::name());
	}
	if (enchantment != nullptr && (cursedKnown || !enchantment->curse())) {
		return enchantment->name(Item::name());
	}
	return Item::name();
}

// Java (:421-452).
Item& Weapon::random() {
	// +0: 75% (3/4), +1: 20% (4/20), +2: 5% (1/20)
	int n = 0;
	if (com::watabou::utils::Random::Int(4) == 0) {
		n++;
		if (com::watabou::utils::Random::Int(5) == 0) {
			n++;
		}
	}
	level(n);

	// we use a separate RNG here so that variance due to things like parchment
	// scrap does not affect levelgen
	com::watabou::utils::Random::pushGenerator(
		com::watabou::utils::Random::Long());

	// 30% chance to be cursed, 10% chance to be enchanted
	const float effectRoll = com::watabou::utils::Random::Float();
	if (effectRoll <
	    0.3f * trinkets::ParchmentScrap::curseChanceMultiplier()) {
		enchant(Enchantment::randomCurse());
		cursed = true;
	} else if (effectRoll >=
	           1.0f - (0.1f *
	                   trinkets::ParchmentScrap::enchantChanceMultiplier())) {
		enchant();
	}

	com::watabou::utils::Random::popGenerator();

	return *this;
}

// Java (:454-464).
Weapon& Weapon::enchant(spd::Ref<Enchantment> ench) {
	if (ench == nullptr || !ench->curse()) {
		curseInfusionBonus = false;
	}
	enchantment = ench;
	updateQuickslot();
	if (ench != nullptr && isIdentified() && Dungeon::hero != nullptr &&
	    Dungeon::hero->isAlive() &&
	    Dungeon::hero->belongings.contains(this)) {
		// Java: Catalog.setSeen(ench.getClass()) and
		// Statistics.itemTypesDiscovered.add(ench.getClass()); the registry
		// entry is the Class object (-fno-rtti), guarded like identify's.
		const spd::Class* const cls = spd::findClass(ench->javaClassName());
		if (cls == nullptr) {
			spd::javaLog("Weapon::enchant: no C++ class registered for %s",
			             ench->javaClassName());
		} else {
			journal::Catalog::setSeen(cls);
			Statistics::itemTypesDiscovered.add(cls);
		}
	}
	return *this;
}

// Java (:466-472): exclude the current enchantment's class from the roll.
// Java passes a possibly-null Class through varargs; the port's empty vector
// is the same list after Arrays.asList(null) has nothing to remove.
Weapon& Weapon::enchant() {
	std::vector<const char*> oldEnchantment;
	if (enchantment != nullptr) {
		oldEnchantment.push_back(enchantment->javaClassName());
	}
	return enchant(Enchantment::random(oldEnchantment));
}

// Java (:474-493).
bool Weapon::hasEnchant(const char* type, actors::Char* owner) {
	if (owner == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Weapon::hasEnchant: owner is null (Java NPE'd at owner.buff, "
			"Weapon.java:475)");
	}
	if (owner->buff(kMagicImmuneName) != nullptr) {
		return false;
	}
	if (enchantment != nullptr && !enchantment->curse() && isHero(owner)) {
		actors::hero::Hero* const hero =
			static_cast<actors::hero::Hero*>(owner);
		if (isEquipped(hero) && owner->buff(kHolyWepBuffName) != nullptr &&
		    hero->subClass != actors::hero::HeroSubClass::PALADIN) {
			return false;
		}
	}
	const spd::Ref<actors::buffs::Buff> bodyFormBuff =
		owner->buff(kBodyFormBuffName);
	if (bodyFormBuff != nullptr) {
		// Java's buff() returns the exact class, so the cast is the
		// -fno-rtti name contract (Buff.h's policy).
		actors::hero::spells::BodyForm::BodyFormBuff* const bodyForm =
			static_cast<actors::hero::spells::BodyForm::BodyFormBuff*>(
				bodyFormBuff.get());
		if (bodyForm->enchant() != nullptr &&
		    std::strcmp(bodyForm->enchant()->javaClassName(), type) == 0) {
			return true;
		}
	}
	if (enchantment != nullptr) {
		return std::strcmp(enchantment->javaClassName(), type) == 0;
	}
	return false;
}

// Java (:496-502).
bool Weapon::hasGoodEnchant() {
	return enchantment != nullptr && !enchantment->curse();
}

bool Weapon::hasCurseEnchant() {
	return enchantment != nullptr && enchantment->curse();
}

// Java (:504-515):
//   if (isEquipped(Dungeon.hero) && !hasCurseEnchant()
//       && Dungeon.hero.buff(HolyWeapon.HolyWepBuff.class) != null
//       && (Dungeon.hero.subClass != HeroSubClass.PALADIN || enchantment == null))
//       return HOLY;
//   return enchantment != null && (cursedKnown || !enchantment.curse())
//       ? enchantment.glowing() : null;
// isEquipped()/hasCurseEnchant() are non-const in the port while Java has no
// const; neither mutates, so the calls go through one documented const_cast
// (the Wand.cpp reset precedent). isEquipped(hero) is false for a null hero,
// so Java's short-circuit keeps hero.buff() safe.
const sprites::ItemSprite::Glowing* Weapon::glowing() const {
	static const sprites::ItemSprite::Glowing kHoly(0xFFFF00);

	Weapon* const self = const_cast<Weapon*>(this);
	actors::hero::Hero* const hero = Dungeon::hero.get();
	if (self->isEquipped(hero) && !self->hasCurseEnchant() &&
	    hero->buff(kHolyWepBuffName) != nullptr &&
	    (hero->subClass != actors::hero::HeroSubClass::PALADIN ||
	     enchantment == nullptr)) {
		return &kHoly;
	}
	return enchantment != nullptr &&
	               (cursedKnown || !enchantment->curse())
	           ? enchantment->glowing()
	           : nullptr;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const messages::MessageClass* Weapon::staticMessageClass() {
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
	static const messages::MessageClass kWeaponClass{kName,
	                                                 &kKindOfWeaponClass};
	return &kWeaponClass;
}

const messages::MessageClass* Weapon::messageClass() const {
	return staticMessageClass();
}

bool Weapon::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       KindOfWeapon::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// Enchantment (:516-666).
// ---------------------------------------------------------------------------

float Weapon::Enchantment::procChanceMultiplier(actors::Char& attacker) {
	return genericProcChanceMultiplier(attacker);
}

// Java (:548-579).
float Weapon::Enchantment::genericProcChanceMultiplier(
	actors::Char& attacker) {
	float multi = items::rings::RingOfArcana::enchantPowerMultiplier(attacker);

	const spd::Ref<actors::buffs::Buff> rageBuff = attacker.buff(kBerserkName);
	if (rageBuff != nullptr) {
		multi = static_cast<actors::buffs::Berserk*>(rageBuff.get())
		            ->enchantFactor(multi);
	}

	const spd::Ref<actors::buffs::Buff> runicBuff =
		attacker.buff(kRunicSlashTrackerName);
	if (runicBuff != nullptr) {
		// Java (:555-558): add the tracker's boost, then consume it.
		multi += static_cast<melee::RunicBlade::RunicSlashTracker*>(
		             runicBuff.get())
		             ->boost;
		runicBuff->detach();
	}

	if (attacker.buff(kSmiteTrackerName) != nullptr) {
		multi += 3.0f;
	}

	const spd::Ref<actors::buffs::Buff> directedBuff =
		attacker.buff(kDirectedPowerTrackerName);
	if (directedBuff != nullptr) {
		multi +=
			static_cast<
				actors::hero::abilities::duelist::DirectedPowerTracker*>(
				directedBuff.get())
				->enchBoost;
		directedBuff->detach();
	}

	const spd::Ref<actors::buffs::Buff> spiritBladesBuff =
		attacker.buff(kSpiritBladesTrackerName);
	if (spiritBladesBuff != nullptr) {
		actors::hero::Hero* const hero = attacker.asHero();
		if (hero == nullptr) {
			spd::throwJavaException(
				"ClassCastException",
				"Weapon$Enchantment::genericProcChanceMultiplier: "
				"Talent$SpiritBladesTracker on a non-Hero attacker (Java "
				"cast ((Hero)attacker), Weapon.java:570)");
		}
		if (hero->pointsInTalent(
			    actors::hero::Talent::SPIRIT_BLADES) == 4) {
			multi += 0.1f;
		}
	}
	const spd::Ref<actors::buffs::Buff> strikingWaveBuff =
		attacker.buff(kStrikingWaveTrackerName);
	if (strikingWaveBuff != nullptr) {
		actors::hero::Hero* const hero = attacker.asHero();
		if (hero == nullptr) {
			spd::throwJavaException(
				"ClassCastException",
				"Weapon$Enchantment::genericProcChanceMultiplier: "
				"Talent$StrikingWaveTracker on a non-Hero attacker (Java "
				"cast ((Hero)attacker), Weapon.java:574)");
		}
		if (hero->pointsInTalent(
			    actors::hero::Talent::STRIKING_WAVE) == 4) {
			multi += 0.2f;
		}
	}

	return multi;
}

spd::String Weapon::Enchantment::name() {
	if (!curse()) {
		return name(messages::Messages::get(messageClass(), "enchant"));
	}
	return name(messages::Messages::get(Item::staticMessageClass(), "curse"));
}

spd::String Weapon::Enchantment::name(const spd::String& weaponName) {
	return messages::Messages::get(messageClass(), "name", weaponName);
}

spd::String Weapon::Enchantment::desc() {
	return messages::Messages::get(messageClass(), "desc");
}

bool Weapon::Enchantment::curse() {
	return false;
}

namespace {

// Java's Enchantment.glowing() is abstract and every concrete enchantment
// (and curse) overrides it with a static ItemSprite.Glowing. The concrete
// classes live in their own translation units -- outside this lane's file set
// -- so the base maps their JVM binary names to the same colours here, exactly
// like Item.cpp's glowing registry. The key is Bundlable::javaClassName()
// (exact class identity, like Java's dispatch): not every concrete curse
// overrides isInstanceOf(), so that predicate cannot be the table key.
struct EnchantmentGlow {
	const char* className;
	const sprites::ItemSprite::Glowing* glow;
};

const char* const kCrystalGlowName =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
    "Crystal";
const char* const kExplosiveGlowName =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
    "Explosive";

const std::vector<EnchantmentGlow>& enchantmentGlows() {
	// Every colour is the Java class's own static Glowing field.
	using Glow = sprites::ItemSprite::Glowing;
	static const Glow kOrange(0xFF4400);     // Blazing.ORANGE
	static const Glow kBlue(0x0000FF);       // Blocking.BLUE
	static const Glow kDarkGreen(0x008800);  // Blooming.DARK_GREEN
	static const Glow kTeal(0x00FFFF);       // Chilling.TEAL
	static const Glow kPurpleBlack(0x440066);  // Corrupting.BLACK
	static const Glow kPink(0xFF00FF);       // Elastic.PINK
	static const Glow kDarkGrey(0x222222);   // Eldritch.GREY
	static const Glow kBlack(0x000000);      // Grim.BLACK (and every curse)
	static const Glow kYellow(0xFFFF00);     // Kinetic.YELLOW
	static const Glow kGreen(0x00FF00);      // Lucky.GREEN
	static const Glow kPurple(0x8844CC);     // Projecting.PURPLE
	static const Glow kWhite(0xFFFFFF, 0.5f);  // Shocking.WHITE
	static const Glow kGrey(0x999999);       // Unstable.GREY
	static const Glow kBloodRed(0x660022);   // Vampiric.RED
	static const Glow kPurpleDeep(0x4400AA); // Venomous.PURPLE
	static const Glow kDustRed(0xAA6666);    // Vorpal.RED

	static const std::vector<EnchantmentGlow> table = {
	    {"com.shatteredpixel.shatteredpixeldungeon.items.weapon."
	     "enchantments.Blazing",
	     &kOrange},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.weapon."
	     "enchantments.Blocking",
	     &kBlue},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.weapon."
	     "enchantments.Blooming",
	     &kDarkGreen},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.weapon."
	     "enchantments.Chilling",
	     &kTeal},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.weapon."
	     "enchantments.Corrupting",
	     &kPurpleBlack},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.weapon."
	     "enchantments.Elastic",
	     &kPink},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.weapon."
	     "enchantments.Eldritch",
	     &kDarkGrey},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.weapon."
	     "enchantments.Grim",
	     &kBlack},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.weapon."
	     "enchantments.Kinetic",
	     &kYellow},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.weapon."
	     "enchantments.Lucky",
	     &kGreen},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.weapon."
	     "enchantments.Projecting",
	     &kPurple},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.weapon."
	     "enchantments.Shocking",
	     &kWhite},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.weapon."
	     "enchantments.Unstable",
	     &kGrey},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.weapon."
	     "enchantments.Vampiric",
	     &kBloodRed},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.weapon."
	     "enchantments.Venomous",
	     &kPurpleDeep},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.weapon."
	     "enchantments.Vorpal",
	     &kDustRed},
	    // Weapon curses: every one returns its static BLACK; Explosive's
	    // WARM/HOT periods are resolved from its durability before the table
	    // (glowing() above), so its entry here is only the BLACK fallback.
	    {"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
	     "Annoying",
	     &kBlack},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
	     "Dazzling",
	     &kBlack},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
	     "Displacing",
	     &kBlack},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
	     "Explosive",
	     &kBlack},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
	     "Friendly",
	     &kBlack},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
	     "Polarized",
	     &kBlack},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
	     "Pressurized",
	     &kBlack},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
	     "Sacrificial",
	     &kBlack},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
	     "Wayward",
	     &kBlack},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
	     "Wondrous",
	     &kBlack},
	};
	return table;
}

}  // namespace

// Java (:608): abstract ItemSprite.Glowing glowing(). See the header for the
// name-table deviation; Crystal's state-dependent variants are below.
const sprites::ItemSprite::Glowing* Weapon::Enchantment::glowing() const {
	// Crystal (:170-181):
	//   if (visualDurability > 50 || thrownWeapon) return LIGHT_BLUE;
	//   else if (visualDurability > 10) return FLAW;
	//   else return CRACK;
	if (std::strcmp(javaClassName(), kCrystalGlowName) == 0) {
		using Glow = sprites::ItemSprite::Glowing;
		static const Glow kLightBlue(0x0088FF);          // LIGHT_BLUE
		static const Glow kFlaw(0x0088FF, 0.5f);         // FLAW
		static const Glow kCrack(0x0088FF, 0.25f);       // CRACK
		const enchantments::Crystal& crystal =
		    static_cast<const enchantments::Crystal&>(*this);
		if (crystal.visualDurability > 50 || crystal.thrownWeapon) {
			return &kLightBlue;
		}
		if (crystal.visualDurability > 10) return &kFlaw;
		return &kCrack;
	}

	// Explosive (:143-145):
	//   if (durability > 50) return BLACK;
	//   else if (durability > 10) return WARM;
	//   else return HOT;
	// durability is private, so the public save interface is the exact
	// window onto it: Explosive::storeInBundle writes the "durability" key
	// (Explosive.h documents the same key).
	if (std::strcmp(javaClassName(), kExplosiveGlowName) == 0) {
		using Glow = sprites::ItemSprite::Glowing;
		static const Glow kBlack(0x000000);       // BLACK
		static const Glow kWarm(0x000000, 0.5f);  // WARM
		static const Glow kHot(0x000000, 0.25f);  // HOT
		spd::Bundle tracker;
		static_cast<const curses::Explosive&>(*this).storeInBundle(tracker);
		const int durability = tracker.getInt("durability");
		if (durability > 50) return &kBlack;
		if (durability > 10) return &kWarm;
		return &kHot;
	}

	for (const EnchantmentGlow& entry : enchantmentGlows()) {
		if (std::strcmp(javaClassName(), entry.className) == 0) {
			return entry.glow;
		}
	}
	return nullptr;
}

// Java (:527-529): the rare content list, in Java's declaration order. The
// -fno-rtti form of Class[] is the dotted JVM name (Armor::Glyph::rare).
const std::vector<const char*>& Weapon::Enchantment::rare() {
	return rareEnchantments();
}

void Weapon::Enchantment::restoreFromBundle(spd::Bundle& bundle) {
	(void)bundle;
}

void Weapon::Enchantment::storeInBundle(spd::Bundle& bundle) const {
	(void)bundle;
}

namespace {

// Static-archive linkage anchors: enchantments and curses are instantiated
// only by dotted class name through spd::newInstance(), so keep their TUs
// (and SPD_REGISTER_CLASS initializers) in the static archive.
spd::Ref<enchantments::Blazing> (*volatile const kLinkBlazing)() = []() { return spd::makeRef<enchantments::Blazing>(); };
spd::Ref<enchantments::Blocking> (*volatile const kLinkBlocking)() = []() { return spd::makeRef<enchantments::Blocking>(); };
spd::Ref<enchantments::Blooming> (*volatile const kLinkBlooming)() = []() { return spd::makeRef<enchantments::Blooming>(); };
spd::Ref<enchantments::Chilling> (*volatile const kLinkChilling)() = []() { return spd::makeRef<enchantments::Chilling>(); };
spd::Ref<enchantments::Corrupting> (*volatile const kLinkCorrupting)() = []() { return spd::makeRef<enchantments::Corrupting>(); };
spd::Ref<enchantments::Crystal> (*volatile const kLinkCrystal)() = []() { return spd::makeRef<enchantments::Crystal>(); };
spd::Ref<enchantments::Elastic> (*volatile const kLinkElastic)() = []() { return spd::makeRef<enchantments::Elastic>(); };
spd::Ref<enchantments::Eldritch> (*volatile const kLinkEldritch)() = []() { return spd::makeRef<enchantments::Eldritch>(); };
spd::Ref<enchantments::Grim> (*volatile const kLinkGrim)() = []() { return spd::makeRef<enchantments::Grim>(); };
spd::Ref<enchantments::Kinetic> (*volatile const kLinkKinetic)() = []() { return spd::makeRef<enchantments::Kinetic>(); };
spd::Ref<enchantments::Lucky> (*volatile const kLinkLucky)() = []() { return spd::makeRef<enchantments::Lucky>(); };
spd::Ref<enchantments::Projecting> (*volatile const kLinkProjecting)() = []() { return spd::makeRef<enchantments::Projecting>(); };
spd::Ref<enchantments::Shocking> (*volatile const kLinkShocking)() = []() { return spd::makeRef<enchantments::Shocking>(); };
spd::Ref<enchantments::Unstable> (*volatile const kLinkUnstable)() = []() { return spd::makeRef<enchantments::Unstable>(); };
spd::Ref<enchantments::Vampiric> (*volatile const kLinkVampiric)() = []() { return spd::makeRef<enchantments::Vampiric>(); };
spd::Ref<enchantments::Venomous> (*volatile const kLinkVenomous)() = []() { return spd::makeRef<enchantments::Venomous>(); };
spd::Ref<enchantments::Vorpal> (*volatile const kLinkVorpal)() = []() { return spd::makeRef<enchantments::Vorpal>(); };
spd::Ref<curses::Annoying> (*volatile const kLinkAnnoying)() = []() { return spd::makeRef<curses::Annoying>(); };
spd::Ref<curses::Dazzling> (*volatile const kLinkDazzling)() = []() { return spd::makeRef<curses::Dazzling>(); };
spd::Ref<curses::Displacing> (*volatile const kLinkDisplacing)() = []() { return spd::makeRef<curses::Displacing>(); };
spd::Ref<curses::Explosive> (*volatile const kLinkExplosive)() = []() { return spd::makeRef<curses::Explosive>(); };
spd::Ref<curses::Friendly> (*volatile const kLinkFriendly)() = []() { return spd::makeRef<curses::Friendly>(); };
spd::Ref<curses::Polarized> (*volatile const kLinkPolarized)() = []() { return spd::makeRef<curses::Polarized>(); };
spd::Ref<curses::Pressurized> (*volatile const kLinkPressurized)() = []() { return spd::makeRef<curses::Pressurized>(); };
spd::Ref<curses::Sacrificial> (*volatile const kLinkSacrificial)() = []() { return spd::makeRef<curses::Sacrificial>(); };
spd::Ref<curses::Wayward> (*volatile const kLinkWayward)() = []() { return spd::makeRef<curses::Wayward>(); };
spd::Ref<curses::Wondrous> (*volatile const kLinkWondrous)() = []() { return spd::makeRef<curses::Wondrous>(); };

// Java: Reflection.newInstance(Random.element(enchants)). The registry entry
// is the Class object (-fno-rtti) and its factory is the no-arg constructor.
spd::Ref<Weapon::Enchantment> newEnchantment(
	const std::vector<const char*>& candidates) {
	(void)kLinkBlazing; (void)kLinkBlocking; (void)kLinkBlooming;
	(void)kLinkChilling; (void)kLinkCorrupting; (void)kLinkCrystal;
	(void)kLinkElastic; (void)kLinkEldritch; (void)kLinkGrim;
	(void)kLinkKinetic; (void)kLinkLucky; (void)kLinkProjecting;
	(void)kLinkShocking; (void)kLinkUnstable; (void)kLinkVampiric;
	(void)kLinkVenomous; (void)kLinkVorpal;
	(void)kLinkAnnoying; (void)kLinkDazzling; (void)kLinkDisplacing;
	(void)kLinkExplosive; (void)kLinkFriendly; (void)kLinkPolarized;
	(void)kLinkPressurized; (void)kLinkSacrificial; (void)kLinkWayward;
	(void)kLinkWondrous;
	const char* const chosen =
		*com::watabou::utils::Random::element(candidates);
	spd::Bundlable* const raw = spd::newInstance(chosen);
	if (raw == nullptr) {
		// Java always has the class; a missing C++ registration is a broken
		// build (or a test link that dropped the translation unit), never data.
		spd::throwJavaException(
			"InstantiationException",
			"Weapon$Enchantment: no C++ class registered for '%s'", chosen);
	}
	return spd::Ref<Weapon::Enchantment>(
		static_cast<Weapon::Enchantment*>(raw));
}

// Java's random*() shared body: copy the table, remove the ignored classes,
// and either recurse into random() or instantiate a uniform element.
spd::Ref<Weapon::Enchantment> randomEnchantmentFrom(
	const std::vector<const char*>& source,
	const std::vector<const char*>& toIgnore) {
	std::vector<const char*> enchants = source;
	for (const char* const ignore : toIgnore) {
		// Java's varargs array can hold a null Class (Weapon::enchant()
		// passes a possibly-null old class); Arrays.asList(null) removes
		// nothing from a list of real classes.
		if (ignore == nullptr) continue;
		enchants.erase(
			std::remove_if(enchants.begin(), enchants.end(),
			               [ignore](const char* name) {
				               return std::strcmp(name, ignore) == 0;
			               }),
			enchants.end());
	}
	if (enchants.empty()) {
		// Java: return random(); -- deliberately WITHOUT toIgnore.
		return Weapon::Enchantment::random();
	}
	return newEnchantment(enchants);
}

}  // namespace

// Java (:610-620): a 50/40/10 type roll, then the matching table.
spd::Ref<Weapon::Enchantment> Weapon::Enchantment::random(
	const std::vector<const char*>& toIgnore) {
	switch (com::watabou::utils::Random::chances(enchantTypeChances())) {
	case 1:
		return randomUncommon(toIgnore);
	case 2:
		return randomRare(toIgnore);
	case 0:
	default:
		return randomCommon(toIgnore);
	}
}

spd::Ref<Weapon::Enchantment> Weapon::Enchantment::randomCommon(
	const std::vector<const char*>& toIgnore) {
	return randomEnchantmentFrom(commonEnchantments(), toIgnore);
}

spd::Ref<Weapon::Enchantment> Weapon::Enchantment::randomUncommon(
	const std::vector<const char*>& toIgnore) {
	return randomEnchantmentFrom(uncommonEnchantments(), toIgnore);
}

spd::Ref<Weapon::Enchantment> Weapon::Enchantment::randomRare(
	const std::vector<const char*>& toIgnore) {
	return randomEnchantmentFrom(rareEnchantments(), toIgnore);
}

spd::Ref<Weapon::Enchantment> Weapon::Enchantment::randomCurse(
	const std::vector<const char*>& toIgnore) {
	return randomEnchantmentFrom(curseEnchantments(), toIgnore);
}

const messages::MessageClass* Weapon::Enchantment::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kEnchantmentClass{
		kEnchantmentName, &kObjectClass};
	return &kEnchantmentClass;
}

const messages::MessageClass* Weapon::Enchantment::messageClass() const {
	return staticMessageClass();
}

bool Weapon::Enchantment::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kEnchantmentName) == 0;
}

}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
