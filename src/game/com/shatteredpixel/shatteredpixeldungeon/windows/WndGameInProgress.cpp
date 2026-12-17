// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndGameInProgress.
// See WndGameInProgress.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndGameInProgress.h"

#include <string>
#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GamesInProgress.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ShatteredPixelDungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/InterlevelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/StartScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/HeroSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ActionIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/DungeonSeed.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndChallenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"
#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

// Messages.get(this, ...) chain: WndGameInProgress -> Window -> Object.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kWindowClass{
    "com.shatteredpixel.shatteredpixeldungeon.ui.Window", &kObjectClass};
const messages::MessageClass kWndGameInProgressClass{
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndGameInProgress",
    &kWindowClass};

// Java's anonymous WndOptions in the Erase handler.
class EraseWarnOptions : public WndOptions {
public:
	EraseWarnOptions(int slot, spd::Ref<watabou::noosa::Image> icon,
	                 const std::string& title, const std::string& message,
	                 const std::string& yes, const std::string& no)
	    : WndOptions(std::move(icon), title, message,
	                 std::vector<std::string>{yes, no}),
	      slot_(slot) {}

protected:
	void onSelect(int index) override {
		WndOptions::onSelect(index);
		if (index == 0) {
			// Java: Dungeon.deleteGame(slot, true);
			Dungeon::deleteGame(slot_, true);
			// Java: ShatteredPixelDungeon.switchNoFade(StartScene.class);
			ShatteredPixelDungeon::switchNoFade(scenes::StartScene::createScene);
		}
	}

private:
	int slot_;
};

}  // namespace

