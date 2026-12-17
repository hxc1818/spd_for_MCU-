// SPD-MCU -- port of Trinity$WndUseTrinity (SPN v4.0.3), implementation.
// WndUseTrinity.h owns the port's scope and its seams.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndUseTrinity.h"

#include <cstring>
#include <optional>
#include <string>
#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/BodyForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/MindForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/SpiritForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Enchanting.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindofMisc.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/Artifact.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Crystal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/WornShortsword.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

namespace cleric = actors::hero::abilities::cleric;
namespace spells = actors::hero::spells;
namespace buffs = actors::buffs;
using Char = actors::Char;
using Hero = actors::hero::Hero;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"Trinity$WndUseTrinity";

const char* const kItemsPrefix =
	"com.shatteredpixel.shatteredpixeldungeon.items.";
const char* const kItemName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kWeaponName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";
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

const char* const kBodyFormBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.BodyForm$"
	"BodyFormBuff";
const char* const kSpiritFormBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.SpiritForm$"
	"SpiritFormBuff";
const char* const kMagicImmune =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
const char* const kCrystal =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Crystal";
const char* const kRing =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring";
const char* const kWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kChaliceOfBlood =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.ChaliceOfBlood";
const char* const kArtifact =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.Artifact";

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

// Java's blind casts in the label expressions, made diagnosable. The stored
// form for the BODY slot is either a Weapon.Enchantment or an Armor.Glyph; the
// other slots hold Items. -fno-rtti has no hierarchy metadata on Bundlable, so
// the package prefix is the same downcast aid Trinity.cpp's asItem uses.
spd::String formName(spd::Bundlable& form, bool body) {
	const char* const name = form.javaClassName();
	if (body) {
		if (isEnchantment(name)) {
			return static_cast<items::weapon::Weapon::Enchantment&>(form)
				.name();
		}
		if (isGlyph(name)) {
			return static_cast<items::armor::Armor::Glyph&>(form).name();
		}
	} else {
		items::Item* const item = static_cast<items::Item*>(&form);
		if (item->isInstanceOf(kItemName)) {
			return item->name();
		}
	}
	spd::throwJavaException("ClassCastException",
	                        "WndUseTrinity: %s cannot be cast to the form "
	                        "type the label reads",
	                        name);
}

// Java's blind `(Item)` casts on the mind/spirit forms, guarded by the same
// package/instance tests Trinity.cpp's asItem uses.
items::Item& requireItem(spd::Bundlable& form, const char* where) {
	const char* const name = form.javaClassName();
	if (!startsWith(name, kItemsPrefix)) {
		spd::throwJavaException("ClassCastException",
		                        "%s: %s cannot be cast to Item", where,
		                        name);
	}
	items::Item& item = static_cast<items::Item&>(form);
	if (!item.isInstanceOf(kItemName)) {
		spd::throwJavaException("ClassCastException",
		                        "%s: %s cannot be cast to Item", where,
		                        name);
	}
	return item;
}

const items::Item* itemOrNull(const spd::Bundlable& form) {
	const char* const name = form.javaClassName();
	if (!startsWith(name, kItemsPrefix)) {
		return nullptr;
	}
	const items::Item* const item = static_cast<const items::Item*>(&form);
	if (!item->isInstanceOf(kItemName)) {
		return nullptr;
	}
	return item;
}

Hero& requireHero(const char* where) {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.hero is null", where);
	}
	return *Dungeon::hero;
}

// Dungeon.hero as the Ref<Char> the buff statics take.
spd::Ref<Char> heroRef() {
	return Dungeon::hero;
}

// Java's blind `(Weapon)` cast on belongings.weapon() (guard: instanceof).
items::weapon::Weapon* equippedWeapon(Hero& hero) {
	const spd::Ref<items::KindOfWeapon> wep = hero.belongings.weapon();
	if (wep == nullptr) {
		return nullptr;
	}
	if (!wep->isInstanceOf(kWeaponName)) {
		spd::throwJavaException("ClassCastException",
		                        "WndUseTrinity: %s cannot be cast to Weapon",
		                        wep->javaClassName());
	}
	return static_cast<items::weapon::Weapon*>(wep.get());
}

