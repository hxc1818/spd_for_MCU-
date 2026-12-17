// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.CharHealthIndicator.
// See CharHealthIndicator.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/CharHealthIndicator.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

// Java: public CharHealthIndicator( Char c ) (:34-37)
CharHealthIndicator::CharHealthIndicator(actors::Char* c) : target_(c) {
	// Java: GameScene.add(this); -- the creator adds it (see the header note).
	init();
}

// Java: @Override protected void createChildren() (:40-44)
void CharHealthIndicator::createChildren() {
	HealthBar::createChildren();
	height_ = HEIGHT;
}

// Java: @Override public void update() (:46-59)
void CharHealthIndicator::update() {
	watabou::noosa::ui::Component::update();

	if (target_ != nullptr && target_->isAlive() && target_->isActive() &&
	    target_->sprite != nullptr && target_->sprite->visible) {
		actors::sprites::CharSprite* sprite = target_->sprite;
		width_ = sprite->widthScaled() * (4 / 6.0f);
		x_ = sprite->x + sprite->widthScaled() / 6.0f;
		y_ = sprite->y - 2;
		level(target_);
		visible = target_->HP < target_->HT || target_->shielding() > 0 ||
		          target_->incomingDOT() > 0;
	} else {
		visible = false;
	}
}

// Java: public void target( Char ch ) (:61-67)
void CharHealthIndicator::target(actors::Char* ch) {
	if (ch != nullptr && ch->isAlive() && ch->isActive()) {
		target_ = ch;
	} else {
		target_ = nullptr;
	}
}

// Java: public Char target() (:69-71)
actors::Char* CharHealthIndicator::target() const { return target_; }

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
