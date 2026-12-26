// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// TrinketCatalyst (SPN v4.0.3), implementation. TrinketCatalyst.h owns the
// port's scope and its seams.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/TrinketCatalyst.h"

#include <cstring>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/AlchemyScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ItemButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoItem.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Scene.h"
#include "game/com/watabou/noosa/audio/Sample.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace trinkets {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.TrinketCatalyst";
const char* const kRandomTrinketName =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.TrinketCatalyst$"
	"RandomTrinket";

// Java (:91): private static final String ROLLED_TRINKETS.
const char* const ROLLED_TRINKETS = "rolled_trinkets";

const messages::MessageClass kWndSadGhostObjectClass{"java.lang.Object",
                                                     nullptr};
const messages::MessageClass kWndSadGhostWindowClass{
	"com.shatteredpixel.shatteredpixeldungeon.ui.Window",
	&kWndSadGhostObjectClass};
const messages::MessageClass kWndSadGhostClass{
	"com.shatteredpixel.shatteredpixeldungeon.windows.WndSadGhost",
	&kWndSadGhostWindowClass};
const messages::MessageClass kHeroMsgClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero",
	&kWndSadGhostObjectClass};

class TrinketItemButton : public ui::ItemButton {
public:
	explicit TrinketItemButton(std::function<void(ui::ItemButton*)> onClickCb)
	    : onClickCb_(std::move(onClickCb)) {}

protected:
	void onClick() override {
		ui::ItemButton::onClick();
		if (onClickCb_) {
			onClickCb_(this);
		}
	}

private:
	std::function<void(ui::ItemButton*)> onClickCb_;
};

class TrinketRewardWindow : public windows::WndInfoItem {
public:
	TrinketRewardWindow(TrinketCatalyst::WndTrinket* ownerWnd,
	                    spd::Ref<items::Item> rewardItem)
	    : WndInfoItem(rewardItem),
	      ownerWnd_(ownerWnd),
	      rewardItem_(std::move(rewardItem)) {
		const float baseW = static_cast<float>(width());
		const float baseH = static_cast<float>(height());
		const float halfW = baseW / 2.0f - 1.0f;

		spd::Ref<ui::RedButton> btnConfirm = ui::RedButton::create(
			messages::Messages::get(&kWndSadGhostClass, "confirm").str());
		btnConfirm->setOnClick([this]() {
			spd::Ref<items::Item> result = rewardItem_;
			TrinketCatalyst::WndTrinket* const owner = ownerWnd_;
			if (result != nullptr &&
			    result->isInstanceOf(kRandomTrinketName)) {
				result = Generator::random(Generator::Category::TRINKET);
			}
			if (Dungeon::hero != nullptr && result != nullptr) {
				const spd::Ref<items::Item> cata =
					Dungeon::hero->belongings.getItem(kName);
				if (cata != nullptr) {
					cata->detach(&Dungeon::hero->belongings.backpack);
					journal::Catalog::countUse(spd::findClass(kName));
					result->identify(true);
					if (scenes::AlchemyScene::instance != nullptr &&
					    watabou::noosa::Game::scene() ==
					        scenes::AlchemyScene::instance) {
						scenes::AlchemyScene::instance->craftItem(
							spd::ArrayList<spd::Ref<items::Item>>(), result);
					} else {
						watabou::noosa::Sample::instance().play(
							Assets::Sounds::PUFF);
						if (result->doPickUp(Dungeon::hero.get(),
						                     Dungeon::hero->pos)) {
							utils::GLog::p(messages::Messages::capitalize(
								messages::Messages::get(
									&kHeroMsgClass,
									"you_now_have", result->name())));
						} else if (Dungeon::level != nullptr) {
							Dungeon::level->drop(result, Dungeon::hero->pos);
						}
						Statistics::itemsCrafted++;
						Badges::validateItemsCrafted();
						Dungeon::saveAll();
					}
				}
			}
			hide();
			if (owner != nullptr) {
				owner->hide();
			}
		});
		btnConfirm->setRect(0.0f, baseH + 2.0f, halfW, 16.0f);
		add(btnConfirm);

		spd::Ref<ui::RedButton> btnCancel = ui::RedButton::create(
			messages::Messages::get(&kWndSadGhostClass, "cancel").str());
		btnCancel->setOnClick([this]() { hide(); });
		btnCancel->setRect(btnConfirm->right() + 2.0f, baseH + 2.0f,
		                   btnConfirm->width(), 16.0f);
		add(btnCancel);

		resize(width(), static_cast<int>(btnCancel->bottom()));
	}

private:
	TrinketCatalyst::WndTrinket* ownerWnd_;
	spd::Ref<items::Item> rewardItem_;
};

}  // namespace

