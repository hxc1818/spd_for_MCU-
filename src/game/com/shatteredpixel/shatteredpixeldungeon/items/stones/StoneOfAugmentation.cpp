// SPD-MCU -- port of ...items.stones.StoneOfAugmentation. See
// StoneOfAugmentation.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfAugmentation.h"

#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfUpgrade.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfEnchantment.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace stones {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfAugmentation";

const char* const kBackpackName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Belongings$Backpack";

}  // namespace

// Java (:43-46). image = ItemSpriteSheet.STONE_AUGMENTATION is an unported
// asset id.
StoneOfAugmentation::StoneOfAugmentation() {
	image_ = sprites::ItemSpriteSheet::STONE_AUGMENTATION;
	preferredBag = spd::findClass(kBackpackName);
}

// Java (:48-51): return ScrollOfEnchantment.enchantable(item);
bool StoneOfAugmentation::usableOnItem(Item& item) const {
	return scrolls::exotic::ScrollOfEnchantment::enchantable(item);
}

// Java (:53-58): GameScene.show(new WndAugment(item));
void StoneOfAugmentation::onItemSelected(Item& item) {
	if (scenes::GameScene::scene == nullptr) {
		unportedMethod("StoneOfAugmentation::onItemSelected",
		               "WndAugment (the augment-choosing window)");
	}
	const spd::Ref<Item> targetRef = item.weak_from_this().lock();
	if (!targetRef) {
		return;
	}
	const spd::Ref<StoneOfAugmentation> stoneRef =
		std::static_pointer_cast<StoneOfAugmentation>(selfRef());

	static const messages::MessageClass kWndAugmentClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.stones."
		"StoneOfAugmentation$WndAugment",
		nullptr};
	std::string msg = messages::Messages::get(&kWndAugmentClass, "choice").str();
	const std::string title =
		messages::Messages::titleCase(targetRef->name()).str();

	static const char* const kWeaponClassName =
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";
	static const char* const kArmorClassName =
		"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor";

	if (targetRef->isInstanceOf(kWeaponClassName)) {
		weapon::Weapon* const wep =
			static_cast<weapon::Weapon*>(targetRef.get());
		if (wep->augment != weapon::Weapon::Augment::NONE) {
			msg += "\n\n" +
			       messages::Messages::get(&kWndAugmentClass, "already").str();
		}
		std::vector<std::string> options;
		std::vector<weapon::Weapon::Augment> augs;
		const struct {
			const weapon::Weapon::Augment* aug;
			const char* key;
		} entries[] = {
			{&weapon::Weapon::Augment::SPEED, "speed"},
			{&weapon::Weapon::Augment::DAMAGE, "damage"},
			{&weapon::Weapon::Augment::NONE, "none"},
		};
		for (const auto& entry : entries) {
			if (wep->augment != *entry.aug) {
				options.push_back(
					messages::Messages::get(&kWndAugmentClass, entry.key).str());
				augs.push_back(*entry.aug);
			}
		}
		options.push_back(
			messages::Messages::get(&kWndAugmentClass, "cancel").str());

		class WndWeaponAugment : public windows::WndOptions {
		public:
			WndWeaponAugment(spd::Ref<watabou::noosa::Image> icon,
			                 const std::string& t, const std::string& m,
			                 const std::vector<std::string>& opts,
			                 spd::Ref<StoneOfAugmentation> stone,
			                 spd::Ref<Item> target,
			                 std::vector<weapon::Weapon::Augment> choices)
			    : WndOptions(std::move(icon), t, m, opts),
			      stone_(std::move(stone)),
			      target_(std::move(target)),
			      choices_(std::move(choices)) {}

		protected:
			void onSelect(int index) override {
				if (index >= 0 &&
				    static_cast<size_t>(index) < choices_.size()) {
					stone_->apply(
						*static_cast<weapon::Weapon*>(target_.get()),
						choices_[static_cast<size_t>(index)]);
				}
			}

		private:
			spd::Ref<StoneOfAugmentation> stone_;
			spd::Ref<Item> target_;
			std::vector<weapon::Weapon::Augment> choices_;
		};

		scenes::GameScene::show(spd::makeRef<WndWeaponAugment>(
			spd::makeRef<sprites::ItemSprite>(targetRef.get()), title, msg,
			options, stoneRef, targetRef, std::move(augs)));
	} else if (targetRef->isInstanceOf(kArmorClassName)) {
		armor::Armor* const arm = static_cast<armor::Armor*>(targetRef.get());
		if (arm->augment != armor::Armor::Augment::NONE) {
			msg += "\n\n" +
			       messages::Messages::get(&kWndAugmentClass, "already").str();
		}
		std::vector<std::string> options;
		std::vector<armor::Armor::Augment> augs;
		const struct {
			const armor::Armor::Augment* aug;
			const char* key;
		} entries[] = {
			{&armor::Armor::Augment::EVASION, "evasion"},
			{&armor::Armor::Augment::DEFENSE, "defense"},
			{&armor::Armor::Augment::NONE, "none"},
		};
		for (const auto& entry : entries) {
			if (arm->augment != *entry.aug) {
				options.push_back(
					messages::Messages::get(&kWndAugmentClass, entry.key).str());
				augs.push_back(*entry.aug);
			}
		}
		options.push_back(
			messages::Messages::get(&kWndAugmentClass, "cancel").str());

		class WndArmorAugment : public windows::WndOptions {
		public:
			WndArmorAugment(spd::Ref<watabou::noosa::Image> icon,
			                const std::string& t, const std::string& m,
			                const std::vector<std::string>& opts,
			                spd::Ref<StoneOfAugmentation> stone,
			                spd::Ref<Item> target,
			                std::vector<armor::Armor::Augment> choices)
			    : WndOptions(std::move(icon), t, m, opts),
			      stone_(std::move(stone)),
			      target_(std::move(target)),
			      choices_(std::move(choices)) {}

		protected:
			void onSelect(int index) override {
				if (index >= 0 &&
				    static_cast<size_t>(index) < choices_.size()) {
					stone_->apply(
						*static_cast<armor::Armor*>(target_.get()),
						choices_[static_cast<size_t>(index)]);
				}
			}

		private:
			spd::Ref<StoneOfAugmentation> stone_;
			spd::Ref<Item> target_;
			std::vector<armor::Armor::Augment> choices_;
		};

		scenes::GameScene::show(spd::makeRef<WndArmorAugment>(
			spd::makeRef<sprites::ItemSprite>(targetRef.get()), title, msg,
			options, stoneRef, targetRef, std::move(augs)));
	}
}

