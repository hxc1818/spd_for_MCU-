// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// exotic.ScrollOfEnchantment (SPN v4.0.3), implementation.
// ScrollOfEnchantment.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfEnchantment.h"

#include <cstring>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/SpiritBow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndEnchantSelect.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndGlyphSelect.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {
namespace exotic {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfEnchantment";
const char* const kWeaponName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";
const char* const kArmorName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor";
const char* const kSpiritBowName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.SpiritBow";

// The selector hands the scroll a raw Item*, but the windows it opens keep a
// spd::Ref (Java's window pins the object). An unmanaged item cannot supply
// one; refuse loudly instead of constructing a dangling window.
spd::Ref<items::Item> requireManaged(items::Item* item, const char* where) {
	if (item == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ScrollOfEnchantment::%s: item is null (Java NPE'd)", where);
	}
	if (item->weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"ScrollOfEnchantment::%s: unmanaged Item (%s); the window holds "
			"spd::Refs, the ownership Java's GC always had",
			where, item->javaClassName());
	}
	return item->shared_from_this();
}

}  // namespace

bool ScrollOfEnchantment::identifiedByUse = false;
ScrollOfEnchantment::SelectItemHook ScrollOfEnchantment::selectItemHook =
	nullptr;

// Java's instance initializer (:47-53).
ScrollOfEnchantment::ScrollOfEnchantment() {
	icon = sprites::ItemSpriteSheet::Icons::SCROLL_ENCHANT;
	// icon = ItemSpriteSheet.Icons.SCROLL_ENCHANT -- unported asset id.
	unique = true;
	talentFactor = 2.0f;
}

// Test seam (see the header).
void ScrollOfEnchantment::setSelectItemHookForTest(SelectItemHook hook) {
	selectItemHook = hook;
}

// Java (:57-68).
void ScrollOfEnchantment::doRead() {
	if (!isKnown()) {
		// Java's identify() is Item's final no-arg form; Scroll only overrides
		// identify(boolean), which would otherwise hide it here.
		Item::identify();
		if (curUser == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"ScrollOfEnchantment::doRead: curUser is null (Java NPE'd at "
				"curUser.belongings, ScrollOfEnchantment.java:61)");
		}
		// curItem = detach(curUser.belongings.backpack): Item::detach ends in
		// the loud detachAll() stub and there is no Backpack Bag, so the
		// assignment is skipped (the sibling scrolls' policy). Item::execute
		// already set curItem to this scroll for quantity 1.
		identifiedByUse = true;
	} else {
		identifiedByUse = false;
	}

	selectItem();
}

// Java (:70-73).
bool ScrollOfEnchantment::enchantable(Item& item) {
	return (item.isInstanceOf(kWeaponName) ||
	        item.isInstanceOf(kArmorName)) &&
	       (item.isUpgradable() || item.isInstanceOf(kSpiritBowName));
}

// Java (:91-93).
spd::String ScrollOfEnchantment::textPrompt() {
	return messages::Messages::get(messageClass(), "inv_title");
}

// Java (:110-113).
bool ScrollOfEnchantment::itemSelectable(Item& item) {
	return enchantable(item);
}

// Java (:115-170).
void ScrollOfEnchantment::onSelect(Item* item) {
	if (item != nullptr && item->isInstanceOf(kWeaponName)) {
		if (!identifiedByUse) {
			// curItem.detach(curUser.belongings.backpack) -- no Backpack Bag.
		}
		identifiedByUse = false;

		weapon::Weapon& weapon = static_cast<weapon::Weapon&>(*item);
		std::vector<const char*> existing;
		if (weapon.enchantment != nullptr) {
			existing.push_back(weapon.enchantment->javaClassName());
		}
		const spd::Ref<weapon::Weapon::Enchantment> ench0 =
			weapon::Weapon::Enchantment::randomCommon(existing);
		const spd::Ref<weapon::Weapon::Enchantment> ench1 =
			weapon::Weapon::Enchantment::randomUncommon(existing);
		std::vector<const char*> ignore2 = existing;
		ignore2.push_back(ench0->javaClassName());
		ignore2.push_back(ench1->javaClassName());
		const spd::Ref<weapon::Weapon::Enchantment> ench2 =
			weapon::Weapon::Enchantment::random(ignore2);
		// Java: GameScene.show(new WndEnchantSelect(weapon, ench0, ench1,
		// ench2)). The window pins the weapon (a Java reference), so it
		// needs the shared owner. The argument-taking factory records it for
		// PixelScene::restoreWindows().
		const spd::Ref<items::Item> weaponRef =
			requireManaged(item, "onSelect(weapon)");
		scenes::GameScene::show(
		    scenes::PixelScene::makeRestorableWindow<
		        windows::WndEnchantSelect>(
		        std::static_pointer_cast<weapon::Weapon>(weaponRef), ench0,
		        ench1, ench2));
	} else if (item != nullptr && item->isInstanceOf(kArmorName)) {
		if (!identifiedByUse) {
			// curItem.detach(curUser.belongings.backpack) -- no Backpack Bag.
		}
		identifiedByUse = false;

		armor::Armor& armorItem = static_cast<armor::Armor&>(*item);
		std::vector<const char*> existing;
		if (armorItem.glyph != nullptr) {
			existing.push_back(armorItem.glyph->javaClassName());
		}
		const spd::Ref<armor::Armor::Glyph> glyph0 =
			armor::Armor::Glyph::randomCommon(existing);
		const spd::Ref<armor::Armor::Glyph> glyph1 =
			armor::Armor::Glyph::randomUncommon(existing);
		std::vector<const char*> ignore2 = existing;
		ignore2.push_back(glyph0->javaClassName());
		ignore2.push_back(glyph1->javaClassName());
		const spd::Ref<armor::Armor::Glyph> glyph2 =
			armor::Armor::Glyph::random(ignore2);
		// Java: GameScene.show(new WndGlyphSelect(armor, glyph0, glyph1,
		// glyph2)). The window pins the armor, so it needs the shared owner.
		// The argument-taking factory records it for
		// PixelScene::restoreWindows().
		const spd::Ref<items::Item> armorRef =
			requireManaged(item, "onSelect(armor)");
		scenes::GameScene::show(
		    scenes::PixelScene::makeRestorableWindow<windows::WndGlyphSelect>(
		        std::static_pointer_cast<armor::Armor>(armorRef), glyph0,
		        glyph1, glyph2));
	} else if (identifiedByUse) {
		confirmCancelation();
	}
}

