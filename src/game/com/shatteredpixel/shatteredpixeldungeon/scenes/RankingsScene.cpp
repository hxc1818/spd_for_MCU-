// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.RankingsScene (SPN v4.0.3),
// implementation. RankingsScene.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/RankingsScene.h"

#include <algorithm>
#include <string>
#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Rankings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ShatteredPixelDungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Flare.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/TitleScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Button.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/IconButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TitleBackground.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"
#include "game/com/watabou/noosa/Audio.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/utils/DeviceCompat.h"
#include "game/com/watabou/utils/GameMath.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace scenes {

namespace {

using actors::hero::HeroClass;
using ui::Icons;
using ui::RenderedTextBlock;
using watabou::noosa::BitmapText;
using watabou::noosa::Camera;
using watabou::noosa::Image;

// Java: private static final float ROW_HEIGHT_MAX/MIN, MAX_ROW_WIDTH, GAP.
constexpr float ROW_HEIGHT_MAX = 20.0f;
constexpr float ROW_HEIGHT_MIN = 12.0f;
constexpr float MAX_ROW_WIDTH = 160.0f;
constexpr float GAP = 4.0f;

// Java Record's nested constants.
constexpr int TEXT_WIN[2] = {0xFFFF88, 0xB2B25F};
constexpr int TEXT_LOSE[2] = {0xDDDDDD, 0x888888};
constexpr int FLARE_WIN = 0x888866;
constexpr int FLARE_LOSE = 0x666666;
constexpr float RECORD_GAP = 4.0f;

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

// Java: Messages.get(RankingsScene.class, ...). Messages normalises the key to
// "<binary name minus package>.<key>".
const messages::MessageClass RANKINGS_SCENE = {
    "com.shatteredpixel.shatteredpixeldungeon.scenes.RankingsScene", nullptr};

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

// Java's anonymous IconButton for the daily records: the click opens
// WndDailies (not ported) and pointer-up tints the icon blue.
class DailiesButton : public ui::IconButton {
public:
	DailiesButton() : IconButton(ui::get(Icons::CALENDAR)) {}

protected:
	void onClick() override {
		// TODO(WndDailies): the daily records window is not ported.
	}

	void onPointerUp() override {
		if (icon()) icon()->hardlight(0.5f, 1.0f, 2.0f);
	}
};

}  // namespace

// Java: public static class Record extends Button
class RankingsScene::Record : public ui::Button {
public:
	Record(int pos, bool latest, spd::Ref<Rankings::Record> record)
	    : rec_(std::move(record)) {
		// Component's constructor cannot dispatch to createChildren() in C++;
		// this explicit init() runs the Java constructor's child creation
		// before the fields below are touched.
		init();

		if (latest) {
			flare = spd::makeRef<effects::Flare>(6, 24);
			flare->angularSpeed = 90;
			flare->color(rec_->win ? FLARE_WIN : FLARE_LOSE);
			addToBack(flare);
		}

		if (pos != Rankings::TABLE_SIZE - 1) {
			position->text(std::to_string(pos + 1));
		} else {
			position->text(" ");
		}
		position->measure();

		desc->text(messages::Messages::titleCase(rec_->desc()).str());

		const int odd = pos % 2;

		if (rec_->win) {
			shield->copy(*spd::makeRef<sprites::ItemSprite>(
			    sprites::ItemSpriteSheet::AMULET, nullptr));
			position->hardlight(TEXT_WIN[odd]);
			desc->hardlight(TEXT_WIN[odd]);
			depth->hardlight(TEXT_WIN[odd]);
			level->hardlight(TEXT_WIN[odd]);
		} else {
			position->hardlight(TEXT_LOSE[odd]);
			desc->hardlight(TEXT_LOSE[odd]);
			depth->hardlight(TEXT_LOSE[odd]);
			level->hardlight(TEXT_LOSE[odd]);

			if (rec_->depth != 0) {
				depth->text(std::to_string(rec_->depth));
				depth->measure();
				steps->copy(*ui::get(Icons::STAIRS));

				add(steps);
				add(depth);
			}

			if (rec_->ascending) {
				shield->copy(*spd::makeRef<sprites::ItemSprite>(
				    sprites::ItemSpriteSheet::AMULET, nullptr));
				shield->hardlight(0.4f, 0.4f, 0.7f);
			}
		}

		if (rec_->daily) {
			shield->copy(*ui::get(Icons::CALENDAR));
			shield->hardlight(0.5f, 1.0f, 2.0f);
		} else if (!rec_->customSeed.isEmpty()) {
			shield->copy(*ui::get(Icons::SEED));
			shield->hardlight(1.0f, 1.5f, 0.67f);
		}

		if (rec_->herolevel != 0) {
			level->text(std::to_string(rec_->herolevel));
			level->measure();
			add(level);
		}

		// Java rec.heroClass is nullable; the port models it as std::optional.
		const HeroClass heroClass = rec_->heroClass.value_or(HeroClass::WARRIOR);
		classIcon->copy(*ui::get(heroClass));
		if (heroClass == HeroClass::ROGUE) {
			// cloak of shadows needs to be brightened a bit
			classIcon->brightness(2.0f);
		}
	}

protected:
	void createChildren() override {
		ui::Button::createChildren();

		shield = spd::makeRef<Image>(*spd::makeRef<sprites::ItemSprite>(
		    sprites::ItemSpriteSheet::TOMB, nullptr));
		add(shield);

		position = makePixelText();
		add(position);

		desc = renderText("", 7);
		add(desc);

		depth = makePixelText();

		steps = spd::makeRef<Image>();

		classIcon = spd::makeRef<Image>();
		add(classIcon);

		level = makePixelText();
	}

