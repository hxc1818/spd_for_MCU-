// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.armor.
// Armor (SPN v4.0.3), implementation. Armor.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace armor {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor";
// Nested class: Java's binary name ('$') is canonical everywhere.
const char* const kGlyphName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor$Glyph";
const char* const kHeroName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";
const char* const kMagicImmuneName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
const char* const kBodyFormBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.BodyForm$BodyFormBuff";
const char* const kStoneName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Stone";

// Java (:133-140) save keys, private in Java.
const char* const USES_LEFT_TO_ID = "uses_left_to_id";
const char* const AVAILABLE_USES = "available_uses";
const char* const GLYPH = "glyph";
const char* const GLYPH_HARDENED = "glyph_hardened";
const char* const CURSE_INFUSION_BONUS = "curse_infusion_bonus";
const char* const MASTERY_POTION_BONUS = "mastery_potion_bonus";
const char* const SEAL = "seal";
const char* const AUGMENT = "augment";

// Augment declaration order (:92-95), for the save enum.
const char* const AUGMENT_NAMES[] = {"EVASION", "DEFENSE", "NONE"};

// Java: owner instanceof Hero. Hero has no subclasses in the Java tree, so
// the exact-name compare is the same test (an instanceof stand-in).
bool isHero(const actors::Char* ch) {
	return ch != nullptr &&
	       std::strcmp(ch->javaClassName(), kHeroName) == 0;
}

}  // namespace

// ---------------------------------------------------------------------------
// Augment (:92-112).
// ---------------------------------------------------------------------------

const Armor::Augment Armor::Augment::EVASION{"EVASION", 2.0f, -1.0f};
const Armor::Augment Armor::Augment::DEFENSE{"DEFENSE", -2.0f, 1.0f};
const Armor::Augment Armor::Augment::NONE{"NONE", 0.0f, 0.0f};

int Armor::Augment::evasionFactor(int level) const {
	return spd::Math::round(static_cast<float>(2 + level) * evasionFactor_);
}

int Armor::Augment::defenseFactor(int level) const {
	return spd::Math::round(static_cast<float>(2 + level) * defenceFactor_);
}

bool Armor::Augment::operator==(const Augment& o) const {
	return this == &o || std::strcmp(name, o.name) == 0;
}

// ---------------------------------------------------------------------------
// Armor core.
// ---------------------------------------------------------------------------

bool Armor::testingNoArmDefSkill = false;

Armor::Armor(int32_t tier) {
	this->tier = tier;
}

// Java (:142-167).
void Armor::storeInBundle(spd::Bundle& bundle) const {
	EquipableItem::storeInBundle(bundle);
	bundle.putFloat(USES_LEFT_TO_ID, usesLeftToID);
	bundle.putFloat(AVAILABLE_USES, availableUsesToID);
	bundle.putBundlable(GLYPH, glyph.get());
	bundle.putBool(GLYPH_HARDENED, glyphHardened);
	bundle.putBool(CURSE_INFUSION_BONUS, curseInfusionBonus);
	bundle.putBool(MASTERY_POTION_BONUS, masteryPotionBonus);
	// Java: bundle.put(SEAL, seal) -- a null seal writes nothing. BrokenSeal
	// is unported and incomplete, so a non-null one cannot even be written.
	if (seal != nullptr) {
		unportedMethod("Armor::storeInBundle(seal)", "BrokenSeal");
	}
	bundle.putBundlable(SEAL, nullptr);
	bundle.putEnum(AUGMENT, augment.name);
}

