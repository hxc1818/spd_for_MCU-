// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.HeroSprite.
// See HeroSprite.h for the port notes and the Java line ranges.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/HeroSprite.h"

#include <memory>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/HeroDisguise.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

namespace {

// HeroDisguise's JVM binary name (the -fno-rtti identity, Item.h's rule).
const char* const kHeroDisguiseName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.HeroDisguise";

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

// Java: HeroClass.spritesheet() (HeroClass.java:296-311). HeroClass is lane
// D's file and its spritesheet() is still a documented seam, so the exact Java
// mapping is kept here.
// TODO(Wave 39 lane A): move into HeroClass::spritesheet() (actors/hero/
// HeroClass.cpp) once lane D ports it.
const char* HeroSprite::sheetFor(hero::HeroClass cls) {
	switch (cls) {
	case hero::HeroClass::MAGE:
		return Assets::Sprites::MAGE;
	case hero::HeroClass::ROGUE:
		return Assets::Sprites::ROGUE;
	case hero::HeroClass::HUNTRESS:
		return Assets::Sprites::HUNTRESS;
	case hero::HeroClass::DUELIST:
		return Assets::Sprites::DUELIST;
	case hero::HeroClass::CLERIC:
		return Assets::Sprites::CLERIC;
	case hero::HeroClass::WARRIOR:
	default:
		return Assets::Sprites::WARRIOR;
	}
}

// Java: public HeroSprite() (:46-58)
HeroSprite::HeroSprite() {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"HeroSprite::HeroSprite(): Dungeon.hero is null");
	}

	// Java: texture( Dungeon.hero.heroClass.spritesheet() );
	setTexture(watabou::noosa::Texture::get(sheetFor(Dungeon::hero->heroClass)));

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
	// Java: texture( cls.spritesheet() );
	setTexture(watabou::noosa::Texture::get(sheetFor(cls)));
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
	// Hero::tier() is the armor tier (the equipped armor's, 6 for class armor,
	// 0 with none), so the film slices the hero's current band.
	const int tier = Dungeon::hero->tier();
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
	    20, false, film, {19, 20, 20, 20, 20, 20, 20, 20, 20, 19});

	if (Dungeon::hero->isAlive()) {
		idle();
	} else {
		die();
	}
}

// Port-only: the owning reference path for Camera.main.panFollow. The sprite
// is owned by the Group it was added to (Group keeps spd::Ref<Gizmo>
// members), so a raw Visual* can be turned back into an owning Ref without
// RTTI: find its slot by address and downcast it (the pointer match proves
// the member is this Visual). Same helper shape as
// DangerIndicator::owningSpriteRef.
spd::Ref<watabou::noosa::Visual> HeroSprite::owningRef() {
	if (parent == nullptr) {
		return nullptr;
	}
	const int index = parent->indexOf(this);
	if (index < 0) {
		return nullptr;
	}
	const spd::Ref<watabou::noosa::Gizmo> member = parent->get(index);
	if (member == nullptr || member.get() != this) {
		return nullptr;
	}
	return std::static_pointer_cast<watabou::noosa::Visual>(member);
}

// Java: Camera.main.panFollow( this, intensity ) -- at HeroSprite.java:107,
// :116 and :131. Guarded for the headless cases (no camera, no parent group).
void HeroSprite::panFollow(float intensity) {
	if (watabou::noosa::Camera::main == nullptr) {
		return;
	}
	const spd::Ref<watabou::noosa::Visual> self = owningRef();
	if (self != nullptr) {
		watabou::noosa::Camera::main->panFollow(self, intensity);
	}
}

// Java: @Override public void place(int p) (:100-104)
void HeroSprite::place(int p) {
	CharSprite::place(p);
	// Java: if (Game.scene() instanceof GameScene) Camera.main.panFollow(this, 5f);
	// -fno-rtti: the active GameScene is its static instance (destroy() clears
	// it), so identity with Game::scene() is exactly Java's instanceof for the
	// port's scene hierarchy.
	if (scenes::GameScene::scene != nullptr &&
	    watabou::noosa::Game::scene() == scenes::GameScene::scene) {
		panFollow(5.0f);
	}
}