	void layout() override {
		ui::Button::layout();

		shield->x = x_ + (16.0f - shield->widthScaled()) / 2.0f;
		shield->y = y_ + (height_ - shield->heightScaled()) / 2.0f;
		align(shield.get());

		position->x = shield->x + (shield->widthScaled() - position->widthScaled()) / 2.0f;
		position->y =
		    shield->y + (shield->heightScaled() - position->heightScaled()) / 2.0f + 1.0f;
		align(position.get());

		if (flare) {
			watabou::utils::PointF center = shield->center();
			flare->point(center);
		}

		classIcon->x =
		    x_ + width_ - 16.0f + (16.0f - classIcon->widthScaled()) / 2.0f;
		classIcon->y = shield->y + (16.0f - classIcon->heightScaled()) / 2.0f;
		align(classIcon.get());

		level->x = classIcon->x +
		           (classIcon->widthScaled() - level->widthScaled()) / 2.0f;
		level->y = classIcon->y +
		           (classIcon->heightScaled() - level->heightScaled()) / 2.0f + 1.0f;
		align(level.get());

		steps->x = x_ + width_ - 32.0f + (16.0f - steps->widthScaled()) / 2.0f;
		steps->y = shield->y + (16.0f - steps->heightScaled()) / 2.0f;
		align(steps.get());

		depth->x = steps->x + (steps->widthScaled() - depth->widthScaled()) / 2.0f;
		depth->y =
		    steps->y + (steps->heightScaled() - depth->heightScaled()) / 2.0f + 1.0f;
		align(depth.get());

		desc->maxWidth(
		    static_cast<int>(steps->x - (x_ + 16.0f + RECORD_GAP)));
		desc->setPos(x_ + 16.0f + RECORD_GAP,
		             shield->y + (shield->heightScaled() - desc->height()) / 2.0f + 1.0f);
		align(desc.get());
	}

	void onPointerDown() override {
		// Java: Sample.INSTANCE.play( Assets.Sounds.CLICK ). Placeholder id 0
		// until the sound asset pipeline is ported.
		watabou::noosa::Sample::instance().play(0);
	}

	void onClick() override {
		if (parent == nullptr) return;
		// SEAM(WndRanking): the detail window is not ported. The row still
		// opens the same kind of modal, showing the record's own description.
		parent->add(spd::makeRef<windows::WndTitledMessage>(
		    messages::Messages::get(&RANKINGS_SCENE, "title").str(),
		    rec_ ? rec_->desc().str() : std::string()));
	}

private:
	spd::Ref<Rankings::Record> rec_;

	spd::Ref<Image> shield;
	spd::Ref<effects::Flare> flare;
	spd::Ref<BitmapText> position;
	spd::Ref<RenderedTextBlock> desc;
	spd::Ref<Image> steps;
	spd::Ref<BitmapText> depth;
	spd::Ref<Image> classIcon;
	spd::Ref<BitmapText> level;
};

spd::Ref<watabou::noosa::Scene> RankingsScene::createScene() {
	return spd::makeRef<RankingsScene>();
}

