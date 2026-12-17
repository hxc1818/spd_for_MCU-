// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.cleric.Trinity (SPN v4.0.3), implementation. The header owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/cleric/Trinity.h"

#include <cstring>
#include <utility>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/BodyForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/MindForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/SpiritForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndUseTrinity.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace abilities {
namespace cleric {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"Trinity";

// Java's save keys (:287-289).
const char* const BODY = "body_form";
const char* const MIND = "mind_form";
const char* const SPIRIT = "spirit_form";

// The -fno-rtti downcast Thief.cpp establishes: a package-prefix check rejects
// the common corrupt case, then Item's own class contract is asked.
const char* const kItemsPrefix =
	"com.shatteredpixel.shatteredpixeldungeon.items.";
const char* const kItemName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";
// Concrete enchantments/curses live in these packages (Weapon.java's nested
// family); concrete glyphs/curses in the armor ones.
const char* const kWeaponEnchantmentsPrefix =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.";
const char* const kWeaponCursesPrefix =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.";
const char* const kArmorGlyphsPrefix =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.";
const char* const kArmorCursesPrefix =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.";

bool startsWith(const char* s, const char* prefix) {
	return std::strncmp(s, prefix, std::strlen(prefix)) == 0;
}

bool isEnchantment(const char* name) {
	return startsWith(name, kWeaponEnchantmentsPrefix) ||
	       startsWith(name, kWeaponCursesPrefix);
}

bool isGlyph(const char* name) {
	return startsWith(name, kArmorGlyphsPrefix) ||
	       startsWith(name, kArmorCursesPrefix);
}

// Java's blind `(Item) mindForm` cast, made diagnosable.
items::Item* asItem(spd::Bundlable& raw, const char* where) {
	if (std::strncmp(raw.javaClassName(), kItemsPrefix,
	                 std::strlen(kItemsPrefix)) != 0) {
		spd::throwJavaException("ClassCastException",
		                        "%s: %s cannot be cast to Item", where,
		                        raw.javaClassName());
	}
	items::Item* const item = static_cast<items::Item*>(&raw);
	if (!item->isInstanceOf(kItemName)) {
		spd::throwJavaException("ClassCastException",
		                        "%s: %s cannot be cast to Item", where,
		                        raw.javaClassName());
	}
	return item;
}

// Java's `X.class.isAssignableFrom(cls)` where cls is the form's class: the
// form object answers through its own isInstanceOf chain (-fno-rtti). A form
// that is not an Item is a Weapon.Enchantment or Armor.Glyph -- the only
// non-Item types the three form slots can hold -- and those are rejected by
// their exact packages BEFORE any Item downcast. Null means "not an Item".
const items::Item* itemOrNull(const spd::Bundlable& form) {
	const char* const name = form.javaClassName();
	if (isEnchantment(name) || isGlyph(name)) {
		return nullptr;
	}
	if (std::strncmp(name, kItemsPrefix, std::strlen(kItemsPrefix)) != 0) {
		return nullptr;
	}
	// Every remaining form-slot class under items. is an Item (the slot
	// invariant), so the downcast is valid; isInstanceOf re-checks it.
	const items::Item* const item =
		static_cast<const items::Item*>(&form);
	if (!item->isInstanceOf(kItemName)) {
		return nullptr;
	}
	return item;
}

bool inList(const std::vector<const char*>& list, const char* name) {
	for (const char* entry : list) {
		if (std::strcmp(entry, name) == 0) {
			return true;
		}
	}
	return false;
}

// Java's cls.getSimpleName(): after the last '.' (or '$' for a nested class).
const char* simpleName(const char* javaName) {
	const char* cut = std::strrchr(javaName, '.');
	const char* const dollar = std::strrchr(javaName, '$');
	if (dollar != nullptr && (cut == nullptr || dollar > cut)) {
		cut = dollar;
	}
	return cut != nullptr ? cut + 1 : javaName;
}

// Messages.get(Trinity.class, ...) in the static helpers: messageClass() is
// non-static, and every key these helpers ask for lives in Trinity's own
// bundle, so the ArmorAbility link (which has none of them) is irrelevant to
// the lookup.
const messages::MessageClass* trinityClass() {
	static const messages::MessageClass kTrinity{kName, nullptr};
	return &kTrinity;
}

Hero& requireHero(const char* where) {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.hero is null", where);
	}
	return *Dungeon::hero;
}

