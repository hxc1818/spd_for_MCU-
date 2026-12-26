// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndUpgrade.
// See WndUpgrade.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndUpgrade.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfUpgrade.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/MagicalInfusion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Crossbow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Greatshield.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MagesStaff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/RoundShield.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/Tomahawk.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ItemSlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/ColorBlock.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/audio/Sample.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

const messages::MessageClass WND_UPGRADE = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndUpgrade", nullptr};

const char* const WAND =
    "com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const ARMOR =
    "com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor";
const char* const WEAPON =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";
const char* const CROSSBOW =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Crossbow";
const char* const TOMAHAWK =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
    "Tomahawk";
const char* const MELEE_WEAPON =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
    "MeleeWeapon";
const char* const ROUND_SHIELD =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
    "RoundShield";
const char* const GREATSHIELD =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
    "Greatshield";
const char* const MISSILE_WEAPON =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
    "MissileWeapon";
const char* const MAGES_STAFF =
    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
    "MagesStaff";
const char* const RING =
    "com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring";
const char* const SCROLL_OF_UPGRADE =
    "com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
    "ScrollOfUpgrade";
const char* const MAGICAL_INFUSION =
    "com.shatteredpixel.shatteredpixeldungeon.items.spells."
    "MagicalInfusion";

template <class T>
T* as(items::Item* item, const char* javaClassName) {
	return item != nullptr && item->isInstanceOf(javaClassName)
	           ? static_cast<T*>(item)
	           : nullptr;
}

int wrapWidth(const watabou::noosa::BitmapText& text, int screenWidth) {
	const float sx = text.scale.x > 0.0f ? text.scale.x : 1.0f;
	return static_cast<int>(
	    std::lround(static_cast<float>(screenWidth) / sx));
}

void showWindow(const spd::Ref<ui::Window>& w) {
	if (scenes::GameScene::scene != nullptr) {
		scenes::GameScene::show(w);
	} else if (watabou::noosa::Game::scene() != nullptr) {
		watabou::noosa::Game::scene()->addToFront(w);
	}
}

// Java: MagicalInfusion's anonymous WndBag.ItemSelector. The port's
// MagicalInfusion::getSelector() returns the spell itself (InventorySpell
// carries the selector logic), so this adapter forwards to those methods.
// preferredBag() keeps the ItemSelector default: MagicalInfusion never sets
// InventorySpell's protected preferredBag (null in Java too).
class MagicalInfusionSelector : public WndBag::ItemSelector {
public:
	explicit MagicalInfusionSelector(
	    const spd::Ref<items::spells::MagicalInfusion>& spell)
	    : spell_(spell) {
		// Java: getSelector() sets curItem = this as a side effect.
		spell_->getSelector();
	}

	std::string textPrompt() override { return spell_->textPrompt().str(); }

	bool itemSelectable(spd::Ref<items::Item> item) override {
		if (item == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"WndUpgrade::getItemSelector: item is null (Java NPE'd in "
				"usableOnItem)");
		}
		return spell_->itemSelectable(*item);
	}

	void onSelect(spd::Ref<items::Item> item) override {
		spell_->onSelect(item.get());
	}

private:
	spd::Ref<items::spells::MagicalInfusion> spell_;
};

}  // namespace