// Java: public void create()
void RankingsScene::create() {
	PixelScene::create();

	// Java: Music.INSTANCE.playTracks({THEME_1, THEME_2}, {1, 1}, false).
	// Only Music::play(path) exists in the port; the second track and the loop
	// flag are dropped.
	watabou::noosa::Music::instance().play(Assets::Music::THEME_1);

	if (uiCamera) uiCamera->visible = false;

	int w = Camera::main->width;
	int h = Camera::main->height;

	const watabou::utils::RectF insets = commonInsets();

	auto bg = spd::makeRef<ui::TitleBackground>(w, h);
	add(bg);

	w = static_cast<int>(static_cast<float>(w) - (insets.left + insets.right));
	h = static_cast<int>(static_cast<float>(h) - (insets.top + insets.bottom));

	// SEAM(Rankings): Rankings.INSTANCE.load() reaches the unported file
	// layer (a loud stub). The host restores the records before entering the
	// scene; this renders whatever is already loaded.

	auto title = spd::makeRef<IconTitle>(
	    ui::get(Icons::RANKINGS),
	    messages::Messages::get(&RANKINGS_SCENE, "title").str());
	title->setSize(200, 0);
	title->setPos(insets.left +
	                  (static_cast<float>(w) - title->reqWidth()) / 2.0f,
	              insets.top + (20.0f - title->height()) / 2.0f);
	align(title.get());
	add(title);

	if (Rankings::INSTANCE.records.size() > 0) {
		// Java divides ints here before widening to float for GameMath.gate.
		const float rowHeight = watabou::utils::GameMath::gate(
		    ROW_HEIGHT_MIN,
		    static_cast<float>((h - 26) / Rankings::INSTANCE.records.size()),
		    ROW_HEIGHT_MAX);

		const float left =
		    (static_cast<float>(w) - std::min(MAX_ROW_WIDTH, static_cast<float>(w))) /
		        2.0f +
		    GAP;
		const float top = (static_cast<float>(h) -
		                   rowHeight * static_cast<float>(Rankings::INSTANCE.records.size())) /
		                  2.0f;

		int pos = 0;

		for (int i = 0; i < Rankings::INSTANCE.records.size(); i++) {
			spd::Ref<Rankings::Record> rec = Rankings::INSTANCE.records.get(i);
			auto row = spd::makeRef<Record>(
			    pos, pos == Rankings::INSTANCE.lastRecord, rec);
			float offset = 0;
			if (rowHeight <= 14) {
				offset = (pos % 2 == 1) ? 5.0f : -5.0f;
			}
			row->setRect(insets.left + left + offset,
			             insets.top + top + static_cast<float>(pos) * rowHeight,
			             static_cast<float>(w) - left * 2.0f, rowHeight);
			add(row);

			pos++;
		}

		if (Rankings::INSTANCE.totalNumber >= Rankings::TABLE_SIZE) {
			auto label = renderText("", 8);
			label->hardlight(0xCCCCCC);
			label->setHightlighting(true, ui::Window::SHPX_COLOR);
			label->text(messages::Messages::get(&RANKINGS_SCENE, "total").str() +
			            " _" + std::to_string(Rankings::INSTANCE.wonNumber) + "_/" +
			            std::to_string(Rankings::INSTANCE.totalNumber));
			add(label);

			label->setPos(insets.left +
			                  (static_cast<float>(w) - label->width()) / 2.0f,
			              insets.top + static_cast<float>(h) - label->height() -
			                  2.0f * GAP);
			align(label.get());
		}
	} else {
		auto noRec = renderText(
		    messages::Messages::get(&RANKINGS_SCENE, "no_games").str(), 8);
		noRec->hardlight(0xCCCCCC);
		noRec->setPos(insets.left +
		                  (static_cast<float>(w) - noRec->width()) / 2.0f,
		              insets.top +
		                  (static_cast<float>(h) - noRec->height()) / 2.0f);
		align(noRec.get());
		add(noRec);
	}

	auto btnExit = spd::makeRef<ExitButton>();
	btnExit->setPos(static_cast<float>(Camera::main->width) - btnExit->width() -
	                    insets.right,
	                insets.top);
	add(btnExit);

	float left = insets.left +
	             (PixelScene::landscape() &&
	                      !watabou::utils::DeviceCompat::isDesktop()
	                  ? 10.0f
	                  : 0.0f);

	if (Rankings::INSTANCE.latestDaily != nullptr) {
		auto btnDailies = spd::makeRef<DailiesButton>();
		btnDailies->init();
		btnDailies->icon()->hardlight(0.5f, 1.0f, 2.0f);
		btnDailies->setRect(left, insets.top, 16, 20);
		left += 16;
		add(btnDailies);
	}

	if (Dungeon::daily) {
		// TODO(WndDailies): addToFront the daily window once it is ported.
	} else if (Badges::isUnlocked(Badges::Badge::VICTORY) &&
	           !SPDSettings::victoryNagged()) {
		// TODO(WndVictoryCongrats): the nag flag is deliberately not consumed
		// until the window exists, so the congrats can still appear later.
	}

	fadeIn();
}

// Java: public void destroy()
void RankingsScene::destroy() {
	PixelScene::destroy();
	// so that opening daily records does not trigger WndDailies opening on
	// future visits
	Dungeon::daily = Dungeon::dailyReplay = false;
}

// Java: protected void onBackPressed()
void RankingsScene::onBackPressed() {
	ShatteredPixelDungeon::switchNoFade(TitleScene::createScene);
}

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
