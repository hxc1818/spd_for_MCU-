// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.armor.
// Armor (SPN v4.0.3), implementation. Armor.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"

#include <algorithm>
#include <cstring>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Momentum.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/BodyForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/HolyWard.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/BrokenSeal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClassArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClericArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/DuelistArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/HuntressArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/LeatherArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/MageArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/MailArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/PlateArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/RogueArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ScaleArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/WarriorArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/AntiEntropy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Bulk.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Corrosion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Displacement.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Metabolism.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Multiplicity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Overgrowth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Stench.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Affection.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/AntiMagic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Brimstone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Camouflage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Entanglement.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Flow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Obfuscation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Potential.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Repulsion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Stone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Swiftness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Thorns.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Viscosity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfArcana.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/ParchmentScrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/ShardOfOblivion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/HeroSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/Random.h"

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
const char* const kWarriorShieldName =
	"com.shatteredpixel.shatteredpixeldungeon.items.BrokenSeal$WarriorShield";
// HolyWard.HolyArmBuff.class (HolyWard.java:70).
const char* const kHolyArmBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"HolyWard$HolyArmBuff";
// AuraOfProtection.AuraBuff.class (Armor.java:825).
const char* const kAuraBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"AuraOfProtection$AuraBuff";
// LifeLinkSpell.LifeLinkSpellBuff.class (Armor.java:826).
const char* const kLifeLinkSpellBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"LifeLinkSpell$LifeLinkSpellBuff";
// Momentum.class (Armor.java:424).
const char* const kMomentumName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Momentum";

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

// Static-archive linkage anchors (GrippingTrap.cpp's kLinkCripple pattern):
// every armour piece lives in its own TU whose only global effect is its
// SPD_REGISTER_CLASS initializer. A static library drops an archive member
// that no one references, and the registry then refuses the class by name.
// These never-called thunks supply the missing constructor references; the
// volatile reads in the Armor constructor stop the optimiser from discarding
// them ([[maybe_unused]] or a plain (void) is dropped at -O2).
spd::Ref<LeatherArmor> (*volatile const kLinkLeatherArmor)() = []() {
	return spd::makeRef<LeatherArmor>();
};
spd::Ref<MailArmor> (*volatile const kLinkMailArmor)() = []() {
	return spd::makeRef<MailArmor>();
};
spd::Ref<ScaleArmor> (*volatile const kLinkScaleArmor)() = []() {
	return spd::makeRef<ScaleArmor>();
};
spd::Ref<PlateArmor> (*volatile const kLinkPlateArmor)() = []() {
	return spd::makeRef<PlateArmor>();
};
spd::Ref<WarriorArmor> (*volatile const kLinkWarriorArmor)() = []() {
	return spd::makeRef<WarriorArmor>();
};
spd::Ref<MageArmor> (*volatile const kLinkMageArmor)() = []() {
	return spd::makeRef<MageArmor>();
};
spd::Ref<RogueArmor> (*volatile const kLinkRogueArmor)() = []() {
	return spd::makeRef<RogueArmor>();
};
spd::Ref<HuntressArmor> (*volatile const kLinkHuntressArmor)() = []() {
	return spd::makeRef<HuntressArmor>();
};
spd::Ref<DuelistArmor> (*volatile const kLinkDuelistArmor)() = []() {
	return spd::makeRef<DuelistArmor>();
};
spd::Ref<ClericArmor> (*volatile const kLinkClericArmor)() = []() {
	return spd::makeRef<ClericArmor>();
};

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
	// Linker anchors, not calls: see kLinkLeatherArmor.
	(void)kLinkLeatherArmor;
	(void)kLinkMailArmor;
	(void)kLinkScaleArmor;
	(void)kLinkPlateArmor;
	(void)kLinkWarriorArmor;
	(void)kLinkMageArmor;
	(void)kLinkRogueArmor;
	(void)kLinkHuntressArmor;
	(void)kLinkDuelistArmor;
	(void)kLinkClericArmor;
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
	// Java: bundle.put(SEAL, seal) -- a null seal writes nothing.
	bundle.putBundlable(SEAL, seal.get());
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
	seal = rawSeal != nullptr
	           ? spd::Ref<BrokenSeal>(static_cast<BrokenSeal*>(rawSeal))
	           : nullptr;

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
		const spd::Ref<BrokenSeal> detaching = detachSeal();
		// Java: GLog.i(Messages.get(Armor.class, "detach_seal"));
		utils::GLog::i(messages::Messages::get(staticMessageClass(),
		                                      "detach_seal"));
		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Armor::execute(DETACH): hero is null (Java NPE'd at "
				"hero.sprite, Armor.java:193)");
		}
		// Java: hero.sprite.operate(hero.pos);
		if (hero->sprite != nullptr) {
			hero->sprite->operate(hero->pos);
		}
		// Java: if (!detaching.collect()) Dungeon.level.drop(detaching, hero.pos);
		if (!detaching->collect()) {
			if (Dungeon::level == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"Armor::execute(DETACH): Dungeon.level is null (Java "
					"NPE'd at Dungeon.level.drop, Armor.java:195)");
			}
			Dungeon::level->drop(detaching, hero->pos);
		}
		Item::updateQuickslot();
	}
}

// Java (:201-212).
bool Armor::collect(bags::Bag* container) {
	if (EquipableItem::collect(container)) {
		if (Dungeon::hero != nullptr && Dungeon::hero->isAlive() &&
		    isIdentified() && glyph != nullptr) {
			// Java: Catalog.setSeen(glyph.getClass()) and
			// Statistics.itemTypesDiscovered.add(glyph.getClass()). The
			// Class object is the registry entry in this port (-fno-rtti); a
			// missing entry can only mean the registry was cleared, so it is
			// guarded and reported like Armor::identify's lookup.
			const spd::Class* const cls =
				spd::findClass(glyph->javaClassName());
			if (cls == nullptr) {
				spd::javaLog(
					"Armor::collect: no C++ class registered for %s",
					glyph->javaClassName());
			} else {
				journal::Catalog::setSeen(cls);
				Statistics::itemTypesDiscovered.add(cls);
			}
		}
		return true;
	}
	return false;
}

