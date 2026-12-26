// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.spells.
// Alchemize (SPN v4.0.3), implementation. Alchemize.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/Alchemize.h"

#include <cstring>
#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Shopkeeper.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndEnergizeItem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoItem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTradeItem.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace spells {

using items::unportedMethod;
using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.Alchemize";

Alchemize::SelectItemHook selectItemHook = nullptr;

}  // namespace

// Java's instance initializer (:47-52).
Alchemize::Alchemize() {
	image_ = sprites::ItemSpriteSheet::ALCHEMIZE;
	talentChance = 1.0f / static_cast<float>(OUT_QUANTITY);
}

// Test seam (see Alchemize.h).
void Alchemize::setSelectItemHookForTest(SelectItemHook hook) {
	selectItemHook = hook;
}

// Java (:57-59).
void Alchemize::onCast(actors::hero::Hero& hero) {
	(void)hero;
	selectItem();
}

// Java: GameScene.selectItem(itemSelector). The hook replaces the UI.
void Alchemize::selectItem() {
	if (selectItemHook != nullptr) {
		selectItemHook(*this);
		return;
	}

	// Java's anonymous WndBag.ItemSelector (:117-138).
	class Selector : public windows::WndBag::ItemSelector {
	public:
		explicit Selector(Alchemize& spell) : spell_(spell) {}

		std::string textPrompt() override { return spell_.textPrompt().str(); }

		bool itemSelectable(spd::Ref<Item> item) override {
			if (item == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"Alchemize::Selector::itemSelectable: item is null "
					"(Java NPE'd in itemSelectable)");
			}
			return spell_.itemSelectable(*item);
		}

		void onSelect(spd::Ref<Item> item) override {
			spell_.onSelect(item.get());
		}

	private:
		Alchemize& spell_;
	};

	// Java keeps the returned WndBag as parentWnd; the port's onSelect() still
	// refuses at WndAlchemizeItem, so the window is not stored.
	scenes::GameScene::selectItem(spd::makeRef<Selector>(*this));
}

// Java (:61-64).
int Alchemize::value() {
	return static_cast<int>(
		20 * (quantity() / static_cast<float>(OUT_QUANTITY)));
}

// Java (:66-69).
int Alchemize::energyVal() {
	return static_cast<int>(
		4 * (quantity() / static_cast<float>(OUT_QUANTITY)));
}

// Java (:108-110).
spd::String Alchemize::textPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:112-116).
bool Alchemize::itemSelectable(Item& item) {
	if (item.isInstanceOf(kName)) {
		return false;
	}
	return actors::mobs::npcs::Shopkeeper::canSell(item) || item.energyVal() > 0;
}

