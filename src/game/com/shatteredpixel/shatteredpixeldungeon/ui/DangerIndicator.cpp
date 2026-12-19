// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.DangerIndicator.
// See DangerIndicator.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/DangerIndicator.h"

#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/AttackIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/QuickSlotButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndKeyBindings.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Group.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

// Java: public DangerIndicator() (:48-54)
DangerIndicator::DangerIndicator() : Tag(COLOR) {
	setSize(SIZE, HEIGHT);
	visible = false;
}

spd::Ref<DangerIndicator> DangerIndicator::create() {
	auto indicator = spd::makeRef<DangerIndicator>();
	indicator->init();
	return indicator;
}

// Java: @Override public GameAction keyAction() (:56-59)
watabou::input::GameAction DangerIndicator::keyAction() {
	return SPDAction::CYCLE();
}

// Java: @Override protected void createChildren() (:61-70)
void DangerIndicator::createChildren() {
	Tag::createChildren();

	number = spd::makeRef<watabou::noosa::BitmapText>();
	add(number);

	// Qualified: Group::get(int) would hide the free Icons factory.
	icon = ui::get(Icons::SKULL);
	add(icon);
}

// Java: @Override protected void layout() (:72-80)
void DangerIndicator::layout() {
	Tag::layout();

	if (icon) {
		icon->x = left() + 14;
		icon->y = y_ + (height_ - icon->height) / 2.0f;
	}

	placeNumber();
}

// Java: private void placeNumber() (:82-86)
void DangerIndicator::placeNumber() {
	if (!number) return;
	number->x = left() + 13 - number->widthScaled();
	number->y = y_ + (height_ - number->baseLine()) / 2.0f;
	scenes::PixelScene::align(number.get());
}

// Java: @Override public void update() (:88-108)
void DangerIndicator::update() {
	if (Dungeon::hero != nullptr && Dungeon::hero->isAlive()) {
		int v = Dungeon::hero->visibleEnemies();
		if (v != lastNumber) {
			lastNumber = v;
			visible = lastNumber > 0;
			if (visible) {
				number->text(std::to_string(lastNumber));
				number->measure();
				placeNumber();

				flash();
			}
		}
	} else {
		visible = false;
	}

	Tag::update();
}

// Java: @Override protected void onPointerDown() (:110-113)
void DangerIndicator::onPointerDown() { brightnessWithColor(1.5f); }

// Java: @Override protected void onPointerUp() (:115-118)
void DangerIndicator::onPointerUp() { brightnessWithColor(1.0f); }

// Port-only: the owning reference path for Camera.main.panFollow. The sprite
// is owned by the Group it was added to (Group keeps spd::Ref<Gizmo>
// members), so the raw Char::sprite back-reference can be turned back into an
// owning Ref without RTTI: find its slot by address and downcast it (the
// pointer match proves the member is the same Visual).
spd::Ref<watabou::noosa::Visual> DangerIndicator::owningSpriteRef(
    watabou::noosa::Visual* sprite) {
	if (sprite == nullptr || sprite->parent == nullptr) {
		return nullptr;
	}
	watabou::noosa::Group* const group = sprite->parent;
	const int index = group->indexOf(sprite);
	if (index < 0) {
		return nullptr;
	}
	const spd::Ref<watabou::noosa::Gizmo> member = group->get(index);
	if (member == nullptr || member.get() != sprite) {
		return nullptr;
	}
	return std::static_pointer_cast<watabou::noosa::Visual>(member);
}

// Java: @Override protected void onClick() (:120-134)
void DangerIndicator::onClick() {
	Tag::onClick();
	if (Dungeon::hero != nullptr && Dungeon::hero->visibleEnemies() > 0) {
		spd::Ref<actors::mobs::Mob> target =
		    Dungeon::hero->visibleEnemy(++enemyIndex);

		// Java: QuickSlotButton.target(target);
		QuickSlotButton::target(target.get());
		if (target && Dungeon::hero->canAttack(target.get())) {
			AttackIndicator::target(target.get());
		}

		if (!Dungeon::hero->curAction &&
		    target->actors::Char::sprite != nullptr) {
			// Java: Camera.main.panFollow(target.sprite, 5f).
			const spd::Ref<watabou::noosa::Visual> follow =
			    owningSpriteRef(target->actors::Char::sprite);
			if (follow != nullptr && watabou::noosa::Camera::main != nullptr) {
				watabou::noosa::Camera::main->panFollow(follow, 5.0f);
			}
		}
	}
}

// Java: @Override protected String hoverText() (:136-139)
std::string DangerIndicator::hoverText() {
	return messages::Messages::titleCase(
	           messages::Messages::get(
	               windows::WndKeyBindings::staticMessageClass(),
	               "tag_danger"))
	    .str();
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