// Java (:214-221).
Item& Armor::identify(bool byHero) {
	if (glyph != nullptr && byHero && Dungeon::hero != nullptr &&
	    Dungeon::hero->isAlive()) {
		// Java: Catalog.setSeen(glyph.getClass()) and
		// Statistics.itemTypesDiscovered.add(glyph.getClass()). The Class
		// object is the registry entry in this port (-fno-rtti); a missing
		// entry can only mean the registry was cleared, so it is guarded and
		// reported like Ring::setKnown's lookup.
		const spd::Class* const cls = spd::findClass(glyph->javaClassName());
		if (cls == nullptr) {
			spd::javaLog("Armor::identify: no C++ class registered for %s",
			             glyph->javaClassName());
		} else {
			journal::Catalog::setSeen(cls);
			Statistics::itemTypesDiscovered.add(cls);
		}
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

namespace {

// Java's anonymous WndOptions subclass in doEquip() (:265-284).
class SealTransferOptions : public windows::WndOptions {
public:
	SealTransferOptions(spd::Ref<watabou::noosa::Image> icon,
	                    const std::string& title,
	                    const std::string& message,
	                    const std::vector<std::string>& options,
	                    spd::Ref<BrokenSeal> seal, spd::Ref<Armor> armor,
	                    spd::Ref<Armor> oldArmor)
	    : WndOptions(icon, title, message, options),
	      seal_(seal),
	      armor_(armor),
	      oldArmor_(oldArmor) {}

	void hide() override {
		// Java: public void hide() { //do nothing, must press button }
	}

protected:
	void onSelect(int index) override {
		WndOptions::onSelect(index);
		if (index == 0) {
			seal_->affixToArmor(armor_.get(), oldArmor_.get());
			armor_->updateQuickslot();
		}
		// Java: super.hide();
		WndOptions::hide();
	}

private:
	spd::Ref<BrokenSeal> seal_;
	spd::Ref<Armor> armor_;
	spd::Ref<Armor> oldArmor_;
};

}  // namespace

// Java (:231-299).
bool Armor::doEquip(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Armor::doEquip: hero is null (Java NPE'd at hero.belongings, "
			"Armor.java:235)");
	}

	// 15/25% chance.
	if (hero->heroClass != actors::hero::HeroClass::CLERIC &&
	    hero->hasTalent(actors::hero::Talent::HOLY_INTUITION) && cursed &&
	    !cursedKnown &&
	    watabou::utils::Random::Int(20) <
	        1 + 2 * hero->pointsInTalent(
	                actors::hero::Talent::HOLY_INTUITION)) {
		cursedKnown = true;
		utils::GLog::p(
			messages::Messages::get(messageClass(), "curse_detected"));
		return false;
	}

	detach(&hero->belongings.backpack);

	const spd::Ref<Armor> oldArmor = hero->belongings.armor_;
	const spd::Ref<Armor> self = std::static_pointer_cast<Armor>(selfRef());
	if (hero->belongings.armor_ == nullptr ||
	    hero->belongings.armor_->doUnequip(hero, true, false)) {

		hero->belongings.armor_ = self;

		cursedKnown = true;
		if (cursed) {
			equipCursed(hero);
			utils::GLog::n(
				messages::Messages::get(staticMessageClass(), "equip_cursed"));
		}

		// Java: ((HeroSprite)hero.sprite).updateArmor(); -- headless has no
		// sprite (Char::sprite policy).
		if (hero->sprite != nullptr) {
			static_cast<actors::sprites::HeroSprite*>(hero->sprite)
				->updateArmor();
		}
		activate(hero);
		actors::hero::talent::onItemEquipped(*hero, *this);
		hero->spend(timeToEquip(hero));

		// Java reads Dungeon.hero here, not the parameter.
		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Armor::doEquip: Dungeon.hero is null (Java NPE'd at "
				"Dungeon.hero.heroClass, Armor.java:261)");
		}
		if (Dungeon::hero->heroClass == actors::hero::HeroClass::WARRIOR &&
		    checkSeal() == nullptr) {
			const spd::Ref<BrokenSeal> seal =
				oldArmor != nullptr ? oldArmor->checkSeal() : nullptr;
			if (seal != nullptr &&
			    (!cursed || (seal->getGlyph() != nullptr &&
			                 seal->getGlyph()->curse()))) {
				scenes::GameScene::show(spd::makeRef<SealTransferOptions>(
					spd::makeRef<sprites::ItemSprite>(
						sprites::ItemSpriteSheet::SEAL),
					messages::Messages::titleCase(seal->trueName()).str(),
					messages::Messages::get(staticMessageClass(),
					                        "seal_transfer")
						.str(),
					std::vector<std::string>{
						messages::Messages::get(staticMessageClass(),
						                        "seal_transfer_yes")
							.str(),
						messages::Messages::get(staticMessageClass(),
						                        "seal_transfer_no")
							.str()},
					seal, self, oldArmor));
			} else {
				hero->next();
			}
		} else {
			hero->next();
		}
		return true;

	} else {

		collect(&hero->belongings.backpack);
		return false;
	}
}

// Java (:301-304).
void Armor::activate(actors::Char* ch) {
	if (seal != nullptr) {
		if (ch == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Armor::activate: ch is null (Java NPE'd at Buff.affect, "
				"Armor.java:303)");
		}
		// Java: Buff.affect(ch, BrokenSeal.WarriorShield.class).setArmor(this);
		// Buff::affect needs the shared owner Java's GC always had.
		const spd::Ref<actors::Char> ref = ch->weak_from_this().lock();
		if (!ref) {
			spd::throwJavaException(
				"IllegalStateException",
				"Armor::activate: unmanaged Char (%s); Buff::affect needs "
				"the shared reference Java's GC always had",
				ch->javaClassName());
		}
		actors::buffs::Buff::affect<BrokenSeal::WarriorShield>(
			ref, kWarriorShieldName)->setArmor(this);
	}
}

