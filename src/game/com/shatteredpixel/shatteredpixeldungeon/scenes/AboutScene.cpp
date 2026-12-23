// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.AboutScene (SPN v4.0.3),
// implementation. AboutScene.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/AboutScene.h"

#include <algorithm>
#include <functional>
#include <string>
#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Chrome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Flare.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/TitleScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ExitButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ScrollPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TitleBackground.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/ColorBlock.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/PointerArea.h"
#include "game/com/watabou/noosa/ui/Component.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace scenes {

namespace {

using ui::Icons;
using ui::RenderedTextBlock;
using ui::ScrollPane;
using ui::TitleBackground;
using ui::Window;
using watabou::noosa::Camera;
using watabou::noosa::ColorBlock;
using watabou::noosa::Group;
using watabou::noosa::Image;
using watabou::noosa::PointerArea;
using watabou::noosa::ui::Component;

// Java: PixelScene.getCommonInsets() (not declared in the ported
// PixelScene.h). The HAL has no system bars, cutouts or safe insets.
watabou::utils::RectF commonInsets() {
	return watabou::utils::RectF(0, 0, 0, 0);
}

// TODO(platform): ShatteredPixelDungeon.platform.openURI(url) is not ported.
// Links stay observable by logging the exact URL the Java code would open.
void openURI(const std::string& url) {
	spd::javaLog("AboutScene: openURI(%s)", url.c_str());
}

// Port of the helper half of PixelScene.renderTextBlock( text, size ): the
// RenderedTextBlock widget with Java's default zoom. PixelScene's C++ overload
// returns BitmapText, which lacks maxWidth()/bottom()/align().
spd::Ref<RenderedTextBlock> renderText(const std::string& str, int pxSize) {
	auto result = spd::makeRef<RenderedTextBlock>(str, pxSize);
	result->setPos(0, 0);
	result->zoom(PixelScene::defaultZoom);
	return result;
}

// Java's anonymous PointerArea inside CreditsBlock: forwards a click on the
// link text to the URL opener.
class LinkArea : public PointerArea {
public:
	explicit LinkArea(std::function<void()> click)
	    : PointerArea(0, 0, 0, 0), click_(std::move(click)) {}

protected:
	void onClick(const spd::Ref<watabou::input::PointerEvent>& event) override {
		(void)event;
		if (click_) click_();
	}

private:
	std::function<void()> click_;
};

// Java: private static class CreditsBlock extends Component (:281-419).
// A file-local helper here: it is self-contained and never named outside this
// scene. `const char*` mirrors Java's nullable Strings.
class CreditsBlock : public Component {
public:
	CreditsBlock(bool large, int highlight, const char* title,
	             spd::Ref<Image> avatar, const std::string& body,
	             const char* linkText, const char* linkUrl) {
		large_ = large;

		if (title != nullptr) {
			title_ = renderText(title, large ? 8 : 6);
			if (highlight != -1) title_->hardlight(highlight);
			add(title_);
		}

		if (avatar != nullptr) {
			avatar_ = std::move(avatar);
			add(avatar_);
		}

		if (large && highlight != -1 && avatar_ != nullptr) {
			flare_ = spd::makeRef<effects::Flare>(7, 24);
			flare_->color(highlight, true);
			flare_->show(*this, *avatar_, 0);
			flare_->angularSpeed = 20;
		}

		body_ = renderText(body, 6);
		if (highlight != -1) body_->setHightlighting(true, highlight);
		if (large) body_->align(RenderedTextBlock::CENTER_ALIGN);
		add(body_);

		if (linkText != nullptr && linkUrl != nullptr) {
			int color = static_cast<int>(0xFFFFFFFFu);
			if (highlight != -1) {
				color = static_cast<int>(0xFF000000u) | highlight;
			}
			linkUnderline_ = spd::makeRef<ColorBlock>(1, 1, color);
			add(linkUnderline_);

			link_ = renderText(linkText, 6);
			if (highlight != -1) link_->hardlight(highlight);
			add(link_);

			const std::string url = linkUrl;
			linkButton_ = spd::makeRef<LinkArea>([url]() { openURI(url); });
			add(linkButton_);
		}
	}

protected:
	// Java: @Override protected void layout() (:342-418)
	void layout() override {
		Component::layout();

		float topY = top();

		if (title_ != nullptr) {
			title_->maxWidth(static_cast<int>(width()));
			title_->setPos(x_ + (width() - title_->width()) / 2.0f, topY);
			topY += title_->height() + (large_ ? 2.0f : 1.0f);
		}

		if (large_) {
			if (avatar_ != nullptr) {
				avatar_->x = x_ + (width() - avatar_->widthScaled()) / 2.0f;
				avatar_->y = topY;
				PixelScene::align(avatar_.get());
				if (flare_ != nullptr) {
					watabou::utils::PointF center = avatar_->center();
					flare_->point(center);
				}
				topY = avatar_->y + avatar_->heightScaled() + 2.0f;
			}

			body_->maxWidth(static_cast<int>(width()));
			body_->setPos(x_ + (width() - body_->width()) / 2.0f, topY);
			topY += body_->height() + 2.0f;

		} else {
			if (avatar_ != nullptr) {
				avatar_->x = x_;
				body_->maxWidth(
				    static_cast<int>(width() - avatar_->widthScaled() - 1.0f));

				const float fullAvHeight =
				    std::max(avatar_->heightScaled(), 16.0f);
				if (fullAvHeight > body_->height()) {
					avatar_->y =
					    topY + (fullAvHeight - avatar_->heightScaled()) / 2.0f;
					PixelScene::align(avatar_.get());
					body_->setPos(
					    avatar_->x + avatar_->widthScaled() + 1.0f,
					    topY + (fullAvHeight - body_->height()) / 2.0f);
					topY += fullAvHeight + 1.0f;
				} else {
					avatar_->y =
					    topY + (body_->height() - fullAvHeight) / 2.0f;
					PixelScene::align(avatar_.get());
					body_->setPos(avatar_->x + avatar_->widthScaled() + 1.0f,
					              topY);
					topY += body_->height() + 2.0f;
				}

			} else {
				topY += 1.0f;
				body_->maxWidth(static_cast<int>(width()));
				body_->setPos(x_, topY);
				topY += body_->height() + 2.0f;
			}
		}

		if (link_ != nullptr) {
			if (large_) topY += 1.0f;
			link_->maxWidth(static_cast<int>(width()));
			link_->setPos(x_ + (width() - link_->width()) / 2.0f, topY);
			topY += link_->height() + 2.0f;

			linkButton_->x = link_->left() - 1.0f;
			linkButton_->y = link_->top() - 1.0f;
			linkButton_->width = link_->width() + 2.0f;
			linkButton_->height = link_->height() + 2.0f;

			linkUnderline_->size(link_->width(), PixelScene::align(0.49f));
			linkUnderline_->x = link_->left();
			linkUnderline_->y = link_->bottom() + 1.0f;
		}

		topY -= 2.0f;

		height_ = std::max(height_, topY - top());
	}

private:
	// Java fields (:283-291).
	bool large_ = false;
	spd::Ref<RenderedTextBlock> title_;
	spd::Ref<Image> avatar_;
	spd::Ref<effects::Flare> flare_;
	spd::Ref<RenderedTextBlock> body_;

