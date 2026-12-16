// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.StartScene (SPN v4.0.3),
// implementation. StartScene.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/StartScene.h"

#include <algorithm>
#include <cstdint>
#include <string>
#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GamesInProgress.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ShatteredPixelDungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/HeroSelectScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/TitleScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Button.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/IconButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StyledButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TitleBackground.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/watabou/noosa/Audio.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/NinePatch.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace scenes {

namespace {

using actors::hero::HeroClass;
using actors::hero::HeroSubClass;
using ui::Icons;
using ui::RenderedTextBlock;
using watabou::noosa::BitmapText;
using watabou::noosa::Camera;
using watabou::noosa::Game;
using watabou::noosa::Image;
using watabou::noosa::NinePatch;

// Java: PixelScene.getCommonInsets() (not declared in the ported PixelScene).
// The HAL has no system bars, cutouts or safe insets, so every edge is 0.
watabou::utils::RectF commonInsets() {
	return watabou::utils::RectF(0, 0, 0, 0);
}

// Port of the helper half of PixelScene.renderTextBlock( text, size ): the
// RenderedTextBlock widget with Java's default zoom.
spd::Ref<RenderedTextBlock> renderText(const std::string& str, int pxSize) {
	auto result = spd::makeRef<RenderedTextBlock>(str, pxSize);
	result->setPos(0, 0);
	result->zoom(PixelScene::defaultZoom);
	return result;
}

// Java: new BitmapText( PixelScene.pixelFont ). The port has no font object;
// BitmapText carries the built-in font and takes a pixel size instead.
spd::Ref<BitmapText> makePixelText() {
	auto text = spd::makeRef<BitmapText>();
	text->setPixelSize(7);
	return text;
}

// Java: Messages.get(StartScene.class, ...).
const messages::MessageClass START_SCENE = {
    "com.shatteredpixel.shatteredpixeldungeon.scenes.StartScene", nullptr};

// SEAM(GamesInProgress): checkAll() is a loud stub in this build (the
// per-slot file read). This is its cache-only equivalent: every slot with a
// cached Info, in slot order. Java additionally sorts by
// SPDSettings.gamesInProgressSort(); the sort button still edits that setting.
spd::ArrayList<spd::Ref<GamesInProgress::Info>> cachedGames() {
	spd::ArrayList<spd::Ref<GamesInProgress::Info>> result;
	for (int32_t i = 1; i <= GamesInProgress::MAX_SLOTS; i++) {
		spd::Ref<GamesInProgress::Info> info = GamesInProgress::slotStates.get(i);
		if (info != nullptr) result.add(info);
	}
	return result;
}

// SEAM(GamesInProgress): firstEmpty() checks every slot on disk. Only a slot
// explicitly cached as empty is safe to select without the unported file read;
// -1 means "no new-game button".
int firstEmptyCached() {
	for (int32_t i = 1; i <= GamesInProgress::MAX_SLOTS; i++) {
		if (GamesInProgress::slotStates.containsKey(i) &&
		    GamesInProgress::slotStates.get(i) == nullptr) {
			return i;
		}
	}
	return -1;
}

// Local stand-in for windows.IconTitle (not ported): an icon followed by a
// label. The health bar is omitted because nothing in this scene sets one.
class IconTitle : public watabou::noosa::ui::Component {
public:
	IconTitle(spd::Ref<Image> icon, const std::string& label)
	    : icon_(std::move(icon)) {
		label_ = renderText(label, 9);
		label_->hardlight(ui::Window::TITLE_COLOR);
		label_->setHightlighting(false);
		add(icon_);
		add(label_);
	}