// Java (:306-320).
void Armor::affixSeal(spd::Ref<BrokenSeal> seal) {
	if (seal == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Armor::affixSeal with a null seal (Java NPE'd at seal.level(), "
			"Armor.java:308)");
	}
	this->seal = seal;
	if (seal->level() > 0) {
		// doesn't trigger upgrading logic such as affecting curses/glyphs
		const int newLevel = trueLevel() + 1;
		level(newLevel);
		// Badges.validateItemLevelAquired(this): an achievement hook with no
		// game state; Badges is unported, so it is skipped, not faked.
	}
	if (seal->getGlyph() != nullptr) {
		inscribe(seal->getGlyph());
	}
	if (isEquipped(Dungeon::hero.get())) {
		actors::buffs::Buff::affect<BrokenSeal::WarriorShield>(
			Dungeon::hero, kWarriorShieldName)->setArmor(this);
	}
}

// Java (:322-345).
spd::Ref<BrokenSeal> Armor::detachSeal() {
	if (seal == nullptr) {
		return nullptr;
	}

	if (isEquipped(Dungeon::hero.get())) {
		const spd::Ref<BrokenSeal::WarriorShield> sealBuff =
			std::static_pointer_cast<BrokenSeal::WarriorShield>(
				Dungeon::hero->buff(kWarriorShieldName));
		if (sealBuff != nullptr) sealBuff->setArmor(nullptr);
	}

	const spd::Ref<BrokenSeal> detaching = seal;
	seal = nullptr;

	if (detaching->level() > 0) {
		degrade();
	}
	if (detaching->canTransferGlyph()) {
		inscribe(nullptr);
	} else {
		detaching->setGlyph(nullptr);
	}
	return detaching;
}

// Java (:347-349).
spd::Ref<BrokenSeal> Armor::checkSeal() {
	return seal;
}

// Java (:351-368).
bool Armor::doUnequip(actors::hero::Hero* hero, bool collect, bool single) {
	if (EquipableItem::doUnequip(hero, collect, single)) {
		hero->belongings.armor_ = nullptr;

		// Java: ((HeroSprite)hero.sprite).updateArmor();
		if (hero->sprite != nullptr) {
			static_cast<actors::sprites::HeroSprite*>(hero->sprite)
				->updateArmor();
		}

		const spd::Ref<actors::buffs::Buff> sealBuff =
			hero->buff(kWarriorShieldName);
		if (sealBuff != nullptr) {
			static_cast<BrokenSeal::WarriorShield*>(sealBuff.get())
				->setArmor(nullptr);
		}
		return true;
	}
	return false;
}

// Java (:370-373).
bool Armor::isEquipped(actors::hero::Hero* hero) {
	return hero != nullptr && hero->belongings.armor().get() == this;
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

	// Java (:416-418): while Stone measures the owner's evasion the factor is
	// bypassed; otherwise the glyph forces a guaranteed hit.
	if (hasGlyph(kStoneName, &owner) && !glyphs::Stone::testingEvasion()) {
		return 0;
	}

	if (isHero(&owner)) {
		actors::hero::Hero* const hero =
			static_cast<actors::hero::Hero*>(&owner);
		const int aEnc = STRReq() - hero->STR();
		if (aEnc > 0) {
			// Java's compound assignment narrows the double quotient back to
			// float (the speedFactor convention).
			evasion = static_cast<float>(
				static_cast<double>(evasion) /
				spd::Math::pow(1.5, static_cast<double>(aEnc)));
		}
		const spd::Ref<actors::buffs::Buff> momentumBuff =
			owner.buff(kMomentumName);
		if (momentumBuff != nullptr) {
			evasion += static_cast<actors::buffs::Momentum*>(
					   momentumBuff.get())
					   ->evasionBonus(hero->lvl, spd::Math::max(0, -aEnc));
		}
	}

	return evasion + augment.evasionFactor(buffedLvl());
}

// Java (:433-442).
float Armor::speedFactor(actors::Char& owner, float speed) {
	if (isHero(&owner)) {
		const int aEnc =
			STRReq() - static_cast<actors::hero::Hero*>(&owner)->STR();
		if (aEnc > 0) {
			// Java's compound assignment narrows the double quotient back to
			// float (the Weapon::accuracyFactor convention).
			speed = static_cast<float>(
				static_cast<double>(speed) /
				spd::Math::pow(1.2, static_cast<double>(aEnc)));
		}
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
		if (glyph == nullptr) {
			this->inscribe(Glyph::random());
		}
	} else if (glyph != nullptr) {
		// chance to lose harden buff is 10/20/40/80/100% when upgrading from
		// +6/7/8/9/10
		if (glyphHardened) {
			if (level() >= 6 &&
			    static_cast<double>(
				    com::watabou::utils::Random::Float(10.0f)) <
				    spd::Math::pow(2.0, static_cast<double>(level() - 6))) {
				glyphHardened = false;
			}

			// chance to remove curse is a static 33%
		} else if (hasCurseGlyph()) {
			if (com::watabou::utils::Random::Int(3) == 0)
				this->inscribe(nullptr);

			// otherwise chance to lose glyph is 10/20/40/80/100% when
			// upgrading from +4/5/6/7/8
		} else {

			// the chance from +4/5, and then +6 can be set to 0% with
			// metamorphed runic transference
			int lossChanceStart = 4;
			if (Dungeon::hero != nullptr &&
			    Dungeon::hero->heroClass != actors::hero::HeroClass::WARRIOR &&
			    Dungeon::hero->hasTalent(
				    actors::hero::Talent::RUNIC_TRANSFERENCE)) {
				lossChanceStart +=
					1 + Dungeon::hero->pointsInTalent(
					        actors::hero::Talent::RUNIC_TRANSFERENCE);
			}

			if (level() >= lossChanceStart &&
			    static_cast<double>(
				    com::watabou::utils::Random::Float(10.0f)) <
				    spd::Math::pow(
				        2.0, static_cast<double>(level() - 4))) {
				this->inscribe(nullptr);
			}
		}
	}

	cursed = false;

	if (seal != nullptr && seal->level() == 0) {
		seal->upgrade();
	}

	return Item::upgrade();
}