	spd::Ref<RenderedTextBlock> link_;
	spd::Ref<ColorBlock> linkUnderline_;
	spd::Ref<LinkArea> linkButton_;
};

// Java: private void addLine( float y, Group content ) (:275-279)
void addLine(float y, const spd::Ref<Group>& content) {
	auto line = spd::makeRef<ColorBlock>(
	    static_cast<float>(Camera::main->width), 1.0f,
	    static_cast<int>(0xFF333333u));
	line->y = y;
	content->add(line);
}

}  // namespace

spd::Ref<watabou::noosa::Scene> AboutScene::createScene() {
	return spd::makeRef<AboutScene>();
}

// Java: public void create() (:43-268)
void AboutScene::create() {
	PixelScene::create();

	const float colWidth = landscape() ? 120.0f : 130.0f;
	const float fullWidth = colWidth * (landscape() ? 2.0f : 1.0f);

	int w = Camera::main->width;
	int h = Camera::main->height;

	const watabou::utils::RectF insets = commonInsets();

	auto BG = spd::makeRef<TitleBackground>(w, h);
	add(BG);

	// darkens the arches
	add(spd::makeRef<ColorBlock>(static_cast<float>(w), static_cast<float>(h),
	                             static_cast<int>(0x44000000u)));

	auto list = spd::makeRef<ScrollPane>(spd::makeRef<Component>());
	list->init();
	add(list);

	spd::Ref<Component> content = list->content();
	content->clear();

	// *** Shattered Pixel Dungeon Credits ***

	auto shpx = spd::makeRef<CreditsBlock>(
	    true, Window::SHPX_COLOR, "Shattered Pixel Dungeon",
	    ui::get(Icons::SHPX),
	    "Developed by: _Evan Debenham_\nBased on Pixel Dungeon's open source",
	    "ShatteredPixel.com", "https://ShatteredPixel.com");
	if (landscape()) {
		shpx->setRect((w - fullWidth) / 2.0f - 6, insets.top + 26, 120, 0);
	} else {
		shpx->setRect((w - fullWidth) / 2.0f, insets.top + 6, 120, 0);
	}
	content->add(shpx);

	auto aleks = spd::makeRef<CreditsBlock>(
	    false, Window::SHPX_COLOR, "Splash & Dungeon Art:",
	    ui::get(Icons::ALEKS), "Aleksandar Komitov", "alekskomitov.com",
	    "https://www.alekskomitov.com/");
	aleks->setSize(colWidth / 2.0f, 0);
	if (landscape()) {
		aleks->setPos(shpx->right(), insets.top + 6);
	} else {
		aleks->setPos(w / 2.0f - colWidth / 2.0f, shpx->bottom() + 6);
	}
	content->add(aleks);

	auto lumine = spd::makeRef<CreditsBlock>(
	    false, Window::SHPX_COLOR, "Composer:", ui::get(Icons::LUMINE),
	    "Lumine Haaristo", "youtube.com/@Lumine...",
	    "https://www.youtube.com/@LumineThomasHaaristo");
	lumine->setRect(aleks->right(), aleks->top(), colWidth / 2.0f, 0);
	content->add(lumine);

	auto pumpkin = spd::makeRef<CreditsBlock>(
	    false, Window::SHPX_COLOR, "Item Pixel Art:", ui::get(Icons::PUMPKINVOLT),
	    "PumpkinVolt", nullptr, nullptr);
	pumpkin->setSize(colWidth / 2.0f, 0);
	pumpkin->setRect(aleks->left(), aleks->bottom() + 6, colWidth / 2.0f, 0);
	content->add(pumpkin);

	auto celesti = spd::makeRef<CreditsBlock>(
	    false, Window::SHPX_COLOR, "Sound Effects:", ui::get(Icons::CELESTI),
	    "Celesti", "celesti-whispers.itch.io",
	    "https://celesti-whispers.itch.io/");
	celesti->setRect(pumpkin->right(), pumpkin->top(), colWidth / 2.0f, 0);
	content->add(celesti);

	auto alastair = spd::makeRef<CreditsBlock>(
	    false, Window::SHPX_COLOR, "Additional Pixel Art:",
	    ui::get(Icons::ALASTAIR), "Alastair Braun", nullptr, nullptr);
	alastair->setSize(colWidth / 2.0f, 0);
	alastair->setRect(pumpkin->left(), celesti->bottom() + 6, colWidth / 2.0f,
	                  0);
	content->add(alastair);

	// *** Pixel Dungeon Credits ***

	const int WATA_COLOR = 0x55AAFF;
	auto wata = spd::makeRef<CreditsBlock>(
	    true, WATA_COLOR, "Pixel Dungeon", ui::get(Icons::WATA),
	    "Developed by: _Watabou_\nInspired by Brian Walker's Brogue",
	    "watabou.itch.io", "https://watabou.itch.io/");
	// Java's if/else here has identical branches (:143-147); kept as one call.
	wata->setRect(shpx->left(), alastair->bottom() + 8, colWidth, 0);
	content->add(wata);

	addLine(wata->top() - 4, content);

	auto cube = spd::makeRef<CreditsBlock>(
	    false, WATA_COLOR, "Music:", ui::get(Icons::CUBE_CODE), "Cube Code",
	    nullptr, nullptr);
	cube->setSize(colWidth / 2.0f, 0);
	if (landscape()) {
		cube->setPos(wata->right() + colWidth / 4.0f,
		             wata->top() + (wata->height() - cube->height()) / 2.0f);
	} else {
		cube->setPos(aleks->left() + colWidth / 4.0f, wata->bottom() + 6);
	}
	content->add(cube);

	// *** libGDX Credits ***

	const int GDX_COLOR = 0xE44D3C;
	auto gdx = spd::makeRef<CreditsBlock>(
	    true, GDX_COLOR, "libGDX", ui::get(Icons::LIBGDX),
	    "ShatteredPD is powered by _libGDX_!", "libgdx.com",
	    "https://libgdx.com/");
	if (landscape()) {
		gdx->setRect(wata->left(), wata->bottom() + 8, colWidth, 0);
	} else {
		gdx->setRect(wata->left(), cube->bottom() + 8, colWidth, 0);
	}
	content->add(gdx);

	addLine(gdx->top() - 4, content);

	auto arcnor = spd::makeRef<CreditsBlock>(
	    false, GDX_COLOR, "Pixel Dungeon GDX:", ui::get(Icons::ARCNOR),
	    "Edu García", "gamedev.place/@arcnor",
	    "https://mastodon.gamedev.place/@arcnor");
	arcnor->setSize(colWidth / 2.0f, 0);
	if (landscape()) {
		arcnor->setPos(gdx->right(),
		               gdx->top() + (gdx->height() - arcnor->height()) / 2.0f);
	} else {
		arcnor->setPos(aleks->left(), gdx->bottom() + 6);
	}
	content->add(arcnor);

	auto purigro = spd::makeRef<CreditsBlock>(
	    false, GDX_COLOR, "Shattered GDX Help:", ui::get(Icons::PURIGRO),
	    "Kevin MacMartin", "github.com/prurigro",
	    "https://github.com/prurigro/");
	purigro->setRect(arcnor->right() + 2, arcnor->top(), colWidth / 2.0f, 0);
	content->add(purigro);

	// *** Transifex Credits ***

	auto transifex = spd::makeRef<CreditsBlock>(
	    true, Window::TITLE_COLOR, nullptr, nullptr,
	    "ShatteredPD is community-translated via _Transifex_! Thank you so "
	    "much to all of Shattered's volunteer translators!",
	    "transifex.com/shattered-pixel/...",
	    "https://explore.transifex.com/shattered-pixel/"
	    "shattered-pixel-dungeon/");
	transifex->setRect((Camera::main->width - colWidth) / 2.0f,
	                   purigro->bottom() + 12, colWidth, 0);
	content->add(transifex);

	addLine(transifex->top() - 4, content);
	addLine(transifex->bottom() + 4, content);

	// *** Freesound Credits ***

	auto freesound = spd::makeRef<CreditsBlock>(
	    true, Window::TITLE_COLOR, nullptr, nullptr,
	    std::string(
	        "Shattered Pixel Dungeon uses the following sound samples from "
	        "_freesound.org_:\n\n") +
	        "Creative Commons Attribution License:\n" +
	        "_SFX ATTACK SWORD 001.wav_ by _JoelAudio_\n" +
	        "_Pack: Slingshots and Longbows_ by _saturdaysoundguy_\n" +
	        "_Cracking/Crunching, A.wav_ by _InspectorJ_\n" +
	        "_Extracting a sword.mp3_ by _Taira Komori_\n" +
	        "_Pack: Uni Sound Library_ by _timmy h123_\n\n" +
	        "Creative Commons Zero License:\n" +
	        "_Pack: Movie Foley: Swords_ by _Black Snow_\n" +
	        "_machine gun shot 2.flac_ by _qubodup_\n" +
	        "_m240h machine gun burst 4.flac_ by _qubodup_\n" +
	        "_Pack: Onomatopoeia_ by _Adam N_\n" +
	        "_Pack: Watermelon_ by _lolamadeus_\n" +
	        "_metal chain_ by _Mediapaja2009_\n" +
	        "_Pack: Sword Clashes Pack_ by _JohnBuhr_\n" +
	        "_Pack: Metal Clangs and Pings_ by _wilhellboy_\n" +
	        "_Pack: Stabbing Stomachs & Crushing Skulls_ by _TheFilmLook_\n" +
	        "_Sheep bleating_ by _zachrau_\n" +
	        "_Lemon,Juicy,Squeeze,Fruit.wav_ by _Filipe Chagas_\n" +
	        "_Lemon,Squeeze,Squishy,Fruit.wav_ by _Filipe Chagas_",
	    "freesound.org", "https://www.freesound.org");
	freesound->setRect(transifex->left() - 10, transifex->bottom() + 8,
	                   colWidth + 20, 0);
	content->add(freesound);

	content->setSize(fullWidth, freesound->bottom() + 10 + insets.bottom);

	list->setRect(0, 0, w, h);
	list->scrollTo(0, 0);

	// Java: ExitButton btnExit = new ExitButton();
	//       int ofs = PixelScene.landscape() ? 0 : 4;
	//       btnExit.setPos( Camera.main.width - btnExit.width() - ofs, ofs );
	auto btnExit = spd::makeRef<ui::ExitButton>();
	const int ofs = landscape() ? 0 : 4;
	btnExit->setPos(static_cast<float>(Camera::main->width) - btnExit->width() -
	                    static_cast<float>(ofs),
	                static_cast<float>(ofs));
	add(btnExit);

	// Java: //fadeIn(); -- intentionally no fade on this scene.
}

// Java: protected void onBackPressed() (:270-273)
void AboutScene::onBackPressed() {
	watabou::noosa::Game::switchScene(TitleScene::createScene);
}

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
