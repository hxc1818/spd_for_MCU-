// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.NewsScene (SPN v4.0.3),
// implementation. NewsScene.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/NewsScene.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ShatteredPixelDungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/TitleScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/services/news/News.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/services/news/NewsArticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StyledButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TitleBackground.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/NinePatch.h"
#include "game/com/watabou/noosa/ui/Component.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace scenes {

namespace {

using services::news::News;
using services::news::NewsArticle;
using ui::Icons;
using ui::RedButton;
using ui::RenderedTextBlock;
using ui::StyledButton;
using ui::TitleBackground;
using ui::Window;
using watabou::noosa::BitmapText;
using watabou::noosa::Camera;
using watabou::noosa::NinePatch;
using watabou::noosa::ui::Component;

// Java: private static final int BTN_HEIGHT = 22; BTN_WIDTH = 100; (:54-55)
constexpr float BTN_HEIGHT = 22.0f;
constexpr float BTN_WIDTH = 100.0f;

// Java: Messages.get(NewsScene.class, ...) and Messages.get(this, ...) inside
// the nested NewsInfo. Each record carries the binary name and superclass
// chain Messages uses for fallback.
const messages::MessageClass GROUP = {"com.watabou.noosa.Group", nullptr};
const messages::MessageClass SCENE = {"com.watabou.noosa.Scene", &GROUP};
const messages::MessageClass PIXEL_SCENE = {
    "com.shatteredpixel.shatteredpixeldungeon.scenes.PixelScene", &SCENE};
const messages::MessageClass NEWS_SCENE = {
    "com.shatteredpixel.shatteredpixeldungeon.scenes.NewsScene",
    &PIXEL_SCENE};
const messages::MessageClass COMPONENT = {"com.watabou.noosa.ui.Component",
                                          nullptr};
const messages::MessageClass NEWS_INFO = {
    "com.shatteredpixel.shatteredpixeldungeon.scenes.NewsScene$NewsInfo",
    &COMPONENT};

// Java: PixelScene.getCommonInsets() (not declared in the ported
// PixelScene.h). The HAL has no system bars, cutouts or safe insets.
watabou::utils::RectF commonInsets() {
	return watabou::utils::RectF(0, 0, 0, 0);
}

// TODO(platform): ShatteredPixelDungeon.platform.openURI(url) is not ported.
void openURI(const std::string& url) {
	spd::javaLog("NewsScene: openURI(%s)", url.c_str());
}

// TODO(Game.platform): the platform's network-metering query is not ported.
// Desktop connections are assumed unmetered.
bool connectedToUnmeteredNetwork() {
	return true;
}

// Port of the helper half of PixelScene.renderTextBlock( text, size ).
spd::Ref<RenderedTextBlock> renderText(const std::string& str, int pxSize) {
	auto result = spd::makeRef<RenderedTextBlock>(str, pxSize);
	result->setPos(0, 0);
	result->zoom(PixelScene::defaultZoom);
	return result;
}

// SEAM: ui.ExitButton is not ported. A StyledButton in the same corner keeps
// the same 20x20 footprint and the same switch-to-title role.
spd::Ref<StyledButton> makeExitButton() {
	return StyledButton::create(Chrome::Type::GREY_BUTTON_TR, "X", 8);
}

// Local stand-in for windows.IconTitle (not ported): an icon followed by a
// wrapping label with the members this scene uses. HealthBar is omitted (the
// scene never shows one).
class IconTitle : public Component {
public:
	IconTitle(spd::Ref<watabou::noosa::Image> icon, const std::string& label) {
		icon_ = std::move(icon);
		label_ = renderText(label, 9);
		label_->hardlight(Window::TITLE_COLOR);
		label_->setHightlighting(false);
		if (icon_ != nullptr) add(icon_);
		add(label_);
		layout();
	}