TrinketCatalyst::TrinketCatalyst() {
	image_ = sprites::ItemSpriteSheet::TRINKET_CATA;
	unique = true;
}

// Java (:63-66).
bool TrinketCatalyst::isIdentified() {
	return true;
}

// Java (:68-71).
bool TrinketCatalyst::isUpgradable() {
	return false;
}

// Java (:73-83). The Document page-read check and its flash are the seam.
bool TrinketCatalyst::doPickUp(actors::hero::Hero* hero, int32_t pos) {
	if (Item::doPickUp(hero, pos)) {
		// Java:
		//   if (!Document.ADVENTURERS_GUIDE.isPageRead(
		//           Document.GUIDE_ALCHEMY)) {
		//       GameScene.flashForDocument(Document.ADVENTURERS_GUIDE,
		//                                  Document.GUIDE_ALCHEMY);
		//   }
		// SEAM: Document is not ported and GameScene has no
		// flashForDocument() yet.
		return true;
	}
	return false;
}

// Java (:87-89).
bool TrinketCatalyst::hasRolledTrinkets() {
	return !rolledTrinkets.isEmpty();
}

// Java (:93-99).
void TrinketCatalyst::storeInBundle(spd::Bundle& bundle) const {
	Item::storeInBundle(bundle);
	if (!rolledTrinkets.isEmpty()) {
		std::vector<spd::Bundlable*> raw;
		raw.reserve(static_cast<size_t>(rolledTrinkets.size()));
		for (int i = 0; i < rolledTrinkets.size(); i++) {
			raw.push_back(rolledTrinkets.get(i).get());
		}
		bundle.putCollection(ROLLED_TRINKETS, raw);
	}
}