// Java (:155-167).
void Armor::restoreFromBundle(spd::Bundle& bundle) {
	EquipableItem::restoreFromBundle(bundle);
	// Java reads both keys with getInt into float fields (widening cast).
	usesLeftToID = static_cast<float>(bundle.getInt(USES_LEFT_TO_ID));
	availableUsesToID = static_cast<float>(bundle.getInt(AVAILABLE_USES));

	spd::Bundlable* const rawGlyph = bundle.get(GLYPH);
	inscribe(rawGlyph != nullptr
	             ? spd::Ref<Glyph>(static_cast<Glyph*>(rawGlyph))
	             : nullptr);
	glyphHardened = bundle.getBoolean(GLYPH_HARDENED);
	curseInfusionBonus = bundle.getBoolean(CURSE_INFUSION_BONUS);
	masteryPotionBonus = bundle.getBoolean(MASTERY_POTION_BONUS);

	spd::Bundlable* const rawSeal = bundle.get(SEAL);
	if (rawSeal != nullptr) {
		unportedMethod("Armor::restoreFromBundle(seal)", "BrokenSeal");
	}

	switch (bundle.getEnum(AUGMENT, AUGMENT_NAMES, 3)) {
	case 0:
		augment = Augment::EVASION;
		break;
	case 1:
		augment = Augment::DEFENSE;
		break;
	default:
		augment = Augment::NONE;
		break;
	}
}

// Java (:169-176).
void Armor::reset() {
	Item::reset();
	usesLeftToID = static_cast<float>(USES_TO_ID);
	availableUsesToID = USES_TO_ID / 2.0f;
	// armor can be kept in bones between runs, the seal cannot.
	seal = nullptr;
}

// Java (:178-183).
spd::ArrayList<spd::String> Armor::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = EquipableItem::actions(hero);
	if (seal != nullptr) actions.add(spd::String(AC_DETACH));
	return actions;
}

// Java (:185-199).
void Armor::execute(actors::hero::Hero* hero, const spd::String& action) {
	EquipableItem::execute(hero, action);
	if (action.equals(AC_DETACH) && seal != nullptr) {
		unportedMethod("Armor::execute(DETACH)",
		               "BrokenSeal, GLog, HeroSprite, Dungeon.level and "
		               "Bag::collect");
	}
}

// Java (:201-212).
bool Armor::collect(bags::Bag* container) {
	if (EquipableItem::collect(container)) {
		if (Dungeon::hero != nullptr && isIdentified() && glyph != nullptr) {
			unportedMethod("Armor::collect",
			               "Hero, Catalog, Statistics and Glyph");
		}
		return true;
	}
	return false;
}

// Java (:214-221).
Item& Armor::identify(bool byHero) {
	if (glyph != nullptr && byHero && Dungeon::hero != nullptr) {
		unportedMethod("Armor::identify",
		               "Hero, Catalog, Statistics and Glyph");
	}
	return Item::identify(byHero);
}

// Java (:223-229).
void Armor::setIDReady() {
	usesLeftToID = -1;
}

bool Armor::readyToIdentify() {
	return !isIdentified() && usesLeftToID <= 0;
}

// Java (:231-299).
bool Armor::doEquip(actors::hero::Hero* hero) {
	(void)hero;
	unportedMethod("Armor::doEquip",
	               "Hero, Talent, Belongings, BrokenSeal, HeroSprite, "
	               "GameScene, WndOptions and GLog");
}

// Java (:301-304).
void Armor::activate(actors::Char* ch) {
	if (seal != nullptr) {
		unportedMethod("Armor::activate", "BrokenSeal::WarriorShield");
	}
	(void)ch;
}

// Java (:306-320).
void Armor::affixSeal(spd::Ref<BrokenSeal> seal) {
	if (seal == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Armor::affixSeal with a null seal (Java NPE'd at seal.level(), "
			"Armor.java:308)");
	}
	unportedMethod("Armor::affixSeal", "BrokenSeal, Badges and Buff");
}

// Java (:322-345).
spd::Ref<BrokenSeal> Armor::detachSeal() {
	if (seal != nullptr) {
		unportedMethod("Armor::detachSeal", "BrokenSeal and Buff");
	}
	return nullptr;
}

// Java (:347-349).
spd::Ref<BrokenSeal> Armor::checkSeal() {
	return seal;
}

