// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.MenuPane.
// See MenuPane.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/MenuPane.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/DangerIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/KeyDisplay.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StatusPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndChallenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndGame.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndJournal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndStory.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"
#include "game/com/watabou/input/GameAction.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/DeviceCompat.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

namespace {

// No RTTI: Messages.get only needs a Java Class's binary name and superclass.
// These mirror the classes named by this file's hover-text lookups (each
// window extends ui.Window, so that is the only superclass link needed).
const messages::MessageClass kWindowClass{
    "com.shatteredpixel.shatteredpixeldungeon.ui.Window", nullptr};
const messages::MessageClass kWndKeyBindingsClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndKeyBindings",
    &kWindowClass};
const messages::MessageClass kWndChallengesClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndChallenges",
    &kWindowClass};

// Java: Messages.titleCase(Messages.get(<class>, key)).
std::string titleCaseMessage(const messages::MessageClass* messageClass,
                             const char* key) {
	return messages::Messages::titleCase(
	           messages::Messages::get(messageClass, key))
	    .str();
}

// Java: TextureCache.get( Assets.Interfaces.MENU ). 32x32; the grey
// placeholder of the same size is the headless fallback.
const spd::Ref<watabou::noosa::Texture>& menuAtlas() {
	static spd::Ref<watabou::noosa::Texture> atlas =
	    watabou::noosa::Texture::get(Assets::Interfaces::MENU);
	if (atlas != nullptr) return atlas;
	static spd::Ref<watabou::noosa::Texture> fallback =
	    spd::makeRef<watabou::noosa::Texture>(
	        spd::makeRef<watabou::noosa::Bitmap>(32, 32, 0xFF808080u));
	return fallback;
}

// Java: TextureCache.get( Assets.Interfaces.MENU_BTN ). 64x16.
const spd::Ref<watabou::noosa::Texture>& menuButtonAtlas() {
	static spd::Ref<watabou::noosa::Texture> atlas =
	    watabou::noosa::Texture::get(Assets::Interfaces::MENU_BTN);
	if (atlas != nullptr) return atlas;
	static spd::Ref<watabou::noosa::Texture> fallback =
	    spd::makeRef<watabou::noosa::Texture>(
	        spd::makeRef<watabou::noosa::Bitmap>(64, 16, 0xFF808080u));
	return fallback;
}

// Java's anonymous Button over the depth icon (:96-118).
class DepthButton : public Button {
protected:
	void onClick() override {
		Button::onClick();

		const levels::Level::Feeling feeling =
		    Dungeon::level != nullptr ? Dungeon::level->feeling
		                              : levels::Level::Feeling::NONE;
		if (feeling == levels::Level::Feeling::NONE) {
			scenes::GameScene::show(
			    scenes::PixelScene::makeRestorableWindow<
			        windows::WndJournal>());
		} else {
			auto wnd = spd::makeRef<windows::WndTitledMessage>(
			    ui::getLarge(feeling),
			    messages::Messages::titleCase(
			        levels::Level::feelingTitle(feeling))
			        .str(),
			    levels::Level::feelingDesc(feeling).str());
			scenes::GameScene::show(wnd);
		}
	}

	// Java: @Override protected String hoverText() (:98-104).
	std::string hoverText() override {
		const levels::Level::Feeling feeling =
		    Dungeon::level != nullptr ? Dungeon::level->feeling
		                              : levels::Level::Feeling::NONE;
		if (feeling != levels::Level::Feeling::NONE) {
			return levels::Level::feelingDesc(feeling).str();
		}
		return std::string();
	}
};

// Java's anonymous Button over the challenge counter (:130-141).
class ChallengeButton : public Button {
protected:
	void onClick() override {
		scenes::GameScene::show(spd::makeRef<windows::WndChallenges>(
		    Dungeon::challenges, false));
	}