	float reqWidth() const {
		return (icon_ ? icon_->widthScaled() : 0.0f) + label_->width() + 2.0f;
	}

protected:
	void layout() override {
		if (icon_) {
			icon_->x = x_ + std::max(0.0f, 8.0f - icon_->widthScaled() / 2.0f);
			icon_->y = y_ + std::max(0.0f, 8.0f - icon_->heightScaled() / 2.0f);
			PixelScene::align(icon_.get());
		}

		const int imWidth =
		    static_cast<int>(std::max(icon_ ? icon_->widthScaled() : 0.0f, 16.0f));
		const int imHeight =
		    static_cast<int>(std::max(icon_ ? icon_->heightScaled() : 0.0f, 16.0f));

		label_->maxWidth(static_cast<int>(width_ - static_cast<float>(imWidth + 2)));
		label_->setPos(x_ + static_cast<float>(imWidth) + 2.0f,
		               imHeight > label_->height()
		                   ? y_ + (static_cast<float>(imHeight) - label_->height()) / 2.0f
		                   : y_);
		PixelScene::align(label_.get());

		height_ = std::max(static_cast<float>(imHeight), label_->height());
	}

private:
	spd::Ref<Image> icon_;
	spd::Ref<RenderedTextBlock> label_;
};

// Local stand-in for ui.ExitButton (not ported): EXIT icon, Java's desktop
// size (20x20) and the BACK key action.
class ExitButton : public ui::IconButton {
public:
	ExitButton() : IconButton(ui::get(Icons::EXIT)) {
		init();
		setSize(20.0f, 20.0f);
	}

protected:
	void onClick() override {
		ShatteredPixelDungeon::switchNoFade(TitleScene::createScene);
	}

	watabou::input::GameAction keyAction() override {
		return watabou::input::GameAction::back();
	}
};

}  // namespace

// Java: private static class SaveSlotButton extends Button
class StartScene::SaveSlotButton : public ui::Button {
public:
	static spd::Ref<SaveSlotButton> create() {
		auto button = spd::makeRef<SaveSlotButton>();
		button->init();
		return button;
	}

	// Java: public void set( int slot )
	void set(int slot) {
		slot_ = slot;
		spd::Ref<GamesInProgress::Info> info = GamesInProgress::check(slot);
		newGame = info == nullptr;
		if (newGame) {
			name->text(messages::Messages::get(&START_SCENE, "new").str());

			if (hero != nullptr) {
				remove(hero);
				hero = nullptr;
				remove(steps);
				steps = nullptr;
				remove(depth);
				depth = nullptr;
				remove(classIcon);
				classIcon = nullptr;
				remove(level);
				level = nullptr;
			}
		} else {
			if (info->subClass.has_value() &&
			    *info->subClass != HeroSubClass::NONE) {
				name->text(messages::Messages::titleCase(
				               actors::hero::heroSubClassTitle(*info->subClass))
				               .str());
			} else {
				name->text(messages::Messages::titleCase(
				               actors::hero::heroClassTitle(
				                   info->heroClass.value_or(HeroClass::WARRIOR)))
				               .str());
			}

			// SEAM(HeroClass): spritesheet() is not ported. The class
			// interface icon stands in for the 12x15 hero frame.
			const HeroClass heroClass =
			    info->heroClass.value_or(HeroClass::WARRIOR);

			if (hero == nullptr) {
				hero = ui::get(heroClass);
				add(hero);

				steps = ui::get(Icons::STAIRS);
				add(steps);
				depth = makePixelText();
				add(depth);

				classIcon = ui::get(heroClass);
				add(classIcon);
				level = makePixelText();
				add(level);
			} else {
				hero->copy(*ui::get(heroClass));
				classIcon->copy(*ui::get(heroClass));
			}

			constexpr int64_t MINUTE = 60LL * 1000;
			constexpr int64_t HOUR = 60 * MINUTE;
			constexpr int64_t DAY = 24 * HOUR;
			constexpr int64_t MONTH = 30 * DAY;

			const int64_t diff = Game::realTime - info->lastPlayed;
			if (diff > 99 * MONTH) {
				lastPlayed->text(" ");  // show no text for >99 months ago
			} else if (diff < MINUTE) {
				lastPlayed->text(
				    messages::Messages::get(&START_SCENE, "one_minute_ago").str());
			} else if (diff < 2 * HOUR) {
				lastPlayed->text(messages::Messages::get(
				                     &START_SCENE, "minutes_ago", diff / MINUTE)
				                     .str());
			} else if (diff < 2 * DAY) {
				lastPlayed->text(messages::Messages::get(
				                     &START_SCENE, "hours_ago", diff / HOUR)
				                     .str());
			} else if (diff < 2 * MONTH) {
				lastPlayed->text(
				    messages::Messages::get(&START_SCENE, "days_ago", diff / DAY)
				        .str());
			} else {
				lastPlayed->text(
				    messages::Messages::get(&START_SCENE, "months_ago", diff / MONTH)
				        .str());
			}

			depth->text(std::to_string(info->depth));
			depth->measure();

			level->text(std::to_string(info->level));
			level->measure();

			if (info->challenges > 0) {
				name->hardlight(ui::Window::TITLE_COLOR);
				lastPlayed->hardlight(ui::Window::TITLE_COLOR);
				depth->hardlight(ui::Window::TITLE_COLOR);
				level->hardlight(ui::Window::TITLE_COLOR);
			} else {
				name->resetColor();
				lastPlayed->resetColor();
				depth->resetColor();
				level->resetColor();
			}

			if (info->daily) {
				if (info->dailyReplay) {
					steps->hardlight(1.0f, 0.5f, 2.0f);
				} else {
					steps->hardlight(0.5f, 1.0f, 2.0f);
				}
			} else if (!info->customSeed.isEmpty()) {
				steps->hardlight(1.0f, 1.5f, 0.67f);
			}
		}

		layout();
	}

protected:
	void createChildren() override {
		ui::Button::createChildren();

		bg = Chrome::get(Chrome::Type::TOAST_TR);
		add(bg);

		name = renderText("", 9);
		add(name);

		lastPlayed = renderText("", 6);
		add(lastPlayed);
	}

