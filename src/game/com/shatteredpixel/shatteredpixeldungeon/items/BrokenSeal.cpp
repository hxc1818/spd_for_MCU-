// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.BrokenSeal
// (SPN v4.0.3), implementation. BrokenSeal.h owns the port's scope and the
// stub policy; the bodies cite the Java lines that could drift.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/BrokenSeal.h"

#include <cstring>
#include <string>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/utils/GameMath.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.BrokenSeal";
const char* const kWarriorShieldName =
	"com.shatteredpixel.shatteredpixeldungeon.items.BrokenSeal$WarriorShield";
const char* const kArmorName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor";
const char* const kCombo =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Combo";
const char* const kHoldFast =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.HoldFast";
const char* const kLockedFloor =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LockedFloor";

// Java (:232): private static final String GLYPH = "glyph";
const char* const GLYPH = "glyph";

// Java (:380-382) save keys of WarriorShield.
const char* const COOLDOWN = "cooldown";
const char* const TURNS_SINCE_ENEMIES = "turns_since_enemies";
const char* const INITIAL_SHIELD = "initial_shield";

// Java's Arrays.asList(names).contains(name) on the Class[] tables: class
// identity is the JVM binary name in this port (-fno-rtti).
bool containsName(const std::vector<const char*>& names, const char* name) {
	for (const char* candidate : names) {
		if (std::strcmp(candidate, name) == 0) {
			return true;
		}
	}
	return false;
}

}  // namespace

// Java (:60-68). `image = ItemSpriteSheet.SEAL` is an unported asset id.
BrokenSeal::BrokenSeal() {
	cursedKnown = true;
	levelKnown = true;
	unique = true;
	bones = false;
	defaultAction_ = spd::String(AC_INFO);
}

// Java (:72-85).
bool BrokenSeal::canTransferGlyph() {
	if (glyph == nullptr) {
		return false;
	}
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"BrokenSeal::canTransferGlyph: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.pointsInTalent, BrokenSeal.java:76)");
	}
	const int32_t points = Dungeon::hero->pointsInTalent(
		actors::hero::Talent::RUNIC_TRANSFERENCE);
	if (points == 2) {
		return true;
	} else if (points == 1) {
		const char* const glyphName = glyph->javaClassName();
		return containsName(armor::Armor::Glyph::common(), glyphName) ||
		       containsName(armor::Armor::Glyph::uncommon(), glyphName);
	}
	return false;
}

// Java (:87-93).
spd::Ref<armor::Armor::Glyph> BrokenSeal::getGlyph() {
	return glyph;
}

void BrokenSeal::setGlyph(spd::Ref<armor::Armor::Glyph> glyph) {
	this->glyph = glyph;
}

// Java (:95-98): 5-15, based on equip tier and iron will.
int BrokenSeal::maxShield(int armTier, int armLvl) {
	(void)armLvl;  // Java's signature has the level but the body ignores it.
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"BrokenSeal::maxShield: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.pointsInTalent, BrokenSeal.java:97)");
	}
	return 3 + 2 * armTier +
	       Dungeon::hero->pointsInTalent(actors::hero::Talent::IRON_WILL);
}

// Java (:105-110).
spd::ArrayList<spd::String> BrokenSeal::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Item::actions(hero);
	actions.add(spd::String(AC_AFFIX));
	return actions;
}

// Java (:112-123).
void BrokenSeal::execute(actors::hero::Hero* hero, const spd::String& action) {
	Item::execute(hero, action);
	if (action.equals(AC_AFFIX)) {
		// Java: curItem = this; GameScene.selectItem(armorSelector);
		// Item::execute already set curItem; the selector is UI.
		unportedMethod("BrokenSeal::execute(AFFIX)",
		               "GameScene::selectItem and WndBag::ItemSelector");
	} else if (action.equals(AC_INFO)) {
		// Java: GameScene.show(new WndUseItem(null, this));
		unportedMethod("BrokenSeal::execute(INFO_WINDOW)",
		               "GameScene and WndUseItem");
	}
}

