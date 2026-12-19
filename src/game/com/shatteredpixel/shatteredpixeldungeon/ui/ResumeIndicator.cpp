// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.ResumeIndicator.
// See ResumeIndicator.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ResumeIndicator.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndKeyBindings.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

// Java: public ResumeIndicator() (:36-43)
ResumeIndicator::ResumeIndicator() : Tag(0xA3A695) {
	setSize(SIZE, SIZE);
	visible = false;
}

spd::Ref<ResumeIndicator> ResumeIndicator::create() {
	auto indicator = spd::makeRef<ResumeIndicator>();
	indicator->init();
	return indicator;
}

// Java: @Override public GameAction keyAction() (:45-48)
watabou::input::GameAction ResumeIndicator::keyAction() {
	return SPDAction::TAG_RESUME();
}

// Java: @Override protected void createChildren() (:50-56)
void ResumeIndicator::createChildren() {
	Tag::createChildren();

	// Qualified: Group::get(int) would hide the free Icons factory.
	icon = ui::get(Icons::ARROW);
	add(icon);
}

// Java: @Override protected void layout() (:58-66)
void ResumeIndicator::layout() {
	Tag::layout();

	if (!icon) return;
	if (!flipped) {
		icon->x = x_ + (SIZE - icon->widthScaled()) / 2.0f + 1;
	} else {
		icon->x = x_ + width_ - (SIZE + icon->widthScaled()) / 2.0f - 1;
	}
	icon->y = y_ + (height_ - icon->height) / 2.0f;
	scenes::PixelScene::align(icon.get());
}

// Java: @Override protected void onPointerDown() (:68-71)
void ResumeIndicator::onPointerDown() {
	if (Dungeon::hero != nullptr && Dungeon::hero->ready_) {
		brightnessWithColor(1.5f);
	}
}

// Java: @Override protected void onPointerUp() (:73-76)
void ResumeIndicator::onPointerUp() {
	if (Dungeon::hero != nullptr && Dungeon::hero->ready_) {
		brightnessWithColor(1.0f);
	}
}

// Java: @Override protected void onClick() (:78-84)
void ResumeIndicator::onClick() {
	Tag::onClick();
	if (Dungeon::hero != nullptr && Dungeon::hero->ready_) {
		Dungeon::hero->resume();
	}
}

// Java: @Override protected String hoverText() (:86-89)
std::string ResumeIndicator::hoverText() {
	return messages::Messages::titleCase(
	           messages::Messages::get(
	               windows::WndKeyBindings::staticMessageClass(), "tag_resume"))
	    .str();
}

// Java: @Override public void update() (:91-101)
void ResumeIndicator::update() {
	if (Dungeon::hero == nullptr || !Dungeon::hero->isAlive()) {
		visible = false;
	} else if (visible != (Dungeon::hero->lastAction != nullptr)) {
		visible = Dungeon::hero->lastAction != nullptr;
		if (visible) flash();
	}
	Tag::update();
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
