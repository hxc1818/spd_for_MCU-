// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndGame.
// See WndGame.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndGame.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GamesInProgress.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/HeroSelectScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/InterlevelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/RankingsScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/TitleScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndChallenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndSettings.h"

#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

// Messages.get(this, ...) chain: WndGame -> Window -> Object.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kWindowClass{
    "com.shatteredpixel.shatteredpixeldungeon.ui.Window", &kObjectClass};
const messages::MessageClass kWndGameClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndGame",
    &kWindowClass};

}  // namespace

WndGame::WndGame() : Window() {
	// Java: RedButton curBtn;
	//       addButton( curBtn = new RedButton(
	//           Messages.get(this, "settings") ) { onClick() {
	//               hide(); GameScene.show(new WndSettings()); } } );
	//       curBtn.icon(Icons.get(Icons.PREFS));
	spd::Ref<ui::RedButton> curBtn = ui::RedButton::create(
	    messages::Messages::get(&kWndGameClass, "settings").str());
	curBtn->setOnClick([this]() {
		hide();
		// Java: GameScene.show(new WndSettings()).
		scenes::GameScene::show(
		    scenes::PixelScene::makeRestorableWindow<WndSettings>());
	});
	addButton(curBtn);
	curBtn->icon(ui::get(ui::Icons::PREFS));

	// Java: if (Dungeon.challenges > 0) { addButton( curBtn = new RedButton(
	//           Messages.get(this, "challenges") ) { onClick() {
	//               hide(); GameScene.show(
	//                   new WndChallenges( Dungeon.challenges, false ) );
	//           } } ); curBtn.icon(Icons.get(Icons.CHALLENGE_COLOR)); }
	if (Dungeon::challenges > 0) {
		curBtn = ui::RedButton::create(
		    messages::Messages::get(&kWndGameClass, "challenges").str());
		curBtn->setOnClick([this]() {
			hide();
			scenes::GameScene::show(spd::makeRef<WndChallenges>(
			    Dungeon::challenges, false));
		});
		addButton(curBtn);
		curBtn->icon(ui::get(ui::Icons::CHALLENGE_COLOR));
	}

	// Java: if (Dungeon.hero == null || !Dungeon.hero.isAlive()) { ... }
	if (Dungeon::hero == nullptr || !Dungeon::hero->isAlive()) {
		// Java: addButton( curBtn = new RedButton(
		//           Messages.get(this, "start") ) { onClick() {
		//               GamesInProgress.selectedClass = Dungeon.hero.heroClass;
		//               GamesInProgress.curSlot = GamesInProgress.firstEmpty();
		//               ShatteredPixelDungeon.switchScene(HeroSelectScene.class);
		//           } } );
		//       curBtn.icon(Icons.get(Icons.ENTER));
		//       curBtn.textColor(Window.TITLE_COLOR);
		curBtn = ui::RedButton::create(
		    messages::Messages::get(&kWndGameClass, "start").str());
		curBtn->setOnClick([]() {
			// Java dereferences Dungeon.hero here (it can be null in the
			// condition that added this button); keep the same read guarded.
			if (Dungeon::hero != nullptr) {
				GamesInProgress::selectedClass =
				    Dungeon::hero->heroClass;
			}
			GamesInProgress::curSlot = GamesInProgress::firstEmpty();
			// Java: ShatteredPixelDungeon.switchScene(HeroSelectScene).
			watabou::noosa::Game::switchScene(
			    &scenes::HeroSelectScene::createScene);
		});
		addButton(curBtn);
		curBtn->icon(ui::get(ui::Icons::ENTER));
		curBtn->textColor(TITLE_COLOR);

		// Java: addButton( curBtn = new RedButton(
		//           Messages.get(this, "rankings") ) { onClick() {
		//               InterlevelScene.mode = InterlevelScene.Mode.DESCEND;
		//               Game.switchScene( RankingsScene.class ); } } );
		//       curBtn.icon(Icons.get(Icons.RANKINGS));
		curBtn = ui::RedButton::create(
		    messages::Messages::get(&kWndGameClass, "rankings").str());
		curBtn->setOnClick([]() {
			// Java: InterlevelScene.mode = Mode.DESCEND;
			//       Game.switchScene(RankingsScene).
			scenes::InterlevelScene::mode =
			    scenes::InterlevelScene::Mode::DESCEND;
			watabou::noosa::Game::switchScene(
			    &scenes::RankingsScene::createScene);
		});
		addButton(curBtn);
		curBtn->icon(ui::get(ui::Icons::RANKINGS));
	}

	// Java: addButton(curBtn = new RedButton(Messages.get(this, "menu")) {
	//           onClick() { try { Dungeon.saveAll(); }
	//                       catch (IOException e) { reportException(e); }
	//                       Game.switchScene(TitleScene.class); } });
	//       curBtn.icon(Icons.get(Icons.DISPLAY));
	//       if (SPDSettings.intro()) curBtn.enable(false);
	curBtn = ui::RedButton::create(
	    messages::Messages::get(&kWndGameClass, "menu").str());
	curBtn->setOnClick([]() {
		// Java: try { Dungeon.saveAll(); } catch (IOException e) {
		//           ShatteredPixelDungeon.reportException(e); }
		//       Game.switchScene(TitleScene.class);
		// The no-exceptions port records a failed write in
		// Dungeon::saveLoadError instead of throwing.
		Dungeon::saveAll();
		watabou::noosa::Game::switchScene(
		    &scenes::TitleScene::createScene);
	});
	addButton(curBtn);
	curBtn->icon(ui::get(ui::Icons::DISPLAY));
	if (SPDSettings::intro()) curBtn->enable(false);

	// Java: resize( WIDTH, pos );
	resize(WIDTH, pos);
}