// Java (:351-368).
bool Armor::doUnequip(actors::hero::Hero* hero, bool collect, bool single) {
	if (EquipableItem::doUnequip(hero, collect, single)) {
		unportedMethod("Armor::doUnequip", "Hero, Belongings, HeroSprite and BrokenSeal");
	}
	return false;
}

// Java (:370-373).
bool Armor::isEquipped(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		return false;
	}
	unportedMethod("Armor::isEquipped", "Hero::belongings");
}

// Java (:375-390).
int Armor::DRMax() {
	return DRMax(buffedLvl());
}

int Armor::DRMax(int32_t lvl) {
	if (Dungeon::isChallenged(Challenges::NO_ARMOR)) {
		return 1 + tier + lvl + augment.defenseFactor(lvl);
	}
	const int max = tier * (2 + lvl) + augment.defenseFactor(lvl);
	if (lvl > max) {
		return ((lvl - max) + 1) / 2;
	}
	return max;
}

// Java (:392-407).
int Armor::DRMin() {
	return DRMin(buffedLvl());
}

int Armor::DRMin(int32_t lvl) {
	if (Dungeon::isChallenged(Challenges::NO_ARMOR)) {
		return 0;
	}
	const int max = DRMax(lvl);
	if (lvl >= max) {
		return lvl - max;
	}
	return lvl;
}

// Java (:413-431).
float Armor::evasionFactor(actors::Char& owner, float evasion) {
	if (testingNoArmDefSkill) return evasion;

	if (hasGlyph(kStoneName, &owner)) {
		unportedMethod("Armor::evasionFactor(Stone)", "Stone::testingEvasion");
	}

	if (isHero(&owner)) {
		unportedMethod("Armor::evasionFactor(Hero)",
		               "Hero::STR and the Momentum buff");
	}

	return evasion + augment.evasionFactor(buffedLvl());
}

// Java (:433-442).
float Armor::speedFactor(actors::Char& owner, float speed) {
	if (isHero(&owner)) {
		unportedMethod("Armor::speedFactor(Hero)", "Hero::STR");
	}
	return speed;
}

// Java (:444-451).
int Armor::level() const {
	int lvl = Item::level();
	if (curseInfusionBonus) lvl += 1 + lvl / 6;
	return lvl;
}

// Java (:453-496).
Item& Armor::upgrade() {
	return upgrade(false);
}

Item& Armor::upgrade(bool inscribe) {
	if (inscribe) {
		unportedMethod("Armor::upgrade(true)", "Glyph::random");
	} else if (glyph != nullptr) {
		unportedMethod("Armor::upgrade(glyph maintenance)",
		               "Glyph, Crystal, Random, Hero and Talent");
	}
	cursed = false;
	if (seal != nullptr) {
		unportedMethod("Armor::upgrade(seal)", "BrokenSeal");
	}
	return Item::upgrade();
}

// Java (:497-561).
int Armor::proc(actors::Char* attacker, actors::Char* defender, int damage) {
	(void)attacker;
	(void)defender;
	(void)damage;
	unportedMethod("Armor::proc",
	               "MagicImmune, Glyph, HolyWard, AuraOfProtection, LifeLink, "
	               "Talent and ShardOfOblivion");
}

// Java (:563-570).
void Armor::onHeroGainExp(float levelPercent, actors::hero::Hero* hero) {
	(void)levelPercent;
	(void)hero;
	unportedMethod("Armor::onHeroGainExp", "Talent");
}

// Java (:572-581).
spd::String Armor::name() {
	if (Dungeon::hero != nullptr) {
		unportedMethod("Armor::name(Hero)",
		               "Hero, Belongings, HolyWard and HeroSubClass");
	}
	if (glyph != nullptr) {
		unportedMethod("Armor::name(Glyph)", "Glyph");
	}
	return Item::name();
}

