// SPD-MCU -- port of ...items.stones.StoneOfIntuition. See StoneOfIntuition.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/StoneOfIntuition.h"

#include <algorithm>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/ExoticPotion.h"
// Ring.h redeclares its nested RingBuff once (a pre-existing header warning
// this file cannot fix); silence it around the include so the stone stays
// -Wall -Wextra clean.
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wredeclared-class-member"
#endif
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/Scroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ExoticScroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/IconButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/TextureFilm.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfIntuition";

const char* const kIntuitionUseTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.stones."
	"StoneOfIntuition$IntuitionUseTracker";

const char* const kRingName =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring";
const char* const kPotionName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion";
const char* const kScrollName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";

}  // namespace

// Java (:58-68):
//   if (item instanceof Ring) return !((Ring) item).isKnown();
//   else if (item instanceof Potion) return !((Potion) item).isKnown();
//   else if (item instanceof Scroll) return !((Scroll) item).isKnown();
//   return false;
//
// NOTE: isKnown() is non-virtual in the frozen Potion/Scroll/Ring APIs, so an
// ExoticPotion/ExoticScroll reached through its base reference answers with the
// base flag instead of Java's dynamic dispatch -- the documented shadow
// limitation (ExoticPotion.h / ExoticScroll.h).
StoneOfIntuition::StoneOfIntuition() {
	image_ = sprites::ItemSpriteSheet::STONE_INTUITION;
}

bool StoneOfIntuition::usableOnItem(Item& item) const {
	if (item.isInstanceOf(kRingName)) {
		return !static_cast<rings::Ring&>(item).isKnown();
	}
	if (item.isInstanceOf(kPotionName)) {
		return !static_cast<potions::Potion&>(item).isKnown();
	}
	if (item.isInstanceOf(kScrollName)) {
		return !static_cast<scrolls::Scroll&>(item).isKnown();
	}
	return false;
}