	// Java: public float reqWidth() (:112-114)
	float reqWidth() const {
		return (icon_ != nullptr ? icon_->widthScaled() : 0.0f) +
		       label_->width() + GAP;
	}

protected:
	// Java: @Override protected void layout() (:87-110), minus the health bar.
	void layout() override {
		const float iconWidth = icon_ != nullptr ? icon_->widthScaled() : 0.0f;
		const float iconHeight = icon_ != nullptr ? icon_->heightScaled() : 0.0f;

		if (icon_ != nullptr) {
			icon_->x = x_ + std::max(0.0f, 8.0f - iconWidth / 2.0f);
			icon_->y = y_ + std::max(0.0f, 8.0f - iconHeight / 2.0f);
			PixelScene::align(icon_.get());
		}

		const int imWidth = static_cast<int>(std::max(iconWidth, 16.0f));
		const int imHeight = static_cast<int>(std::max(iconHeight, 16.0f));

		label_->maxWidth(static_cast<int>(width_ - (imWidth + GAP)));
		label_->setPos(x_ + imWidth + GAP,
		               imHeight > label_->height()
		                   ? y_ + (imHeight - label_->height()) / 2.0f
		                   : y_);
		PixelScene::align(label_.get());

		height_ = std::max(static_cast<float>(imHeight), label_->height());
	}

private:
	static constexpr float GAP = 2.0f;
	spd::Ref<watabou::noosa::Image> icon_;
	spd::Ref<RenderedTextBlock> label_;
};

// Java: private static class WndArticle extends WndTitledMessage (:308-326).
// Declared before ArticleButton because its onClick constructs one.
class WndArticle : public windows::WndTitledMessage {
public:
	explicit WndArticle(const NewsArticle& article)
	    : WndTitledMessage(
	          // SEAM: News.parseArticleIcon() is not ported; the generic news
	          // icon stands in for the article icon.
	          ui::get(Icons::NEWS), article.title, article.summary) {
		auto link = RedButton::create(
		    messages::Messages::get(&NEWS_SCENE, "read_more").str());
		const std::string url = article.URL;
		link->setOnClick([url]() { openURI(url); });
		link->setRect(0, static_cast<float>(height()) + 2,
		              static_cast<float>(width()), BTN_HEIGHT);
		add(link);
		resize(width(), static_cast<int>(link->bottom()));
	}
};

// Java: private static class ArticleButton extends StyledButton (:259-306).
class ArticleButton : public StyledButton {
public:
	explicit ArticleButton(const NewsArticle& article)
	    : StyledButton(Chrome::Type::GREY_BUTTON_TR, article.title, 6),
	      article_(article) {
		// Java's constructor runs after the superclass has built its children;
		// C++ needs the explicit init() (see Component.h).
		init();

		// SEAM: News.parseArticleIcon() is not ported; the generic news icon
		// stands in.
		icon(ui::get(Icons::NEWS));

		const int64_t lastRead = SPDSettings::newsLastRead();
		if (lastRead > 0 && article_.date > lastRead) {
			textColor(Window::SHPX_COLOR);
		}

		date_ = spd::makeRef<BitmapText>(
		    News::parseArticleDate(article_));
		date_->scale.set(PixelScene::align(0.5f));
		date_->hardlight(0x888888);
		date_->measure();
		add(date_);
	}

protected:
	// Java: @Override protected void layout() (:282-295)
	void layout() override {
		StyledButton::layout();

		icon_->x = x_ + bg->marginLeft() + (16 - icon_->widthScaled()) / 2.0f;
		PixelScene::align(icon_.get());
		text_->x = x_ + bg->marginLeft() + 18.0f;

		if (date_ != nullptr) {
			date_->x = x_ + width_ - bg->marginRight() -
			           date_->widthScaled() + 1;
			date_->y = y_ + height_ - bg->marginBottom() -
			           date_->heightScaled() + 2.5f;
			PixelScene::align(date_.get());
		}
	}

	// Java: @Override protected void onClick() (:297-305)
	void onClick() override {
		StyledButton::onClick();
		textColor(Window::WHITE);
		if (article_.date > SPDSettings::newsLastRead()) {
			SPDSettings::newsLastRead(article_.date);
		}
		watabou::noosa::Scene* scene = watabou::noosa::Game::scene();
		if (scene != nullptr) {
			scene->addToFront(spd::makeRef<WndArticle>(article_));
		}
	}

private:
	NewsArticle article_;
	spd::Ref<BitmapText> date_;
};

// Java: private static class NewsInfo extends Component (:175-257).
class NewsInfo : public Component {
public:
	NewsInfo() {
		bg_ = Chrome::get(Chrome::Type::GREY_BUTTON_TR);
		add(bg_);

		std::string message;

		if (messages::Messages::languageCode() != "en") {
			message += messages::Messages::get(&NEWS_INFO, "english_warn").str();
		}

		if (!News::articlesAvailable()) {
			if (SPDSettings::news()) {
				if (SPDSettings::WiFi() && !connectedToUnmeteredNetwork()) {
					message += "\n\n" +
					           messages::Messages::get(&NEWS_INFO, "metered_network")
					               .str();

					button_ = RedButton::create(
					    messages::Messages::get(&NEWS_INFO, "enable_data").str());
					button_->setOnClick([]() {
						SPDSettings::WiFi(false);
						News::checkForNews();
						ShatteredPixelDungeon::seamlessResetScene();
					});
					add(button_);
				} else {
					message += "\n\n" +
					           messages::Messages::get(&NEWS_INFO, "no_internet")
					               .str();
				}
			} else {
				message += "\n\n" +
				           messages::Messages::get(&NEWS_INFO, "news_disabled")
				               .str();

				button_ = RedButton::create(
				    messages::Messages::get(&NEWS_INFO, "enable_news").str());
				button_->setOnClick([]() {
					SPDSettings::news(true);
					News::checkForNews();
					ShatteredPixelDungeon::seamlessResetScene();
				});
				add(button_);
			}
		}

		// Java: if (message.startsWith("\n\n")) message = message.replaceFirst(
		//     "\n\n", "");
		if (message.rfind("\n\n", 0) == 0) message = message.substr(2);

		text_ = renderText(message, 6);
		text_->hardlight(actors::sprites::CharSprite::WARNING);
		add(text_);
	}

protected:
	// Java: @Override protected void layout() (:233-256)
	void layout() override {
		bg_->x = x_;
		bg_->y = y_;

		text_->maxWidth(static_cast<int>(width_) - bg_->marginHor());
		text_->setPos(x_ + bg_->marginLeft(), y_ + bg_->marginTop() + 1);

		height_ = (text_->bottom()) - y_;

		if (button_ != nullptr) {
			height_ += 4;
			button_->multiline = true;
			button_->setSize(width_ - bg_->marginHor(), 16);
			button_->setSize(width_ - bg_->marginHor(),
			                 std::max(button_->reqHeight(), 16.0f));
			button_->setPos(x_ + (width_ - button_->width()) / 2,
			                y_ + height_);
			height_ = button_->bottom() - y_;
		}

		height_ += bg_->marginBottom() + 1;

		bg_->size(width_, height_);
	}

private:
	spd::Ref<NinePatch> bg_;
	spd::Ref<RenderedTextBlock> text_;
	spd::Ref<RedButton> button_;
};

}  // namespace