namespace {

// Java passes `attacker` straight into Glyph.proc; a null attacker NPEs
// inside the glyph. C++ cannot dereference it, so the null is refused at the
// same point with the Java site named.
int glyphProc(Armor& armor, Armor::Glyph& glyph, actors::Char* attacker,
              actors::Char* defender, int damage) {
	if (attacker == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Armor::proc: attacker is null (Java NPEs inside the glyph "
			"proc, Armor.java:515)");
	}
	return glyph.proc(armor, *attacker, *defender, damage);
}

// PrismaticImage and ShadowClone.ShadowAlly have no subclasses in the Java
// tree, so the exact-name compare is Java's instanceof (the port's rule).
const char* const kPrismaticImageName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.PrismaticImage";
const char* const kShadowAllyName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.rogue."
	"ShadowClone$ShadowAlly";

}  // namespace

// Java (:497-561). Ported in full: the MagicImmune gate, the trinity glyph
// (BodyForm), the HolyWard branch with its blocking reduction, the ordinary
// glyph/trinity/aura path, and the ID-progress tail.
int Armor::proc(actors::Char* attacker, actors::Char* defender, int damage) {
	if (defender == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Armor::proc: defender is null (Java NPEs at defender.buff, "
			"Armor.java:500)");
	}

	if (defender->buff(kMagicImmuneName) == nullptr) {
		Glyph* trinityGlyph = nullptr;
		// only when it's the hero or a char that uses the hero's armor.
		actors::hero::Hero* const hero = Dungeon::hero.get();
		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Armor::proc: Dungeon.hero is null (Java NPEs at "
				"Dungeon.hero.buff, Armor.java:503)");
		}
		if (hero->buff(kBodyFormBuffName) != nullptr &&
		    (defender == hero ||
		     std::strcmp(defender->javaClassName(), kPrismaticImageName) == 0 ||
		     std::strcmp(defender->javaClassName(), kShadowAllyName) == 0)) {
			const spd::Ref<actors::buffs::Buff> bodyFormBuff =
				hero->buff(kBodyFormBuffName);
			if (!bodyFormBuff->isInstanceOf(kBodyFormBuffName)) {
				spd::throwJavaException(
					"ClassCastException",
					"Armor::proc: %s cannot be cast to "
					"BodyForm$BodyFormBuff",
					bodyFormBuff->javaClassName());
			}
			trinityGlyph =
				static_cast<actors::hero::spells::BodyForm::BodyFormBuff*>(
					bodyFormBuff.get())
					->glyph();
			// Java compares getClass() identity; the port's class identity is
			// the JVM binary name.
			if (glyph != nullptr && trinityGlyph != nullptr &&
			    std::strcmp(trinityGlyph->javaClassName(),
			                glyph->javaClassName()) == 0) {
				trinityGlyph = nullptr;
			}
		}

		if (isHero(defender) &&
		    isEquipped(static_cast<actors::hero::Hero*>(defender)) &&
		    defender->buff(kHolyArmBuffName) != nullptr) {
			if (glyph != nullptr &&
			    (static_cast<actors::hero::Hero*>(defender)->subClass ==
			         actors::hero::HeroSubClass::PALADIN ||
			     hasCurseGlyph())) {
				damage =
					glyphProc(*this, *glyph, attacker, defender, damage);
			}
			if (trinityGlyph != nullptr) {
				damage = glyphProc(*this, *trinityGlyph, attacker, defender,
				                   damage);
			}
			const int blocking =
				static_cast<actors::hero::Hero*>(defender)->subClass ==
						actors::hero::HeroSubClass::PALADIN
					? 3
					: 1;
			damage -= spd::Math::round(
				static_cast<float>(blocking) *
				Glyph::genericProcChanceMultiplier(*defender));
		} else {
			if (glyph != nullptr) {
				damage =
					glyphProc(*this, *glyph, attacker, defender, damage);
			}
			if (trinityGlyph != nullptr) {
				damage = glyphProc(*this, *trinityGlyph, attacker, defender,
				                   damage);
			}
			// so that this effect procs for allies using this armor via aura
			// of protection.
			if (defender->alignment == hero->alignment &&
			    hero->buff(kAuraBuffName) != nullptr &&
			    ((Dungeon::level != nullptr &&
			      Dungeon::level->distance(defender->pos, hero->pos) <= 2) ||
			     defender->buff(kLifeLinkSpellBuffName) != nullptr) &&
			    hero->buff(kHolyArmBuffName) != nullptr) {
				const int blocking =
					hero->subClass == actors::hero::HeroSubClass::PALADIN
						? 3
						: 1;
				damage -= spd::Math::round(
					static_cast<float>(blocking) *
					Glyph::genericProcChanceMultiplier(*defender));
			}
		}
		damage = spd::Math::max(damage, 0);
	}

	// Java (:542-558): ID progress while the hero wears it.
	if (!levelKnown &&
	    defender == Dungeon::hero.get()) {
		const float uses = spd::Math::min(
			availableUsesToID,
			actors::hero::talent::itemIDSpeedFactor(*Dungeon::hero, *this));
		availableUsesToID -= uses;
		usesLeftToID -= uses;
		if (usesLeftToID <= 0) {
			if (items::trinkets::ShardOfOblivion::passiveIDDisabled()) {
				if (usesLeftToID > -1) {
					utils::GLog::p(
						messages::Messages::get(
							items::trinkets::ShardOfOblivion::
								staticMessageClass(),
							"identify_ready"),
						name());
				}
				setIDReady();
			} else {
				// Armor::identify(bool) hides Item::identify(); Java's final
				// Item.identify() delegates to the virtual identify(true),
				// which also records the glyph in the Catalog and Statistics.
				Item::identify();
				utils::GLog::p(messages::Messages::get(staticMessageClass(),
				                                      "identify"));
				Badges::validateItemLevelAquired(*this);
			}
		}
	}

	return damage;
}

// Java (:563-570).
void Armor::onHeroGainExp(float levelPercent, actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Armor::onHeroGainExp: hero is null (Java NPE'd in "
			"Talent.itemIDSpeedFactor, Armor.java:564)");
	}
	levelPercent *= actors::hero::talent::itemIDSpeedFactor(*hero, *this);
	if (!levelKnown && isEquipped(hero) &&
	    availableUsesToID <= static_cast<float>(USES_TO_ID) / 2.0f) {
		// gains enough uses to ID over 0.5 levels
		availableUsesToID =
			spd::Math::min(static_cast<float>(USES_TO_ID) / 2.0f,
			               availableUsesToID +
			                   levelPercent * static_cast<float>(USES_TO_ID));
	}
}