// Java (:70-75): GameScene.show(new WndGuess(item));
void StoneOfIntuition::onItemSelected(Item& item) {
	if (scenes::GameScene::scene == nullptr) {
		unportedMethod("StoneOfIntuition::onItemSelected",
		               "WndGuess (the guessing window)");
	}
	const spd::Ref<Item> targetRef = item.weak_from_this().lock();
	if (!targetRef || targetRef->isIdentified()) {
		return;
	}
	const spd::Ref<StoneOfIntuition> stoneRef =
		std::static_pointer_cast<StoneOfIntuition>(selfRef());

	static const char* const kExoticPotionName =
		"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
		"ExoticPotion";
	static const char* const kExoticScrollName =
		"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
		"ExoticScroll";

	std::vector<std::string> unIDed;
	if (targetRef->isInstanceOf(kPotionName)) {
		const bool isExo = targetRef->isInstanceOf(kExoticPotionName);
		for (const ItemStatusKey& key : potions::Potion::getUnknown()) {
			if (isExo) {
				const std::string* const mapped =
					potions::exotic::ExoticPotion::regToExo().find(key);
				if (mapped != nullptr) {
					unIDed.push_back(*mapped);
				}
			} else {
				unIDed.push_back(key);
			}
		}
	} else if (targetRef->isInstanceOf(kScrollName)) {
		const bool isExo = targetRef->isInstanceOf(kExoticScrollName);
		for (const ItemStatusKey& key : scrolls::Scroll::getUnknown()) {
			if (isExo) {
				const std::string* const mapped =
					scrolls::exotic::ExoticScroll::regToExo().find(key);
				if (mapped != nullptr) {
					unIDed.push_back(*mapped);
				}
			} else {
				unIDed.push_back(key);
			}
		}
	} else if (targetRef->isInstanceOf(kRingName)) {
		for (const ItemStatusKey& key : rings::Ring::getUnknown()) {
			unIDed.push_back(key);
		}
	} else {
		return;
	}

	if (unIDed.empty()) {
		return;
	}

	class WndGuess : public ui::Window {
	public:
		WndGuess(spd::Ref<StoneOfIntuition> stoneObj,
		         spd::Ref<Item> targetObj,
		         const std::vector<std::string>& candidates)
		    : ui::Window(),
		      stone_(std::move(stoneObj)),
		      target_(std::move(targetObj)) {
			static constexpr int kWidth = 120;
			static constexpr int kBtnSize = 20;
			static const messages::MessageClass kWndGuessClass{
				"com.shatteredpixel.shatteredpixeldungeon.items.stones."
				"StoneOfIntuition$WndGuess",
				nullptr};

			spd::Ref<windows::IconTitle> titlebar =
				spd::makeRef<windows::IconTitle>(
					spd::makeRef<sprites::ItemSprite>(target_.get()),
					messages::Messages::titleCase(target_->name()).str());
			titlebar->setRect(0.0f, 0.0f, static_cast<float>(kWidth), 0.0f);
			add(titlebar);

			spd::Ref<ui::RenderedTextBlock> body =
				spd::makeRef<ui::RenderedTextBlock>(
					messages::Messages::get(&kWndGuessClass, "text").str(), 6);
			body->maxWidth(kWidth);
			body->setPos(0.0f, titlebar->bottom() + 2.0f);
			add(body);

			guessBtn_ = ui::RedButton::create("");
			guessBtn_->visible = false;
			guessBtn_->icon(
				spd::makeRef<sprites::ItemSprite>(target_.get()));
			guessBtn_->enable(false);
			guessBtn_->setOnClick([this]() {
				stone_->useAnimation();
				if (!curGuess_.empty() &&
				    curGuess_ == target_->javaClassName()) {
					if (target_->isInstanceOf(kRingName)) {
						static_cast<rings::Ring*>(target_.get())->setKnown();
						Item::updateQuickslot();
					} else {
						target_->identify();
					}
					utils::GLog::p(
						messages::Messages::get(&kWndGuessClass, "correct"));
				} else {
					utils::GLog::w(
						messages::Messages::get(&kWndGuessClass, "incorrect"));
				}
				if (!stone_->anonymous) {
					journal::Catalog::countUse(spd::findClass(kName));
					if (curUser != nullptr) {
						if (curUser->buff(kIntuitionUseTrackerName) ==
						    nullptr) {
							actors::buffs::Buff::affect<IntuitionUseTracker>(
								static_cast<actors::Char*>(curUser)
									->shared_from_this(),
								kIntuitionUseTrackerName);
						} else {
							if (curItem != nullptr) {
								curItem->detach(&curUser->belongings.backpack);
							}
							curUser->buff(kIntuitionUseTrackerName)->detach();
						}
						actors::hero::talent::onRunestoneUsed(
							*curUser, curUser->pos, spd::findClass(kName));
					}
				}
				curGuess_.clear();
				hide();
			});

			float top = body->bottom() + 5.0f;
			float left = 0.0f;
			int rows = 1;
			const int count = static_cast<int>(candidates.size());
			if (count <= 5) {
				rows = 1;
				top += static_cast<float>(kBtnSize) / 2.0f;
				left = static_cast<float>(kWidth - kBtnSize * count) / 2.0f;
			} else {
				rows = 2;
				left =
					static_cast<float>(kWidth - kBtnSize * ((count + 1) / 2)) /
					2.0f;
			}

			class GuessIconButton : public ui::IconButton {
			public:
				GuessIconButton(WndGuess* owner,
				                std::string clsName,
				                std::string label)
				    : owner_(owner),
				      clsName_(std::move(clsName)),
				      label_(std::move(label)) {}

			protected:
				void onClick() override {
					if (owner_ != nullptr) {
						owner_->selectGuess(clsName_, label_);
					}
					ui::IconButton::onClick();
				}

			private:
				WndGuess* owner_;
				std::string clsName_;
				std::string label_;
			};

			const spd::Ref<watabou::noosa::Texture> iconTex =
				watabou::noosa::Texture::get(Assets::Sprites::ITEM_ICONS);
			const watabou::noosa::TextureFilm* const iconFilm =
				sprites::ItemSpriteSheet::Icons::ensureFilm();

			int placed = 0;
			float maxIconBottom = top;
			for (const std::string& clsName : candidates) {
				spd::Bundlable* const raw = spd::newInstance(clsName.c_str());
				if (raw == nullptr) {
					continue;
				}
				const spd::Ref<Item> tmp(static_cast<Item*>(raw));
				const std::string lbl =
					messages::Messages::titleCase(
						messages::Messages::get(tmp->messageClass(), "name"))
						.str();
				spd::Ref<GuessIconButton> btn =
					spd::makeRef<GuessIconButton>(this, clsName, lbl);
				btn->init();
				if (iconTex != nullptr && iconFilm != nullptr) {
					const watabou::utils::RectF* const fr =
						iconFilm->get(tmp->icon);
					if (fr != nullptr) {
						spd::Ref<watabou::noosa::Image> im =
							spd::makeRef<watabou::noosa::Image>(iconTex);
						im->frame(*fr);
						im->scale.set(2.0f);
						btn->icon(im);
					}
				}
				btn->setRect(left + static_cast<float>(placed * kBtnSize), top,
				             static_cast<float>(kBtnSize),
				             static_cast<float>(kBtnSize));
				add(btn);
				maxIconBottom = std::max(maxIconBottom, btn->bottom());

				++placed;
				if (rows == 2 && placed == (count + 1) / 2) {
					placed = 0;
					if (count % 2 == 1) {
						left += static_cast<float>(kBtnSize) / 2.0f;
					}
					top += static_cast<float>(kBtnSize);
				}
			}

			const float guessY = std::max(80.0f, maxIconBottom + 4.0f);
			guessBtn_->setRect(0.0f, guessY, static_cast<float>(kWidth), 20.0f);
			add(guessBtn_);
			resize(kWidth, static_cast<int>(guessBtn_->bottom()));
		}

		void selectGuess(const std::string& clsName,
		                 const std::string& label) {
			curGuess_ = clsName;
			guessBtn_->visible = true;
			guessBtn_->text(label);
			guessBtn_->enable(true);
		}

	private:
		spd::Ref<StoneOfIntuition> stone_;
		spd::Ref<Item> target_;
		spd::Ref<ui::RedButton> guessBtn_;
		std::string curGuess_;
	};

	scenes::GameScene::show(
		spd::makeRef<WndGuess>(stoneRef, targetRef, unIDed));
}