WndUpgrade::WndUpgrade(spd::Ref<items::Item> upgrader,
                       spd::Ref<items::Item> toUpgrade, bool force)
    : Window(), upgrader_(std::move(upgrader)), force_(force) {
	spd::Ref<TextTitleBar> title = spd::makeRef<TextTitleBar>(
	    messages::Messages::get(&WND_UPGRADE, "title").str());
	title->setRect(0.0f, 0.0f, static_cast<float>(WIDTH), 0.0f);
	add(title);

	int quantity = upgrader_ ? upgrader_->quantity() : 0;
	spd::Ref<items::Item> moreUpgradeItem;
	if (Dungeon::hero && upgrader_) {
		moreUpgradeItem = Dungeon::hero->belongings.getItem(
		    upgrader_->javaClassName());
	}
	if (moreUpgradeItem && moreUpgradeItem != upgrader_) {
		quantity += moreUpgradeItem->quantity();
	}

	std::string mainText =
	    messages::Messages::get(&WND_UPGRADE, "desc").str();
	if (quantity > 1) {
		mainText +=
		    "\n" +
		    messages::Messages::get(&WND_UPGRADE, "remaining", quantity)
		        .str();
	}

	spd::Ref<watabou::noosa::BitmapText> message =
	    scenes::PixelScene::renderTextBlock(std::string(), 6);
	message->maxWidth(wrapWidth(*message, WIDTH));
	message->text(mainText);
	message->x = 0.0f;
	message->y = title->bottom() + static_cast<float>(GAP);
	add(message);

	// *** Computing current and next level to display ***
	int levelFrom = toUpgrade->isIdentified() ? toUpgrade->level() : 0;
	int levelTo = levelFrom + 1;

	items::wands::Wand* toUpgradeWand = as<items::wands::Wand>(toUpgrade.get(), WAND);
	if (toUpgradeWand != nullptr && toUpgradeWand->resinBonus > 0) {
		levelTo--;
	}

	items::weapon::Weapon* toUpgradeWeapon =
	    as<items::weapon::Weapon>(toUpgrade.get(), WEAPON);
	items::armor::Armor* toUpgradeArmor =
	    as<items::armor::Armor>(toUpgrade.get(), ARMOR);

	const bool curseInfused =
	    (toUpgradeWeapon != nullptr &&
	     toUpgradeWeapon->curseInfusionBonus) ||
	    (toUpgradeArmor != nullptr && toUpgradeArmor->curseInfusionBonus) ||
	    (toUpgradeWand != nullptr && toUpgradeWand->curseInfusionBonus);

	if (curseInfused) {
		if (toUpgrade->trueLevel() / 6 <
		    (toUpgrade->trueLevel() + 1) / 6) {
			// New level bracket for the curse infusion bonus.
			levelTo++;
		}
	}

	// *** Sprites, showing item at current level and with +1 ***
	spd::Ref<watabou::noosa::ColorBlock> bg1 =
	    spd::makeRef<watabou::noosa::ColorBlock>(
	        static_cast<float>(ITEMSLOT_SIZE),
	        static_cast<float>(ITEMSLOT_SIZE),
	        static_cast<int>(0x9953564Du));
	bg1->x = COL_2 - static_cast<float>(ITEMSLOT_SIZE) / 2.0f;
	bg1->y = message->y + message->heightScaled() +
	         2.0f * static_cast<float>(GAP);
	add(bg1);

	spd::Ref<watabou::noosa::ColorBlock> bg2 =
	    spd::makeRef<watabou::noosa::ColorBlock>(
	        static_cast<float>(ITEMSLOT_SIZE),
	        static_cast<float>(ITEMSLOT_SIZE),
	        static_cast<int>(0x9953564Du));
	bg2->x = COL_3 - static_cast<float>(ITEMSLOT_SIZE) / 2.0f;
	bg2->y = message->y + message->heightScaled() +
	         2.0f * static_cast<float>(GAP);
	add(bg2);

	if (!toUpgrade->isIdentified()) {
		if (!toUpgrade->cursed && toUpgrade->cursedKnown) {
			bg1->hardlight(1.0f, 1.0f, 2.0f);
			bg2->hardlight(1.0f, 1.0f, 2.0f);
		} else {
			bg1->hardlight(2.0f, 1.0f, 2.0f);
			bg2->hardlight(2.0f, 1.0f, 2.0f);
		}
	} else if (toUpgrade->cursed && toUpgrade->cursedKnown) {
		bg1->hardlight(2.0f, 0.5f, 1.0f);
		bg2->hardlight(2.0f, 0.5f, 1.0f);
	}

	spd::Ref<sprites::ItemSprite> i1 = spd::makeRef<sprites::ItemSprite>();
	i1->view(toUpgrade.get());
	i1->x = COL_2 - i1->width / 2.0f;
	i1->y = bg1->y +
	        (static_cast<float>(ITEMSLOT_SIZE) - i1->height) / 2.0f;
	scenes::PixelScene::align(i1.get());
	add(i1);

	spd::Ref<sprites::ItemSprite> i2 = spd::makeRef<sprites::ItemSprite>();
	i2->view(toUpgrade.get());
	i2->x = COL_3 - i2->width / 2.0f;
	i2->y = i1->y;
	scenes::PixelScene::align(i2.get());
	add(i2);

	// Java BitmapText(PixelScene.pixelFont): the port's embedded font.
	const int smallText = 6;
	spd::Ref<watabou::noosa::BitmapText> t1 =
	    scenes::PixelScene::renderTextBlock(std::string(), smallText);
	spd::Ref<watabou::noosa::BitmapText> t2 =
	    scenes::PixelScene::renderTextBlock(std::string(), smallText);
	if (toUpgrade->isIdentified()) {
		t1->text(levelFrom > 0 ? "+" + std::to_string(levelFrom)
		                       : std::string());
		t1->hardlight(ui::ItemSlot::UPGRADED);
		t2->text("+" + std::to_string(levelTo));
		t2->hardlight(ui::ItemSlot::UPGRADED);

		if (curseInfused) {
			t1->hardlight(ui::ItemSlot::CURSE_INFUSED);
			t2->hardlight(ui::ItemSlot::CURSE_INFUSED);
		}
	} else {
		t1->text("?");
		t2->text("+1?");
		t2->hardlight(ui::ItemSlot::UPGRADED);
	}
	t1->measure();
	t1->x = COL_2 + static_cast<float>(ITEMSLOT_SIZE) / 2.0f -
	        t1->widthScaled();
	t1->y = bg1->y + static_cast<float>(ITEMSLOT_SIZE) - t1->baseLine() -
	        1.0f;
	add(t1);

	t2->measure();
	t2->x = COL_3 + static_cast<float>(ITEMSLOT_SIZE) / 2.0f -
	        t2->widthScaled();
	t2->y = bg2->y + static_cast<float>(ITEMSLOT_SIZE) - t2->baseLine() -
	        1.0f;
	add(t2);

	float bottom = i1->y + static_cast<float>(ITEMSLOT_SIZE);

	// *** Lines for stats, highlighting differences between levels ***

	// Physical damage.
	if (toUpgradeWeapon != nullptr) {
		items::weapon::Weapon::Augment aug = toUpgradeWeapon->augment;
		bottom = fillFields(
		    messages::Messages::get(&WND_UPGRADE, "damage").str(),
		    std::to_string(aug.damageFactor(toUpgradeWeapon->min(levelFrom))) +
		        "-" +
		        std::to_string(
		            aug.damageFactor(toUpgradeWeapon->max(levelFrom))),
		    std::to_string(aug.damageFactor(toUpgradeWeapon->min(levelTo))) +
		        "-" +
		        std::to_string(
		            aug.damageFactor(toUpgradeWeapon->max(levelTo))),
		    bottom);
	}

	items::weapon::melee::Crossbow* crossbow =
	    as<items::weapon::melee::Crossbow>(toUpgrade.get(), CROSSBOW);
	if (crossbow != nullptr) {
		bottom = fillFields(
		    messages::Messages::get(&WND_UPGRADE, "dart_damage").str(),
		    std::to_string(crossbow->dartMin(levelFrom)) + "-" +
		        std::to_string(crossbow->dartMax(levelFrom)),
		    std::to_string(crossbow->dartMin(levelTo)) + "-" +
		        std::to_string(crossbow->dartMax(levelTo)),
		    bottom);
	}

	items::weapon::missiles::Tomahawk* tomahawk =
	    as<items::weapon::missiles::Tomahawk>(toUpgrade.get(), TOMAHAWK);
	if (tomahawk != nullptr) {
		bottom = fillFields(
		    messages::Messages::get(&WND_UPGRADE, "bleeding").str(),
		    std::to_string(std::lround(tomahawk->minBleed(levelFrom))) +
		        "-" +
		        std::to_string(std::lround(tomahawk->maxBleed(levelFrom))),
		    std::to_string(std::lround(tomahawk->minBleed(levelTo))) + "-" +
		        std::to_string(std::lround(tomahawk->maxBleed(levelTo))),
		    bottom);
	}

	items::weapon::melee::MeleeWeapon* melee =
	    as<items::weapon::melee::MeleeWeapon>(toUpgrade.get(), MELEE_WEAPON);
	if (Dungeon::hero &&
	    Dungeon::hero->heroClass == actors::hero::HeroClass::DUELIST &&
	    melee != nullptr &&
	    !melee->upgradeAbilityStat(levelFrom).empty()) {
		bottom = fillFields(
		    messages::Messages::get(toUpgrade->messageClass(),
		                            "upgrade_ability_stat_name")
		        .str(),
		    melee->upgradeAbilityStat(levelFrom).str(),
		    melee->upgradeAbilityStat(levelTo).str(), bottom);
	}

	// Blocking (armor and shields).
	if (toUpgradeArmor != nullptr) {
		items::armor::Armor::Augment aug = toUpgradeArmor->augment;
		(void)aug;
		bottom = fillFields(
		    messages::Messages::get(&WND_UPGRADE, "blocking").str(),
		    std::to_string(toUpgradeArmor->DRMin(levelFrom)) + "-" +
		        std::to_string(toUpgradeArmor->DRMax(levelFrom)),
		    std::to_string(toUpgradeArmor->DRMin(levelTo)) + "-" +
		        std::to_string(toUpgradeArmor->DRMax(levelTo)),
		    bottom);
	} else if (items::weapon::melee::RoundShield* roundShield =
	               as<items::weapon::melee::RoundShield>(toUpgrade.get(),
	                                                     ROUND_SHIELD)) {
		bottom = fillFields(
		    messages::Messages::get(&WND_UPGRADE, "blocking").str(),
		    "0-" + std::to_string(roundShield->DRMax(levelFrom)),
		    "0-" + std::to_string(roundShield->DRMax(levelTo)), bottom);
	} else if (items::weapon::melee::Greatshield* greatShield =
	               as<items::weapon::melee::Greatshield>(toUpgrade.get(),
	                                                     GREATSHIELD)) {
		bottom = fillFields(
		    messages::Messages::get(&WND_UPGRADE, "blocking").str(),
		    "0-" + std::to_string(greatShield->DRMax(levelFrom)),
		    "0-" + std::to_string(greatShield->DRMax(levelTo)), bottom);
	}

	// Weight (strength requirement).
	if (toUpgradeWeapon != nullptr) {
		bottom = fillFields(
		    messages::Messages::get(&WND_UPGRADE, "weight").str(),
		    std::to_string(toUpgradeWeapon->STRReq(levelFrom)),
		    std::to_string(toUpgradeWeapon->STRReq(levelTo)), bottom);
	} else if (toUpgradeArmor != nullptr) {
		bottom = fillFields(
		    messages::Messages::get(&WND_UPGRADE, "weight").str(),
		    std::to_string(toUpgradeArmor->STRReq(levelFrom)),
		    std::to_string(toUpgradeArmor->STRReq(levelTo)), bottom);
	}

	// Durability.
	items::weapon::missiles::MissileWeapon* missile =
	    as<items::weapon::missiles::MissileWeapon>(toUpgrade.get(),
	                                               MISSILE_WEAPON);
	if (missile != nullptr) {
		const int uses1 = static_cast<int>(std::ceil(
		    100.0f / missile->durabilityPerUse(levelFrom)));
		const int uses2 = static_cast<int>(std::ceil(
		    100.0f / missile->durabilityPerUse(levelTo)));
		const char* const kInfinity = "\xE2\x88\x9E";
		bottom = fillFields(
		    messages::Messages::get(&WND_UPGRADE, "durability").str(),
		    uses1 > 100 ? std::string(kInfinity) : std::to_string(uses1),
		    uses2 > 100 ? std::string(kInfinity) : std::to_string(uses2),
		    bottom);

		bottom = fillFields(
		    messages::Messages::get(&WND_UPGRADE, "quantity").str(),
		    std::to_string(toUpgrade->quantity()),
		    std::to_string(missile->defaultQuantity()), bottom);
	}

	// A separate reference for wand properties, so a mage's staff can
	// include them.
	spd::Ref<items::Item> wand = toUpgrade;
	items::weapon::melee::MagesStaff* staff =
	    as<items::weapon::melee::MagesStaff>(toUpgrade.get(), MAGES_STAFF);
	if (staff != nullptr && staff->wandClass() != nullptr &&
	    staff->wandClass()->name != nullptr) {
		// Reflection.newInstance(wandClass) through the save registry.
		if (const spd::Class* wandCls =
		        spd::findClass(staff->wandClass()->name)) {
			if (wandCls->factory != nullptr) {
				spd::Bundlable* made = wandCls->factory();
				wand = spd::Ref<items::Item>(
				    static_cast<items::Item*>(made));
			}
		}
	}

	items::wands::Wand* wandPtr = as<items::wands::Wand>(wand.get(), WAND);
	if (wandPtr != nullptr) {
		if (!wandPtr->upgradeStat1(levelFrom).empty()) {
			bottom = fillFields(
			    messages::Messages::get(wand->messageClass(),
			                            "upgrade_stat_name_1")
			        .str(),
			    wandPtr->upgradeStat1(levelFrom).str(),
			    wandPtr->upgradeStat1(levelTo).str(), bottom);
		}
		if (!wandPtr->upgradeStat2(levelFrom).empty()) {
			bottom = fillFields(
			    messages::Messages::get(wand->messageClass(),
			                            "upgrade_stat_name_2")
			        .str(),
			    wandPtr->upgradeStat2(levelFrom).str(),
			    wandPtr->upgradeStat2(levelTo).str(), bottom);
		}
		if (!wandPtr->upgradeStat3(levelFrom).empty()) {
			bottom = fillFields(
			    messages::Messages::get(wand->messageClass(),
			                            "upgrade_stat_name_3")
			        .str(),
			    wandPtr->upgradeStat3(levelFrom).str(),
			    wandPtr->upgradeStat3(levelTo).str(), bottom);
		}

		// Max charges.
		const int chargeboost =
		    levelFrom + (staff != nullptr ? 1 : 0);
		bottom = fillFields(
		    messages::Messages::get(&WND_UPGRADE, "charges").str(),
		    std::to_string(std::min<int32_t>(
		        10, wandPtr->initialCharges() + chargeboost)),
		    std::to_string(std::min<int32_t>(
		        10, wandPtr->initialCharges() + chargeboost + 1)),
		    bottom);
	}

	// Ring stats.
	items::rings::Ring* ring = as<items::rings::Ring>(toUpgrade.get(), RING);
	if (ring != nullptr && ring->isKnown()) {
		if (!ring->upgradeStat1(levelFrom).empty()) {
			bottom = fillFields(
			    messages::Messages::get(toUpgrade->messageClass(),
			                            "upgrade_stat_name_1")
			        .str(),
			    ring->upgradeStat1(levelFrom).str(),
			    ring->upgradeStat1(levelTo).str(), bottom);
		}
		if (!ring->upgradeStat2(levelFrom).empty()) {
			bottom = fillFields(
			    messages::Messages::get(toUpgrade->messageClass(),
			                            "upgrade_stat_name_2")
			        .str(),
			    ring->upgradeStat2(levelFrom).str(),
			    ring->upgradeStat2(levelTo).str(), bottom);
		}
		if (!ring->upgradeStat3(levelFrom).empty()) {
			bottom = fillFields(
			    messages::Messages::get(toUpgrade->messageClass(),
			                            "upgrade_stat_name_3")
			        .str(),
			    ring->upgradeStat3(levelFrom).str(),
			    ring->upgradeStat3(levelTo).str(), bottom);
		}
	}

	// Visual separators for each column.
	spd::Ref<watabou::noosa::ColorBlock> sep =
	    spd::makeRef<watabou::noosa::ColorBlock>(
	        1.0f, 1.0f, static_cast<int>(0xFF222222u));
	sep->size(1.0f, bottom - (message->y + message->heightScaled()));
	sep->x = static_cast<float>(WIDTH) / 2.0f;
	sep->y = message->y + message->heightScaled() +
	         static_cast<float>(GAP);
	add(sep);

	sep = spd::makeRef<watabou::noosa::ColorBlock>(
	    1.0f, 1.0f, static_cast<int>(0xFF222222u));
	sep->size(1.0f, bottom - (message->y + message->heightScaled()));
	sep->x = 3.0f * static_cast<float>(WIDTH) / 4.0f;
	sep->y = message->y + message->heightScaled() +
	         static_cast<float>(GAP);
	add(sep);

	// *** Extra info texts underneath the stats ***

	if (!toUpgrade->isIdentified()) {
		if (ring != nullptr && !ring->isKnown()) {
			bottom = addMessage(
			    messages::Messages::get(&WND_UPGRADE, "unknown_ring").str(),
			    actors::sprites::CharSprite::WARNING, bottom);
		} else {
			bottom = addMessage(
			    messages::Messages::get(&WND_UPGRADE, "unided").str(),
			    actors::sprites::CharSprite::WARNING, bottom);
		}
	}

	// Enchantment and curse messages.
	if (!upgrader_->isInstanceOf(MAGICAL_INFUSION)) {
		if ((toUpgradeWeapon != nullptr &&
		     toUpgradeWeapon->hasGoodEnchant()) ||
		    (toUpgradeArmor != nullptr &&
		     toUpgradeArmor->hasGoodGlyph())) {
			int lossChance = 0;
			if ((toUpgradeWeapon != nullptr &&
			     toUpgradeWeapon->enchantHardened) ||
			    (toUpgradeArmor != nullptr &&
			     toUpgradeArmor->glyphHardened)) {
				lossChance = std::min(
				    100, 10 * static_cast<int>(std::pow(
				             2.0, static_cast<double>(levelFrom - 6))));
			} else {
				lossChance = std::min(
				    100, 10 * static_cast<int>(std::pow(
				             2.0, static_cast<double>(levelFrom - 4))));
				if (Dungeon::hero &&
				    Dungeon::hero->heroClass !=
				        actors::hero::HeroClass::WARRIOR &&
				    Dungeon::hero->hasTalent(
				        actors::hero::Talent::RUNIC_TRANSFERENCE)) {
					if (levelFrom <
					    5 + Dungeon::hero->pointsInTalent(
					            actors::hero::Talent::
					                RUNIC_TRANSFERENCE)) {
						lossChance = 0;
					}
				}
			}

			if (lossChance >= 10) {
				std::string warn;
				if (toUpgradeWeapon != nullptr) {
					if (toUpgradeWeapon->enchantHardened) {
						warn = messages::Messages::get(
						           &WND_UPGRADE, "harden", lossChance)
						           .str();
					} else {
						warn = messages::Messages::get(
						           &WND_UPGRADE, "enchant", lossChance)
						           .str();
					}
				} else {
					if (toUpgradeArmor->glyphHardened) {
						warn = messages::Messages::get(
						           &WND_UPGRADE, "harden", lossChance)
						           .str();
					} else {
						warn = messages::Messages::get(
						           &WND_UPGRADE, "glyph", lossChance)
						           .str();
					}
				}
				bottom = addMessage(warn, actors::sprites::CharSprite::WARNING,
				                    bottom);
			}
		}

		if ((toUpgrade->cursed ||
		     (toUpgradeWeapon != nullptr &&
		      toUpgradeWeapon->hasCurseEnchant()) ||
		     (toUpgradeArmor != nullptr &&
		      toUpgradeArmor->hasCurseGlyph())) &&
		    toUpgrade->cursedKnown) {
			if ((toUpgrade->cursed && melee != nullptr &&
			     toUpgradeWeapon->hasCurseEnchant()) ||
			    (toUpgradeArmor != nullptr &&
			     toUpgradeArmor->hasCurseGlyph())) {
				bottom = addMessage(
				    messages::Messages::get(&WND_UPGRADE,
				                            "cursed_weaken")
				        .str(),
				    actors::sprites::CharSprite::POSITIVE, bottom);
			} else {
				bottom = addMessage(
				    messages::Messages::get(&WND_UPGRADE, "cursed").str(),
				    actors::sprites::CharSprite::POSITIVE, bottom);
			}

			if (curseInfused) {
				bottom = addMessage(
				    messages::Messages::get(&WND_UPGRADE,
				                            "curse_infusion")
				        .str(),
				    actors::sprites::CharSprite::WARNING, bottom);
			}
		}
	}

	// Arcane resin warning.
	if (toUpgradeWand != nullptr && toUpgradeWand->resinBonus > 0) {
		bottom = addMessage(
		    messages::Messages::get(&WND_UPGRADE, "resin").str(),
		    actors::sprites::CharSprite::WARNING, bottom);
	}

	if (missile != nullptr && missile->extraThrownLeft) {
		bottom = addMessage(
		    messages::Messages::get(&WND_UPGRADE, "thrown_dust").str(),
		    actors::sprites::CharSprite::WARNING, bottom);
	}

	// *** Buttons for confirming/cancelling ***
	btnUpgrade = ui::RedButton::create(
	    messages::Messages::get(&WND_UPGRADE, "upgrade").str());
	btnUpgrade->setOnClick([this, upgrader = upgrader_,
	                        toUpgrade = toUpgrade]() {
		spd::Ref<actors::hero::Hero> hero = Dungeon::hero;
		if (hero) {
			items::scrolls::ScrollOfUpgrade::upgrade(hero.get());
		}

		spd::Ref<items::Item> upgraded = toUpgrade;
		if (items::scrolls::ScrollOfUpgrade* s =
		        as<items::scrolls::ScrollOfUpgrade>(upgrader.get(),
		                                            SCROLL_OF_UPGRADE)) {
			s->readAnimation();
			(void)s->upgradeItem(*toUpgrade);
			// Java: Sample.INSTANCE.play(Assets.Sounds.READ).
			watabou::noosa::Sample::instance().play(Assets::Sounds::READ);
		} else if (items::spells::MagicalInfusion* m =
		               as<items::spells::MagicalInfusion>(
		                   upgrader.get(), MAGICAL_INFUSION)) {
			m->useAnimation();
			(void)m->upgradeItem(*toUpgrade);
		}

		const bool force = force_;
		if (!force && hero) {
			upgrader->detach(&hero->belongings.backpack);
		}
		spd::Ref<items::Item> more =
		    hero ? hero->belongings.getItem(upgrader->javaClassName())
		         : nullptr;

		hide();

		if (more && toUpgrade->isUpgradable()) {
			showWindow(spd::makeRef<WndUpgrade>(more, upgraded, false));
		}
	});
	btnUpgrade->setRect(0.0f,
	                    bottom + 2.0f * static_cast<float>(GAP),
	                    static_cast<float>(WIDTH) / 2.0f, 16.0f);
	add(btnUpgrade);

	btnCancel = ui::RedButton::create(
	    messages::Messages::get(&WND_UPGRADE, "back").str());
	btnCancel->setOnClick([this, upgrader = upgrader_, force = force_]() {
		// Java: hide(); then reShowSelector() on the upgrader. The port
		// copies what it needs first: hide() may destroy this window (and
		// this closure), and the local copies keep the objects alive.
		const spd::Ref<items::Item> up = upgrader;
		hide();
		if (up->isInstanceOf(SCROLL_OF_UPGRADE)) {
			static_cast<items::scrolls::ScrollOfUpgrade*>(up.get())
				->reShowSelector(force);
		} else if (up->isInstanceOf(MAGICAL_INFUSION)) {
			static_cast<items::spells::MagicalInfusion*>(up.get())
				->reShowSelector();
		}
	});
	btnCancel->setRect(btnUpgrade->right() + 1.0f,
	                   bottom + 2.0f * static_cast<float>(GAP),
	                   static_cast<float>(WIDTH) / 2.0f, 16.0f);
	add(btnCancel);

	if (Dungeon::hero) {
		btnUpgrade->enable(Dungeon::hero->ready_);
	} else {
		btnUpgrade->enable(false);
	}

	// upgrader_ (not the constructor parameter, which was moved from).
	btnUpgrade->icon(spd::makeRef<sprites::ItemSprite>(upgrader_.get()));
	btnCancel->icon(ui::get(ui::Icons::EXIT));

	bottom = btnCancel->bottom();

	resize(WIDTH, static_cast<int>(bottom));
}