// Java (:60-70).
void StoneOfAugmentation::apply(weapon::Weapon& weapon,
                                weapon::Weapon::Augment augment) {
	// Java: weapon.augment = augment;
	weapon.augment = augment;

	// Java: useAnimation(); -- InventoryStone's loud stub (HeroSprite and
	// Sample); it aborts, so the tail below is faithful but unreachable.
	useAnimation();

	// Java: ScrollOfUpgrade.upgrade(curUser);
	scrolls::ScrollOfUpgrade::upgrade(curUser);

	if (!anonymous) {
		// Java: curItem.detach(curUser.belongings.backpack);
		//       Catalog.countUse(getClass());
		if (curUser == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"StoneOfAugmentation::apply: curUser is null (Java NPE'd at "
				"curUser.belongings, StoneOfAugmentation.java:66)");
		}
		if (curItem == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"StoneOfAugmentation::apply: curItem is null (Java NPE'd at "
				"curItem.detach, StoneOfAugmentation.java:66)");
		}
		curItem->detach(&curUser->belongings.backpack);
		journal::Catalog::countUse(spd::findClass(javaClassName()));
		actors::hero::talent::onRunestoneUsed(
			*curUser, curUser->pos, spd::findClass(javaClassName()));
	}
}

// Java (:72-82).
void StoneOfAugmentation::apply(armor::Armor& armor,
                                armor::Armor::Augment augment) {
	// Java: armor.augment = augment;
	armor.augment = augment;

	// Java: useAnimation(); -- the same loud stub as above.
	useAnimation();

	// Java: ScrollOfUpgrade.upgrade(curUser);
	scrolls::ScrollOfUpgrade::upgrade(curUser);

	if (!anonymous) {
		// Java: curItem.detach(curUser.belongings.backpack);
		//       Catalog.countUse(getClass());
		if (curUser == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"StoneOfAugmentation::apply: curUser is null (Java NPE'd at "
				"curUser.belongings, StoneOfAugmentation.java:78)");
		}
		if (curItem == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"StoneOfAugmentation::apply: curItem is null (Java NPE'd at "
				"curItem.detach, StoneOfAugmentation.java:78)");
		}
		curItem->detach(&curUser->belongings.backpack);
		journal::Catalog::countUse(spd::findClass(javaClassName()));
		actors::hero::talent::onRunestoneUsed(
			*curUser, curUser->pos, spd::findClass(javaClassName()));
	}
}

// Java (:84-87).
int StoneOfAugmentation::value() {
	return 30 * quantity();
}

// Java (:89-92).
int StoneOfAugmentation::energyVal() {
	return 5 * quantity();
}

// -fno-rtti / Messages seams.

const char* StoneOfAugmentation::javaClassName() const {
	return kName;
}

const messages::MessageClass* StoneOfAugmentation::staticMessageClass() {
	static const messages::MessageClass kStoneOfAugmentationClass{
		kName, InventoryStone::staticMessageClass()};
	return &kStoneOfAugmentationClass;
}

const messages::MessageClass* StoneOfAugmentation::messageClass() const {
	return staticMessageClass();
}

bool StoneOfAugmentation::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       InventoryStone::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredStoneOfAugmentation = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfAugmentation",
	StoneOfAugmentation);

}  // namespace

}  // namespace stones
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
