// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.BuffIndicator.
// See BuffIndicator.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"

#include <algorithm>
#include <cmath>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIcon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/IconButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoBuff.h"
#include "game/com/watabou/noosa/Audio.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/tweeners/AlphaTweener.h"
#include "game/com/watabou/utils/GameMath.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

namespace {

using spd::game::com::watabou::noosa::BitmapText;
using spd::game::com::watabou::noosa::Image;
using spd::game::com::watabou::noosa::Texture;
using spd::game::com::watabou::noosa::tweeners::AlphaTweener;

// Java's anonymous AlphaTweener inside layout(): fade out while the icon
// grows to 6x, then erase it.
class FadeTweener : public AlphaTweener {
public:
	FadeTweener(watabou::noosa::Visual* target, float alpha, float time)
	    : AlphaTweener(target, alpha, time) {}

protected:
	void updateValues(float progress) override {
		AlphaTweener::updateValues(progress);
		if (image != nullptr) image->scale.set(1.0f + 5.0f * progress);
	}

	void onComplete() override {
		if (image != nullptr) image->killAndErase();
	}
};

}  // namespace

BuffIndicator* BuffIndicator::heroInstance = nullptr;
BuffIndicator* BuffIndicator::bossInstance = nullptr;

// Java: private static class BuffButton extends IconButton (:315-404)
class BuffIndicator::BuffButton : public IconButton {
public:
	BuffButton(spd::Ref<actors::buffs::Buff> buff, bool large)
	    : IconButton(spd::makeRef<BuffIcon>(*buff, large)),
	      buff_(std::move(buff)),
	      large_(large) {}

	// Java: private int topOffset = 0; (public in Java, read by layout())
	int topOffset = 0;
	// Java: public Image grey; public BitmapText text;
	spd::Ref<Image> grey;
	spd::Ref<BitmapText> text;

	// Java: public void updateIcon()
	void updateIcon() {
		static_cast<BuffIcon*>(icon_.get())->refresh(*buff_);

		// Round up to the nearest pixel if <50% faded, otherwise round down.
		if (!large_ || buff_->iconTextDisplay().isEmpty()) {
			text->visible = false;
			grey->visible = true;
			const float fadeHeight =
			    watabou::utils::GameMath::gate(0.0f,
			                                  buff_->iconFadePercent(),
			                                  1.0f) *
			    icon_->heightScaled();
			const float zoom =
			    camera() != nullptr ? camera()->zoom : 1.0f;
			if (fadeHeight < icon_->heightScaled() / 2.0f) {
				grey->scale.set(icon_->widthScaled(),
				                std::ceil(zoom * fadeHeight) / zoom);
			} else {
				grey->scale.set(icon_->widthScaled(),
				                std::floor(zoom * fadeHeight) / zoom);
			}
		} else if (!buff_->iconTextDisplay().isEmpty()) {
			text->visible = true;
			grey->visible = false;
			if (buff_->type == actors::buffs::Buff::buffType::POSITIVE) {
				text->hardlight(actors::sprites::CharSprite::POSITIVE);
			} else if (buff_->type ==
			           actors::buffs::Buff::buffType::NEGATIVE) {
				text->hardlight(actors::sprites::CharSprite::NEGATIVE);
			}
			text->alpha(0.7f);

			text->text(buff_->iconTextDisplay().str());
			text->measure();
		}
	}

protected:
	// Java: @Override protected void createChildren() (:334-342)
	void createChildren() override {
		IconButton::createChildren();

		grey = spd::makeRef<Image>(
		    Texture::solid(static_cast<uint32_t>(0xCC666666u)));
		add(grey);

		text = spd::makeRef<BitmapText>();
		add(text);

		// The tail of Java's constructor.
		bringToFront(grey.get());
		bringToFront(text.get());
	}