// Java (:583-641).
spd::String Armor::info() {
	spd::String info = Item::info();

	if (levelKnown) {
		info = info + "\n\n" +
		       messages::Messages::get(staticMessageClass(), "curr_absorb",
		                               tier, DRMin(), DRMax(), STRReq());
		if (Dungeon::hero != nullptr) {
			unportedMethod("Armor::info(curr_absorb)", "Hero::STR");
		}
	} else {
		info = info + "\n\n" +
		       messages::Messages::get(staticMessageClass(), "avg_absorb",
		                               tier, DRMin(0), DRMax(0), STRReq(0));
		if (Dungeon::hero != nullptr) {
			unportedMethod("Armor::info(avg_absorb)", "Hero::STR");
		}
	}

	if (augment == Augment::EVASION) {
		info = info + " " +
		       messages::Messages::get(staticMessageClass(), "evasion");
	} else if (augment == Augment::DEFENSE) {
		info = info + " " +
		       messages::Messages::get(staticMessageClass(), "defense");
	}

	if (Dungeon::hero != nullptr) {
		unportedMethod("Armor::info(holy glyph)",
		               "Hero, Belongings, HolyWard and HeroSubClass");
	}
	if (glyph != nullptr) {
		unportedMethod("Armor::info(glyph)", "Glyph");
	} else if (glyphHardened) {
		info = info + "\n\n" +
		       messages::Messages::get(staticMessageClass(),
		                               "hardened_no_glyph");
	}

	if (cursed && isEquipped(Dungeon::hero.get())) {
		info = info + "\n\n" +
		       messages::Messages::get(staticMessageClass(), "cursed_worn");
	} else if (cursedKnown && cursed) {
		info = info + "\n\n" +
		       messages::Messages::get(staticMessageClass(), "cursed");
	} else if (!isIdentified() && cursedKnown) {
		if (glyph != nullptr && glyph->curse()) {
			info = info + "\n\n" +
			       messages::Messages::get(staticMessageClass(),
			                               "weak_cursed");
		} else {
			info = info + "\n\n" +
			       messages::Messages::get(staticMessageClass(),
			                               "not_cursed");
		}
	}

	if (seal != nullptr) {
		unportedMethod("Armor::info(seal)", "BrokenSeal");
	}

	return info;
}

// Java (:653-684).
Item& Armor::random() {
	unportedMethod("Armor::random", "ParchmentScrap and Glyph");
}

// Java (:686-703).
int Armor::STRReq() {
	return STRReq(level());
}

int Armor::STRReq(int32_t lvl) {
	int req = STRReq(tier, lvl);
	if (masteryPotionBonus) {
		req -= 2;
	}
	return req;
}

int Armor::STRReq(int32_t tier, int32_t lvl) {
	lvl = spd::Math::max(0, lvl);
	// strength req decreases at +1,+3,+6,+10,etc.
	return (8 + spd::Math::round(static_cast<float>(tier) * 2.0f)) -
	       static_cast<int>(spd::Math::sqrt(8.0 * lvl + 1) - 1) / 2;
}

