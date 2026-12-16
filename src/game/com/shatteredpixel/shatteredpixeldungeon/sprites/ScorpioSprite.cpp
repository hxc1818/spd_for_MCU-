// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.ScorpioSprite.
// See ScorpioSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ScorpioSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MissileSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/utils/Callback.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

namespace {

// The Java anonymous Callback in onComplete(): ch.onAttackComplete().
// It reads the sprite's ch field at call time, exactly like an inner class
// reading its enclosing instance's field.
class AttackCompleteCallback : public watabou::utils::Callback {
public:
	explicit AttackCompleteCallback(ScorpioSprite* sprite) : sprite_(sprite) {}

	void call() override {
		// Java dereferences ch unconditionally; the guard keeps a sprite that
		// was never linked from crashing where the port has no exception.
		if (sprite_->ch != nullptr) {
			sprite_->ch->onAttackComplete();
		}
	}

private:
	ScorpioSprite* sprite_;
};

}  // namespace

// Java: public ScorpioSprite() (:34-56)
ScorpioSprite::ScorpioSprite() {
	// Java: texture( Assets.Sprites.SCORPIO );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::SCORPIO, 17, 17);

	idle_ = headless::animation(
	    12, true, frames, {0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 1, 2, 1, 2});

	run_ = headless::animation(8, true, frames, {5, 5, 6, 6});

	attack_ = headless::animation(15, false, frames, {0, 3, 4});

	zap_ = headless::clone(attack_);

	die_ = headless::animation(12, false, frames, {0, 7, 8, 9, 10});

	play(idle_);
}

// Java: @Override public int blood() (:58-61)
int ScorpioSprite::blood() {
	return 0xFF44FF22;
}

// Java: @Override public void attack( int cell ) (:63-75)
void ScorpioSprite::attack(int cell) {
	if (!Dungeon::level->adjacent(cell, ch->pos)) {
		cellToAttack = cell;
		zap(cell);
	} else {
		MobSprite::attack(cell);
	}
}

// Java: @Override public void onComplete( Animation anim ) (:77-92)
void ScorpioSprite::onComplete(Animation& anim) {
	if (&anim == zap_.get()) {
		idle();

		// Java: ((MissileSprite)parent.recycle( MissileSprite.class )).reset(
		//     this, cellToAttack, new ScorpioShot(), new Callback() {
		//         @Override public void call() { ch.onAttackComplete(); }
		//     });
		if (parent == nullptr) {
			spd::throwJavaException(
			    "NullPointerException",
			    "ScorpioSprite::onComplete(): parent is null (Java NPE'd at "
			    "parent.recycle, ScorpioSprite.java:82)");
		}
		const spd::Ref<items::Item> shot = spd::makeRef<ScorpioShot>();
		const spd::Ref<watabou::utils::Callback> callback =
		    spd::makeRef<AttackCompleteCallback>(this);
		MissileSprite::obtain(*parent).reset(this, cellToAttack, shot.get(),
		                                    callback);
	} else {
		MobSprite::onComplete(anim);
	}
}

// Java: public class ScorpioShot extends Item (:94-98), instance initializer
// image = ItemSpriteSheet.FISHING_SPEAR.
ScorpioSprite::ScorpioShot::ScorpioShot() {
	// ItemSpriteSheet lives in the sibling `sprites` namespace, which
	// unqualified lookup cannot see from actors::sprites (`sprites` would name
	// actors::sprites itself), so it is fully qualified.
	image_ = spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::
	    ItemSpriteSheet::FISHING_SPEAR;
}

const char* ScorpioSprite::ScorpioShot::javaClassName() const {
	return className();
}

bool ScorpioSprite::ScorpioShot::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, className()) == 0 ||
	       items::Item::isInstanceOf(javaClassName);
}

const char* ScorpioSprite::ScorpioShot::className() {
	return "com.shatteredpixel.shatteredpixeldungeon.sprites."
	       "ScorpioSprite$ScorpioShot";
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