	// Java: @Override protected void layout() (:369-382)
	void layout() override {
		IconButton::layout();

		grey->x = icon_->x = x_ + (large_ ? 0.0f : 1.0f);
		grey->y = icon_->y =
		    y_ + (large_ ? 0.0f : 2.0f) + static_cast<float>(topOffset);

		if (text->width > width_) {
			text->scale.set(scenes::PixelScene::align(0.5f));
		} else {
			text->scale.set(1.0f);
		}
		text->x = x_ + width_ - text->widthScaled() - 1.0f;
		text->y = y_ + width_ - text->baseLine() - 2.0f;
	}

	// Java: @Override protected void onClick() (:384-388)
	void onClick() override {
		// Java: Game.scene().addToFront( new WndInfoBuff( buff ) ).
		scenes::GameScene::show(spd::makeRef<windows::WndInfoBuff>(*buff_));
	}

	// Java: @Override protected void onPointerDown() (:389-393)
	void onPointerDown() override {
		// Don't affect the buff color; just play the click.
		watabou::noosa::Sample::instance().play(Assets::Sounds::CLICK);
	}

	// Java: @Override protected void onPointerUp() (:394-398)
	void onPointerUp() override {}

private:
	spd::Ref<actors::buffs::Buff> buff_;
	bool large_ = false;
};

// Java: public BuffIndicator( Char ch, boolean large ) (:157-165)
BuffIndicator::BuffIndicator(spd::Ref<actors::Char> ch, bool large)
    : ch(std::move(ch)), large(large) {
	if (static_cast<const void*>(this->ch.get()) ==
	    static_cast<const void*>(Dungeon::hero.get())) {
		heroInstance = this;
	}
}

// Java: @Override public void destroy() (:167-174)
void BuffIndicator::destroy() {
	watabou::noosa::ui::Component::destroy();

	if (this == heroInstance) {
		heroInstance = nullptr;
	}
}

// Java: @Override public synchronized void update() (:176-183)
void BuffIndicator::update() {
	watabou::noosa::ui::Component::update();
	if (needsRefresh) {
		needsRefresh = false;
		layout();
	}
}

// Java: public boolean allBuffsVisible() (:311-313)
bool BuffIndicator::allBuffsVisible() const {
	return !buffsHidden;
}