// Java (:572-581):
//   if (isEquipped(Dungeon.hero) && !hasCurseGlyph()
//       && Dungeon.hero.buff(HolyWard.HolyArmBuff.class) != null
//       && (Dungeon.hero.subClass != HeroSubClass.PALADIN || glyph == null))
//       return Messages.get(HolyWard.class, "glyph_name", super.name());
//   return glyph != null && (cursedKnown || !glyph.curse())
//       ? glyph.name(super.name()) : super.name();
// super.name() is Item::name() (EquipableItem does not override it); calling
// it qualified keeps the virtual dispatch from re-entering Armor::name.
spd::String Armor::name() {
	actors::hero::Hero* const hero = Dungeon::hero.get();
	if (isEquipped(hero) && !hasCurseGlyph() &&
	    hero->buff(kHolyArmBuffName) != nullptr &&
	    (hero->subClass != actors::hero::HeroSubClass::PALADIN ||
	     glyph == nullptr)) {
		return messages::Messages::get(
			actors::hero::spells::HolyWard::INSTANCE.messageClass(),
			"glyph_name", Item::name());
	}
	if (glyph != nullptr && (cursedKnown || !glyph->curse())) {
		return glyph->name(Item::name());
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
		if (Dungeon::hero != nullptr &&
		    STRReq() > Dungeon::hero->STR()) {
			info = info + " " +
			       messages::Messages::get(staticMessageClass(), "too_heavy");
		}
	} else {
		info = info + "\n\n" +
		       messages::Messages::get(staticMessageClass(), "avg_absorb",
		                               tier, DRMin(0), DRMax(0), STRReq(0));
		if (Dungeon::hero != nullptr &&
		    STRReq(0) > Dungeon::hero->STR()) {
			info = info + " " +
			       messages::Messages::get(staticMessageClass(),
			                               "probably_too_heavy");
		}
	}

	if (augment == Augment::EVASION) {
		info = info + " " +
		       messages::Messages::get(staticMessageClass(), "evasion");
	} else if (augment == Augment::DEFENSE) {
		info = info + " " +
		       messages::Messages::get(staticMessageClass(), "defense");
	}

	// Java's chain: the holy-glyph text, else the glyph text, else the
	// hardened-without-glyph note.
	if (isEquipped(Dungeon::hero.get()) && !hasCurseGlyph() &&
	    Dungeon::hero->buff(kHolyArmBuffName) != nullptr &&
	    (Dungeon::hero->subClass != actors::hero::HeroSubClass::PALADIN ||
	     glyph == nullptr)) {
		info = info + "\n\n" +
		       messages::Messages::capitalize(messages::Messages::get(
		           staticMessageClass(), "inscribed",
		           messages::Messages::get(
		               actors::hero::spells::HolyWard::INSTANCE.messageClass(),
		               "glyph_name",
		               messages::Messages::get(
		                   Armor::Glyph::staticMessageClass(), "glyph"))));
		info = info + " " +
		       messages::Messages::get(
		           actors::hero::spells::HolyWard::INSTANCE.messageClass(),
		           "glyph_desc");
	} else if (glyph != nullptr && (cursedKnown || !glyph->curse())) {
		info = info + "\n\n" +
		       messages::Messages::capitalize(messages::Messages::get(
		           staticMessageClass(), "inscribed", glyph->name()));
		if (glyphHardened) {
			info = info + " " +
			       messages::Messages::get(staticMessageClass(),
			                               "glyph_hardened");
		}
		info = info + " " + glyph->desc();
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
		info = info + "\n\n" +
		       messages::Messages::get(staticMessageClass(), "seal_attached",
		                               seal->maxShield(tier, level()));
	}

	return info;
}

// Java (:643-651):
//   if (seal == null) return super.emitter();
//   Emitter emitter = new Emitter();
//   emitter.pos(ItemSpriteSheet.film.width(image)/2f + 2f,
//               ItemSpriteSheet.film.height(image)/3f);
//   emitter.fillTarget = false;
//   emitter.pour(Speck.factory( Speck.RED_LIGHT ), 0.6f);
//   return emitter;
// ItemSprite::view(Item) adopts the fresh Emitter (see Item.h), exactly like
// Java's parent group owning an unattached one through the GC.
watabou::noosa::particles::Emitter* Armor::emitter() {
	if (seal == nullptr) return Item::emitter();
	watabou::noosa::particles::Emitter* const emitter =
		new watabou::noosa::particles::Emitter();
	emitter->pos(
		sprites::ItemSpriteSheet::film.width(image()) / 2.0f + 2.0f,
		sprites::ItemSpriteSheet::film.height(image()) / 3.0f);
	emitter->fillTarget = false;
	emitter->pour(effects::Speck::factory(effects::Speck::RED_LIGHT), 0.6f);
	return emitter;
}

// Java (:653-684).
Item& Armor::random() {
	// +0: 75% (3/4)
	// +1: 20% (4/20)
	// +2: 5%  (1/20)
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

	// 30% chance to be cursed
	// 15% chance to be inscribed
	const float effectRoll = com::watabou::utils::Random::Float();
	if (effectRoll <
	    0.3f * trinkets::ParchmentScrap::curseChanceMultiplier()) {
		inscribe(Glyph::randomCurse());
		cursed = true;
	} else if (effectRoll >=
	           1.0f - (0.15f * trinkets::ParchmentScrap::enchantChanceMultiplier())) {
		inscribe();
	}

	com::watabou::utils::Random::popGenerator();

	return *this;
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
	// the hero needs runic transference to actually transfer, but we still
	// attach the glyph here in case they take that talent in the future
	if (seal != nullptr) {
		seal->setGlyph(glyph);
	}
	if (glyph != nullptr && isIdentified() && Dungeon::hero != nullptr &&
	    Dungeon::hero->isAlive() &&
	    Dungeon::hero->belongings.contains(this)) {
		// Java: Catalog.setSeen(glyph.getClass()) and
		// Statistics.itemTypesDiscovered.add(glyph.getClass()); the registry
		// entry is the Class object (-fno-rtti), guarded like Weapon::enchant.
		const spd::Class* const cls = spd::findClass(glyph->javaClassName());
		if (cls == nullptr) {
			spd::javaLog("Armor::inscribe: no C++ class registered for %s",
			             glyph->javaClassName());
		} else {
			journal::Catalog::setSeen(cls);
			Statistics::itemTypesDiscovered.add(cls);
		}
	}
	return *this;
}