// Java: @Override public void move(int from, int to) (:106-113)
void HeroSprite::move(int from, int to) {
	CharSprite::move(from, to);
	if (ch != nullptr && ch->flying) {
		play(fly);
	}
	// Java: Camera.main.panFollow(this, 20f);
	panFollow(20.0f);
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
	panFollow(20.0f);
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
	//
	// RETRYING CACHE: only a film sliced from the REAL sheet is cached.
	// Texture::get() misses while no asset loader is installed, and pinning
	// that miss would keep every later armor-tier film on the synthetic grid
	// forever (the ui::uiAtlas() rule: a failed lookup is never final). Until
	// the sheet resolves, the documented headless fallback is returned, so
	// frame ids and frame size stay exact either way.
	static std::unique_ptr<watabou::noosa::TextureFilm> resolved;
	static const watabou::noosa::TextureFilm fallback =
	    headless::tiersFilm(FRAME_WIDTH, FRAME_HEIGHT);

	if (resolved == nullptr) {
		// Java: SmartTexture texture = TextureCache.get( Assets.Sprites.ROGUE );
		//       tiers = new TextureFilm( texture, texture.width, FRAME_HEIGHT );
		const spd::Ref<watabou::noosa::Texture> texture =
		    watabou::noosa::Texture::get(Assets::Sprites::ROGUE);
		if (texture != nullptr) {
			resolved = std::make_unique<watabou::noosa::TextureFilm>(
			    texture, texture->width(), FRAME_HEIGHT);
		}
	}
	if (resolved != nullptr) {
		return *resolved;
	}
	// Headless fallback: one full-width band per tier, exactly the ids.
	return fallback;
}

// Java: public static Image avatar(Hero hero) (:177-183)
spd::Ref<watabou::noosa::Image> HeroSprite::avatar(hero::Hero& hero) {
	// Java: if (hero.buff(HeroDisguise.class) != null)
	//           return avatar(hero.buff(HeroDisguise.class).getDisguise(),
	//                         hero.tier());
	//       else return avatar(hero.heroClass, hero.tier());
	const spd::Ref<buffs::Buff> disguiseBuff = hero.buff(kHeroDisguiseName);
	if (disguiseBuff != nullptr) {
		const spd::Ref<buffs::HeroDisguise> disguise =
			std::static_pointer_cast<buffs::HeroDisguise>(disguiseBuff);
		if (!disguise->getDisguise().has_value()) {
			// Java NPEs here: getDisguise() is null until fx() has rolled it
			// (no sprite means fx never ran), and cl.spritesheet()
			// dereferences it.
			spd::throwJavaException(
				"NullPointerException",
				"HeroSprite::avatar: HeroDisguise has no disguise class yet "
				"(Java NPE'd at cl.spritesheet(), HeroSprite.java:179)");
		}
		return avatar(*disguise->getDisguise(), hero.tier());
	}
	return avatar(hero.heroClass, hero.tier());
}

// Java: public static Image avatar(HeroClass cl, int armorTier) (:181-193)
spd::Ref<watabou::noosa::Image> HeroSprite::avatar(hero::HeroClass cl,
                                                  int armorTier) {
	// Java: Image avatar = new Image( cl.spritesheet() );
	spd::Ref<watabou::noosa::Image> avatar = spd::makeRef<watabou::noosa::Image>(
	    watabou::noosa::Texture::get(sheetFor(cl)));

	const watabou::noosa::TextureFilm film = tiers();
	const watabou::utils::RectF* const patch = film.get(armorTier);
	if (patch != nullptr) {
		if (avatar->texture != nullptr) {
			// Java: RectF frame = avatar.texture.uvRect(1, 0, FRAME_WIDTH,
			//       FRAME_HEIGHT); frame.shift(patch.left, patch.top);
			float u0 = 0.0f;
			float v0 = 0.0f;
			float u1 = 0.0f;
			float v1 = 0.0f;
			avatar->texture->uvRect(1, 0, FRAME_WIDTH, FRAME_HEIGHT, u0, v0, u1,
			                        v1);
			watabou::utils::RectF frame(u0, v0, u1, v1);
			frame.shift(patch->left, patch->top);
			avatar->frame(frame);
		} else {
			// Without a texture there is no uvRect, so only the tier patch is
			// applied (the headless film still has exact band geometry).
			avatar->frame(*patch);
		}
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
