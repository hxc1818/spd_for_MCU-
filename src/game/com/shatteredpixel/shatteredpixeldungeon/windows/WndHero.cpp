// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndHero.
// See WndHero.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndHero.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>
#include <string>
#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/HeroDisguise.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/HeroSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIcon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/IconButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ScrollPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StatusPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TalentButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TalentsPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/DungeonSeed.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndHeroInfo.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndInfoBuff.h"
#include "game/com/watabou/input/KeyBindings.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/audio/Sample.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

int WndHero::lastIdx = 0;

namespace {

const messages::MessageClass WND_HERO = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndHero", nullptr};
const messages::MessageClass WND_HERO_STATS_TAB = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndHero$StatsTab",
    &WND_HERO};

// Java's anonymous IconTab subclasses all just run a callback after
// super.select().
class LambdaIconTab : public WndTabbed::IconTab {
public:
	LambdaIconTab(WndTabbed* owner, spd::Ref<watabou::noosa::Image> icon,
	              std::function<void(bool)> callback)
	    : IconTab(owner, std::move(icon)), callback_(std::move(callback)) {}

	void select(bool value) override {
		IconTab::select(value);
		if (callback_) callback_(value);
	}

private:
	std::function<void(bool)> callback_;
};

// The return type is Ref<Tab> so WndTabbed::add(Tab) is an exact match
// (Ref<LambdaIconTab> would convert to both Ref<Tab> and Ref<Gizmo>).
spd::Ref<WndTabbed::Tab> lambdaTab(WndTabbed* owner,
                                 spd::Ref<watabou::noosa::Image> icon,
                                 std::function<void(bool)> callback) {
	return spd::makeRef<LambdaIconTab>(owner, std::move(icon),
	                                  std::move(callback));
}

// Java: Hero.name() (Hero.java:427-433): the disguise's class title while
// HeroDisguise is attached, else className(). Hero.cpp (another lane) does not
// declare the override, so the body is repeated here.
spd::String heroName(actors::hero::Hero& hero) {
	const spd::Ref<actors::buffs::Buff> disguiseBuff = hero.buff(
	    "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.HeroDisguise");
	if (disguiseBuff != nullptr) {
		const spd::Ref<actors::buffs::HeroDisguise> disguise =
			std::static_pointer_cast<actors::buffs::HeroDisguise>(
			    disguiseBuff);
		if (!disguise->getDisguise().has_value()) {
			// Java NPEs: getDisguise() is null until fx() has rolled it.
			spd::throwJavaException(
				"NullPointerException",
				"WndHero::heroName: HeroDisguise has no disguise class yet "
				"(Java NPE'd at getDisguise().title(), Hero.java:429)");
		}
		return actors::hero::heroClassTitle(*disguise->getDisguise());
	}
	return hero.className();
}

// Java: GameScene.show(w) when the current scene is a GameScene, else
// Game.scene().addToFront(w). The Scene registry check stands in for
// `instanceof GameScene` (-fno-rtti).
void showWindow(const spd::Ref<ui::Window>& w) {
	if (scenes::GameScene::scene != nullptr &&
	    watabou::noosa::Game::scene() ==
	        static_cast<watabou::noosa::Scene*>(scenes::GameScene::scene)) {
		scenes::GameScene::show(w);
	} else if (watabou::noosa::Game::scene() != nullptr) {
		watabou::noosa::Game::scene()->addToFront(w);
	}
}

// Java's anonymous IconButton: runs a callback after Button.onClick().
class LambdaIconButton : public ui::IconButton {
public:
	LambdaIconButton(spd::Ref<watabou::noosa::Image> icon,
	                 std::function<void()> callback)
	    : IconButton(std::move(icon)), callback_(std::move(callback)) {}

protected:
	void onClick() override {
		ui::IconButton::onClick();
		if (callback_) callback_();
	}

private:
	std::function<void()> callback_;
};

}  // namespace

// Java: @Override public boolean onSignal(KeyEvent event) -- the HERO_INFO key
// closes the window. Window has no virtual onSignal in the port, so this is a
// separate key listener (the WndTabbed::TabKeyListener pattern).
class WndHero::InfoKeyListener
    : public watabou::input::KeyEvent::Listener {
public:
	explicit InfoKeyListener(WndHero* owner) : owner_(owner) {}

	void invalidate() { owner_ = nullptr; }

	bool onSignal(
	    const spd::Ref<watabou::input::KeyEvent>& event) override {
		if (owner_ == nullptr || !event) return false;
		if (event->pressed &&
		    watabou::input::KeyBindings::getActionForKey(*event) ==
		        SPDAction::HERO_INFO()) {
			owner_->onBackPressed();
			return true;
		}
		return false;
	}

private:
	WndHero* owner_;
};