// Java: public WndGameInProgress(final int slot)
WndGameInProgress::WndGameInProgress(int slot) : Window() {
	// Java: final GamesInProgress.Info info = GamesInProgress.check(slot);
	spd::Ref<GamesInProgress::Info> info = GamesInProgress::check(slot);
	if (info == nullptr) {
		spd::throwJavaException(
		    "NullPointerException",
		    "WndGameInProgress: GamesInProgress.check(%d) returned null",
		    slot);
	}

	// Java: String className = null;
	//       if (info.subClass != HeroSubClass.NONE) className =
	//           info.subClass.title();
	//       else className = info.heroClass.title();
	std::string className;
	const actors::hero::HeroSubClass subClass =
	    info->subClass.value_or(actors::hero::HeroSubClass::NONE);
	if (subClass != actors::hero::HeroSubClass::NONE) {
		className =
		    actors::hero::heroSubClassTitle(subClass).str();
	} else {
		if (!info->heroClass.has_value()) {
			spd::throwJavaException(
			    "NullPointerException",
			    "WndGameInProgress: Info.heroClass is null");
		}
		className =
		    actors::hero::heroClassTitle(*info->heroClass).str();
	}

	// Java: IconTitle title = new IconTitle();
	//       title.icon( HeroSprite.avatar(info.heroClass, info.armorTier) );
	//       title.label( Messages.get(this, "title", info.level, className)
	//                          .toUpperCase(Locale.ENGLISH) );
	//       title.color(Window.TITLE_COLOR);
	//       title.setRect( 0, 0, WIDTH, 0 );
	//       add(title);
	spd::Ref<IconTitle> title = spd::makeRef<IconTitle>();
	title->icon(actors::sprites::HeroSprite::avatar(
	    info->heroClass.value_or(actors::hero::HeroClass::WARRIOR),
	    info->armorTier));
	title->label(messages::Messages::upperCase(
	                 messages::Messages::get(&kWndGameInProgressClass, "title",
	                                         info->level, className))
	                 .str());
	title->color(TITLE_COLOR);
	title->setRect(0.0f, 0.0f, static_cast<float>(WIDTH), 0.0f);
	add(title);

	// Java: if (info.challenges > 0) GAP -= 2;
	if (info->challenges > 0) GAP -= 2;

	// Java: pos = title.bottom() + GAP;
	pos = title->bottom() + static_cast<float>(GAP);

	// Java: if (info.challenges > 0) { RedButton btnChallenges = ...;
	//           btnChallenges.icon(Icons.get(Icons.CHALLENGE_COLOR));
	//           float btnW = btnChallenges.reqWidth() + 2;
	//           btnChallenges.setRect( (WIDTH - btnW)/2, pos, btnW , 18 );
	//           add( btnChallenges );
	//           pos = btnChallenges.bottom() + GAP; }
	if (info->challenges > 0) {
		spd::Ref<ui::RedButton> btnChallenges = ui::RedButton::create(
		    messages::Messages::get(&kWndGameInProgressClass, "challenges")
		        .str());
		btnChallenges->setOnClick([challenges = info->challenges]() {
			// Java: Game.scene().add( new WndChallenges( info.challenges,
			//                                           false ) );
			if (watabou::noosa::Game::scene() != nullptr) {
				watabou::noosa::Game::scene()->add(
				    spd::makeRef<WndChallenges>(challenges, false));
			}
		});
		btnChallenges->icon(ui::get(ui::Icons::CHALLENGE_COLOR));
		const float btnW = btnChallenges->reqWidth() + 2.0f;
		btnChallenges->setRect((static_cast<float>(WIDTH) - btnW) / 2.0f, pos,
		                       btnW, 18.0f);
		add(btnChallenges);
		pos = btnChallenges->bottom() + static_cast<float>(GAP);
	}

	// Java: pos += GAP;
	pos += static_cast<float>(GAP);

	// Java: int strBonus = info.strBonus;
	//       if (strBonus > 0) statSlot( str, info.str + " + " + strBonus );
	//       else if (strBonus < 0) statSlot( str, info.str + " - " + -strBonus );
	//       else statSlot( str, info.str );
	const int strBonus = info->strBonus;
	if (strBonus > 0) {
		statSlot(messages::Messages::get(&kWndGameInProgressClass, "str")
		             .str(),
		         std::to_string(info->str) + " + " + std::to_string(strBonus));
	} else if (strBonus < 0) {
		statSlot(messages::Messages::get(&kWndGameInProgressClass, "str")
		             .str(),
		         std::to_string(info->str) + " - " +
		             std::to_string(-strBonus));
	} else {
		statSlot(messages::Messages::get(&kWndGameInProgressClass, "str")
		             .str(),
		         info->str);
	}

	// Java: if (info.shld > 0) statSlot( health,
	//                                      info.hp + "+" + info.shld + "/" + info.ht );
	//       else statSlot( health, (info.hp) + "/" + info.ht );
	if (info->shld > 0) {
		statSlot(messages::Messages::get(&kWndGameInProgressClass, "health")
		             .str(),
		         std::to_string(info->hp) + "+" +
		             std::to_string(info->shld) + "/" +
		             std::to_string(info->ht));
	} else {
		statSlot(messages::Messages::get(&kWndGameInProgressClass, "health")
		             .str(),
		         std::to_string(info->hp) + "/" + std::to_string(info->ht));
	}

	// Java: statSlot( exp, info.exp + "/" + Hero.maxExp(info.level) );
	statSlot(messages::Messages::get(&kWndGameInProgressClass, "exp").str(),
	         std::to_string(info->exp) + "/" +
	             std::to_string(actors::hero::Hero::maxExp(info->level)));

	// Java: pos += GAP;
	pos += static_cast<float>(GAP);

	// Java: statSlot( gold, info.goldCollected );
	//       statSlot( depth, info.maxDepth );
	statSlot(messages::Messages::get(&kWndGameInProgressClass, "gold").str(),
	         info->goldCollected);
	statSlot(messages::Messages::get(&kWndGameInProgressClass, "depth").str(),
	         info->maxDepth);

	// Java: if (info.daily) { ... } else if (!info.customSeed.isEmpty()) { ... }
	//       else statSlot( dungeon_seed, DungeonSeed.convertToCode(info.seed) );
	if (info->daily) {
		if (info->dailyReplay) {
			statSlot(
			    messages::Messages::get(&kWndGameInProgressClass, "replay_for")
			        .str(),
			    "_" + info->customSeed.str() + "_");
		} else {
			statSlot(
			    messages::Messages::get(&kWndGameInProgressClass, "daily_for")
			        .str(),
			    "_" + info->customSeed.str() + "_");
		}
	} else if (!info->customSeed.empty()) {
		statSlot(
		    messages::Messages::get(&kWndGameInProgressClass, "custom_seed")
		        .str(),
		    "_" + info->customSeed.str() + "_");
	} else {
		statSlot(
		    messages::Messages::get(&kWndGameInProgressClass, "dungeon_seed")
		        .str(),
		    utils::DungeonSeed::convertToCode(info->seed).str());
	}

	// Java: pos += GAP;
	pos += static_cast<float>(GAP);

	// Java: RedButton cont = new RedButton(Messages.get(this, "continue")) {
	//           onClick() { super.onClick(); GamesInProgress.curSlot = slot;
	//                       Dungeon.hero = null;
	//                       Dungeon.daily = Dungeon.dailyReplay = false;
	//                       ActionIndicator.clearAction();
	//                       InterlevelScene.mode = InterlevelScene.Mode.CONTINUE;
	//                       ShatteredPixelDungeon.switchScene(
	//                           InterlevelScene.class); } };
	spd::Ref<ui::RedButton> cont = ui::RedButton::create(
	    messages::Messages::get(&kWndGameInProgressClass, "continue").str());
	cont->setOnClick([slot]() {
		GamesInProgress::curSlot = slot;
		Dungeon::hero = nullptr;
		Dungeon::daily = false;
		Dungeon::dailyReplay = false;
		// Java: ActionIndicator.clearAction();
		ui::ActionIndicator::clearAction();
		// Java: InterlevelScene.mode = InterlevelScene.Mode.CONTINUE;
		//       ShatteredPixelDungeon.switchScene(InterlevelScene.class);
		scenes::InterlevelScene::mode =
		    scenes::InterlevelScene::Mode::CONTINUE;
		watabou::noosa::Game::switchScene(
		    scenes::InterlevelScene::createScene);
	});

	// Java: RedButton erase = new RedButton(Messages.get(this, "erase")) {
	//           onClick() { super.onClick();
	//             ShatteredPixelDungeon.scene().add(new WndOptions(...) {
	//               onSelect(int index) { if (index == 0) {
	//                   Dungeon.deleteGame(slot, true);
	//                   ShatteredPixelDungeon.switchNoFade(StartScene.class);
	//               } } }); } };
	spd::Ref<ui::RedButton> erase = ui::RedButton::create(
	    messages::Messages::get(&kWndGameInProgressClass, "erase").str());
	erase->setOnClick([slot]() {
		spd::Ref<EraseWarnOptions> warn = spd::makeRef<EraseWarnOptions>(
		    slot, ui::get(ui::Icons::WARNING),
		    messages::Messages::get(&kWndGameInProgressClass,
		                            "erase_warn_title")
		        .str(),
		    messages::Messages::get(&kWndGameInProgressClass,
		                            "erase_warn_body")
		        .str(),
		    messages::Messages::get(&kWndGameInProgressClass,
		                            "erase_warn_yes")
		        .str(),
		    messages::Messages::get(&kWndGameInProgressClass,
		                            "erase_warn_no")
		        .str());
		if (watabou::noosa::Game::scene() != nullptr) {
			watabou::noosa::Game::scene()->add(warn);
		}
	});

	// Java: cont.icon(Icons.get(Icons.ENTER));
	//       cont.setRect(0, pos, WIDTH/2 -1, 20);
	//       add(cont);
	cont->icon(ui::get(ui::Icons::ENTER));
	cont->setRect(0.0f, pos, static_cast<float>(WIDTH) / 2.0f - 1.0f, 20.0f);
	add(cont);

	// Java: erase.icon(Icons.get(Icons.CLOSE));
	//       erase.setRect(WIDTH/2 + 1, pos, WIDTH/2 - 1, 20);
	//       add(erase);
	erase->icon(ui::get(ui::Icons::CLOSE));
	erase->setRect(static_cast<float>(WIDTH) / 2.0f + 1.0f, pos,
	               static_cast<float>(WIDTH) / 2.0f - 1.0f, 20.0f);
	add(erase);

	// Java: resize(WIDTH, (int)cont.bottom()+1);
	resize(WIDTH, static_cast<int>(cont->bottom()) + 1);
}

