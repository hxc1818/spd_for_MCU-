// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.
// PotionOfMastery (SPN v4.0.3), implementation. PotionOfMastery.h owns the
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/PotionOfMastery.h"

#include <cstring>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/SpiritBow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {
namespace exotic {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfMastery";
const char* const kWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";
const char* const kSpiritBow =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.SpiritBow";
const char* const kArmor =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor";

// Java's anonymous WndBag.ItemSelector (:69-134). The selector's non-UI
// methods forward to the potion, exactly like the Java inner class.
class MasterySelector : public windows::WndBag::ItemSelector {
public:
	MasterySelector(spd::Ref<PotionOfMastery> potion, actors::hero::Hero* hero)
	    : potion_(std::move(potion)), hero_(hero) {}

	std::string textPrompt() override { return potion_->textPrompt().str(); }

	bool itemSelectable(spd::Ref<items::Item> item) override {
		if (item == nullptr) {
			// Java NPE'd in itemSelectable(Item) on a null bag entry.
			spd::throwJavaException(
				"NullPointerException",
				"PotionOfMastery selector: itemSelectable with a null item");
		}
		return potion_->itemSelectable(*item);
	}

	void onSelect(spd::Ref<items::Item> item) override {
		if (hero_ == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"PotionOfMastery selector: onSelect without a hero (Java "
				"NPE'd at curUser, PotionOfMastery.java:121)");
		}
		potion_->onSelect(*hero_, item.get());
	}

private:
	spd::Ref<PotionOfMastery> potion_;
	actors::hero::Hero* hero_;
};

// Java's anonymous WndOptions in the null-item branch (:87-105).
class MasteryCancelOptions : public windows::WndOptions {
public:
	MasteryCancelOptions(spd::Ref<watabou::noosa::Image> icon,
	                      const std::string& title,
	                      const std::string& message,
	                      const std::vector<std::string>& options,
	                      spd::Ref<PotionOfMastery> potion,
	                      actors::hero::Hero* hero)
	    : WndOptions(std::move(icon), title, message, options),
	      potion_(std::move(potion)),
	      hero_(hero) {}

	void onBackPressed() override {}  // Java: public void onBackPressed() {}

protected:
	void onSelect(int index) override {
		if (hero_ == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"PotionOfMastery cancel window: no hero (Java NPE'd at "
				"curUser, PotionOfMastery.java:96)");
		}
		potion_->onCancelSelected(*hero_, index);
	}

private:
	spd::Ref<PotionOfMastery> potion_;
	actors::hero::Hero* hero_;
};

}  // namespace

// Java (:52).
bool PotionOfMastery::identifiedByUse = false;

// Java (:44-50): icon is an unported asset id; the data is real.
PotionOfMastery::PotionOfMastery() {
	icon = sprites::ItemSpriteSheet::Icons::POTION_MASTERY;
	unique = true;
	talentFactor = 2.0f;
}

// Java (:57-68).
void PotionOfMastery::drink(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"PotionOfMastery::drink: hero is null (Java NPE'd at "
			"hero.belongings, PotionOfMastery.java:62)");
	}

	if (!isKnown()) {
		// Java (:62-64).
		identify(true);
		curItem = detach(&hero->belongings.backpack);
		identifiedByUse = true;
	} else {
		// Java (:66).
		identifiedByUse = false;
	}

	// Java (:67): GameScene.selectItem( itemSelector );
	selectItem(*hero);
}

// Java (:91-93): the selector's textPrompt().
spd::String PotionOfMastery::textPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:90-133): the selector's onSelect(Item). `item` may be null.
void PotionOfMastery::onSelect(actors::hero::Hero& hero, items::Item* item) {
	if (item == nullptr && identifiedByUse) {
		// Java (:87-105): the "potion will be consumed" confirmation.
		const spd::Ref<PotionOfMastery> self =
			std::static_pointer_cast<PotionOfMastery>(selfRef());
		scenes::GameScene::show(spd::makeRef<MasteryCancelOptions>(
			spd::makeRef<sprites::ItemSprite>(this),
			messages::Messages::titleCase(name()).str(),
			messages::Messages::get(ExoticPotion::staticMessageClass(),
			                        "warning")
				.str(),
			std::vector<std::string>{
				messages::Messages::get(ExoticPotion::staticMessageClass(),
				                        "yes")
					.str(),
				messages::Messages::get(ExoticPotion::staticMessageClass(),
				                        "no")
					.str()},
			self, &hero));
	} else if (item != nullptr) {
		useOn(hero, *item);
	}
}