	// Java: @Override protected String hoverText() (:136-139).
	std::string hoverText() override {
		return titleCaseMessage(&kWndChallengesClass, "title");
	}
};

// Java's anonymous WndStory subclass whose hide() ends the intro (:343-351).
class IntroWndStory : public windows::WndStory {
public:
	using windows::WndStory::WndStory;

	void hide() override {
		windows::WndStory::hide();
		if (SPDSettings::intro()) {
			scenes::GameScene::endIntro();
		}
	}
};

}  // namespace

// Java: private static class JournalButton extends Button (:230-366)
class MenuPane::JournalButton : public Button {
public:
	// Java's outer MenuPane reads flashingDoc/flashingPage directly (:222-223).
	friend class MenuPane;

	JournalButton() = default;

	// Java: @Override public GameAction keyAction() (:246-249)
	watabou::input::GameAction keyAction() override {
		return SPDAction::JOURNAL();
	}

	// Java: public void updateKeyDisplay() (:300-309)
	void updateKeyDisplay() {
		if (!keyIcon) return;
		keyIcon->updateKeys();
		keyIcon->visible = keyIcon->keyCount() > 0;
		journalIcon->visible = !keyIcon->visible;
		if (keyIcon->keyCount() > 0) {
			bg->brightness(0.8f -
			               (std::min(6, keyIcon->keyCount()) / 20.0f));
		} else {
			bg->resetColor();
		}
	}

protected:
	// Java: @Override protected void createChildren() (:251-264)
	void createChildren() override {
		Button::createChildren();

		bg = spd::makeRef<watabou::noosa::Image>(menuButtonAtlas(), 2, 2, 13,
		                                         11);
		add(bg);

		journalIcon = spd::makeRef<watabou::noosa::Image>(
		    menuButtonAtlas(), 31, 0, 11, 6);
		add(journalIcon);

		keyIcon = spd::makeRef<KeyDisplay>();
		add(keyIcon);
		updateKeyDisplay();

		// Java's constructor body runs after super() has built the children
		// (:239-244).
		width_ = bg->width + 4;
		height_ = bg->height + 10;
	}

	// Java: @Override protected void layout() (:266-282)
	void layout() override {
		Button::layout();

		bg->x = x_ + 2;
		bg->y = y_ + 8;

		journalIcon->x = bg->x + (bg->widthScaled() -
		                          journalIcon->widthScaled()) /
		                             2.0f;
		journalIcon->y = bg->y + (bg->heightScaled() -
		                          journalIcon->heightScaled()) /
		                             2.0f;
		scenes::PixelScene::align(journalIcon.get());

		keyIcon->x = bg->x + 1;
		keyIcon->y = bg->y + 1;
		keyIcon->width = bg->width - 2;
		keyIcon->height = bg->height - 2;
		scenes::PixelScene::align(keyIcon.get());
	}

	// Java: @Override public void update() (:286-298)
	void update() override {
		Button::update();

		if (flashingPage.has_value()) {
			time += watabou::noosa::Game::elapsed;
			journalIcon->am =
			    std::abs(std::cos(StatusPane::FLASH_RATE * time));
			keyIcon->am = journalIcon->am;
			bg->brightness(0.5f + journalIcon->am);
			if (time >= 3.14159265358979323846 / StatusPane::FLASH_RATE) {
				time = 0;
			}
		}
	}

	// Java: @Override protected void onPointerDown() (:311-315)
	void onPointerDown() override {
		bg->brightness(1.5f);
		// Java: Sample.INSTANCE.play( Assets.Sounds.CLICK ).
		watabou::noosa::Sample::instance().play(Assets::Sounds::CLICK);
	}

	// Java: @Override protected void onPointerUp() (:317-324)
	void onPointerUp() override {
		if (keyIcon->keyCount() > 0) {
			bg->brightness(0.8f -
			               (std::min(6, keyIcon->keyCount()) / 20.0f));
		} else {
			bg->resetColor();
		}
	}

