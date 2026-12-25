// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.TargetHealthIndicator.
// See TargetHealthIndicator.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TargetHealthIndicator.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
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

	const spd::Ref<actors::Actor> locked = targetWeak_.lock();
	actors::Char* const current =
	    targetRaw_ != nullptr ? targetRaw_
	                          : (locked ? locked->asChar() : nullptr);
	if (current != nullptr && current->isAlive() && current->isActive() &&
	    current->sprite != nullptr && current->sprite->visible) {
		actors::sprites::CharSprite* sprite = current->sprite;
		width_ = sprite->widthScaled();
		x_ = sprite->x;
		y_ = sprite->y - 3;
		level(current);
		visible = true;
	} else {
		if (locked == nullptr && targetRaw_ == nullptr) {
			targetWeak_.reset();
		}
		visible = false;
	}
}

// Java: public void target( Char ch ) (:56-62)
void TargetHealthIndicator::target(actors::Char* ch) {
	if (ch != nullptr && ch->isAlive() && ch->isActive()) {
		if (!ch->weak_from_this().expired()) {
			targetWeak_ = ch->weak_from_this();
			targetRaw_ = nullptr;
		} else {
			targetWeak_.reset();
			targetRaw_ = ch;
		}
	} else {
		targetWeak_.reset();
		targetRaw_ = nullptr;
	}
}

// Java: public Char target() (:64-66)
actors::Char* TargetHealthIndicator::target() const {
	if (targetRaw_ != nullptr) return targetRaw_;
	const spd::Ref<actors::Actor> locked = targetWeak_.lock();
	return locked ? locked->asChar() : nullptr;
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