class WndHero::StatsTab : public watabou::noosa::Group {
public:
	StatsTab() { initialize(); }

	// Java: public float height().
	float height() { return pos_; }

	void initialize() {
		for (const spd::Ref<watabou::noosa::Gizmo>& g : members_) {
			if (g) g->destroy();
		}
		clear();

		spd::Ref<actors::hero::Hero> hero = Dungeon::hero;
		if (!hero) return;

		const spd::String titleText = messages::Messages::upperCase(
		    messages::Messages::get(&WND_HERO_STATS_TAB, "title", hero->lvl,
		                            heroName(*hero)));
		spd::Ref<IconTitle> title = spd::makeRef<IconTitle>();
		title->icon(actors::sprites::HeroSprite::avatar(*hero));
		title->label(titleText.str());
		title->color(ui::Window::TITLE_COLOR);
		title->setRect(0.0f, 0.0f, static_cast<float>(WIDTH - 16), 0.0f);
		add(title);

		spd::Ref<ui::IconButton> infoButton = spd::makeRef<LambdaIconButton>(
		    ui::get(ui::Icons::INFO), [hero]() {
			    showWindow(spd::makeRef<WndHeroInfo>(hero->heroClass));
		    });
		infoButton->init();
		infoButton->setRect(title->right(), 0.0f, 16.0f, 16.0f);
		add(infoButton);

		pos_ = title->bottom() + 2.0f * static_cast<float>(GAP);

		const int strBonus = hero->STR() - hero->STR_;
		if (strBonus > 0) {
			statSlot(messages::Messages::get(&WND_HERO_STATS_TAB, "str")
			             .str(),
			         std::to_string(hero->STR_) + " + " +
			             std::to_string(strBonus));
		} else if (strBonus < 0) {
			statSlot(messages::Messages::get(&WND_HERO_STATS_TAB, "str")
			             .str(),
			         std::to_string(hero->STR_) + " - " +
			             std::to_string(-strBonus));
		} else {
			statSlot(messages::Messages::get(&WND_HERO_STATS_TAB, "str")
			             .str(),
			         std::to_string(hero->STR()));
		}
		if (hero->shielding() > 0) {
			statSlot(
			    messages::Messages::get(&WND_HERO_STATS_TAB, "health").str(),
			    std::to_string(hero->HP) + "+" +
			        std::to_string(hero->shielding()) + "/" +
			        std::to_string(hero->HT));
		} else {
			statSlot(
			    messages::Messages::get(&WND_HERO_STATS_TAB, "health").str(),
			    std::to_string(hero->HP) + "/" + std::to_string(hero->HT));
		}
		statSlot(messages::Messages::get(&WND_HERO_STATS_TAB, "exp").str(),
		         std::to_string(hero->exp) + "/" +
		             std::to_string(hero->maxExp()));

		pos_ += static_cast<float>(GAP);

		statSlot(messages::Messages::get(&WND_HERO_STATS_TAB, "gold").str(),
		         std::to_string(Statistics::goldCollected));
		statSlot(messages::Messages::get(&WND_HERO_STATS_TAB, "depth").str(),
		         std::to_string(Statistics::deepestFloor));
		if (Dungeon::daily) {
			if (!Dungeon::dailyReplay) {
				statSlot(
				    messages::Messages::get(&WND_HERO_STATS_TAB,
				                            "daily_for")
				        .str(),
				    "_" + Dungeon::customSeedText.str() + "_");
			} else {
				statSlot(
				    messages::Messages::get(&WND_HERO_STATS_TAB,
				                            "replay_for")
				        .str(),
				    "_" + Dungeon::customSeedText.str() + "_");
			}
		} else if (!Dungeon::customSeedText.empty()) {
			statSlot(messages::Messages::get(&WND_HERO_STATS_TAB,
			                                "custom_seed")
			             .str(),
			         "_" + Dungeon::customSeedText.str() + "_");
		} else {
			statSlot(messages::Messages::get(&WND_HERO_STATS_TAB,
			                                "dungeon_seed")
			             .str(),
			         utils::DungeonSeed::convertToCode(Dungeon::seed).str());
		}

		pos_ += static_cast<float>(GAP);
	}

private:
	static constexpr int GAP = 6;