// Java: private void addButton( RedButton btn )
void WndGame::addButton(spd::Ref<ui::RedButton> btn) {
	// Java: add( btn );
	//       btn.setRect( 0, pos > 0 ? pos += GAP : 0, WIDTH, BTN_HEIGHT );
	//       pos += BTN_HEIGHT;
	buttons_.push_back(btn);
	add(btn);
	if (pos > 0) pos += GAP;
	btn->setRect(0.0f, static_cast<float>(pos), static_cast<float>(WIDTH),
	             static_cast<float>(BTN_HEIGHT));
	pos += BTN_HEIGHT;
}

// Java: private void addButtons( RedButton btn1, RedButton btn2 )
void WndGame::addButtons(spd::Ref<ui::RedButton> btn1,
                         spd::Ref<ui::RedButton> btn2) {
	// Java: add( btn1 );
	//       btn1.setRect( 0, pos > 0 ? pos += GAP : 0,
	//                     (WIDTH - GAP) / 2, BTN_HEIGHT );
	//       add( btn2 );
	//       btn2.setRect( btn1.right() + GAP, btn1.top(),
	//                     WIDTH - btn1.right() - GAP, BTN_HEIGHT );
	//       pos += BTN_HEIGHT;
	buttons_.push_back(btn1);
	buttons_.push_back(btn2);
	add(btn1);
	if (pos > 0) pos += GAP;
	btn1->setRect(0.0f, static_cast<float>(pos),
	              static_cast<float>((WIDTH - GAP) / 2),
	              static_cast<float>(BTN_HEIGHT));
	add(btn2);
	btn2->setRect(btn1->right() + static_cast<float>(GAP), btn1->top(),
	              static_cast<float>(WIDTH) - btn1->right() -
	                  static_cast<float>(GAP),
	              static_cast<float>(BTN_HEIGHT));
	pos += BTN_HEIGHT;
}

// Port-only test accessors: the RedButtons in add order (Java's children).
int WndGame::buttonCount() const {
	return static_cast<int>(buttons_.size());
}

spd::Ref<ui::RedButton> WndGame::button(int index) const {
	if (index < 0 || index >= static_cast<int>(buttons_.size())) {
		return nullptr;
	}
	return buttons_[static_cast<size_t>(index)];
}

namespace {

const bool kRegisteredWndGame =
	SPD_REGISTER_WINDOW(WndGame::JAVA_NAME, WndGame);

}  // namespace

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