// Java (:77-88).
spd::String StoneOfIntuition::desc() {
	spd::String text = InventoryStone::desc();
	if (Dungeon::hero != nullptr) {
		if (Dungeon::hero->buff(kIntuitionUseTrackerName) == nullptr) {
			text = text + spd::String("\n\n") +
			       messages::Messages::get(messageClass(), "break_info");
		} else {
			text = text + spd::String("\n\n") +
			       messages::Messages::get(messageClass(), "break_warn");
		}
	}
	return text;
}

// ---------------------------------------------------------------------------
// IntuitionUseTracker (:90)
// ---------------------------------------------------------------------------

StoneOfIntuition::IntuitionUseTracker::IntuitionUseTracker() {
	revivePersists = true;
}

const char* StoneOfIntuition::IntuitionUseTracker::javaClassName() const {
	return kIntuitionUseTrackerName;
}

bool StoneOfIntuition::IntuitionUseTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kIntuitionUseTrackerName) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* StoneOfIntuition::IntuitionUseTracker::messageClass() const {
	static const messages::MessageClass kTrackerClass{
		kIntuitionUseTrackerName, actors::buffs::Buff::messageClass()};
	return &kTrackerClass;
}

// -fno-rtti / Messages seams.

const char* StoneOfIntuition::javaClassName() const {
	return kName;
}

const messages::MessageClass* StoneOfIntuition::staticMessageClass() {
	static const messages::MessageClass kStoneOfIntuitionClass{
		kName, InventoryStone::staticMessageClass()};
	return &kStoneOfIntuitionClass;
}

const messages::MessageClass* StoneOfIntuition::messageClass() const {
	return staticMessageClass();
}

bool StoneOfIntuition::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       InventoryStone::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredStoneOfIntuition = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfIntuition",
	StoneOfIntuition);

const bool kRegisteredIntuitionUseTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.stones."
	"StoneOfIntuition$IntuitionUseTracker",
	StoneOfIntuition::IntuitionUseTracker);

}  // namespace

}  // namespace stones
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
