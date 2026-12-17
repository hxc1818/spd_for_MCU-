// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// Weapon (SPN v4.0.3), implementation. Weapon.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/HolyWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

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
const char* const kMagicImmuneName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
const char* const kBodyFormBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.BodyForm$BodyFormBuff";
const char* const kProjectingName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Projecting";
const char* const kMissileWeaponName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.MissileWeapon";
// HolyWeapon.HolyWepBuff.class (HolyWeapon.java:75).
const char* const kHolyWepBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"HolyWeapon$HolyWepBuff";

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

// Java (:136-207).
int Weapon::proc(actors::Char* attacker, actors::Char* defender,
                 int damage) {
	(void)attacker;
	(void)defender;
	(void)damage;
	unportedMethod("Weapon::proc",
	               "MagicImmune, Enchantment, Hero, Talent, BodyForm, "
	               "HolyWeapon, Smite, MissileWeapon and ShardOfOblivion");
}

// Java (:209-216).
void Weapon::onHeroGainExp(float levelPercent, actors::hero::Hero* hero) {
	(void)levelPercent;
	(void)hero;
	unportedMethod("Weapon::onHeroGainExp", "Talent");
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
		if (Dungeon::hero != nullptr && enchantment != nullptr) {
			unportedMethod("Weapon::collect",
			               "Hero, Catalog, Statistics and Enchantment");
		}
		return true;
	}
	return false;
}

// Java (:271-278).
Item& Weapon::identify(bool byHero) {
	if (enchantment != nullptr && byHero && Dungeon::hero != nullptr) {
		unportedMethod("Weapon::identify",
		               "Hero, Catalog, Statistics and Enchantment");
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

// Java (:288-304).
float Weapon::accuracyFactor(actors::Char* owner, actors::Char* target) {
	(void)target;
	if (owner == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Weapon::accuracyFactor: owner is null (Java NPE'd at owner.buff, "
			"Weapon.java:299)");
	}
	if (isHero(owner)) {
		unportedMethod("Weapon::accuracyFactor(Hero)", "Hero::STR");
	}
	const float acc = ACC;
	if (owner->buff(kWaywardBuffName) != nullptr && enchantment != nullptr &&
	    enchantment->isInstanceOf(kWaywardName)) {
		return acc / 5.0f;
	}
	return acc;
}

// Java (:307-309).
float Weapon::delayFactor(actors::Char* owner) {
	return baseDelay(owner) * (1.0f / speedMultiplier(owner));
}

// Java (:311-321).
float Weapon::baseDelay(actors::Char* owner) {
	float delay = augment.delayFactor(DLY);
	if (isHero(owner)) {
		unportedMethod("Weapon::baseDelay(Hero)", "Hero::STR");
	}
	return delay;
}

// Java (:323-331).
float Weapon::speedMultiplier(actors::Char* owner) {
	(void)owner;
	unportedMethod("Weapon::speedMultiplier", "RingOfFuror and Scimitar");
}

// Java (:333-350).
int Weapon::reachFactor(actors::Char* owner) {
	int reach = RCH;
	if (isHero(owner)) {
		unportedMethod("Weapon::reachFactor(Hero)", "RingOfForce and AscendedForm");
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

Item& Weapon::upgrade(bool enchant) {
	if (enchant) {
		unportedMethod("Weapon::upgrade(true)", "Enchantment::random");
	} else if (enchantment != nullptr) {
		unportedMethod("Weapon::upgrade(enchant maintenance)",
		               "Enchantment, Crystal and Random");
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
	unportedMethod("Weapon::random", "Enchantment and ParchmentScrap");
}

// Java (:454-464).
Weapon& Weapon::enchant(spd::Ref<Enchantment> ench) {
	if (ench == nullptr || !ench->curse()) {
		curseInfusionBonus = false;
	}
	enchantment = ench;
	updateQuickslot();
	if (ench != nullptr && isIdentified() && Dungeon::hero != nullptr) {
		unportedMethod("Weapon::enchant", "Hero, Catalog and Statistics");
	}
	return *this;
}

// Java (:466-472).
Weapon& Weapon::enchant() {
	unportedMethod("Weapon::enchant()", "Enchantment::random");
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
		// Java also checks isEquipped/HolyWeapon/subClass here; all of that
		// needs the Hero, so the whole hero case aborts.
		unportedMethod("Weapon::hasEnchant(Hero)",
		               "Hero, Belongings, HolyWeapon and HeroSubClass");
	}
	if (owner->buff(kBodyFormBuffName) != nullptr) {
		unportedMethod("Weapon::hasEnchant(BodyForm)", "BodyForm");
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

float Weapon::Enchantment::genericProcChanceMultiplier(
	actors::Char& attacker) {
	(void)attacker;
	unportedMethod("Weapon::Enchantment::genericProcChanceMultiplier",
	               "RingOfArcana, Berserk, RunicBlade, Smite, ElementalStrike "
	               "and Talent");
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

// Java (:527-529): the rare content list, in Java's declaration order. The
// -fno-rtti form of Class[] is the dotted JVM name (Armor::Glyph::rare).
const std::vector<const char*>& Weapon::Enchantment::rare() {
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

void Weapon::Enchantment::restoreFromBundle(spd::Bundle& bundle) {
	(void)bundle;
}

void Weapon::Enchantment::storeInBundle(spd::Bundle& bundle) const {
	(void)bundle;
}

spd::Ref<Weapon::Enchantment> Weapon::Enchantment::random(
	const std::vector<const char*>& toIgnore) {
	(void)toIgnore;
	unportedMethod("Weapon::Enchantment::random", "the enchantment content family");
}

spd::Ref<Weapon::Enchantment> Weapon::Enchantment::randomCommon(
	const std::vector<const char*>& toIgnore) {
	(void)toIgnore;
	unportedMethod("Weapon::Enchantment::randomCommon",
	               "the enchantment content family");
}

spd::Ref<Weapon::Enchantment> Weapon::Enchantment::randomUncommon(
	const std::vector<const char*>& toIgnore) {
	(void)toIgnore;
	unportedMethod("Weapon::Enchantment::randomUncommon",
	               "the enchantment content family");
}

spd::Ref<Weapon::Enchantment> Weapon::Enchantment::randomRare(
	const std::vector<const char*>& toIgnore) {
	(void)toIgnore;
	unportedMethod("Weapon::Enchantment::randomRare",
	               "the enchantment content family");
}

spd::Ref<Weapon::Enchantment> Weapon::Enchantment::randomCurse(
	const std::vector<const char*>& toIgnore) {
	(void)toIgnore;
	unportedMethod("Weapon::Enchantment::randomCurse",
	               "the enchantment content family");
}

const messages::MessageClass* Weapon::Enchantment::messageClass() const {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kEnchantmentClass{
		kEnchantmentName, &kObjectClass};
	return &kEnchantmentClass;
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