	// Java: @Override protected void onClick() (:326-360)
	void onClick() override {
		time = 0;
		keyIcon->am = journalIcon->am = 1;

		if (flashingPage.has_value()) {
			if (flashingDoc.has_value() &&
			    *flashingDoc == journal::Document::ALCHEMY_GUIDE) {
				windows::WndJournal::last_index = 2;
				scenes::GameScene::show(
				    scenes::PixelScene::makeRestorableWindow<
				        windows::WndJournal>());
			} else if (flashingDoc.has_value() &&
			           journal::Document::pageNames(*flashingDoc)
			               .contains(spd::String(*flashingPage))) {
				if (flashingDoc == journal::Document::ADVENTURERS_GUIDE) {
					windows::WndJournal::last_index = 1;
				} else if (journal::Document::isLoreDoc(*flashingDoc)) {
					windows::WndJournal::last_index = 3;
					// Java (:294): the lore page opens on the catalog's
					// lore tab.
					windows::WndJournal::catalogItemIdx(3);
				}
				auto wnd = spd::makeRef<IntroWndStory>(
				    spd::Ref<watabou::noosa::Image>(),
				    journal::Document::pageTitle(*flashingDoc,
				                                 spd::String(*flashingPage))
				        .str(),
				    journal::Document::pageBody(*flashingDoc,
				                                spd::String(*flashingPage))
				        .str());
				scenes::GameScene::show(wnd);
				journal::Document::readPage(*flashingDoc,
				                            spd::String(*flashingPage));
			} else {
				scenes::GameScene::show(
				    scenes::PixelScene::makeRestorableWindow<
				        windows::WndJournal>());
			}
			flashingPage.reset();
		} else {
			scenes::GameScene::show(
			    scenes::PixelScene::makeRestorableWindow<
			        windows::WndJournal>());
		}
	}

	// Java: @Override protected String hoverText() (:362-365)
	std::string hoverText() override {
		return titleCaseMessage(&kWndKeyBindingsClass, "journal");
	}

private:
	// Java: private Image bg; private Image journalIcon;
	//         private KeyDisplay keyIcon; (:232-234)
	spd::Ref<watabou::noosa::Image> bg;
	spd::Ref<watabou::noosa::Image> journalIcon;
	spd::Ref<KeyDisplay> keyIcon;

	// Java: private Document flashingDoc = null; private String flashingPage =
	// null; (:236-237). std::optional is Java's nullable reference.
	std::optional<journal::Document::Type> flashingDoc;
	std::optional<std::string> flashingPage;

	// Java: private float time; (:284)
	float time = 0.0f;
};

// Java: private static class MenuButton extends Button (:368-420)
class MenuPane::MenuButton : public Button {
public:
	MenuButton() = default;

protected:
	// Java: @Override protected void createChildren() (:379-385)
	void createChildren() override {
		Button::createChildren();

		image = spd::makeRef<watabou::noosa::Image>(menuButtonAtlas(), 17, 2,
		                                           12, 11);
		add(image);

		// Java's constructor body (:372-376).
		width_ = image->width + 4;
		height_ = image->height + 10;
	}

	// Java: @Override protected void layout() (:387-393)
	void layout() override {
		Button::layout();

		image->x = x_ + 2;
		image->y = y_ + 8;
	}

	// Java: @Override protected void onPointerDown() (:395-399)
	void onPointerDown() override {
		image->brightness(1.5f);
		// Java: Sample.INSTANCE.play( Assets.Sounds.CLICK ).
		watabou::noosa::Sample::instance().play(Assets::Sounds::CLICK);
	}

	// Java: @Override protected void onPointerUp() (:401-404)
	void onPointerUp() override { image->resetColor(); }

	// Java: @Override protected void onClick() (:406-409)
	void onClick() override {
		scenes::GameScene::show(
		    scenes::PixelScene::makeRestorableWindow<windows::WndGame>());
	}

