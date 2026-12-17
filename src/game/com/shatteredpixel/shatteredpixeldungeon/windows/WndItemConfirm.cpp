// SPD-MCU -- port of Trinity$WndItemConfirm (SPN v4.0.3), implementation.
// WndItemConfirm.h owns the port's scope and its seams.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndItemConfirm.h"

#include <cstring>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/cleric/Trinity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/BodyForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/ClericSpell.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/MindForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/SpiritForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace cleric = actors::hero::abilities::cleric;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"Trinity$WndItemConfirm";
const char* const kTrinity =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"Trinity";
const char* const kMeleeWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"MeleeWeapon";
const char* const kArmor =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor";
const char* const kWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kMissileWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"MissileWeapon";

// Java's blind cast `((MeleeWeapon) item)` (guarded by instanceof above).
items::weapon::melee::MeleeWeapon& asMelee(items::Item& item) {
	return static_cast<items::weapon::melee::MeleeWeapon&>(item);
}

items::armor::Armor& asArmor(items::Item& item) {
	return static_cast<items::armor::Armor&>(item);
}

}  // namespace

// Java (:437-476).
WndItemConfirm::WndItemConfirm(ui::Window* parentWnd,
                               spd::Ref<items::Item> item,
                               items::artifacts::HolyTome& tome,
                               actors::hero::spells::ClericSpell& spell)
    : WndTitledMessage(
          spd::Ref<watabou::noosa::Image>(spd::makeRef<sprites::ItemSprite>(
              item.get())),
          messages::Messages::titleCase(getName(*item)).str(),
          getText(*item).str()) {
	namespace spells = actors::hero::spells;

	std::string text;
	if (&spell == &spells::BodyForm::INSTANCE) {
		text = messages::Messages::get(itemConfirmMessageClass(), "body")
		           .str();
	} else if (&spell == &spells::MindForm::INSTANCE) {
		text = messages::Messages::get(itemConfirmMessageClass(), "mind")
		           .str();
	} else {
		text = messages::Messages::get(itemConfirmMessageClass(), "spirit")
		           .str();
	}

	const spd::Ref<ui::RedButton> btnConfirm =
		ui::RedButton::create(text);
	btnConfirm->setOnClick([this, parentWnd, item, &tome, &spell]() {
		if (parentWnd != nullptr) {
			parentWnd->hide();
		}
		hide();

		// Java (:455-463): write the item into the matching Trinity form.
		const FormSlot slot = formSlotFor(*item);
		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"WndItemConfirm: Dungeon.hero is null (Java NPE'd at "
				"Dungeon.hero.armorAbility, Trinity.java:456)");
		}
		const spd::Ref<actors::hero::abilities::ArmorAbility>& ability =
			Dungeon::hero->armorAbility;
		if (ability == nullptr ||
		    std::strcmp(ability->javaClassName(), kTrinity) != 0) {
			spd::throwJavaException(
				"ClassCastException",
				"WndItemConfirm: Dungeon.hero.armorAbility is %s, not Trinity "
				"(Trinity.java:456)",
				ability == nullptr ? "null" : ability->javaClassName());
		}
		// Java: ((Trinity)Dungeon.hero.armorAbility).bodyForm = ...
		// (:455-463). The downcast is guarded by the class-name test above
		// (-fno-rtti).
		cleric::Trinity& trinity = static_cast<cleric::Trinity&>(*ability);
		switch (slot) {
		case FormSlot::BODY_ENCHANTMENT:
			trinity.setForm(cleric::Trinity::Form::BODY,
			                asMelee(*item).enchantment);
			break;
		case FormSlot::BODY_GLYPH:
			trinity.setForm(cleric::Trinity::Form::BODY,
			                asArmor(*item).glyph);
			break;
		case FormSlot::MIND:
			trinity.setForm(cleric::Trinity::Form::MIND, item);
			break;
		case FormSlot::SPIRIT:
			trinity.setForm(cleric::Trinity::Form::SPIRIT, item);
			break;
		}
		// Java (:464): spell.onSpellCast(tome, Dungeon.hero).
		spell.onSpellCast(tome, *Dungeon::hero);
		// Java (:466-468): the hero's operate animation, Enchanting.show and
		// the TELEPORT sample are sprite/audio-only.
	});
	btnConfirm->setRect(0.0f, static_cast<float>(height()) + 2.0f,
	                    static_cast<float>(width()), 16.0f);
	add(btnConfirm);

	resize(width(), static_cast<int>(btnConfirm->bottom()));
}

// Java's instanceof chain (:455-463).
WndItemConfirm::FormSlot WndItemConfirm::formSlotFor(items::Item& item) {
	if (item.isInstanceOf(kMeleeWeapon)) {
		return FormSlot::BODY_ENCHANTMENT;
	}
	if (item.isInstanceOf(kArmor)) {
		return FormSlot::BODY_GLYPH;
	}
	if (item.isInstanceOf(kWand) || item.isInstanceOf(kMissileWeapon)) {
		return FormSlot::MIND;
	}
	return FormSlot::SPIRIT;
}

// Java (:478-485).
spd::String WndItemConfirm::getName(items::Item& item) {
	if (item.isInstanceOf(kMeleeWeapon)) {
		const spd::Ref<items::weapon::Weapon::Enchantment>& ench =
			asMelee(item).enchantment;
		if (ench == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"WndItemConfirm::getName: the melee weapon has no "
				"enchantment (Trinity.java:480)");
		}
		return ench->name();
	}
	if (item.isInstanceOf(kArmor)) {
		const spd::Ref<items::armor::Armor::Glyph>& glyph = asArmor(item).glyph;
		if (glyph == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"WndItemConfirm::getName: the armor has no glyph "
				"(Trinity.java:482)");
		}
		return glyph->name();
	}
	return item.name();
}

// Java (:487-495): the item's description plus Trinity's use text for its
// class (trinityItemUseText takes the form object where Java takes its Class).
spd::String WndItemConfirm::getText(items::Item& item) {
	if (item.isInstanceOf(kMeleeWeapon)) {
		const spd::Ref<items::weapon::Weapon::Enchantment>& ench =
			asMelee(item).enchantment;
		if (ench == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"WndItemConfirm::getText: the melee weapon has no "
				"enchantment (Trinity.java:489)");
		}
		return ench->desc() + "\n\n" +
		       cleric::Trinity::trinityItemUseText(*ench);
	}
	if (item.isInstanceOf(kArmor)) {
		const spd::Ref<items::armor::Armor::Glyph>& glyph = asArmor(item).glyph;
		if (glyph == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"WndItemConfirm::getText: the armor has no glyph "
				"(Trinity.java:491)");
		}
		return glyph->desc() + "\n\n" +
		       cleric::Trinity::trinityItemUseText(*glyph);
	}
	return item.desc() + "\n\n" + cleric::Trinity::trinityItemUseText(item);
}

const messages::MessageClass* WndItemConfirm::itemConfirmMessageClass() {
	// Java walks WndItemConfirm -> WndTitledMessage -> Window -> Object on a
	// miss; none of those declares its own message resource.
	static const messages::MessageClass kClass{kName, nullptr};
	return &kClass;
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
