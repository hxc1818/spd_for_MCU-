// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.MobSprite.
// See MobSprite.h for the port notes and the Java line ranges.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/CharHealthIndicator.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/tweeners/AlphaTweener.h"
#include "game/com/watabou/noosa/tweeners/ScaleTweener.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/Random.h"

#include <unordered_map>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

namespace {

// Java asks the object's runtime class (`instanceof`); -fno-rtti cannot. Every
// MobSprite registers itself here from the base constructor, keyed by its
// CharSprite identity, so the lookup below is exact for any subclass depth.
// Process-lifetime and deliberately leaked, like Mob's sprite pool: sprites
// may be destroyed during static teardown after a function-local static would
// already be gone.
std::unordered_map<const CharSprite*, MobSprite*>& mobSpriteRegistry() {
	static std::unordered_map<const CharSprite*, MobSprite*>* registry =
		new std::unordered_map<const CharSprite*, MobSprite*>();
	return *registry;
}

// Java: new AlphaTweener(this, 0, FADE_TIME) { onComplete ->
// MobSprite.this.killAndErase(); } (MobSprite.java:49-54).
class FadeTweener : public watabou::noosa::tweeners::AlphaTweener {
public:
	FadeTweener(MobSprite* sprite, float time)
	    : AlphaTweener(sprite, 0, time), sprite_(sprite) {}

protected:
	void onComplete() override {
		// Java: MobSprite.this.killAndErase();
		sprite_->killAndErase();
	}

private:
	MobSprite* sprite_;
};

// Java: new ScaleTweener(this, new PointF(0, 0), FALL_TIME) { ... }
// (MobSprite.java:70-82).
class FallTweener : public watabou::noosa::tweeners::ScaleTweener {
public:
	FallTweener(MobSprite* sprite, float time)
	    : ScaleTweener(sprite, watabou::utils::PointF(0, 0), time),
	      sprite_(sprite) {}

protected:
	void onComplete() override {
		// Java: MobSprite.this.killAndErase(); parent.erase(this);
		sprite_->killAndErase();
		// parent.erase(this) is omitted: see the MobSprite.h port note.
	}

	void updateValues(float progress) override {
		ScaleTweener::updateValues(progress);
		// Java: y += 12 * Game.elapsed; am = 1 - progress;
		sprite_->y += 12 * watabou::noosa::Game::elapsed;
		sprite_->am = 1 - progress;
	}

private:
	MobSprite* sprite_;
};

}  // namespace

MobSprite::MobSprite() {
	mobSpriteRegistry().emplace(static_cast<CharSprite*>(this), this);
}

MobSprite::~MobSprite() {
	mobSpriteRegistry().erase(static_cast<CharSprite*>(this));
}

// Port-only: see the header. The up-cast to CharSprite is always safe; the
// down-cast is never performed unless the identity lookup already matched.
MobSprite* MobSprite::asMobSprite(CharSprite* sprite) {
	if (sprite == nullptr) {
		return nullptr;
	}
	std::unordered_map<const CharSprite*, MobSprite*>& registry =
		mobSpriteRegistry();
	const auto found = registry.find(sprite);
	return found == registry.end() ? nullptr : found->second;
}

// Java: @Override public void update() (:38-41)
void MobSprite::update() {
	sleeping = false;
	if (ch != nullptr && ch->isAlive()) {
		// Java: ((Mob)ch) -- a Hero would throw ClassCastException. The port's
		// hierarchy rule (Char::asHero()) makes "not a Hero" mean Mob; a Hero
		// refuses loudly instead of a silent bad cast.
		if (ch->asHero() != nullptr) {
			spd::throwJavaException(
				"ClassCastException",
				"MobSprite::update(): ch is a Hero, so Java's (Mob)ch cast "
				"fails (MobSprite.java:39)");
		}
		mobs::Mob* const mob = static_cast<mobs::Mob*>(ch);
		sleeping = mob->state == mob->SLEEPING;
	}
	CharSprite::update();
}

// Java: @Override public void onComplete(Animation anim) (:43-56)
void MobSprite::onComplete(Animation& anim) {
	CharSprite::onComplete(anim);

	if (&anim == die_.get() && parent != nullptr) {
		parent->add(spd::makeRef<FadeTweener>(this, FADE_TIME));
	}
}

// Java: public void fall() (:58-83)
void MobSprite::fall() {
	// Java: origin.set(width / 2, height - DungeonTilemap.SIZE / 2);
	origin.set(width / 2, height -
	                        static_cast<float>(tiles::DungeonTilemap::SIZE / 2));
	angularSpeed = watabou::utils::Random::Int(2) == 0 ? -720 : 720;
	am = 1;

	hideEmo();

	// Java: if (health != null) health.killAndErase();
	if (health != nullptr) {
		health->killAndErase();
	}

	if (parent != nullptr) {
		parent->add(spd::makeRef<FallTweener>(this, FALL_TIME));
	}
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