	// Java: @Override public GameAction keyAction() (:411-414)
	watabou::input::GameAction keyAction() override {
		return watabou::input::GameAction::back();
	}

	// Java: @Override protected String hoverText() (:416-419)
	std::string hoverText() override {
		return titleCaseMessage(&kWndKeyBindingsClass, "menu");
	}

private:
	// Java: private Image image; (:370)
	spd::Ref<watabou::noosa::Image> image;
};

spd::Ref<MenuPane> MenuPane::create() {
	auto pane = spd::makeRef<MenuPane>();
	pane->init();
	return pane;
}

// Java: @Override protected void createChildren() (:74-154)
void MenuPane::createChildren() {
	watabou::noosa::ui::Component::createChildren();

	bg = spd::makeRef<watabou::noosa::Image>(menuAtlas(), 1, 0, 31, 21);
	add(bg);

	versionOverflowBG = spd::makeRef<watabou::noosa::NinePatch>(
	    bg->texture, 1, 22, 6, 8, 3, 0, 2, 0);
	add(versionOverflowBG);

	// Java: new BitmapText( "v" + Game.version, PixelScene.pixelFont ).
	// Game.version (the display string) has no C++ counterpart: Dungeon.version
	// and SPDSettings.version are save-format integers, and main_pc.cpp keeps
	// its own "4.0.3" banner. The label stays "v".
	version = spd::makeRef<watabou::noosa::BitmapText>("v");
	version->hardlight(0xCACFC2);
	add(version);

	const levels::Level::Feeling feeling =
	    Dungeon::level != nullptr ? Dungeon::level->feeling
	                              : levels::Level::Feeling::NONE;
	depthIcon = ui::get(feeling);
	add(depthIcon);

	depthText = spd::makeRef<watabou::noosa::BitmapText>(
	    std::to_string(Dungeon::depth));
	depthText->hardlight(0xCACFC2);
	depthText->measure();
	add(depthText);

	depthButton = spd::makeRef<DepthButton>();
	depthButton->init();
	add(depthButton);

	if (Challenges::activeChallenges() > 0) {
		challengeIcon = ui::get(Icons::CHAL_COUNT);
		add(challengeIcon);

		challengeText = spd::makeRef<watabou::noosa::BitmapText>(
		    std::to_string(Challenges::activeChallenges()));
		challengeText->hardlight(0xCACFC2);
		challengeText->measure();
		add(challengeText);

		challengeButton = spd::makeRef<ChallengeButton>();
		challengeButton->init();
		add(challengeButton);
	}

	btnJournal = spd::makeRef<JournalButton>();
	btnJournal->init();
	add(btnJournal);

	btnMenu = spd::makeRef<MenuButton>();
	btnMenu->init();
	add(btnMenu);

	// Java: pickedUp = new Toolbar.PickedUpItem(); add(pickedUp);
	pickedUp = spd::makeRef<Toolbar::PickedUpItem>();
	add(pickedUp);

	danger = DangerIndicator::create();
	add(danger);
}