spd::Ref<watabou::noosa::Scene> NewsScene::createScene() {
	return spd::makeRef<NewsScene>();
}

// Java: public void create() (:57-160)
void NewsScene::create() {
	PixelScene::create();

	if (uiCamera != nullptr) uiCamera->visible = false;

	int w = Camera::main->width;
	int h = Camera::main->height;
	const watabou::utils::RectF insets = commonInsets();

	auto BG = spd::makeRef<TitleBackground>(w, h);
	add(BG);

	w = static_cast<int>(w - (insets.left + insets.right));
	h = static_cast<int>(h - (insets.top + insets.bottom));

	const int fullWidth = landscape() ? 202 : 100;
	const int left = static_cast<int>(insets.left) + (w - fullWidth) / 2;

	auto btnExit = makeExitButton();
	btnExit->setRect(insets.left + w - 20.0f, insets.top, 20, 20);
	add(btnExit);

	auto title = spd::makeRef<IconTitle>(
	    ui::get(Icons::NEWS),
	    messages::Messages::get(&NEWS_SCENE, "title").str());
	title->setSize(200, 0);
	title->setPos(insets.left + (w - title->reqWidth()) / 2.0f,
	              insets.top + (20 - title->height()) / 2.0f);
	align(title.get());
	add(title);

	float top = 18 + insets.top;

	displayingNoArticles = !News::articlesAvailable();
	if (displayingNoArticles || messages::Messages::languageCode() != "en") {
		auto newsInfo = spd::makeRef<NewsInfo>();
		newsInfo->setRect(static_cast<float>(left), top,
		                  static_cast<float>(fullWidth), 0);
		add(newsInfo);

		top = newsInfo->bottom();
	}

	if (!displayingNoArticles) {
		std::vector<NewsArticle> articles = News::articles();

		const float articleSpace = h - top - 2 + insets.top;
		int rows = static_cast<int>(articles.size());
		if (landscape()) {
			rows /= 2;
		}
		rows++;

		// The !articles.empty() guards keep the port out of pop_back UB where
		// Java would throw IndexOutOfBounds (a fatal error in this port too).
		while (!articles.empty() &&
		       (articleSpace) / (BTN_HEIGHT + 0.5f) < rows) {
			articles.pop_back();
			if (landscape() && !articles.empty()) {
				articles.pop_back();
			}
			rows--;
		}

		const float gap =
		    ((articleSpace) - (BTN_HEIGHT * rows)) / static_cast<float>(rows);

		bool rightCol = false;
		for (const NewsArticle& article : articles) {
			auto b = spd::makeRef<ArticleButton>(article);
			b->multiline = true;
			if (!rightCol) {
				top += gap;
				b->setRect(static_cast<float>(left), top, BTN_WIDTH,
				           BTN_HEIGHT);
			} else {
				b->setRect(static_cast<float>(left) + fullWidth - BTN_WIDTH,
				           top, BTN_WIDTH, BTN_HEIGHT);
			}
			align(b.get());
			add(b);
			if (!landscape()) {
				top += BTN_HEIGHT;
			} else {
				if (rightCol) {
					top += BTN_HEIGHT;
				}
				rightCol = !rightCol;
			}
		}
		top += gap;
	} else {
		top += 20;
	}

	auto btnSite = StyledButton::create(
	    Chrome::Type::GREY_BUTTON_TR,
	    messages::Messages::get(&NEWS_SCENE, "read_more").str());
	btnSite->setOnClick([]() { openURI("https://ShatteredPixel.com"); });
	btnSite->icon(ui::get(Icons::NEWS));
	btnSite->textColor(Window::TITLE_COLOR);
	btnSite->setRect(static_cast<float>(left), top,
	                 static_cast<float>(fullWidth), BTN_HEIGHT);
	add(btnSite);
}

// Java: protected void onBackPressed() (:162-165)
void NewsScene::onBackPressed() {
	ShatteredPixelDungeon::switchNoFade(TitleScene::createScene);
}

// Java: public void update() (:167-173)
void NewsScene::update() {
	if (displayingNoArticles && News::articlesAvailable()) {
		ShatteredPixelDungeon::seamlessResetScene();
	}
	PixelScene::update();
}

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