// Java (:705-723).
int Armor::value() {
	if (seal != nullptr) return 0;

	int price = 20 * tier;
	if (hasGoodGlyph()) {
		price = static_cast<int>(price * 1.5);
	}
	if (cursedKnown && (cursed || hasCurseGlyph())) {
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

// Java (:725-740).
Armor& Armor::inscribe(spd::Ref<Glyph> glyph) {
	if (glyph == nullptr || !glyph->curse()) {
		curseInfusionBonus = false;
	}
	this->glyph = glyph;
	updateQuickslot();
	if (seal != nullptr) {
		unportedMethod("Armor::inscribe(seal)", "BrokenSeal::setGlyph");
	}
	if (glyph != nullptr && isIdentified() && Dungeon::hero != nullptr) {
		unportedMethod("Armor::inscribe", "Hero, Catalog and Statistics");
	}
	return *this;
}

// Java (:742-748).
Armor& Armor::inscribe() {
	unportedMethod("Armor::inscribe()", "Glyph::random");
}

// Java (:750-769).
bool Armor::hasGlyph(const char* type, actors::Char* owner) {
	if (owner == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Armor::hasGlyph: owner is null (Java NPE'd at owner.buff, "
			"Armor.java:751)");
	}
	if (owner->buff(kMagicImmuneName) != nullptr) {
		return false;
	}
	if (glyph != nullptr && !glyph->curse() && isHero(owner)) {
		unportedMethod("Armor::hasGlyph(Hero)",
		               "Hero, Belongings, HolyWard and HeroSubClass");
	}
	if (owner->buff(kBodyFormBuffName) != nullptr) {
		unportedMethod("Armor::hasGlyph(BodyForm)", "BodyForm");
	}
	if (glyph != nullptr) {
		return std::strcmp(glyph->javaClassName(), type) == 0;
	}
	return false;
}

// Java (:771-778).
bool Armor::hasGoodGlyph() {
	return glyph != nullptr && !glyph->curse();
}

bool Armor::hasCurseGlyph() {
	return glyph != nullptr && glyph->curse();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Armor::javaClassName() const {
	return kName;
}

const messages::MessageClass* Armor::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kEquipableClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem",
		&kItemClass};
	static const messages::MessageClass kArmorClass{kName, &kEquipableClass};
	return &kArmorClass;
}

const messages::MessageClass* Armor::messageClass() const {
	return staticMessageClass();
}

bool Armor::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       EquipableItem::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// Glyph (:792-918).
// ---------------------------------------------------------------------------

float Armor::Glyph::procChanceMultiplier(actors::Char& defender) {
	return genericProcChanceMultiplier(defender);
}

float Armor::Glyph::genericProcChanceMultiplier(actors::Char& defender) {
	(void)defender;
	unportedMethod("Armor::Glyph::genericProcChanceMultiplier",
	               "RingOfArcana, AuraOfProtection, LifeLink and Talent");
}

spd::String Armor::Glyph::name() {
	if (!curse()) {
		return name(messages::Messages::get(messageClass(), "glyph"));
	}
	return name(messages::Messages::get(Item::staticMessageClass(), "curse"));
}

spd::String Armor::Glyph::name(const spd::String& armorName) {
	return messages::Messages::get(messageClass(), "name", armorName);
}

spd::String Armor::Glyph::desc() {
	return messages::Messages::get(messageClass(), "desc");
}

bool Armor::Glyph::curse() {
	return false;
}

void Armor::Glyph::restoreFromBundle(spd::Bundle& bundle) {
	(void)bundle;
}

void Armor::Glyph::storeInBundle(spd::Bundle& bundle) const {
	(void)bundle;
}

spd::Ref<Armor::Glyph> Armor::Glyph::random(
	const std::vector<const char*>& toIgnore) {
	(void)toIgnore;
	unportedMethod("Armor::Glyph::random", "the glyph content family");
}

spd::Ref<Armor::Glyph> Armor::Glyph::randomCommon(
	const std::vector<const char*>& toIgnore) {
	(void)toIgnore;
	unportedMethod("Armor::Glyph::randomCommon", "the glyph content family");
}

spd::Ref<Armor::Glyph> Armor::Glyph::randomUncommon(
	const std::vector<const char*>& toIgnore) {
	(void)toIgnore;
	unportedMethod("Armor::Glyph::randomUncommon", "the glyph content family");
}

spd::Ref<Armor::Glyph> Armor::Glyph::randomRare(
	const std::vector<const char*>& toIgnore) {
	(void)toIgnore;
	unportedMethod("Armor::Glyph::randomRare", "the glyph content family");
}

spd::Ref<Armor::Glyph> Armor::Glyph::randomCurse(
	const std::vector<const char*>& toIgnore) {
	(void)toIgnore;
	unportedMethod("Armor::Glyph::randomCurse", "the glyph content family");
}

const messages::MessageClass* Armor::Glyph::messageClass() const {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kGlyphClass{kGlyphName,
	                                                &kObjectClass};
	return &kGlyphClass;
}

bool Armor::Glyph::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kGlyphName) == 0;
}

}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