	void statSlot(const std::string& label, const std::string& value) {
		int size = 8;
		spd::Ref<watabou::noosa::BitmapText> txt;
		do {
			txt = scenes::PixelScene::renderTextBlock(label, size);
			size--;
		} while (size > 0 &&
		         txt->widthScaled() >= static_cast<float>(WIDTH) * 0.55f);
		txt->x = 0.0f;
		txt->y = pos_ + (6.0f - txt->heightScaled()) / 2.0f;
		scenes::PixelScene::align(txt.get());
		add(txt);

		size = 8;
		do {
			txt = scenes::PixelScene::renderTextBlock(value, size);
			size--;
		} while (size > 0 &&
		         txt->widthScaled() >= static_cast<float>(WIDTH) * 0.45f);
		txt->x = static_cast<float>(WIDTH) * 0.55f;
		txt->y = pos_ + (6.0f - txt->heightScaled()) / 2.0f;
		scenes::PixelScene::align(txt.get());
		add(txt);

		pos_ += static_cast<float>(GAP) + txt->heightScaled();
	}

	float pos_ = 0.0f;
};

class WndHero::TalentsTab : public watabou::noosa::ui::Component {
public:
	void relayout() { layout(); }

	void scrollToBottom() {
		if (!pane) return;
		pane->scrollTo(0.0f, pane->content()->height() - pane->height());
	}

protected:
	void createChildren() override {
		watabou::noosa::ui::Component::createChildren();
		// TalentsPane(mode) reads Dungeon.hero.talents and asserts a hero
		// where Java would NPE. The window can be built without one (title
		// screen, headless test), so the pane is hero-only.
		if (Dungeon::hero) {
			pane = ui::TalentsPane::create(ui::TalentButton::Mode::UPGRADE);
			add(pane);
		}
	}

	void layout() override {
		watabou::noosa::ui::Component::layout();
		if (pane) pane->setRect(x_, y_, width_, height_);
	}

private:
	spd::Ref<ui::TalentsPane> pane;
};

class WndHero::BuffsTab : public watabou::noosa::ui::Component {
public:
	void relayout() { layout(); }

	void setupList() {
		spd::Ref<watabou::noosa::ui::Component> content = buffList->content();
		spd::Ref<actors::hero::Hero> hero = Dungeon::hero;
		if (!hero) return;

		for (const spd::Ref<actors::buffs::Buff>& buff : hero->buffs()) {
			if (buff && buff->icon() != ui::BuffIndicator::NONE) {
				spd::Ref<BuffSlot> slot = spd::makeRef<BuffSlot>(buff);
				slot->init();
				slot->setRect(0.0f, pos_, static_cast<float>(WIDTH),
				              slot->icon->height);
				content->add(slot);
				slots.push_back(slot);
				pos_ += static_cast<float>(GAP) + slot->height();
			}
		}
		content->setSize(buffList->width(), pos_);
		buffList->setSize(buffList->width(), buffList->height());
	}

protected:
	void createChildren() override {
		watabou::noosa::ui::Component::createChildren();
		buffList = spd::makeRef<BuffScrollPane>(
		    spd::makeRef<watabou::noosa::ui::Component>(), this);
		buffList->init();
		add(buffList);
	}

	void layout() override {
		watabou::noosa::ui::Component::layout();
		if (buffList) buffList->setRect(0.0f, 0.0f, width_, height_);
	}

private:
	static constexpr int GAP = 2;

	class BuffSlot : public watabou::noosa::ui::Component {
	public:
		explicit BuffSlot(spd::Ref<actors::buffs::Buff> buff)
		    : buff_(std::move(buff)) {}

		void createChildren() override {
			if (initialized_) return;
			initialized_ = true;

			icon = spd::makeRef<ui::BuffIcon>(*buff_, true);
			icon->y = y_;
			add(icon);

			txt = spd::makeRef<watabou::noosa::BitmapText>(
			    messages::Messages::titleCase(buff_->name()).str());
			txt->setPixelSize(8);
			txt->x = icon->width + static_cast<float>(GAP);
			txt->y = y_ + (icon->height - txt->heightScaled()) / 2.0f;
			scenes::PixelScene::align(txt.get());
			add(txt);
		}

