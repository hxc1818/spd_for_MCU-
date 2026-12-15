// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.HeroSprite.
// See HeroSprite.h for the port notes and the Java line ranges.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/HeroSprite.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

namespace {

// Java: read()'s anonymous Callback (:130-136): idle(); ch.onOperateComplete();
class ReadCallback : public watabou::utils::Callback {
public:
	explicit ReadCallback(HeroSprite* sprite) : sprite_(sprite) {}

	void call() override {
		sprite_->idle();
		if (sprite_->ch != nullptr) {
			sprite_->ch->onOperateComplete();
		}
	}

private:
	HeroSprite* sprite_;
};

}  // namespace

// Java: public HeroSprite() (:46-58)
HeroSprite::HeroSprite() {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"HeroSprite::HeroSprite(): Dungeon.hero is null");
	}

	// Java: texture( Dungeon.hero.heroClass.spritesheet() );
	// TODO(Assets): HeroClass::spritesheet() needs Assets/TextureCache.

	updateArmor();

	link(*Dungeon::hero);

	if (ch->isAlive()) {
		idle();
	} else {
		die();
	}
}

// Java: public void disguise(HeroClass cls) (:60-63)
void HeroSprite::disguise(hero::HeroClass cls) {
	(void)cls;
	// Java: texture( cls.spritesheet() ); -- TODO(Assets).
	updateArmor();
}

// Java: public void updateArmor() (:65-98)
void HeroSprite::updateArmor() {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"HeroSprite::updateArmor(): Dungeon.hero is null");
	}
	// Java: new TextureFilm( tiers(), Dungeon.hero.tier(), FRAME_WIDTH,
	//                        FRAME_HEIGHT )
	// TODO: Hero::tier() (the armor tier) is unported; tier 0 keeps the film
	// geometry exact.
	const int tier = 0;
	const watabou::noosa::TextureFilm film(tiers(), tier, FRAME_WIDTH,
	                                       FRAME_HEIGHT);

	idle_ = headless::animation(1, true, film, {0, 0, 0, 1, 0, 0, 1, 1});

	run_ = headless::animation(RUN_FRAMERATE, true, film,
	                          {2, 3, 4, 5, 6, 7});

	die_ = headless::animation(20, false, film, {8, 9, 10, 11, 12, 11});

	attack_ = headless::animation(15, false, film, {13, 14, 15, 0});

	zap_ = headless::clone(attack_);

	operate_ = headless::animation(8, false, film, {16, 17, 16, 17});

	fly = headless::animation(1, true, film, {18});

	read_ = headless::animation(
	    20, false, film, {19, 20, 20, 20, 20, 20, 20, 20, 20, 20, 19});

	if (Dungeon::hero->isAlive()) {
		idle();
	} else {
		die();
	}
}

// Java: @Override public void place(int p) (:100-104)
void HeroSprite::place(int p) {
	CharSprite::place(p);
	// Java: if (Game.scene() instanceof GameScene) Camera.main.panFollow(this,
	// 5f); -- panFollow takes a Ref<Visual>; see HeroSprite.h.
}

// Java: @Override public void move(int from, int to) (:106-113)
void HeroSprite::move(int from, int to) {
	CharSprite::move(from, to);
	if (ch != nullptr && ch->flying) {
		play(fly);
	}
	// Java: Camera.main.panFollow(this, 20f);
}

// Java: @Override public void idle() (:115-120)
void HeroSprite::idle() {
	CharSprite::idle();
	if (ch != nullptr && ch->flying) {
		play(fly);
	}
}

// Java: @Override public void jump(int from, int to, float height,
// float duration, Callback callback) (:122-126)
void HeroSprite::jump(int from, int to, float height, float duration,
                      const spd::Ref<watabou::utils::Callback>& callback) {
	CharSprite::jump(from, to, height, duration, callback);
	play(fly);
	// Java: Camera.main.panFollow(this, 20f);
}

// Java: public synchronized void read() (:128-138)
void HeroSprite::read() {
	animCallback = spd::makeRef<ReadCallback>(this);
	play(read_);
}

// Java: @Override public void bloodBurstA(PointF from, int damage)
// (:140-149) -- intentionally empty (content rating).
void HeroSprite::bloodBurstA(const watabou::utils::PointF& from, int damage) {
	(void)from;
	(void)damage;
}

// Java: @Override public void update() (:151-156)
void HeroSprite::update() {
	if (ch == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"HeroSprite::update(): ch is null (Java NPE'd at ch.isAlive())");
	}

	sleeping = false;
	if (ch->isAlive()) {
		// Java: ((Hero)ch).resting -- the port's hierarchy rule.
		hero::Hero* const hero = ch->asHero();
		if (hero == nullptr) {
			spd::throwJavaException(
				"ClassCastException",
				"HeroSprite::update(): ch is not a Hero");
		}
		sleeping = hero->resting;
	}

	CharSprite::update();
}

// Java: public void sprint(float speed) (:158-160)
void HeroSprite::sprint(float speed) {
	run_->delay = 1.0f / speed / RUN_FRAMERATE;
}

// Java: public static TextureFilm tiers() (:162-171)
watabou::noosa::TextureFilm HeroSprite::tiers() {
	// Java caches in the static `tiers` field; C++ cannot have both the field
	// and the method, so the cache is a function-local static.
	static const watabou::noosa::TextureFilm film_ =
	    headless::tiersFilm(FRAME_WIDTH, FRAME_HEIGHT);
	return film_;
}

// Java: public static Image avatar(Hero hero) (:173-179)
spd::Ref<watabou::noosa::Image> HeroSprite::avatar(hero::Hero& hero) {
	// TODO: HeroDisguise is unported, so the disguise branch has no source;
	// Hero::tier() is unported too (tier 0).
	return avatar(hero.heroClass, 0);
}

// Java: public static Image avatar(HeroClass cl, int armorTier) (:181-193)
spd::Ref<watabou::noosa::Image> HeroSprite::avatar(hero::HeroClass cl,
                                                  int armorTier) {
	(void)cl;  // TODO(Assets): cl.spritesheet() needs a texture.

	const watabou::noosa::TextureFilm film = tiers();
	const watabou::utils::RectF* const patch = film.get(armorTier);
	spd::Ref<watabou::noosa::Image> avatar = spd::makeRef<watabou::noosa::Image>();
	if (patch != nullptr) {
		// Java: frame = avatar.texture.uvRect(1, 0, FRAME_WIDTH,
		// FRAME_HEIGHT); frame.shift(patch.left, patch.top);
		// Without a texture there is no uvRect, so only the tier patch is
		// applied.
		avatar->frame(*patch);
	}
	return avatar;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