	void layout() override {
		ui::Button::layout();

		bg->x = x_;
		bg->y = y_;
		bg->size(width_, height_);

		if (hero != nullptr) {
			hero->x = x_ + 8.0f;
			hero->y = y_ + (height_ - hero->heightScaled()) / 2.0f;
			align(hero.get());

			name->setPos(hero->x + hero->widthScaled() + 6.0f,
			             y_ + (height_ - name->height() - lastPlayed->height() - 2.0f) /
			                     2.0f);
			align(name.get());

			lastPlayed->setPos(hero->x + hero->widthScaled() + 6.0f,
			                   name->bottom() + 2.0f);

			classIcon->x =
			    x_ + width_ - 24.0f + (16.0f - classIcon->widthScaled()) / 2.0f;
			classIcon->y = y_ + (height_ - classIcon->heightScaled()) / 2.0f;
			align(classIcon.get());

			level->x = classIcon->x +
			           (classIcon->widthScaled() - level->widthScaled()) / 2.0f;
			level->y = classIcon->y +
			           (classIcon->heightScaled() - level->heightScaled()) / 2.0f +
			           1.0f;
			align(level.get());

			steps->x = x_ + width_ - 40.0f + (16.0f - steps->widthScaled()) / 2.0f;
			steps->y = y_ + (height_ - steps->heightScaled()) / 2.0f;
			align(steps.get());

			depth->x =
			    steps->x + (steps->widthScaled() - depth->widthScaled()) / 2.0f;
			depth->y =
			    steps->y + (steps->heightScaled() - depth->heightScaled()) / 2.0f +
			    1.0f;
			align(depth.get());
		} else {
			name->setPos(x_ + (width_ - name->width()) / 2.0f,
			             y_ + (height_ - name->height()) / 2.0f);
			align(name.get());
		}
	}

	void onPointerDown() override {
		bg->brightness(1.2f);
		// Java: Sample.INSTANCE.play( Assets.Sounds.CLICK ).
		watabou::noosa::Sample::instance().play(0);
	}

	void onPointerUp() override { bg->resetColor(); }

	void onClick() override {
		if (newGame) {
			GamesInProgress::selectedClass = std::nullopt;
			GamesInProgress::curSlot = slot_;
			Game::switchScene(HeroSelectScene::createScene);
		} else {
			// TODO(WndGameInProgress): the continue/erase dialog is not ported.
		}
	}

private:
	spd::Ref<NinePatch> bg;

	spd::Ref<Image> hero;
	spd::Ref<RenderedTextBlock> name;
	spd::Ref<RenderedTextBlock> lastPlayed;

	spd::Ref<Image> steps;
	spd::Ref<BitmapText> depth;
	spd::Ref<Image> classIcon;
	spd::Ref<BitmapText> level;

	int slot_ = 0;
	bool newGame = false;
};

spd::Ref<watabou::noosa::Scene> StartScene::createScene() {
	return spd::makeRef<StartScene>();
}

