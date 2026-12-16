// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.TargetHealthIndicator.
// See TargetHealthIndicator.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TargetHealthIndicator.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

// Java: public TargetHealthIndicator() (:33-37)
TargetHealthIndicator::TargetHealthIndicator() {
	instance = this;
}

// Java: @Override public void update() (:40-54)
void TargetHealthIndicator::update() {
	watabou::noosa::ui::Component::update();

	if (target_ != nullptr && target_->isAlive() && target_->isActive() &&
	    target_->sprite != nullptr && target_->sprite->visible) {
		actors::sprites::CharSprite* sprite = target_->sprite;
		width_ = sprite->widthScaled();
		x_ = sprite->x;
		y_ = sprite->y - 3;
		level(target_);
		visible = true;
	} else {
		visible = false;
	}
}

// Java: public void target( Char ch ) (:56-62)
void TargetHealthIndicator::target(actors::Char* ch) {
	if (ch != nullptr && ch->isAlive() && ch->isActive()) {
		target_ = ch;
	} else {
		target_ = nullptr;
	}
}

// Java: public Char target() (:64-66)
actors::Char* TargetHealthIndicator::target() const { return target_; }

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