// Java (:125-183).
void BrokenSeal::affixToArmor(armor::Armor* armor, Item* outgoing) {
	if (armor == nullptr) {
		return;
	}

	if (!armor->cursedKnown) {
		// Java: GLog.w(Messages.get(BrokenSeal.class, "unknown_armor"));
		// GLog is unported and this branch changes no state, so it is
		// skipped, not faked.
		return;
	} else if (armor->cursed &&
	           (getGlyph() == nullptr || !getGlyph()->curse())) {
		// Java: GLog.w(Messages.get(BrokenSeal.class, "cursed_armor")); --
		// same log-only branch.
		return;
	} else if (armor->glyph != nullptr && getGlyph() != nullptr &&
	           (canTransferGlyph() ||
	            (outgoing != nullptr && outgoing->isInstanceOf(kName))) &&
	           std::strcmp(armor->glyph->javaClassName(),
	                       getGlyph()->javaClassName()) != 0) {
		// Java shows a WndOptions and does the transfer in its callback
		// (:138-167). The window is UI; the choice it offers is not
		// representable without it.
		unportedMethod("BrokenSeal::affixToArmor(glyph choice)",
		               "GameScene, WndOptions and ItemSprite");
	}

	if (outgoing == this) {
		// Java: detach(Dungeon.hero.belongings.backpack); -- the backpack is
		// the unported Bag (Belongings::backpackItems has no Bag object).
		unportedMethod("BrokenSeal::affixToArmor(detach seal)",
		               "Dungeon.hero.belongings backpack (Bag)");
	} else if (outgoing != nullptr && outgoing->isInstanceOf(kArmorName)) {
		static_cast<armor::Armor*>(outgoing)->detachSeal();
	}

	// Java: GLog.p(...), Dungeon.hero.sprite.operate(...),
	// Sample.INSTANCE.play(Assets.Sounds.UNLOCK) -- GLog, HeroSprite and
	// Sample are unported. The hero dereference itself is Java's NPE.
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"BrokenSeal::affixToArmor: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.sprite, BrokenSeal.java:157)");
	}
	armor->affixSeal(std::static_pointer_cast<BrokenSeal>(selfRef()));
	Dungeon::hero->next();
}

// Java (:185-188).
spd::String BrokenSeal::name() {
	if (glyph != nullptr) {
		return glyph->name(Item::name());
	}
	return Item::name();
}

// Java (:190-198).
spd::String BrokenSeal::info() {
	spd::String info = Item::info();
	if (glyph != nullptr) {
		info = info + "\n\n" +
		       messages::Messages::get(messageClass(), "inscribed",
		                               glyph->name());
		info = info + " " + glyph->desc();
	}
	return info;
}

// Java (:200-204).
bool BrokenSeal::isUpgradable() {
	return level() == 0;
}

// Java (:232-244).
void BrokenSeal::storeInBundle(spd::Bundle& bundle) const {
	Item::storeInBundle(bundle);
	bundle.putBundlable(GLYPH, glyph.get());
}

void BrokenSeal::restoreFromBundle(spd::Bundle& bundle) {
	Item::restoreFromBundle(bundle);
	spd::Bundlable* const rawGlyph = bundle.get(GLYPH);
	glyph = rawGlyph != nullptr
	            ? spd::Ref<armor::Armor::Glyph>(
	                  static_cast<armor::Armor::Glyph*>(rawGlyph))
	            : nullptr;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* BrokenSeal::javaClassName() const {
	return kName;
}

const messages::MessageClass* BrokenSeal::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kBrokenSealClass{kName, &kItemClass};
	return &kBrokenSealClass;
}

const messages::MessageClass* BrokenSeal::messageClass() const {
	return staticMessageClass();
}

bool BrokenSeal::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// WarriorShield (:246-406).
// ---------------------------------------------------------------------------

// Java's instance initializer (:248-253).
BrokenSeal::WarriorShield::WarriorShield() {
	type = buffType::POSITIVE;
	detachesAtZero = false;
	shieldUsePriority = 2;
}