// Java: MindForm.targetSelector, which is not a CellSelector.Listener in the
// port (its onSelect/prompt are ported pieces of the interface). This adapter
// restores Java's `GameScene.selectCell(mindEffect)` call shape.
class MindSelectorListener : public scenes::CellSelector::Listener {
public:
	explicit MindSelectorListener(spd::Ref<spd::Bundlable> effect) {
		selector_.setEffect(std::move(effect));
	}

	void onSelect(std::optional<int32_t> cell) override {
		selector_.onSelect(cell);
	}

	std::string prompt() override {
		return selector_.prompt().str();
	}

private:
	spells::MindForm::targetSelector selector_;
};

}  // namespace

const messages::MessageClass& WndUseTrinity::wndUseTrinityMessages() {
	// Java walks WndUseTrinity -> WndTitledMessage -> Window -> Object on a
	// miss; none of those declares its own message resource.
	static const messages::MessageClass kClass{kName, nullptr};
	return kClass;
}

// Java (:111-283).
WndUseTrinity::WndUseTrinity(
	actors::hero::abilities::cleric::Trinity& trinity,
	items::armor::ClassArmor& armor)
    : WndTitledMessage(
          spd::Ref<watabou::noosa::Image>(
              spd::makeRef<ui::HeroIcon>(trinity)),
          messages::Messages::titleCase(trinity.name()).str(),
          messages::Messages::get(&wndUseTrinityMessages(), "text").str()) {
	// Java: int top = height;
	int top = height();

	// -- BODY (:118-203) ----------------------------------------------------
	const spd::Ref<spd::Bundlable> bodyForm =
		trinity.formAt(cleric::Trinity::Form::BODY);
	if (bodyForm != nullptr) {
		const char* const formClass = bodyForm->javaClassName();
		const bool enchantment = isEnchantment(formClass);
		const bool glyph = isGlyph(formClass);
		if (!enchantment && !glyph) {
			spd::throwJavaException(
				"ClassCastException",
				"WndUseTrinity: body form %s is neither a Weapon.Enchantment "
				"nor an Armor.Glyph",
				formClass);
		}

		const spd::Ref<ui::RedButton> btnBody = ui::RedButton::create(
			messages::Messages::get(
				&wndUseTrinityMessages(), "body",
				messages::Messages::titleCase(formName(*bodyForm, true)))
				.str() +
				" " +
				cleric::Trinity::trinityItemUseText(*bodyForm).str(),
			6);
		btnBody->setOnClick([this, &armor, bodyForm, formClass,
		                     enchantment]() {
			Hero& hero = requireHero("WndUseTrinity$body");
			if (enchantment) {
				items::weapon::Weapon* const weapon =
					equippedWeapon(hero);
				if (weapon != nullptr && weapon->enchantment != nullptr &&
				    std::strcmp(weapon->enchantment->javaClassName(),
				                formClass) == 0) {
					// Java: GLog.w(Messages.get(Trinity.class,
					// "no_duplicate")) -- message-only.
					hide();
					return;
				}

				const spd::Ref<items::weapon::Weapon::Enchantment> ench =
					std::static_pointer_cast<
						items::weapon::Weapon::Enchantment>(bodyForm);
				buffs::Buff::prolong<spells::BodyForm::BodyFormBuff>(
					heroRef(), kBodyFormBuff,
					static_cast<float>(spells::BodyForm::duration()))
					->setEffect(bodyForm);

				// Crystal is set to 30-60% durability (~10-20 melee weapon
				// uses) based on talent tier.
				if (std::strcmp(formClass, kCrystal) == 0) {
					static_cast<items::weapon::enchantments::Crystal&>(
						*bodyForm)
						.setDurability(
							static_cast<float>(
								spells::BodyForm::duration()) *
							1.5f);
				}

				// Sample.INSTANCE.play(Assets.Sounds.TELEPORT): audio seam.
				const spd::Ref<items::weapon::melee::WornShortsword> w =
					spd::makeRef<items::weapon::melee::WornShortsword>();
				w->enchant(ench);
				effects::Enchanting::show(hero, *w);
				// Dungeon.hero.sprite.operate(Dungeon.hero.pos): sprite.
				hero.spendAndNext(1.0f);
				armor.charge -=
					cleric::Trinity::trinityChargeUsePerEffect(*bodyForm);
				items::Item::updateQuickslot();
				buffs::Invisibility::dispel();
				hide();
			} else {
				const spd::Ref<items::armor::Armor> armorSlot =
					hero.belongings.armor();
				if (armorSlot != nullptr && armorSlot->glyph != nullptr &&
				    std::strcmp(armorSlot->glyph->javaClassName(),
				                formClass) == 0) {
					// GLog.w(no_duplicate) -- message-only.
					hide();
					return;
				}

				const spd::Ref<items::armor::Armor::Glyph> glyph =
					std::static_pointer_cast<items::armor::Armor::Glyph>(
						bodyForm);
				buffs::Buff::prolong<spells::BodyForm::BodyFormBuff>(
					heroRef(), kBodyFormBuff,
					static_cast<float>(spells::BodyForm::duration()))
					->setEffect(bodyForm);
				// Sample TELEPORT: audio seam.
				const spd::Ref<items::armor::ClothArmor> a =
					spd::makeRef<items::armor::ClothArmor>();
				a->inscribe(glyph);
				effects::Enchanting::show(hero, *a);
				// sprite.operate: sprite.
				hero.spendAndNext(1.0f);
				armor.charge -=
					cleric::Trinity::trinityChargeUsePerEffect(*bodyForm);
				items::Item::updateQuickslot();
				buffs::Invisibility::dispel();
				hide();
			}
		});
		btnBody->multiline = true;
		btnBody->setSize(static_cast<float>(width()), 100.0f);
		btnBody->setRect(0.0f, static_cast<float>(top) + 2.0f,
		                 static_cast<float>(width()), btnBody->reqHeight());
		add(btnBody);
		top = static_cast<int>(btnBody->bottom());

		const Hero& hero = requireHero("WndUseTrinity$body enable");
		btnBody->enable(hero.buff(kMagicImmune) == nullptr &&
		                armor.charge >=
		                    cleric::Trinity::trinityChargeUsePerEffect(
		                        *bodyForm));
	}

	// -- MIND (:205-235) ----------------------------------------------------
	const spd::Ref<spd::Bundlable> mindForm =
		trinity.formAt(cleric::Trinity::Form::MIND);
	if (mindForm != nullptr) {
		items::Item& mindItem =
			requireItem(*mindForm, "WndUseTrinity$mind label");
		const spd::Ref<ui::RedButton> btnMind = ui::RedButton::create(
			messages::Messages::get(
				&wndUseTrinityMessages(), "mind",
				messages::Messages::titleCase(mindItem.name()))
				.str() +
				" " +
				cleric::Trinity::trinityItemUseText(*mindForm).str(),
			6);
		btnMind->setOnClick([this, mindForm]() {
			hide();
			const spd::Ref<scenes::CellSelector::Listener> mindEffect =
				spd::makeRef<MindSelectorListener>(mindForm);
			scenes::GameScene::selectCell(mindEffect);
			// Sample TELEPORT: audio seam.
			Hero& hero = requireHero("WndUseTrinity$mind");
			effects::Enchanting::show(
				hero, requireItem(*mindForm, "WndUseTrinity$mind"));
			// Dungeon.hero.sprite.operate: sprite.
			// QuickSlotButton.useTargeting(Dungeon.quickslot.getSlot(armor)):
			// UI, and the quickslot holds a Ref<Item> while the window
			// borrows the armor.
		});
		btnMind->multiline = true;
		btnMind->setSize(static_cast<float>(width()), 100.0f);
		btnMind->setRect(0.0f, static_cast<float>(top) + 2.0f,
		                 static_cast<float>(width()), btnMind->reqHeight());
		add(btnMind);
		top = static_cast<int>(btnMind->bottom());

		btnMind->enable(armor.charge >=
		                cleric::Trinity::trinityChargeUsePerEffect(*mindForm));
		const items::Item* const mind = itemOrNull(*mindForm);
		if (mind != nullptr && mind->isInstanceOf(kWand) &&
		    requireHero("WndUseTrinity$mind enable")
		            .buff(kMagicImmune) != nullptr) {
			btnMind->enable(false);
		}
	}

	// -- SPIRIT (:237-279) --------------------------------------------------
	const spd::Ref<spd::Bundlable> spiritForm =
		trinity.formAt(cleric::Trinity::Form::SPIRIT);
	if (spiritForm != nullptr) {
		items::Item& spiritItem =
			requireItem(*spiritForm, "WndUseTrinity$spirit label");
		const spd::Ref<ui::RedButton> btnSpirit = ui::RedButton::create(
			messages::Messages::get(
				&wndUseTrinityMessages(), "spirit",
				messages::Messages::titleCase(spiritItem.name()))
				.str() +
				" " +
				cleric::Trinity::trinityItemUseText(*spiritForm).str(),
			6);
		btnSpirit->setOnClick([this, &armor, spiritForm]() {
			Hero& hero = requireHero("WndUseTrinity$spirit");
			const char* const formClass = spiritForm->javaClassName();
			const spd::Ref<items::rings::Ring> ring =
				hero.belongings.ring();
			const spd::Ref<items::KindofMisc> misc =
				hero.belongings.misc();
			const spd::Ref<items::artifacts::Artifact> artifact =
				hero.belongings.artifact();
			if ((ring != nullptr &&
			     std::strcmp(ring->javaClassName(), formClass) == 0) ||
			    (misc != nullptr &&
			     std::strcmp(misc->javaClassName(), formClass) == 0) ||
			    (artifact != nullptr &&
			     std::strcmp(artifact->javaClassName(), formClass) == 0)) {
				// GLog.w(no_duplicate) -- message-only.
				hide();
				return;
			}
			buffs::Invisibility::dispel();
			items::Item& item =
				requireItem(*spiritForm, "WndUseTrinity$spirit");
			// Rings and the Chalice specifically get their passive effects
			// for 20 turns.
			if (item.isInstanceOf(kRing) ||
			    std::strcmp(formClass, kChaliceOfBlood) == 0) {
				buffs::Buff::prolong<spells::SpiritForm::SpiritFormBuff>(
					heroRef(), kSpiritFormBuff,
					spells::SpiritForm::SpiritFormBuff::DURATION)
					->setEffect(
						std::static_pointer_cast<items::Item>(spiritForm));
				hero.spendAndNext(1.0f);
			} else {
				if (!item.isInstanceOf(kArtifact)) {
					spd::throwJavaException(
						"ClassCastException",
						"WndUseTrinity: %s cannot be cast to Artifact",
						formClass);
				}
				spells::SpiritForm::applyActiveArtifactEffect(
					armor,
					static_cast<items::artifacts::Artifact&>(item));
				// turn spending is handled within the application of the
				// artifact effect
			}
			// Sample TELEPORT: audio seam.
			effects::Enchanting::show(hero, item);
			// Dungeon.hero.sprite.operate: sprite.
			armor.charge -=
				cleric::Trinity::trinityChargeUsePerEffect(*spiritForm);
			items::Item::updateQuickslot();
			hide();
		});
		if (spiritItem.isInstanceOf(kArtifact)) {
			static_cast<items::artifacts::Artifact&>(spiritItem)
				.resetForTrinity(spells::SpiritForm::artifactLevel());
		}
		btnSpirit->multiline = true;
		btnSpirit->setSize(static_cast<float>(width()), 100.0f);
		btnSpirit->setRect(0.0f, static_cast<float>(top) + 2.0f,
		                   static_cast<float>(width()),
		                   btnSpirit->reqHeight());
		add(btnSpirit);
		top = static_cast<int>(btnSpirit->bottom());

		const Hero& hero = requireHero("WndUseTrinity$spirit enable");
		btnSpirit->enable(hero.buff(kMagicImmune) == nullptr &&
		                  armor.charge >=
		                      cleric::Trinity::trinityChargeUsePerEffect(
		                          *spiritForm));
	}

	resize(width(), top);
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