// Java: private void statSlot( String label, String value )
void WndGameInProgress::statSlot(const std::string& label,
                                 const std::string& value) {
	// Java: int size = 8;
	//       RenderedTextBlock txt;
	//       do { txt = PixelScene.renderTextBlock( label, size ); size--; }
	//       while (txt.width() >= WIDTH * 0.55f);
	int size = 8;
	spd::Ref<ui::RenderedTextBlock> txt;
	do {
		txt = spd::makeRef<ui::RenderedTextBlock>(label, size);
		--size;
	} while (size >= 1 &&
	         txt->width() >= static_cast<float>(WIDTH) * 0.55f);
	// Java: txt.setPos(0, pos + (6 - txt.height())/2);
	//       PixelScene.align(txt);
	//       add( txt );
	txt->setPos(0.0f, pos + (6.0f - txt->height()) / 2.0f);
	scenes::PixelScene::align(txt.get());
	add(txt);

	// Java: size = 8;
	//       do { txt = PixelScene.renderTextBlock( value, size ); size--; }
	//       while (txt.width() >= WIDTH * 0.45f);
	size = 8;
	do {
		txt = spd::makeRef<ui::RenderedTextBlock>(value, size);
		--size;
	} while (size >= 1 &&
	         txt->width() >= static_cast<float>(WIDTH) * 0.45f);
	// Java: txt.setPos(WIDTH * 0.55f, pos + (6 - txt.height())/2);
	//       PixelScene.align(txt);
	//       add( txt );
	txt->setPos(static_cast<float>(WIDTH) * 0.55f,
	            pos + (6.0f - txt->height()) / 2.0f);
	scenes::PixelScene::align(txt.get());
	add(txt);

	// Java: pos += GAP + txt.height();
	pos += static_cast<float>(GAP) + txt->height();
}

// Java: private void statSlot( String label, int value )
void WndGameInProgress::statSlot(const std::string& label, int value) {
	// Java: statSlot( label, Integer.toString( value ) );
	statSlot(label, std::to_string(value));
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