// Java: public void create()
void StartScene::create() {
	PixelScene::create();

	// SEAM(Badges, Journal): Java loads the global profiles here. Their C++
	// loadGlobal() reaches the unported file layer (a loud stub), so the host
	// restores them before entering the scene.

	if (uiCamera) uiCamera->visible = false;

	int w = Camera::main->width;
	int h = Camera::main->height;

	const watabou::utils::RectF insets = commonInsets();

	auto bg = spd::makeRef<ui::TitleBackground>(w, h);
	add(bg);

	w = static_cast<int>(static_cast<float>(w) - (insets.left + insets.right));
	h = static_cast<int>(static_cast<float>(h) - (insets.top + insets.bottom));

	auto btnExit = spd::makeRef<ExitButton>();
	btnExit->setPos(insets.left + static_cast<float>(w) - btnExit->width(),
	                insets.top);
	add(btnExit);

	auto title = spd::makeRef<IconTitle>(
	    ui::get(Icons::ENTER),
	    messages::Messages::get(&START_SCENE, "title").str());
	title->setSize(200, 0);
	title->setPos(insets.left +
	                  (static_cast<float>(w) - title->reqWidth()) / 2.0f,
	              insets.top + (20.0f - title->height()) / 2.0f);
	align(title.get());
	add(title);

	// SEAM(GamesInProgress): cachedGames() replaces the loud checkAll() stub.
	spd::ArrayList<spd::Ref<GamesInProgress::Info>> games = cachedGames();

	const int slotCount =
	    std::min(static_cast<int>(GamesInProgress::MAX_SLOTS), games.size() + 1);
	int slotGap = 10 - slotCount;
	int slotsHeight = slotCount * SLOT_HEIGHT + (slotCount - 1) * slotGap;
	slotsHeight += 14;

	while (slotGap >= 2 && static_cast<float>(slotsHeight) >
	                          (static_cast<float>(h) - title->bottom() - 2.0f)) {
		slotGap--;
		slotsHeight -= slotCount - 1;
	}

	float yPos = insets.top +
	             (static_cast<float>(h - slotsHeight) + title->bottom() + 2.0f) /
	                 2.0f -
	             4.0f;
	yPos = std::max(yPos, title->bottom() + 2.0f);
	const float slotLeft =
	    insets.left + (static_cast<float>(w) - static_cast<float>(SLOT_WIDTH)) / 2.0f;

	for (int i = 0; i < games.size(); i++) {
		auto existingGame = SaveSlotButton::create();
		existingGame->set(games.get(i)->slot);
		existingGame->setRect(slotLeft, yPos, SLOT_WIDTH, SLOT_HEIGHT);
		yPos += static_cast<float>(SLOT_HEIGHT + slotGap);
		align(existingGame.get());
		add(existingGame);
	}

	const int newSlot = firstEmptyCached();
	if (games.size() < GamesInProgress::MAX_SLOTS && newSlot != -1) {
		auto newGame = SaveSlotButton::create();
		newGame->set(newSlot);
		newGame->setRect(slotLeft, yPos, SLOT_WIDTH, SLOT_HEIGHT);
		yPos += static_cast<float>(SLOT_HEIGHT + slotGap);
		align(newGame.get());
		add(newGame);
	}

	GamesInProgress::curSlot = 0;

	std::string sortText = "";
	const std::string sort = SPDSettings::gamesInProgressSort();
	if (sort == "level") {
		sortText = messages::Messages::get(&START_SCENE, "sort_level").str();
	} else if (sort == "last_played") {
		sortText = messages::Messages::get(&START_SCENE, "sort_recent").str();
	}

	auto btnSort = ui::StyledButton::create(Chrome::Type::TOAST_TR, sortText, 6);
	btnSort->textColor(0xCCCCCC);
	btnSort->setOnClick([]() {
		if (SPDSettings::gamesInProgressSort() == "level") {
			SPDSettings::gamesInProgressSort("last_played");
		} else {
			SPDSettings::gamesInProgressSort("level");
		}
		ShatteredPixelDungeon::seamlessResetScene();
	});

	if (yPos + 10.0f > static_cast<float>(Camera::main->height)) {
		btnSort->setRect(slotLeft - btnSort->reqWidth() - 6.0f,
		                 static_cast<float>(Camera::main->height) - 14.0f,
		                 btnSort->reqWidth() + 4.0f, 12);
	} else {
		btnSort->setRect(slotLeft, yPos, btnSort->reqWidth() + 4.0f, 12);
	}
	if (games.size() >= 2) add(btnSort);

	fadeIn();
}

// Java: protected void onBackPressed()
void StartScene::onBackPressed() {
	ShatteredPixelDungeon::switchNoFade(TitleScene::createScene);
}

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