void WndUpgrade::update() {
	ui::Window::update();
	if (!btnUpgrade) return;
	if (!btnUpgrade->active && Dungeon::hero && Dungeon::hero->ready_) {
		btnUpgrade->enable(true);
	}
}

void WndUpgrade::onBackPressed() {
	// Java: super.onBackPressed(); then the same reShowSelector() tail as the
	// Cancel button. The port copies upgrader/force first because the base
	// call hides (and may destroy) this window.
	const spd::Ref<items::Item> up = upgrader_;
	const bool force = force_;
	ui::Window::onBackPressed();
	if (up->isInstanceOf(SCROLL_OF_UPGRADE)) {
		static_cast<items::scrolls::ScrollOfUpgrade*>(up.get())
			->reShowSelector(force);
	} else if (up->isInstanceOf(MAGICAL_INFUSION)) {
		static_cast<items::spells::MagicalInfusion*>(up.get())
			->reShowSelector();
	}
}

spd::Ref<WndBag::ItemSelector> WndUpgrade::getItemSelector() {
	// Java (:506-513): the upgrader's selector, or null for any other item.
	if (upgrader_ == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"WndUpgrade::getItemSelector: upgrader is null (Java NPE'd at "
			"upgrader instanceof)");
	}
	if (upgrader_->isInstanceOf(SCROLL_OF_UPGRADE)) {
		return static_cast<items::scrolls::ScrollOfUpgrade*>(upgrader_.get())
			->getSelector(force_);
	}
	if (upgrader_->isInstanceOf(MAGICAL_INFUSION)) {
		return spd::makeRef<MagicalInfusionSelector>(
			std::static_pointer_cast<items::spells::MagicalInfusion>(
				upgrader_));
	}
	return nullptr;
}