// Java (:263-270).
int32_t BrokenSeal::WarriorShield::icon() {
	if (coolingDown() || shielding() > 0 || cooldown < 0) {
		return ui::BuffIndicator::SEAL_SHIELD;
	}
	return ui::BuffIndicator::NONE;
}

// Java (:272-280).
void BrokenSeal::WarriorShield::tintIcon(watabou::noosa::Image& icon) {
	icon.resetColor();
	if (coolingDown() && shielding() == 0) {
		icon.brightness(0.3f);
	} else if (cooldown < 0) {
		icon.invert();
	}
}

// Java (:282-293).
float BrokenSeal::WarriorShield::iconFadePercent() {
	if (shielding() > 0) {
		return com::watabou::utils::GameMath::gate(
			0.0f, 1.0f - shielding() / (float)initialShield, 1.0f);
	} else if (coolingDown()) {
		return com::watabou::utils::GameMath::gate(
			0.0f, cooldown / (float)COOLDOWN_START, 1.0f);
	} else if (cooldown < 0) {
		return com::watabou::utils::GameMath::gate(
			0.0f, (COOLDOWN_START + cooldown) / (float)COOLDOWN_START, 1.0f);
	}
	return 0.0f;
}

// Java (:295-304).
spd::String BrokenSeal::WarriorShield::iconTextDisplay() {
	if (shielding() > 0) {
		return spd::String(std::to_string(shielding()));
	} else if (coolingDown() || cooldown < 0) {
		return spd::String(std::to_string(cooldown));
	}
	return spd::String();
}

// Java (:306-315).
spd::String BrokenSeal::WarriorShield::desc() {
	if (shielding() > 0) {
		return messages::Messages::get(messageClass(), "desc_active",
		                               shielding(), cooldown);
	} else if (cooldown < 0) {
		return messages::Messages::get(messageClass(),
		                               "desc_negative_cooldown", cooldown);
	}
	return messages::Messages::get(messageClass(), "desc_cooldown", cooldown);
}

// Java (:317-345).
bool BrokenSeal::WarriorShield::act() {
	if (cooldown > 0) {
		// Java: if (cooldown > 0 && Regeneration.regenOn()) cooldown--;
		// Regeneration is unported. Its regenOn() only consults the ported
		// LockedFloor buff: regen is off while a locked floor still has time.
		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"BrokenSeal::WarriorShield::act: Dungeon.hero is null (Java "
				"NPE'd in Regeneration.regenOn, Regeneration.java:116)");
		}
		bool regenOn = true;
		const spd::Ref<actors::buffs::Buff> lock =
			Dungeon::hero->buff(kLockedFloor);
		if (lock != nullptr &&
		    !std::static_pointer_cast<actors::buffs::LockedFloor>(lock)
		         ->regenOn()) {
			regenOn = false;
		}
		if (regenOn) {
			cooldown--;
		}
	}

	if (shielding() > 0) {
		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"BrokenSeal::WarriorShield::act: Dungeon.hero is null (Java "
				"NPE'd at Dungeon.hero.visibleEnemies, BrokenSeal.java:324)");
		}
		if (Dungeon::hero->buff(kCombo) != nullptr) {
			// Java: Dungeon.hero.buff(Combo.class) == null -- Combo is
			// unported, so the branch it would take cannot be evaluated.
			unportedMethod("BrokenSeal::WarriorShield::act", "Combo");
		}
		if (Dungeon::hero->visibleEnemies() == 0) {
			// Java: turnsSinceEnemies += HoldFast.buffDecayFactor(target);
			// With no HoldFast buff attached the factor is exactly 1.
			if (target != nullptr && target->buff(kHoldFast) != nullptr) {
				unportedMethod("BrokenSeal::WarriorShield::act",
				               "HoldFast::buffDecayFactor");
			}
			turnsSinceEnemies += 1.0f;
			if (turnsSinceEnemies >= 5) {
				if (cooldown > 0) {
					const float percentLeft =
						shielding() / (float)initialShield;
					// max of 50% cooldown refund
					cooldown = spd::Math::max(
						0, (int)(cooldown - COOLDOWN_START *
						                        (percentLeft / 2.0f)));
				}
				decShield(shielding());
			}
		} else {
			turnsSinceEnemies = 0;
		}
	}

	if (shielding() <= 0 && maxShield() <= 0 && cooldown == 0) {
		detach();
	}

	spend(TICK);
	return true;
}