// Java WndConfirmCancel.onSelect (:75-87).
void ScrollOfEnchantment::onCancelSelected(int32_t index) {
	switch (index) {
	case 0:
		if (curUser == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"ScrollOfEnchantment::onCancelSelected: curUser is null (Java "
				"NPE'd at curUser.spendAndNext, ScrollOfEnchantment.java:81)");
		}
		curUser->spendAndNext(TIME_TO_READ);
		identifiedByUse = false;
		break;
	case 1:
		selectItem();
		break;
	default:
		// Java's switch has no default: nothing happens.
		break;
	}
}

// Java (:75-87): GameScene.show(new WndOptions(...)).
void ScrollOfEnchantment::confirmCancelation() {
	class WndConfirmCancel : public windows::WndOptions {
	public:
		explicit WndConfirmCancel(ScrollOfEnchantment& scroll)
		    : WndOptions(
		          spd::makeRef<sprites::ItemSprite>(&scroll),
		          messages::Messages::titleCase(scroll.name()).str(),
		          messages::Messages::get(
		              scroll.messageClass(), "warning")
		              .str(),
		          std::vector<std::string>{
		              messages::Messages::get(scroll.messageClass(), "yes")
		                  .str(),
		              messages::Messages::get(scroll.messageClass(), "no")
		                  .str()}),
		      scroll_(scroll) {}

		// Java: public void onBackPressed() {} -- intentionally empty.
		void onBackPressed() override {}

	protected:
		void onSelect(int index) override {
			scroll_.onCancelSelected(index);
		}

	private:
		ScrollOfEnchantment& scroll_;
	};

	scenes::GameScene::show(spd::makeRef<WndConfirmCancel>(*this));
}

// Port-only (see the header): the standalone selector windows are Java's
// nested classes and read Item's protected statics.
spd::Ref<Item> ScrollOfEnchantment::currentItem() {
	return curItem;
}

actors::hero::Hero* ScrollOfEnchantment::currentUser() {
	return curUser;
}

// Java: GameScene.selectItem(itemSelector). The hook replaces the UI.
void ScrollOfEnchantment::selectItem() {
	if (selectItemHook != nullptr) {
		selectItemHook(*this);
		return;
	}

	class Selector : public windows::WndBag::ItemSelector {
	public:
		explicit Selector(ScrollOfEnchantment& scroll) : scroll_(scroll) {}

		std::string textPrompt() override {
			return scroll_.textPrompt().str();
		}

		const spd::Class* preferredBag() override {
			return spd::findClass(
				"com.shatteredpixel.shatteredpixeldungeon.actors.hero."
				"Belongings$Backpack");
		}

		bool itemSelectable(spd::Ref<items::Item> item) override {
			if (item == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"ScrollOfEnchantment::Selector::itemSelectable: item is "
					"null (Java NPE'd in enchantable)");
			}
			return scroll_.itemSelectable(*item);
		}

		void onSelect(spd::Ref<items::Item> item) override {
			scroll_.onSelect(item.get());
		}

	private:
		ScrollOfEnchantment& scroll_;
	};

	scenes::GameScene::selectItem(spd::makeRef<Selector>(*this));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ScrollOfEnchantment::javaClassName() const {
	return kName;
}

const messages::MessageClass* ScrollOfEnchantment::staticMessageClass() {
	static const messages::MessageClass kScrollOfEnchantmentClass{
		kName, ExoticScroll::staticMessageClass()};
	return &kScrollOfEnchantmentClass;
}

const messages::MessageClass* ScrollOfEnchantment::messageClass() const {
	return staticMessageClass();
}

bool ScrollOfEnchantment::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       ExoticScroll::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredScrollOfEnchantment = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfEnchantment",
	ScrollOfEnchantment);

}  // namespace

}  // namespace exotic
}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