// The concrete classes the charge table compares by identity
// (Trinity.java:518-521, :547-556). Names, not instances: Java compares Class
// objects and these are the registry's exact binary names.
const char* const kWandOfFireblast =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfFireblast";
const char* const kWandOfRegrowth =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfRegrowth";
const char* const kDriedRose =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.DriedRose";
const char* const kUnstableSpellbook =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"UnstableSpellbook";
const char* const kSkeletonKey =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.SkeletonKey";
const char* const kEtherealChains =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.EtherealChains";
const char* const kTalismanOfForesight =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TalismanOfForesight";
const char* const kTimekeepersHourglass =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TimekeepersHourglass";
const char* const kMissileWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"MissileWeapon";
const char* const kWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kRing =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring";
const char* const kArtifact =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.Artifact";

}  // namespace

// Java's instance initializer (:82-84).
Trinity::Trinity() {
	baseChargeUse = 25.0f;
}

// Java (:90-99). The no-imbue branch is a GLog message (GLog unported,
// skipped); the other branch shows WndUseTrinity.
void Trinity::activate(items::armor::ClassArmor& armor, Hero& hero,
                       int32_t target) {
	(void)hero;
	(void)target;

	if (bodyForm == nullptr && mindForm == nullptr && spiritForm == nullptr) {
		// Java: GLog.w(Messages.get(this, "no_imbue")); -- message-only
		// branch, control flow kept (Mageroyal precedent).
	} else {
		// Java: GameScene.show(new WndUseTrinity(armor));
		scenes::GameScene::show(
			spd::makeRef<windows::WndUseTrinity>(*this, armor));
	}
}

// Java (:101-107): the mind form's own targeting position, else the base's.
int32_t Trinity::targetedPos(Char& user, int32_t dst) {
	if (mindForm != nullptr) {
		Hero* const userHero = user.asHero();
		if (userHero == nullptr) {
			// Java: (Hero) user -- ClassCastException for a non-hero.
			spd::throwJavaException(
				"ClassCastException",
				"Trinity::targetedPos(): %s cannot be cast to Hero",
				user.javaClassName());
		}
		items::Item* const item = asItem(*mindForm, "Trinity::targetedPos");
		// Java: ((Item)mindForm).targetingPos((Hero)user, dst).
		// TODO(Wave 43 lane C): Wand::targetingPos is still a loud stub in
		// items/wands/Wand.cpp even though Ballistica is ported; that file is
		// outside this lane's scope.
		return item->targetingPos(userHero, dst);
	}
	return ArmorAbility::targetedPos(user, dst);
}

// Java (:312-315), declaration order.
std::vector<Talent> Trinity::talents() {
	return {Talent::BODY_FORM, Talent::MIND_FORM, Talent::SPIRIT_FORM,
	        Talent::HEROIC_ENERGY};
}

// ---------------------------------------------------------------------------
// Trinity's use text and charge table (:499-560).
// ---------------------------------------------------------------------------

// Java: public static String trinityItemUseText(Class<?> cls) (:499-531).
spd::String Trinity::trinityItemUseText(const spd::Bundlable& form) {
	const float chargeUse = trinityChargeUsePerEffect(form);
	const char* const name = form.javaClassName();
	const items::Item* const item = itemOrNull(form);
	const spd::String chargeText =
		messages::Messages::decimalFormat("#.##",
		                                  static_cast<double>(chargeUse));

	if (item == nullptr) {
		// Java: Weapon.Enchantment or Armor.Glyph.
		if (inList(items::weapon::Weapon::Enchantment::rare(), name) ||
		    inList(items::armor::Armor::Glyph::rare(), name)) {
			return messages::Messages::get(trinityClass(),
			                               "rare_ench_glyph_use",
			                               spells::BodyForm::duration(),
			                               chargeText);
		}
		return messages::Messages::get(trinityClass(), "ench_glyph_use",
		                               spells::BodyForm::duration(),
		                               chargeText);
	}
	if (item->isInstanceOf(kMissileWeapon)) {
		return messages::Messages::get(trinityClass(), "thrown_use",
		                               spells::MindForm::itemLevel(),
		                               chargeText);
	}
	if (item->isInstanceOf(kWand)) {
		if (std::strcmp(name, kWandOfFireblast) == 0 ||
		    std::strcmp(name, kWandOfRegrowth) == 0) {
			return messages::Messages::get(trinityClass(),
			                               "wand_multi_use",
			                               spells::MindForm::itemLevel(),
			                               chargeText);
		}
		return messages::Messages::get(trinityClass(), "wand_use",
		                               spells::MindForm::itemLevel(),
		                               chargeText);
	}
	if (item->isInstanceOf(kRing)) {
		return messages::Messages::get(trinityClass(), "ring_use",
		                               spells::SpiritForm::ringLevel(),
		                               chargeText);
	}
	if (item->isInstanceOf(kArtifact)) {
		return messages::Messages::get(
			trinityClass(), spd::String(simpleName(name)) + "_use",
			spells::SpiritForm::artifactLevel(), chargeText);
	}
	return "error!";
}