float WndUpgrade::fillFields(const std::string& title,
                             const std::string& msg1,
                             const std::string& msg2, float bottom) {
	std::string m1 = msg1;
	std::string m2 = msg2;

	// The ~ symbol is more commonly used in Chinese.
	const spd::String lang = messages::Messages::languageCode();
	if (lang.equals("zh") || lang.equals("zh-hant")) {
		m1 = spd::String(m1).replace(u'-', u'~').str();
		m2 = spd::String(m2).replace(u'-', u'~').str();
	}

	spd::Ref<watabou::noosa::BitmapText> ttl =
	    scenes::PixelScene::renderTextBlock(std::string(), 6);
	// Java: ttl.align(RenderedTextBlock.CENTER_ALIGN). BitmapText has no
	// alignment; the position below centres it by measured width instead.
	ttl->maxWidth(wrapWidth(*ttl, WIDTH / 2));
	ttl->text(title);
	ttl->x = COL_1 - ttl->widthScaled() / 2.0f;
	ttl->y = bottom + static_cast<float>(GAP);
	scenes::PixelScene::align(ttl.get());
	add(ttl);

	spd::Ref<watabou::noosa::BitmapText> m1txt =
	    scenes::PixelScene::renderTextBlock(m1, 6);
	m1txt->x = COL_2 - m1txt->widthScaled() / 2.0f;
	m1txt->y = ttl->y;
	scenes::PixelScene::align(m1txt.get());
	add(m1txt);

	spd::Ref<watabou::noosa::BitmapText> m2txt =
	    scenes::PixelScene::renderTextBlock(m2, 6);
	m2txt->x = COL_3 - m2txt->widthScaled() / 2.0f;
	m2txt->y = ttl->y;
	scenes::PixelScene::align(m2txt.get());
	add(m2txt);

	return ttl->y + ttl->heightScaled() + static_cast<float>(GAP);
}

float WndUpgrade::addMessage(const std::string& text, int color,
                             float bottom) {
	spd::Ref<watabou::noosa::BitmapText> message =
	    scenes::PixelScene::renderTextBlock(std::string(), 6);
	message->maxWidth(wrapWidth(*message, WIDTH));
	message->text(text);
	message->x = 0.0f;
	message->y = bottom + static_cast<float>(GAP);
	message->hardlight(color);
	add(message);

	return message->y + message->heightScaled();
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