// Java: @Override protected void layout() (:188-309)
void BuffIndicator::layout() {
	std::vector<spd::Ref<actors::buffs::Buff>> newBuffs;
	for (const spd::Ref<actors::buffs::Buff>& buff : ch->buffs()) {
		if (buff->icon() != NONE) {
			newBuffs.push_back(buff);
		}
	}

	const int size = large ? SIZE_LARGE : SIZE_SMALL;

	// Remove any icons no longer present (over a copy: the map changes).
	std::vector<spd::Ref<actors::buffs::Buff>> oldBuffs;
	oldBuffs.reserve(buffButtons.size());
	for (const auto& entry : buffButtons) oldBuffs.push_back(entry.first);

	for (const spd::Ref<actors::buffs::Buff>& buff : oldBuffs) {
		if (std::find(newBuffs.begin(), newBuffs.end(), buff) !=
		    newBuffs.end()) {
			continue;
		}

		auto entry = std::find_if(
		    buffButtons.begin(), buffButtons.end(),
		    [&buff](const auto& e) { return e.first == buff; });
		if (entry == buffButtons.end()) continue;
		spd::Ref<BuffButton> button = entry->second;

		spd::Ref<Image> icon = button->icon();
		icon->originToCenter();
		icon->alpha(0.6f);

		// Java adds the icon and the tweener before destroying the button.
		// The port destroys first so the icon's parent is not reset back to
		// null by Group::destroy() after it moved to this indicator.
		button->destroy();
		remove(button);
		buffButtons.erase(entry);

		add(icon);
		add(spd::makeRef<FadeTweener>(icon.get(), 0.0f, 0.6f));
	}

	// Add new icons.
	for (const spd::Ref<actors::buffs::Buff>& buff : newBuffs) {
		const bool present = std::any_of(
		    buffButtons.begin(), buffButtons.end(),
		    [&buff](const auto& e) { return e.first == buff; });
		if (!present) {
			auto icon = spd::makeRef<BuffButton>(buff, large);
			icon->init();
			add(icon);
			buffButtons.emplace_back(buff, icon);
		}
	}

	// Layout.
	int row = 1;
	float rowTop = 0;
	int pos = 0;
	float lastIconRight = 0;
	int total = 0;
	for (const auto& entry : buffButtons) {
		const spd::Ref<BuffButton>& icon = entry.second;
		if (total >= maxBuffs) {
			icon->visible = false;
			continue;
		}
		icon->visible = true;

		// Offset handles oversized click boxes on multiple rows.
		icon->topOffset = (row > 1 && !large) ? -1 : 0;
		icon->updateIcon();
		// Button areas are slightly oversized, especially on small buttons.
		icon->setRect(x_ + pos * (size + 1),
		              y_ + rowTop - static_cast<float>(icon->topOffset),
		              static_cast<float>(size + 1),
		              static_cast<float>(size + (large ? 0 : 5)));
		scenes::PixelScene::align(
		    static_cast<watabou::noosa::ui::Component*>(icon.get()));
		pos++;

		lastIconRight = icon->right() - 1;

		// Out of overall width but more height left, or this row hit its
		// limit. rowWidthLimits has 9 entries, like Java; a row beyond that
		// has no limit (Java would throw there).
		const float rowLimit = row < 9 ? rowWidthLimits[row] : 0.0f;
		if ((rowTop + 2 * size + 2 <= height_ &&
		     (pos * (size + 1) + size > width_)) ||
		    (rowLimit != 0 && pos * (size + 1) + size > rowLimit)) {
			row++;
			// rowHeightAdjusts has 9 entries like Java; beyond that there
			// is no adjustment (Java would throw there).
			rowTop += static_cast<float>(size + 1) +
			         (row < 9 ? rowHeightAdjusts[row] : 0.0f);
			pos = 0;
		}
		total++;
	}

	buffsHidden = false;
	// Squish buff icons together if there isn't enough room.
	const float excessWidth = lastIconRight - right();

	if (excessWidth > 0) {
		// If multiple rows, only compress the last row.
		std::vector<spd::Ref<BuffButton>> buttons;
		const float lastRowY = scenes::PixelScene::align(y_ + rowTop);
		int i = 1;
		for (const auto& entry : buffButtons) {
			const spd::Ref<BuffButton>& button = entry.second;
			if (i > maxBuffs) {
				button->visible = false;
				buffsHidden = true;
				continue;
			}
			if (button->top() + static_cast<float>(button->topOffset) ==
			    lastRowY) {
				buttons.push_back(button);
			}
			i++;
		}

		// Java divides by buttons.size()-1 as a float (an int -1 when the
		// list is empty). Keep the same arithmetic.
		const int gaps = static_cast<int>(buttons.size()) - 1;
		float leftAdjust = excessWidth / static_cast<float>(gaps);
		// Can't squish by more than 50%.
		if (leftAdjust >= size * 0.48f) leftAdjust = size * 0.5f;
		float cumulativeAdjust = leftAdjust * static_cast<float>(gaps);

		std::reverse(buttons.begin(), buttons.end());
		for (const spd::Ref<BuffButton>& icon : buttons) {
			icon->setPos(icon->left() - cumulativeAdjust, icon->top());
			icon->visible = icon->right() <= right() + 1;
			if (!icon->visible) buffsHidden = true;
			scenes::PixelScene::align(icon.get());
			bringToFront(icon.get());
			icon->givePointerPriority();
			cumulativeAdjust -= leftAdjust;
		}
	}

	if (this == heroInstance && buffButtons.size() >= 10) {
		Badges::validateManyBuffs();
	}
}

// Java: public static void refreshHero() (:406-410)
void BuffIndicator::refreshHero() {
	if (heroInstance != nullptr) {
		heroInstance->needsRefresh = true;
	}
}

// Java: public static void refreshBoss() (:412-416)
void BuffIndicator::refreshBoss() {
	if (bossInstance != nullptr) {
		bossInstance->needsRefresh = true;
	}
}

// Java: public static void setBossInstance( BuffIndicator boss ) (:418-420)
void BuffIndicator::setBossInstance(BuffIndicator* boss) {
	bossInstance = boss;
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