// Java: public static float trinityChargeUsePerEffect(Class<?> cls)
// (:533-560).
float Trinity::trinityChargeUsePerEffect(const spd::Bundlable& form) {
	Hero& hero = requireHero("Trinity::trinityChargeUsePerEffect");
	if (hero.armorAbility == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Trinity::trinityChargeUsePerEffect: Dungeon.hero.armorAbility "
			"is null (Trinity.java:534)");
	}
	const float chargeUse = hero.armorAbility->chargeUse(hero);
	const char* const name = form.javaClassName();
	const items::Item* const item = itemOrNull(form);

	if (item == nullptr) {
		if (inList(items::weapon::Weapon::Enchantment::rare(), name) ||
		    inList(items::armor::Armor::Glyph::rare(), name)) {
			return 2 * chargeUse;  // 50 charge
		}
	}
	if (std::strcmp(name, kWandOfFireblast) == 0 ||
	    std::strcmp(name, kWandOfRegrowth) == 0) {
		return 2 * chargeUse;
	}
	if (item != nullptr && item->isInstanceOf(kArtifact)) {
		if (std::strcmp(name, kDriedRose) == 0 ||
		    std::strcmp(name, kUnstableSpellbook) == 0 ||
		    std::strcmp(name, kSkeletonKey) == 0) {
			return 2 * chargeUse;  // 50 charge
		}
		if (std::strcmp(name, kEtherealChains) == 0 ||
		    std::strcmp(name, kTalismanOfForesight) == 0 ||
		    std::strcmp(name, kTimekeepersHourglass) == 0) {
			return 1.4f * chargeUse;  // 35 charge
		}
	}
	// all other effects are standard charge use, 25 at base
	return chargeUse;
}

// Java (:291-305), Java's exact conditionals.
void Trinity::storeInBundle(spd::Bundle& bundle) const {
	ArmorAbility::storeInBundle(bundle);
	if (bodyForm != nullptr) {
		bundle.putBundlable(BODY, bodyForm.get());
	}
	if (mindForm != nullptr) {
		bundle.putBundlable(MIND, mindForm.get());
	}
	if (spiritForm != nullptr) {
		bundle.putBundlable(SPIRIT, spiritForm.get());
	}
}

void Trinity::restoreFromBundle(spd::Bundle& bundle) {
	ArmorAbility::restoreFromBundle(bundle);
	if (bundle.contains(BODY)) {
		spd::Bundlable* const raw = bundle.get(BODY);
		bodyForm = raw != nullptr ? spd::Ref<spd::Bundlable>(raw) : nullptr;
	}
	if (bundle.contains(MIND)) {
		spd::Bundlable* const raw = bundle.get(MIND);
		mindForm = raw != nullptr ? spd::Ref<spd::Bundlable>(raw) : nullptr;
	}
	if (bundle.contains(SPIRIT)) {
		spd::Bundlable* const raw = bundle.get(SPIRIT);
		spiritForm = raw != nullptr ? spd::Ref<spd::Bundlable>(raw) : nullptr;
	}
}

const messages::MessageClass* Trinity::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            ArmorAbility::messageClass()};
	return &kChain;
}

// Java (:307-310).
int32_t Trinity::icon() {
	return ui::HeroIcon::TRINITY;
}

// Port-only accessors for the private form fields, see Trinity.h.
spd::Ref<spd::Bundlable> Trinity::formAt(Form form) const {
	switch (form) {
	case Form::BODY:
		return bodyForm;
	case Form::MIND:
		return mindForm;
	case Form::SPIRIT:
		return spiritForm;
	}
	return nullptr;
}

void Trinity::setForm(Form form, spd::Ref<spd::Bundlable> value) {
	switch (form) {
	case Form::BODY:
		bodyForm = std::move(value);
		break;
	case Form::MIND:
		mindForm = std::move(value);
		break;
	case Form::SPIRIT:
		spiritForm = std::move(value);
		break;
	}
}

// Java's getClass().getName() for this concrete ability.
const char* Trinity::javaClassName() const {
	return kName;
}

// ---------------------------------------------------------------------------
// Registry: the ability under its JVM binary name.
// ---------------------------------------------------------------------------

namespace {

const bool kRegisteredTrinity = SPD_REGISTER_CLASS(kName, Trinity);

}  // namespace

}  // namespace cleric
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