// Java (:347-352).
void BrokenSeal::WarriorShield::activate() {
	incShield(maxShield());
	cooldown = spd::Math::max(0, cooldown + COOLDOWN_START);
	turnsSinceEnemies = 0;
	initialShield = maxShield();
}

// Java (:354-356).
bool BrokenSeal::WarriorShield::coolingDown() const {
	return cooldown > 0;
}

// Java (:358-361).
void BrokenSeal::WarriorShield::reduceCooldown(float percentage) {
	cooldown -= spd::Math::round(COOLDOWN_START * percentage);
	cooldown = spd::Math::max(cooldown, -COOLDOWN_START);
}

// Java (:363-365).
void BrokenSeal::WarriorShield::setArmor(armor::Armor* arm) {
	armor = arm;
}

// Java (:367-378).
int BrokenSeal::WarriorShield::maxShield() {
	actors::hero::Hero* const hero =
		target != nullptr ? target->asHero() : nullptr;
	if (hero == nullptr) {
		// Java: ((Hero)target) -- a ClassCastException (or NPE) when the
		// buff is not attached to a hero.
		spd::throwJavaException(
			"ClassCastException",
			"BrokenSeal::WarriorShield::maxShield: target is not a Hero "
			"(BrokenSeal.java:369)");
	}
	// metamorphed iron will logic
	if (hero->heroClass != actors::hero::HeroClass::WARRIOR &&
	    hero->hasTalent(actors::hero::Talent::IRON_WILL)) {
		return hero->pointsInTalent(actors::hero::Talent::IRON_WILL);
	}
	if (armor != nullptr && armor->isEquipped(hero) &&
	    armor->checkSeal() != nullptr) {
		return armor->checkSeal()->maxShield(armor->tier, armor->level());
	}
	return 0;
}

// Java (:380-405).
void BrokenSeal::WarriorShield::storeInBundle(spd::Bundle& bundle) const {
	actors::buffs::ShieldBuff::storeInBundle(bundle);
	bundle.putInt(COOLDOWN, cooldown);
	bundle.putFloat(TURNS_SINCE_ENEMIES, turnsSinceEnemies);
	bundle.putInt(INITIAL_SHIELD, initialShield);
}

void BrokenSeal::WarriorShield::restoreFromBundle(spd::Bundle& bundle) {
	actors::buffs::ShieldBuff::restoreFromBundle(bundle);
	if (bundle.contains(COOLDOWN)) {
		cooldown = bundle.getInt(COOLDOWN);
		turnsSinceEnemies = bundle.getFloat(TURNS_SINCE_ENEMIES);
		initialShield = bundle.getInt(INITIAL_SHIELD);
	} else if (shielding() > 0) {
		// if we have shield from pre-3.1, have it last a bit
		turnsSinceEnemies = -100.0f;
		initialShield = shielding();
	}
}

const char* BrokenSeal::WarriorShield::javaClassName() const {
	return kWarriorShieldName;
}

bool BrokenSeal::WarriorShield::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kWarriorShieldName) == 0 ||
	       actors::buffs::ShieldBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* BrokenSeal::WarriorShield::messageClass() const {
	static const messages::MessageClass kChain{
		kWarriorShieldName, actors::buffs::ShieldBuff::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredSeal = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.BrokenSeal", BrokenSeal);

const bool kRegisteredWarriorShield = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.BrokenSeal$WarriorShield",
	BrokenSeal::WarriorShield);

}  // namespace

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