// Java: @Override protected void layout() (:156-212)
void MenuPane::layout() {
	watabou::noosa::ui::Component::layout();

	bg->x = x_;
	bg->y = y_;

	version->scale.set(scenes::PixelScene::align(0.5f));
	version->measure();

	float rightMargin = watabou::utils::DeviceCompat::isDesktop() ? 1.0f : 8.0f;
	// don't care about hiding 'indev'
	if (watabou::utils::DeviceCompat::isDebug()) rightMargin = 1.0f;
	float overFlow = version->widthScaled() - (bg->width - 4 - rightMargin);
	if (overFlow >= 1) {
		version->x = x_ + 2 - overFlow;
		versionOverflowBG->size(overFlow + 3, 8);
		versionOverflowBG->x = version->x - 3;
		versionOverflowBG->y = y_;
	} else {
		version->x = x_ + 3;
		versionOverflowBG->visible = false;
	}
	version->y = y_ + 3 - (version->baseLine() * version->scale.y) / 2.0f;
	version->y -= 0.001f;
	scenes::PixelScene::align(version.get());

	btnMenu->setPos(x_ + WIDTH - btnMenu->width(), y_);

	btnJournal->setPos(btnMenu->left() - btnJournal->width() + 2, y_);

	depthIcon->x =
	    btnJournal->left() - 7 + (7 - depthIcon->widthScaled()) / 2.0f - 0.1f;
	depthIcon->y = y_ + 8;
	scenes::PixelScene::align(depthIcon.get());

	depthText->scale.set(scenes::PixelScene::align(0.67f));
	depthText->x = depthIcon->x +
	               (depthIcon->widthScaled() - depthText->widthScaled()) /
	                   2.0f;
	depthText->y = depthIcon->y + depthIcon->heightScaled();
	scenes::PixelScene::align(depthText.get());

	depthButton->setRect(depthIcon->x, depthIcon->y, depthIcon->widthScaled(),
	                     depthIcon->heightScaled() +
	                         depthText->heightScaled());

	if (challengeIcon != nullptr) {
		challengeIcon->x = btnJournal->left() - 14 +
		                   (7 - challengeIcon->widthScaled()) / 2.0f - 0.1f;
		challengeIcon->y = depthIcon->y;
		scenes::PixelScene::align(challengeIcon.get());

		challengeText->scale.set(scenes::PixelScene::align(0.67f));
		challengeText->x =
		    challengeIcon->x +
		    (challengeIcon->widthScaled() - challengeText->widthScaled()) /
		        2.0f;
		challengeText->y = challengeIcon->y + challengeIcon->heightScaled();
		scenes::PixelScene::align(challengeText.get());

		challengeButton->setRect(challengeIcon->x, challengeIcon->y,
		                         challengeIcon->widthScaled(),
		                         challengeIcon->heightScaled() +
		                             challengeText->heightScaled());
	}

	// Java: danger.setPos( x + WIDTH - danger.width(), y + bg.height + 1 );
	//       danger.setSize( camera.width - danger.width(), danger.height() );
	// The camera is null when the pane is not attached to a scene yet.
	if (danger != nullptr) {
		danger->setPos(x_ + WIDTH - danger->width(), y_ + bg->height + 1);
		watabou::noosa::Camera* cam = camera();
		if (cam != nullptr) {
			danger->setSize(static_cast<float>(cam->width) - danger->width(),
			                danger->height());
		}
	}
}

// Java: public void pickup(Item item, int cell) (:214-219)
void MenuPane::pickup(spd::Ref<items::Item> item, int cell) {
	if (pickedUp != nullptr && btnJournal != nullptr) {
		pickedUp->reset(item.get(), cell, btnJournal->centerX(),
		                btnJournal->centerY() - btnJournal->height() / 2);
	}
}

// Java: public void flashForPage( Document doc, String page ) (:221-224)
void MenuPane::flashForPage(journal::Document::Type doc,
                            const std::string& page) {
	if (btnJournal) {
		btnJournal->flashingDoc = doc;
		btnJournal->flashingPage = page;
	}
}

// Java: public void updateKeys() (:226-228)
void MenuPane::updateKeys() {
	if (btnJournal) btnJournal->updateKeyDisplay();
}

std::optional<journal::Document::Type> MenuPane::flashingDocument() const {
	return btnJournal != nullptr ? btnJournal->flashingDoc : std::nullopt;
}

std::optional<std::string> MenuPane::flashingPage() const {
	return btnJournal != nullptr ? btnJournal->flashingPage : std::nullopt;
}

int MenuPane::keyDisplayCount() const {
	if (btnJournal == nullptr || btnJournal->keyIcon == nullptr) {
		return 0;
	}
	return btnJournal->keyIcon->keyCount();
}

bool MenuPane::pickedUpVisible() const {
	return pickedUp != nullptr && pickedUp->visible;
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