// Java (:118-127).
void Alchemize::onSelect(Item* item) {
	if (item == nullptr) {
		return;
	}
	if (scenes::GameScene::scene == nullptr) {
		unportedMethod("Alchemize::onSelect",
		               "GameScene::show and WndAlchemizeItem");
	}
	const spd::Ref<Item> itemRef = item->weak_from_this().lock();
	if (!itemRef) {
		return;
	}
	const spd::Ref<Alchemize> spellRef =
		std::static_pointer_cast<Alchemize>(selfRef());

	class WndAlchemizeItem : public windows::WndInfoItem {
	public:
		WndAlchemizeItem(const spd::Ref<Item>& target,
		                 const spd::Ref<Alchemize>& spell)
		    : windows::WndInfoItem(target) {
			static const messages::MessageClass kWndAlchemizeClass{
				"com.shatteredpixel.shatteredpixeldungeon.items.spells."
				"Alchemize$WndAlchemizeItem",
				nullptr};
			static constexpr float kGap = 2.0f;
			static constexpr float kBtnHeight = 18.0f;
			float pos = static_cast<float>(height());

			if (actors::mobs::npcs::Shopkeeper::canSell(*target)) {
				if (target->quantity() == 1) {
					spd::Ref<ui::RedButton> btnSell = ui::RedButton::create(
						messages::Messages::get(&kWndAlchemizeClass, "sell",
						                        target->value())
							.str());
					btnSell->setOnClick([this, target, spell]() {
						windows::WndTradeItem::sell(*target);
						spell->consumeAlchemize();
						hide();
					});
					btnSell->setRect(0.0f, pos + kGap,
					                 static_cast<float>(width()), kBtnHeight);
					btnSell->icon(spd::makeRef<sprites::ItemSprite>(
						sprites::ItemSpriteSheet::GOLD));
					add(btnSell);
					pos = btnSell->bottom();
				} else {
					const int priceAll = target->value();
					spd::Ref<ui::RedButton> btnSell1 = ui::RedButton::create(
						messages::Messages::get(&kWndAlchemizeClass, "sell_1",
						                        priceAll / target->quantity())
							.str());
					btnSell1->setOnClick([this, target, spell]() {
						windows::WndTradeItem::sellOne(*target);
						spell->consumeAlchemize();
						hide();
					});
					btnSell1->setRect(0.0f, pos + kGap,
					                  static_cast<float>(width()), kBtnHeight);
					btnSell1->icon(spd::makeRef<sprites::ItemSprite>(
						sprites::ItemSpriteSheet::GOLD));
					add(btnSell1);

					spd::Ref<ui::RedButton> btnSellAll = ui::RedButton::create(
						messages::Messages::get(&kWndAlchemizeClass, "sell_all",
						                        priceAll)
							.str());
					btnSellAll->setOnClick([this, target, spell]() {
						windows::WndTradeItem::sell(*target);
						spell->consumeAlchemize();
						hide();
					});
					btnSellAll->setRect(0.0f, btnSell1->bottom() + 1.0f,
					                    static_cast<float>(width()),
					                    kBtnHeight);
					btnSellAll->icon(spd::makeRef<sprites::ItemSprite>(
						sprites::ItemSpriteSheet::GOLD));
					add(btnSellAll);
					pos = btnSellAll->bottom();
				}
			}

			if (target->energyVal() > 0) {
				if (target->quantity() == 1) {
					spd::Ref<ui::RedButton> btnEnergize =
						ui::RedButton::create(
							messages::Messages::get(&kWndAlchemizeClass,
							                        "energize",
							                        target->energyVal())
								.str());
					btnEnergize->setOnClick([this, target, spell]() {
						windows::WndEnergizeItem::energizeAll(target);
						spell->consumeAlchemize();
						hide();
					});
					btnEnergize->setRect(0.0f, pos + kGap,
					                     static_cast<float>(width()),
					                     kBtnHeight);
					btnEnergize->icon(spd::makeRef<sprites::ItemSprite>(
						sprites::ItemSpriteSheet::ENERGY));
					add(btnEnergize);
					pos = btnEnergize->bottom();
				} else {
					const int energyAll = target->energyVal();
					spd::Ref<ui::RedButton> btnEnergize1 =
						ui::RedButton::create(
							messages::Messages::get(
								&kWndAlchemizeClass, "energize_1",
								energyAll / target->quantity())
								.str());
					btnEnergize1->setOnClick([this, target, spell]() {
						windows::WndEnergizeItem::energizeOne(target);
						spell->consumeAlchemize();
						hide();
					});
					btnEnergize1->setRect(0.0f, pos + kGap,
					                      static_cast<float>(width()),
					                      kBtnHeight);
					btnEnergize1->icon(spd::makeRef<sprites::ItemSprite>(
						sprites::ItemSpriteSheet::ENERGY));
					add(btnEnergize1);

					spd::Ref<ui::RedButton> btnEnergizeAll =
						ui::RedButton::create(
							messages::Messages::get(&kWndAlchemizeClass,
							                        "energize_all", energyAll)
								.str());
					btnEnergizeAll->setOnClick([this, target, spell]() {
						windows::WndEnergizeItem::energizeAll(target);
						spell->consumeAlchemize();
						hide();
					});
					btnEnergizeAll->setRect(0.0f, btnEnergize1->bottom() + 1.0f,
					                        static_cast<float>(width()),
					                        kBtnHeight);
					btnEnergizeAll->icon(spd::makeRef<sprites::ItemSprite>(
						sprites::ItemSpriteSheet::ENERGY));
					add(btnEnergizeAll);
					pos = btnEnergizeAll->bottom();
				}
			}

			resize(width(), static_cast<int>(pos));
		}
	};

	scenes::GameScene::show(spd::makeRef<WndAlchemizeItem>(itemRef, spellRef));
}

// Java WndAlchemizeItem.consumeAlchemize() (:232-254).
void Alchemize::consumeAlchemize() {
	if (curItem == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Alchemize::consumeAlchemize: curItem is null (Java NPE'd at "
			"curItem.quantity, Alchemize.java:234)");
	}
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Alchemize::consumeAlchemize: Dungeon.hero is null (Java NPE'd "
			"at Dungeon.hero.belongings, Alchemize.java:236)");
	}
	if (curItem->quantity() <= 1) {
		// detachAll is Item's ported (quickslot-aware) detach.
		curItem->detachAll(&Dungeon::hero->belongings.backpack);
	} else {
		curItem->detach(&Dungeon::hero->belongings.backpack);
		selectItem();
	}
	// Java: Sample.INSTANCE.play(Assets.Sounds.TELEPORT);
	watabou::noosa::Sample::instance().play(Assets::Sounds::TELEPORT);
	// Java: Catalog.countUse(getClass()) -- getClass() is WndAlchemizeItem
	// (the window), which is unported; Catalog has no window category.
	if (curItem->isInstanceOf(kName) &&
	    Random::Float() < static_cast<Alchemize*>(curItem.get())->talentChance) {
		const spd::Class* const cls = spd::findClass(kName);
		if (cls != nullptr) {
			actors::hero::talent::onScrollUsed(
				*Dungeon::hero, Dungeon::hero->pos,
				static_cast<Alchemize*>(curItem.get())->talentFactor, cls);
		}
	}
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Alchemize::javaClassName() const {
	return kName;
}

const messages::MessageClass* Alchemize::staticMessageClass() {
	static const messages::MessageClass kAlchemizeClass{
		kName, Spell::staticMessageClass()};
	return &kAlchemizeClass;
}

const messages::MessageClass* Alchemize::messageClass() const {
	return staticMessageClass();
}

bool Alchemize::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Spell::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredAlchemize = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.Alchemize",
	Alchemize);

}  // namespace

}  // namespace spells
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
