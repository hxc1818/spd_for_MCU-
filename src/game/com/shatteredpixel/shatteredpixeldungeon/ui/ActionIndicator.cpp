// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.ActionIndicator.
// See ActionIndicator.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ActionIndicator.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"
#include "game/com/watabou/noosa/BitmapText.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

// Java: default int actionIcon() (:195-197)
int ActionIndicator::Action::actionIcon() { return HeroIcon::NONE; }

// Java: default Visual primaryVisual() (:199-202)
spd::Ref<watabou::noosa::Visual> ActionIndicator::Action::primaryVisual() {
	// Java: new HeroIcon(this).
	return spd::makeRef<HeroIcon>(*this);
}

// Java: default Visual secondaryVisual() (:204-207)
spd::Ref<watabou::noosa::Visual> ActionIndicator::Action::secondaryVisual() {
	return nullptr;  // no second visual by default
}

// Java: public ActionIndicator() (:40-47)
ActionIndicator::ActionIndicator() : Tag(0) {
	instance = this;

	setSize(SIZE, SIZE);
	visible = false;
}

spd::Ref<ActionIndicator> ActionIndicator::create() {
	auto indicator = spd::makeRef<ActionIndicator>();
	indicator->init();
	return indicator;
}

// Java: @Override public GameAction keyAction() (:49-52)
watabou::input::GameAction ActionIndicator::keyAction() {
	return SPDAction::TAG_ACTION();
}

// Java: @Override public void destroy() (:54-58)
void ActionIndicator::destroy() {
	Tag::destroy();
	if (instance == this) instance = nullptr;
}

// Java: @Override protected synchronized void layout() (:60-81)
void ActionIndicator::layout() {
	Tag::layout();

	if (!primaryVis) return;

	if (!flipped) {
		primaryVis->x = x_ + (SIZE - primaryVis->widthScaled()) / 2.0f + 1;
	} else {
		primaryVis->x = x_ + width_ - (SIZE + primaryVis->widthScaled()) / 2.0f - 1;
	}
	primaryVis->y = y_ + (height_ - primaryVis->heightScaled()) / 2.0f;
	scenes::PixelScene::align(primaryVis.get());

	if (secondVis) {
		if (secondVis->widthScaled() > 16) {
			secondVis->x = primaryVis->center().x - secondVis->widthScaled() / 2.0f;
		} else {
			secondVis->x =
			    primaryVis->center().x + 8 - secondVis->widthScaled();
		}
		// Java: if (secondVis instanceof BitmapText) txt.y = center.y + 8 -
		// txt.baseLine(); else secondVis.y = center.y + 8 - secondVis.height();
		// The no-RTTI tag is Visual::isBitmapText().
		if (secondVis->isBitmapText()) {
			const auto* txt =
			    static_cast<const watabou::noosa::BitmapText*>(secondVis.get());
			secondVis->y = primaryVis->center().y + 8 - txt->baseLine();
		} else {
			secondVis->y =
			    primaryVis->center().y + 8 - secondVis->heightScaled();
		}
		scenes::PixelScene::align(secondVis.get());
	}
}

// Java: @Override public void update() (:85-134)
void ActionIndicator::update() {
	Tag::update();

	if (!visible && action != nullptr) {
		visible = true;
		needsRefresh = true;
		flash();
	} else {
		visible = action != nullptr;
	}

	if (needsRefresh) {
		if (primaryVis) {
			primaryVis->destroy();
			primaryVis->killAndErase();
			primaryVis = nullptr;
		}
		if (secondVis) {
			secondVis->destroy();
			secondVis->killAndErase();
			secondVis = nullptr;
		}
		if (action) {
			primaryVis = action->primaryVisual();
			if (primaryVis) add(primaryVis);

			secondVis = action->secondaryVisual();
			if (secondVis) add(secondVis);

			setColor(action->indicatorColor());
		}

		layout();
		needsRefresh = false;
	}

	// Java reads Dungeon.hero.ready directly (NPE without a hero); the port
	// treats a missing hero as "nothing to dim for".
	const bool ready = Dungeon::hero != nullptr && Dungeon::hero->ready_;
	if (!ready) {
		if (primaryVis) primaryVis->alpha(0.5f);
		if (secondVis) secondVis->alpha(0.5f);
	} else {
		if (primaryVis) primaryVis->alpha(1.0f);
		if (secondVis) secondVis->alpha(1.0f);
	}
}

// Java: @Override protected void onPointerDown() (:136-139)
void ActionIndicator::onPointerDown() {
	if (action != nullptr && Dungeon::hero != nullptr &&
	    Dungeon::hero->ready_) {
		brightnessWithColor(1.5f);
	}
}

// Java: @Override protected void onPointerUp() (:141-144)
void ActionIndicator::onPointerUp() {
	if (action != nullptr && Dungeon::hero != nullptr &&
	    Dungeon::hero->ready_) {
		brightnessWithColor(1.0f);
	}
}

// Java: @Override protected void onClick() (:146-152)
void ActionIndicator::onClick() {
	Tag::onClick();
	if (action != nullptr && Dungeon::hero != nullptr &&
	    Dungeon::hero->ready_) {
		action->doAction();
	}
}

// Java: @Override protected String hoverText() (:154-162)
std::string ActionIndicator::hoverText() {
	if (!action) return std::string();
	return std::string(
	    messages::Messages::titleCase(action->actionName()).c_str());
}

// Java: public static void setAction( Action action ) (:164-169)
void ActionIndicator::setAction(const spd::Ref<Action>& action) {
	ActionIndicator::action = action;
	refresh();
}

// Java: public static void clearAction() (:171-173)
void ActionIndicator::clearAction() { clearAction(nullptr); }

// Java: public static void clearAction( Action action ) (:175-181)
void ActionIndicator::clearAction(const spd::Ref<Action>& action) {
	if (!action || ActionIndicator::action == action) {
		ActionIndicator::action = nullptr;
	}
}

// Java: public static void refresh() (:183-189)
void ActionIndicator::refresh() {
	if (instance != nullptr) {
		instance->needsRefresh = true;
	}
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