// Java WndOptions.onSelect (:92-115).
void PotionOfMastery::onCancelSelected(actors::hero::Hero& hero,
                                       int32_t index) {
	switch (index) {
	case 0:
		if (curUser == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"PotionOfMastery::onCancelSelected: curUser is null (Java "
				"NPE'd at curUser.spendAndNext, PotionOfMastery.java:96)");
		}
		curUser->spendAndNext(1.0f);
		identifiedByUse = false;
		break;
	case 1:
		selectItem(hero);
		break;
	default:
		// Java's switch has no default: nothing happens.
		break;
	}
}

// Java: GameScene.selectItem(itemSelector). The real WndBag flow; a run with
// no active scene simply opens nothing, exactly like GameScene's null guard.
void PotionOfMastery::selectItem(actors::hero::Hero& hero) {
	const spd::Ref<PotionOfMastery> self =
		std::static_pointer_cast<PotionOfMastery>(selfRef());
	scenes::GameScene::selectItem(spd::makeRef<MasterySelector>(self, &hero));
}

// Java (:82-86).
bool PotionOfMastery::itemSelectable(const items::Item& item) const {
	return (item.isInstanceOf(kWeapon) && !item.isInstanceOf(kSpiritBow) &&
	        !static_cast<const weapon::Weapon&>(item).masteryPotionBonus) ||
	       (item.isInstanceOf(kArmor) &&
	        !static_cast<const armor::Armor&>(item).masteryPotionBonus);
}

// Java (:90-133), the `else if (item != null)` branch. onSelect() above runs
// the null-item confirmation window.
void PotionOfMastery::useOn(actors::hero::Hero& hero, items::Item& item) {
	if (item.isInstanceOf(kWeapon)) {
		// Java (:118-120).
		static_cast<weapon::Weapon&>(item).masteryPotionBonus = true;
		utils::GLog::p(
			messages::Messages::get(staticMessageClass(), "weapon_easier"));
	} else if (item.isInstanceOf(kArmor)) {
		// Java (:121-124).
		static_cast<armor::Armor&>(item).masteryPotionBonus = true;
		utils::GLog::p(
			messages::Messages::get(staticMessageClass(), "armor_easier"));
	}

	// Java (:126).
	updateQuickslot();

	// Java (:128-129): Sample.INSTANCE.play( Assets.Sounds.DRINK ) and
	// curUser.sprite.operate( curUser.pos ) -- audio/VFX only.

	if (!identifiedByUse) {
		// Java (:131-133): curItem.detach( curUser.belongings.backpack );
		if (curItem == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"PotionOfMastery::useOn: curItem is null (Java NPE'd at "
				"curItem.detach, PotionOfMastery.java:132)");
		}
		(void)curItem->detach(&hero.belongings.backpack);
	}
	identifiedByUse = false;

	if (!anonymous) {
		// Java (:137): Catalog.countUse( PotionOfMastery.class ) -- Catalog is
		// unported (journal/statistics only).
		// Java (:138-140): if (Random.Float() < talentChance)
		// Talent.onPotionUsed(curUser, curUser.pos, talentFactor);
		if (spd::game::com::watabou::utils::Random::Float() < talentChance) {
			actors::hero::talent::onPotionUsed(hero, hero.pos, talentFactor);
		}
	}
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* PotionOfMastery::javaClassName() const {
	return kName;
}

const messages::MessageClass* PotionOfMastery::staticMessageClass() {
	static const messages::MessageClass kPotionOfMasteryClass{
		kName, ExoticPotion::staticMessageClass()};
	return &kPotionOfMasteryClass;
}

const messages::MessageClass* PotionOfMastery::messageClass() const {
	return staticMessageClass();
}

bool PotionOfMastery::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       ExoticPotion::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPotionOfMastery = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfMastery",
	PotionOfMastery);

}  // namespace

}  // namespace exotic
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