		void layout() override {
			watabou::noosa::ui::Component::layout();
			if (!icon || !txt) return;
			icon->y = y_;
			txt->maxWidth(scenes::PixelScene::wrapWidth(
			    *txt, static_cast<int>(width_ - icon->width)));
			txt->x = icon->width + static_cast<float>(GAP);
			txt->y = y_ + (icon->height - txt->heightScaled()) / 2.0f;
			scenes::PixelScene::align(txt.get());
		}

		bool onClick(float px, float py) {
			if (inside(px, py)) {
				// Java: Sample.INSTANCE.play(Assets.Sounds.CLICK).
				watabou::noosa::Sample::instance().play(Assets::Sounds::CLICK);
				if (buff_) {
					showWindow(spd::makeRef<WndInfoBuff>(*buff_));
				}
				return true;
			}
			return false;
		}

		spd::Ref<ui::BuffIcon> icon;
		spd::Ref<watabou::noosa::BitmapText> txt;

	private:
		spd::Ref<actors::buffs::Buff> buff_;
		bool initialized_ = false;
	};

	class BuffScrollPane : public ui::ScrollPane {
	public:
		BuffScrollPane(spd::Ref<watabou::noosa::ui::Component> content,
		               BuffsTab* owner)
		    : ScrollPane(std::move(content)), owner_(owner) {}

		void onClick(float px, float py) override {
			if (owner_ == nullptr) return;
			for (const spd::Ref<BuffSlot>& slot : owner_->slots) {
				if (slot->onClick(px, py)) break;
			}
		}

	private:
		BuffsTab* owner_;
	};

	spd::Ref<ui::ScrollPane> buffList;
	std::vector<spd::Ref<BuffSlot>> slots;
	float pos_ = 0.0f;
};

WndHero::WndHero() : WndTabbed() {
	// Java's onSignal override: HERO_INFO closes the window. Added after
	// WndTabbed's tab listener, so (stack mode) it runs first.
	infoListener_ = spd::makeRef<InfoKeyListener>(this);
	watabou::input::KeyEvent::addKeyListener(infoListener_);

	resize(WIDTH, HEIGHT);

	stats = spd::makeRef<StatsTab>();
	add(stats);

	talents = spd::makeRef<TalentsTab>();
	add(talents);
	talents->init();
	talents->setRect(0.0f, 0.0f, static_cast<float>(WIDTH),
	                 static_cast<float>(HEIGHT));

	buffs = spd::makeRef<BuffsTab>();
	add(buffs);
	// Two-phase construction: setupList() reads the ScrollPane that
	// createChildren() builds, so init() must run first.
	buffs->init();
	buffs->setRect(0.0f, 0.0f, static_cast<float>(WIDTH),
	               static_cast<float>(HEIGHT));
	buffs->setupList();

	add(lambdaTab(
	    this, ui::get(ui::Icons::RANKINGS), [this](bool value) {
		    if (value) {
			    lastIdx = 0;
			    if (!stats->visible) {
				    stats->initialize();
			    }
		    }
		    stats->visible = stats->active = value;
	    }));

	add(lambdaTab(
	    this, ui::get(ui::Icons::TALENT), [this](bool value) {
		    if (value) lastIdx = 1;
		    if (value) ui::StatusPane::talentBlink = 0.0f;
		    talents->visible = talents->active = value;
	    }));

	add(lambdaTab(
	    this, ui::get(ui::Icons::BUFFS), [this](bool value) {
		    if (value) lastIdx = 2;
		    buffs->visible = buffs->active = value;
	    }));

	layoutTabs();

	talents->setRect(0.0f, 0.0f, static_cast<float>(WIDTH),
	                 static_cast<float>(HEIGHT));
	talents->scrollToBottom();
	talents->relayout();

	select(lastIdx);
}

WndHero::~WndHero() {
	if (infoListener_) {
		static_cast<InfoKeyListener*>(infoListener_.get())->invalidate();
		watabou::input::KeyEvent::removeKeyListener(infoListener_);
		infoListener_ = nullptr;
	}
}

void WndHero::destroy() {
	if (infoListener_) {
		static_cast<InfoKeyListener*>(infoListener_.get())->invalidate();
		watabou::input::KeyEvent::removeKeyListener(infoListener_);
		infoListener_ = nullptr;
	}
	WndTabbed::destroy();
}

void WndHero::offset(int xOffset, int yOffset) {
	ui::Window::offset(xOffset, yOffset);
	if (talents) talents->relayout();
	if (buffs) buffs->relayout();
}

namespace {

const bool kRegisteredWndHero =
	SPD_REGISTER_WINDOW(WndHero::JAVA_NAME, WndHero);

}  // namespace

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