// Java (:742-748).
Armor& Armor::inscribe() {
	// Java: Class<? extends Glyph> oldGlyphClass = glyph != null
	//           ? glyph.getClass() : null; Glyph gl = Glyph.random(oldGlyphClass);
	// The null Class in the varargs list removes nothing (Arrays.asList(null)),
	// so the port passes an empty ignore list in that case.
	std::vector<const char*> oldGlyphClass;
	if (glyph != nullptr) {
		oldGlyphClass.push_back(glyph->javaClassName());
	}
	return inscribe(Glyph::random(oldGlyphClass));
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
	if (glyph != nullptr && !glyph->curse() && isHero(owner) &&
	    isEquipped(static_cast<actors::hero::Hero*>(owner)) &&
	    owner->buff(kHolyArmBuffName) != nullptr &&
	    static_cast<actors::hero::Hero*>(owner)->subClass !=
	        actors::hero::HeroSubClass::PALADIN) {
		return false;
	}
	// Java: owner.buff(BodyForm.BodyFormBuff.class) -- read by binary name,
	// then the unchecked Java cast is validated through the buff's own
	// isInstanceOf chain (-fno-rtti).
	const spd::Ref<actors::buffs::Buff> bodyFormBuff =
		owner->buff(kBodyFormBuffName);
	if (bodyFormBuff != nullptr) {
		if (!bodyFormBuff->isInstanceOf(kBodyFormBuffName)) {
			spd::throwJavaException(
				"ClassCastException",
				"Armor::hasGlyph: %s cannot be cast to "
				"BodyForm$BodyFormBuff",
				bodyFormBuff->javaClassName());
		}
		actors::hero::spells::BodyForm::BodyFormBuff& formBuff =
			static_cast<actors::hero::spells::BodyForm::BodyFormBuff&>(
				*bodyFormBuff);
		// Java compares glyph().getClass() with the Class parameter; the
		// port's parameter is the class's JVM binary name (the registry
		// identity), so the exact-name compare is Java's equals().
		const Armor::Glyph* const formGlyph = formBuff.glyph();
		if (formGlyph != nullptr &&
		    std::strcmp(formGlyph->javaClassName(), type) == 0) {
			return true;
		}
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

// Java (:780-790):
//   if (isEquipped(Dungeon.hero) && !hasCurseGlyph()
//       && Dungeon.hero.buff(HolyWard.HolyArmBuff.class) != null
//       && (Dungeon.hero.subClass != HeroSubClass.PALADIN || glyph == null))
//       return HOLY;
//   return glyph != null && (cursedKnown || !glyph.curse())
//       ? glyph.glowing() : null;
// isEquipped()/hasCurseGlyph() are non-const in the port while Java has no
// const; neither mutates, so the calls go through one documented const_cast
// (the Wand.cpp reset precedent). isEquipped(hero) is false for a null hero,
// so Java's short-circuit keeps hero.buff() safe.
const sprites::ItemSprite::Glowing* Armor::glowing() const {
	static const sprites::ItemSprite::Glowing kHoly(0xFFFF00);

	Armor* const self = const_cast<Armor*>(this);
	actors::hero::Hero* const hero = Dungeon::hero.get();
	if (self->isEquipped(hero) && !self->hasCurseGlyph() &&
	    hero->buff(kHolyArmBuffName) != nullptr &&
	    (hero->subClass != actors::hero::HeroSubClass::PALADIN ||
	     glyph == nullptr)) {
		return &kHoly;
	}
	return glyph != nullptr && (cursedKnown || !glyph->curse())
	           ? glyph->glowing()
	           : nullptr;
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

// Java (:794-813): the Class<?>[] content lists, in Java's declaration
// order. Each entry is the JVM binary name -- the -fno-rtti form of Class[].
const std::vector<const char*>& Armor::Glyph::common() {
	static const std::vector<const char*> kCommon = {
		"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs."
		"Obfuscation",
		"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs."
		"Swiftness",
		"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs."
		"Viscosity",
		"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs."
		"Potential"};
	return kCommon;
}

const std::vector<const char*>& Armor::Glyph::uncommon() {
	static const std::vector<const char*> kUncommon = {
		"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs."
		"Brimstone",
		"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Stone",
		"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs."
		"Entanglement",
		"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs."
		"Repulsion",
		"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs."
		"Camouflage",
		"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Flow"};
	return kUncommon;
}

const std::vector<const char*>& Armor::Glyph::rare() {
	static const std::vector<const char*> kRare = {
		"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs."
		"Affection",
		"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs."
		"AntiMagic",
		"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Thorns"};
	return kRare;
}

const std::vector<const char*>& Armor::Glyph::curses() {
	static const std::vector<const char*> kCurses = {
		"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses."
		"AntiEntropy",
		"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses."
		"Corrosion",
		"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses."
		"Displacement",
		"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses."
		"Metabolism",
		"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses."
		"Multiplicity",
		"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.Stench",
		"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses."
		"Overgrowth",
		"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.Bulk"};
	return kCurses;
}

float Armor::Glyph::procChanceMultiplier(actors::Char& defender) {
	return genericProcChanceMultiplier(defender);
}

// Java (:821-831).
float Armor::Glyph::genericProcChanceMultiplier(actors::Char& defender) {
	float multi = rings::RingOfArcana::enchantPowerMultiplier(defender);

	// Java dereferences Dungeon.hero unconditionally in the alignment test.
	actors::hero::Hero* const hero = Dungeon::hero.get();
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Armor$Glyph::genericProcChanceMultiplier: Dungeon.hero is null "
			"(Java NPE'd at Dungeon.hero.alignment, Armor.java:824)");
	}
	if (hero->alignment == defender.alignment &&
	    hero->buff(kAuraBuffName) != nullptr) {
		// Java's || evaluates the level distance first.
		if (Dungeon::level == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Armor$Glyph::genericProcChanceMultiplier: Dungeon.level is "
				"null (Java NPE'd at Dungeon.level.distance, Armor.java:826)");
		}
		if (Dungeon::level->distance(defender.pos, hero->pos) <= 2 ||
		    defender.buff(kLifeLinkSpellBuffName) != nullptr) {
			multi +=
				0.25f +
				0.25f * static_cast<float>(hero->pointsInTalent(
					             actors::hero::Talent::AURA_OF_PROTECTION));
		}
	}

	return multi;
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

namespace {

// Java's Glyph.glowing() is abstract and every concrete glyph (and curse)
// overrides it with a static ItemSprite.Glowing. The concrete classes live in
// their own translation units -- outside this lane's file set -- so the base
// maps their JVM binary names to the same colours here, exactly like
// Item.cpp's glowing registry. The key is Bundlable::javaClassName() (exact
// class identity, like Java's dispatch): not every concrete curse overrides
// isInstanceOf(), so that predicate cannot be the table key.
struct GlyphGlow {
	const char* className;
	const sprites::ItemSprite::Glowing* glow;
};

const std::vector<GlyphGlow>& glyphGlows() {
	// Every colour is the Java class's own static Glowing field.
	using Glow = sprites::ItemSprite::Glowing;
	static const Glow kBlack(0x000000);      // every armor curse's BLACK
	static const Glow kPink(0xFF4488);       // Affection.PINK
	static const Glow kTeal(0x88EEFF);       // AntiMagic.TEAL
	static const Glow kOrange(0xFF4400);     // Brimstone.ORANGE
	static const Glow kGreen(0x448822);      // Camouflage.GREEN
	static const Glow kBrown(0x663300);      // Entanglement.BROWN
	static const Glow kBlue(0x0000FF);       // Flow.BLUE
	static const Glow kGrey(0x888888);       // Obfuscation.GREY
	static const Glow kWhiteSlow(0xFFFFFF, 0.6f);  // Potential.WHITE
	static const Glow kWhite(0xFFFFFF);      // Repulsion.WHITE
	static const Glow kStoneGrey(0x222222);  // Stone.GREY
	static const Glow kYellow(0xFFFF00);     // Swiftness.YELLOW
	static const Glow kRed(0x660022);        // Thorns.RED
	static const Glow kPurple(0x8844CC);     // Viscosity.PURPLE

	static const std::vector<GlyphGlow> table = {
	    {"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs."
	     "Affection",
	     &kPink},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs."
	     "AntiMagic",
	     &kTeal},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs."
	     "Brimstone",
	     &kOrange},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs."
	     "Camouflage",
	     &kGreen},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs."
	     "Entanglement",
	     &kBrown},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs."
	     "Flow",
	     &kBlue},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs."
	     "Obfuscation",
	     &kGrey},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs."
	     "Potential",
	     &kWhiteSlow},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs."
	     "Repulsion",
	     &kWhite},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs."
	     "Stone",
	     &kStoneGrey},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs."
	     "Swiftness",
	     &kYellow},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs."
	     "Thorns",
	     &kRed},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs."
	     "Viscosity",
	     &kPurple},
	    // Armor curses: every one returns its static BLACK.
	    {"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses."
	     "AntiEntropy",
	     &kBlack},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses."
	     "Bulk",
	     &kBlack},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses."
	     "Corrosion",
	     &kBlack},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses."
	     "Displacement",
	     &kBlack},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses."
	     "Metabolism",
	     &kBlack},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses."
	     "Multiplicity",
	     &kBlack},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses."
	     "Overgrowth",
	     &kBlack},
	    {"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses."
	     "Stench",
	     &kBlack},
	};
	return table;
}

}  // namespace

