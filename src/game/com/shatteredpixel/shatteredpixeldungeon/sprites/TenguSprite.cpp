// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.TenguSprite.
// See TenguSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/TenguSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include <cstring>

#include "compat/Bundle.h"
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

// The Java anonymous Callback in attack(): ch.onAttackComplete().
class AttackCompleteCallback : public watabou::utils::Callback {
public:
	explicit AttackCompleteCallback(TenguSprite* sprite) : sprite_(sprite) {}

	void call() override {
		if (sprite_->ch != nullptr) {
			sprite_->ch->onAttackComplete();
		}
	}

private:
	TenguSprite* sprite_;
};

}  // namespace

// Java: public TenguSprite() (:33-56)
TenguSprite::TenguSprite() {
	// Java: texture( Assets.Sprites.TENGU );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::TENGU, 14, 16);

	idle_ = headless::animation(2, true, frames, {0, 0, 0, 1});

	run_ = headless::animation(15, false, frames, {2, 3, 4, 5, 0});

	attack_ = headless::animation(15, false, frames, {6, 7, 7, 0});

	zap_ = headless::clone(attack_);

	die_ = headless::animation(8, false, frames, {8, 9, 10, 10, 10, 10, 10, 10});

	play(run_);
	isMoving = true;
}

// Java: @Override public void play(Animation anim) (:58-67)
void TenguSprite::play(const spd::Ref<Animation>& anim) {
	if (isMoving && anim != run_) {
		// Java: synchronized (this) { isMoving = false; notifyAll(); }
		// Single-threaded port: no lock, no waiters.
		isMoving = false;
	}
	CharSprite::play(anim);
}

// Java: @Override public void move( int from, int to ) (:69-83)
void TenguSprite::move(int from, int to) {
	place(to);

	play(run_);
	turnTo(from, to);

	isMoving = true;

	if (Dungeon::level->water[to]) {
		// Java: GameScene.ripple( to ); -- GameScene::ripple is ported, but
		// this call site is still unwired.
	}
}

// Java: @Override public void update() (:85-91)
void TenguSprite::update() {
	// Java: if (paused && !curAnim.looped) updateAnimation();
	// The port guards the null curAnim Java would NPE on.
	if (paused && curAnim != nullptr && !curAnim->looped) {
		updateAnimation();
	}
	MobSprite::update();
}

// Java: @Override public void attack( int cell ) (:93-112)
void TenguSprite::attack(int cell) {
	if (!Dungeon::level->adjacent(cell, ch->pos)) {
		// Java: ((MissileSprite)parent.recycle( MissileSprite.class )).reset(
		//     this, cell, new TenguShuriken(), new Callback() {
		//         @Override public void call() { ch.onAttackComplete(); }
		//     });
		if (parent == nullptr) {
			spd::throwJavaException(
			    "NullPointerException",
			    "TenguSprite::attack(): parent is null (Java NPE'd at "
			    "parent.recycle, TenguSprite.java:97)");
		}
		const spd::Ref<items::Item> shuriken = spd::makeRef<TenguShuriken>();
		const spd::Ref<watabou::utils::Callback> callback =
		    spd::makeRef<AttackCompleteCallback>(this);
		MissileSprite::obtain(*parent).reset(this, cell, shuriken.get(),
		                                    callback);

		zap(ch->pos);
	} else {
		MobSprite::attack(cell);
	}
}

// Java: @Override public void onComplete( Animation anim ) (:114-126)
void TenguSprite::onComplete(Animation& anim) {
	if (&anim == run_.get()) {
		// Java: synchronized (this) { isMoving = false; idle(); notifyAll(); }
		isMoving = false;
		idle();
	} else {
		MobSprite::onComplete(anim);
	}
}

// Java: public static class TenguShuriken extends Item (:128-132), instance
// initializer image = ItemSpriteSheet.SHURIKEN.
TenguSprite::TenguShuriken::TenguShuriken() {
	// ItemSpriteSheet lives in the sibling `sprites` namespace, which
	// unqualified lookup cannot see from actors::sprites (`sprites` would name
	// actors::sprites itself), so it is fully qualified.
	image_ = spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::
	    ItemSpriteSheet::SHURIKEN;
}

const char* TenguSprite::TenguShuriken::javaClassName() const {
	return className();
}

bool TenguSprite::TenguShuriken::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, className()) == 0 ||
	       items::Item::isInstanceOf(javaClassName);
}

const char* TenguSprite::TenguShuriken::className() {
	return "com.shatteredpixel.shatteredpixeldungeon.sprites."
	       "TenguSprite$TenguShuriken";
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredTenguShuriken = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.sprites.TenguSprite$TenguShuriken",
	TenguSprite::TenguShuriken);

}  // namespace

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