// Java (:101-108).
void TrinketCatalyst::restoreFromBundle(spd::Bundle& bundle) {
	Item::restoreFromBundle(bundle);
	rolledTrinkets.clear();
	if (bundle.contains(ROLLED_TRINKETS)) {
		for (spd::Bundlable* const entry :
		     bundle.getCollection(ROLLED_TRINKETS)) {
			rolledTrinkets.add(spd::Ref<Trinket>(
				static_cast<Trinket*>(entry)));
		}
	}
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* TrinketCatalyst::javaClassName() const {
	return kName;
}

const messages::MessageClass* TrinketCatalyst::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Item::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* TrinketCatalyst::messageClass() const {
	return staticMessageClass();
}

bool TrinketCatalyst::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// Recipe (Java :110-144).
// ---------------------------------------------------------------------------

bool TrinketCatalyst::Recipe::testIngredients(
	const spd::ArrayList<spd::Ref<items::Item>>& ingredients) {
	return ingredients.size() == 1 && ingredients.get(0) != nullptr &&
	       ingredients.get(0)->isInstanceOf(kName);
}

int32_t TrinketCatalyst::Recipe::cost(
	const spd::ArrayList<spd::Ref<items::Item>>& ingredients) {
	(void)ingredients;
	return 6;
}

spd::Ref<items::Item> TrinketCatalyst::Recipe::brew(
	const spd::ArrayList<spd::Ref<items::Item>>& ingredients) {
	if (!testIngredients(ingredients)) {
		return nullptr;
	}
	const spd::Ref<items::Item> dup = ingredients.get(0)->duplicate();
	const spd::Ref<TrinketCatalyst> newCata =
		std::static_pointer_cast<TrinketCatalyst>(dup);
	newCata->collect();

	ingredients.get(0)->quantity(0);

	if (watabou::noosa::Game::scene() != nullptr) {
		watabou::noosa::Game::scene()->addToFront(
			spd::makeRef<WndTrinket>(newCata));
	}
	Dungeon::saveAll();
	return nullptr;
}

spd::Ref<items::Item> TrinketCatalyst::Recipe::sampleOutput(
	const spd::ArrayList<spd::Ref<items::Item>>& ingredients) {
	(void)ingredients;
	return spd::makeRef<Trinket::PlaceHolder>();
}

// ---------------------------------------------------------------------------
// RandomTrinket (Java :146-152).
// ---------------------------------------------------------------------------

TrinketCatalyst::RandomTrinket::RandomTrinket() {
	image_ = sprites::ItemSpriteSheet::SOMETHING;
}

const char* TrinketCatalyst::RandomTrinket::javaClassName() const {
	return kRandomTrinketName;
}

const messages::MessageClass*
TrinketCatalyst::RandomTrinket::staticMessageClass() {
	static const messages::MessageClass kChain{
		kRandomTrinketName, Item::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass*
TrinketCatalyst::RandomTrinket::messageClass() const {
	return staticMessageClass();
}

bool TrinketCatalyst::RandomTrinket::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kRandomTrinketName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// WndTrinket (Java :154-264).
// ---------------------------------------------------------------------------

TrinketCatalyst::WndTrinket::WndTrinket(spd::Ref<TrinketCatalyst> cata)
    : Window() {
	static constexpr int kWidth = 120;
	static constexpr int kBtnSize = 24;
	static constexpr int kBtnGap = 4;
	static constexpr int kGap = 2;
	static constexpr int kNumTrinkets = 4;

	spd::Ref<windows::IconTitle> titlebar = spd::makeRef<windows::IconTitle>();
	titlebar->icon(spd::makeRef<sprites::ItemSprite>(cata.get()));
	titlebar->label(
		messages::Messages::titleCase(
			messages::Messages::get(TrinketCatalyst::staticMessageClass(),
			                        "window_title"))
			.str());
	titlebar->setRect(0.0f, 0.0f, static_cast<float>(kWidth), 0.0f);
	add(titlebar);

	spd::Ref<ui::RenderedTextBlock> message =
		spd::makeRef<ui::RenderedTextBlock>(
			messages::Messages::get(TrinketCatalyst::staticMessageClass(),
			                        "window_text")
				.str(),
			6);
	message->maxWidth(kWidth);
	message->setPos(0.0f, titlebar->bottom() + static_cast<float>(kGap));
	add(message);

	// roll new trinkets if trinkets were not already rolled
	int safety = 0;
	while (cata->rolledTrinkets.size() < kNumTrinkets && safety < 16) {
		++safety;
		const spd::Ref<items::Item> rolled =
			Generator::random(Generator::Category::TRINKET);
		if (rolled != nullptr) {
			cata->rolledTrinkets.add(std::static_pointer_cast<Trinket>(rolled));
		}
	}

	const int count = cata->rolledTrinkets.size() < kNumTrinkets
	                      ? cata->rolledTrinkets.size()
	                      : kNumTrinkets;
	for (int i = 0; i < count; ++i) {
		spd::Ref<TrinketItemButton> btnReward =
			spd::makeRef<TrinketItemButton>([this](ui::ItemButton* selfBtn) {
				if (selfBtn != nullptr && selfBtn->item() != nullptr &&
				    watabou::noosa::Game::scene() != nullptr) {
					watabou::noosa::Game::scene()->addToFront(
						spd::makeRef<TrinketRewardWindow>(this,
						                                  selfBtn->item()));
				}
			});
		btnReward->init();
		btnReward->item(cata->rolledTrinkets.get(i));
		btnReward->setRect(
			static_cast<float>((i + 1) * (kWidth - kBtnGap) / kNumTrinkets -
			                   kBtnSize),
			message->top() + message->height() + static_cast<float>(kBtnGap),
			static_cast<float>(kBtnSize), static_cast<float>(kBtnSize));
		add(btnReward);
	}

	resize(kWidth, static_cast<int>(message->top() + message->height() +
	                                static_cast<float>(2 * kBtnGap + kBtnSize)));
}

void TrinketCatalyst::WndTrinket::onBackPressed() {
	// do nothing
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
	"TrinketCatalyst",
	TrinketCatalyst);

const bool kRandomTrinketRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
	"TrinketCatalyst$RandomTrinket",
	TrinketCatalyst::RandomTrinket);

}  // namespace

}  // namespace trinkets
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