// Java (:860): abstract ItemSprite.Glowing glowing(). See the header for the
// name-table deviation.
const sprites::ItemSprite::Glowing* Armor::Glyph::glowing() const {
	for (const GlyphGlow& entry : glyphGlows()) {
		if (std::strcmp(javaClassName(), entry.className) == 0) {
			return entry.glow;
		}
	}
	return nullptr;
}

void Armor::Glyph::restoreFromBundle(spd::Bundle& bundle) {
	(void)bundle;
}

void Armor::Glyph::storeInBundle(spd::Bundle& bundle) const {
	(void)bundle;
}

namespace {

// Java (:804-808): the 50/40/10 type roll.
const std::vector<float>& glyphTypeChances() {
	static const std::vector<float> kChances = {50.0f, 40.0f, 10.0f};
	return kChances;
}

// Static-archive linkage anchors: glyphs and curses are instantiated only by
// dotted class name through spd::newInstance(), so keep their TUs (and
// SPD_REGISTER_CLASS initializers) in the static archive.
spd::Ref<glyphs::Affection> (*volatile const kLinkAffection)() = []() { return spd::makeRef<glyphs::Affection>(); };
spd::Ref<glyphs::AntiMagic> (*volatile const kLinkAntiMagic)() = []() { return spd::makeRef<glyphs::AntiMagic>(); };
spd::Ref<glyphs::Brimstone> (*volatile const kLinkBrimstone)() = []() { return spd::makeRef<glyphs::Brimstone>(); };
spd::Ref<glyphs::Camouflage> (*volatile const kLinkCamouflage)() = []() { return spd::makeRef<glyphs::Camouflage>(); };
spd::Ref<glyphs::Entanglement> (*volatile const kLinkEntanglement)() = []() { return spd::makeRef<glyphs::Entanglement>(); };
spd::Ref<glyphs::Flow> (*volatile const kLinkFlow)() = []() { return spd::makeRef<glyphs::Flow>(); };
spd::Ref<glyphs::Obfuscation> (*volatile const kLinkObfuscation)() = []() { return spd::makeRef<glyphs::Obfuscation>(); };
spd::Ref<glyphs::Potential> (*volatile const kLinkPotential)() = []() { return spd::makeRef<glyphs::Potential>(); };
spd::Ref<glyphs::Repulsion> (*volatile const kLinkRepulsion)() = []() { return spd::makeRef<glyphs::Repulsion>(); };
spd::Ref<glyphs::Stone> (*volatile const kLinkStone)() = []() { return spd::makeRef<glyphs::Stone>(); };
spd::Ref<glyphs::Swiftness> (*volatile const kLinkSwiftness)() = []() { return spd::makeRef<glyphs::Swiftness>(); };
spd::Ref<glyphs::Thorns> (*volatile const kLinkThorns)() = []() { return spd::makeRef<glyphs::Thorns>(); };
spd::Ref<glyphs::Viscosity> (*volatile const kLinkViscosity)() = []() { return spd::makeRef<glyphs::Viscosity>(); };
spd::Ref<curses::AntiEntropy> (*volatile const kLinkAntiEntropy)() = []() { return spd::makeRef<curses::AntiEntropy>(); };
spd::Ref<curses::Bulk> (*volatile const kLinkBulk)() = []() { return spd::makeRef<curses::Bulk>(); };
spd::Ref<curses::Corrosion> (*volatile const kLinkCorrosion)() = []() { return spd::makeRef<curses::Corrosion>(); };
spd::Ref<curses::Displacement> (*volatile const kLinkDisplacement)() = []() { return spd::makeRef<curses::Displacement>(); };
spd::Ref<curses::Metabolism> (*volatile const kLinkMetabolism)() = []() { return spd::makeRef<curses::Metabolism>(); };
spd::Ref<curses::Multiplicity> (*volatile const kLinkMultiplicity)() = []() { return spd::makeRef<curses::Multiplicity>(); };
spd::Ref<curses::Overgrowth> (*volatile const kLinkOvergrowth)() = []() { return spd::makeRef<curses::Overgrowth>(); };
spd::Ref<curses::Stench> (*volatile const kLinkStench)() = []() { return spd::makeRef<curses::Stench>(); };

// Java: Reflection.newInstance(Random.element(glyphs)). The registry entry is
// the Class object (-fno-rtti) and its factory is the no-arg constructor.
spd::Ref<Armor::Glyph> newGlyph(const std::vector<const char*>& candidates) {
	(void)kLinkAffection; (void)kLinkAntiMagic; (void)kLinkBrimstone;
	(void)kLinkCamouflage; (void)kLinkEntanglement; (void)kLinkFlow;
	(void)kLinkObfuscation; (void)kLinkPotential; (void)kLinkRepulsion;
	(void)kLinkStone; (void)kLinkSwiftness; (void)kLinkThorns;
	(void)kLinkViscosity;
	(void)kLinkAntiEntropy; (void)kLinkBulk; (void)kLinkCorrosion;
	(void)kLinkDisplacement; (void)kLinkMetabolism; (void)kLinkMultiplicity;
	(void)kLinkOvergrowth; (void)kLinkStench;
	const char* const chosen =
		*com::watabou::utils::Random::element(candidates);
	spd::Bundlable* const raw = spd::newInstance(chosen);
	if (raw == nullptr) {
		// Java always has the class; a missing C++ registration is a broken
		// build (or a test link that dropped the translation unit), never data.
		spd::throwJavaException(
			"InstantiationException",
			"Armor$Glyph: no C++ class registered for '%s'", chosen);
	}
	return spd::Ref<Armor::Glyph>(static_cast<Armor::Glyph*>(raw));
}

// Java's random*() shared body: copy the table, remove the ignored classes,
// and either recurse into random() or instantiate a uniform element.
spd::Ref<Armor::Glyph> randomGlyphFrom(
	const std::vector<const char*>& source,
	const std::vector<const char*>& toIgnore) {
	std::vector<const char*> glyphs = source;
	for (const char* const ignore : toIgnore) {
		// Java's varargs array can hold a null Class (Armor::inscribe() passes
		// a possibly-null old class); Arrays.asList(null) removes nothing from
		// a list of real classes.
		if (ignore == nullptr) continue;
		glyphs.erase(
			std::remove_if(glyphs.begin(), glyphs.end(),
			               [ignore](const char* name) {
				               return std::strcmp(name, ignore) == 0;
			               }),
			glyphs.end());
	}
	if (glyphs.empty()) {
		// Java: return random(); -- deliberately WITHOUT toIgnore.
		return Armor::Glyph::random();
	}
	return newGlyph(glyphs);
}

}  // namespace

// Java (:862-872): a 50/40/10 type roll, then the matching table.
spd::Ref<Armor::Glyph> Armor::Glyph::random(
	const std::vector<const char*>& toIgnore) {
	switch (com::watabou::utils::Random::chances(glyphTypeChances())) {
	case 1:
		return randomUncommon(toIgnore);
	case 2:
		return randomRare(toIgnore);
	case 0:
	default:
		return randomCommon(toIgnore);
	}
}

spd::Ref<Armor::Glyph> Armor::Glyph::randomCommon(
	const std::vector<const char*>& toIgnore) {
	return randomGlyphFrom(common(), toIgnore);
}

spd::Ref<Armor::Glyph> Armor::Glyph::randomUncommon(
	const std::vector<const char*>& toIgnore) {
	return randomGlyphFrom(uncommon(), toIgnore);
}

spd::Ref<Armor::Glyph> Armor::Glyph::randomRare(
	const std::vector<const char*>& toIgnore) {
	return randomGlyphFrom(rare(), toIgnore);
}

spd::Ref<Armor::Glyph> Armor::Glyph::randomCurse(
	const std::vector<const char*>& toIgnore) {
	return randomGlyphFrom(curses(), toIgnore);
}

const messages::MessageClass* Armor::Glyph::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kGlyphClass{kGlyphName,
	                                                &kObjectClass};
	return &kGlyphClass;
}

const messages::MessageClass* Armor::Glyph::messageClass() const {
	return staticMessageClass();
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

// Armor stays unregistered on purpose. Java's only constructor is Armor(int
// tier), so the save layer's no-arg factory cannot restore an exact Armor
// instance -- every saved armour is a concrete subclass with its own
// registration. The generated registry's refusing stub for this name is
// therefore unreachable, and forcing a factory (new Armor(0)) would invent a
// tier the save never stored (Armor does not save `tier`).
