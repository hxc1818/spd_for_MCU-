// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.HeroSprite
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/sprites/
//   HeroSprite.java (179 lines)
//
// WHAT THIS IS: the hero's sprite. It builds the six animation slots plus
// fly/read from the tier film, links itself to Dungeon.hero, and adds the
// hero-only behaviour: resting drives `sleeping`, flying swaps in the fly
// animation on move/idle/jump, read() plays the book animation and reports
// onOperateComplete, and sprint() rescales the run delay.
//
// PORTED: the animation table in updateArmor() (fps, loop flags and frame ids
// exactly), place()/move()/idle()/jump() delegation, read()'s callback,
// bloodBurstA() (a no-op by design: content rating), update()'s resting state,
// sprint(), and avatar() (HeroDisguise-aware, with Hero::tier() as the armor
// tier). place()/move()/jump() also pan the camera now (see panFollow()).
//
// REPRESENTATION DECISIONS:
//   * texture( HeroClass.spritesheet() ) resolves through Texture::get
//     (BitmapCache HAL loader). HeroClass::spritesheet() itself is still not
//     declared (HeroClass lives outside this lane), so HeroSprite keeps the
//     exact Java mapping in sheetFor(). updateArmor() slices
//     the real tier film; without a sheet the SpritesAMFrames grid stands in,
//     so frame ids and geometry are exact either way.
//   * Java's `tiers` static field is a function-local static in tiers(): the
//     class has a method of the same name and C++ cannot have both. Only a
//     film sliced from the real ROGUE sheet is cached; a Texture::get() miss
//     (no asset loader yet) is retried on the next call, exactly like
//     ui::uiAtlas(), so a late loader install still upgrades the tier film.
//   * NAME DEVIATION: the `read` Animation field is `read_` because Java also
//     has a read() method.
//   * Camera.main.panFollow(this, ...) goes through panFollow(): Camera takes
//     a spd::Ref<Visual> and a sprite has no owning Ref to itself, so the Ref
//     is recovered from the parent Group's member slot by address (the
//     DangerIndicator::owningSpriteRef pattern). Headless (no camera, no
//     parent group) the pan is skipped; the movement itself still runs.
//   * updateArmor() slices Hero::tier() (the equipped armor's tier, 6 for
//     class armor, 0 with none), and avatar(Hero&) consults HeroDisguise and
//     forwards the same Hero::tier(), exactly like Java.
//   * place()/move()/idle()/jump() SHADOW CharSprite members (in Java
//     everything is virtual): calls through HeroSprite* behave like Java,
//     calls through CharSprite* bind the base version. bloodBurstA() is a
//     real override (CharSprite's is virtual, as in Java).
//
// UNPORTED DEPENDENCIES: HeroClass::spritesheet() (mapped locally).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/TextureFilm.h"
#include "game/com/watabou/utils/Callback.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class HeroSprite : public CharSprite {
public:
	// Java (:38-42).
	static constexpr int FRAME_WIDTH = 12;
	static constexpr int FRAME_HEIGHT = 15;
	static constexpr int RUN_FRAMERATE = 20;

	// Java: public HeroSprite() (:46-58).
	HeroSprite();

	// Java: public void disguise(HeroClass cls) (:60-63).
	void disguise(hero::HeroClass cls);
	// Java: public void updateArmor() (:65-98).
	void updateArmor();

	// Java: @Override public void place(int p) (:100-104).
	void place(int p);
	// Java: @Override public void move(int from, int to) (:106-113).
	void move(int from, int to);
	// Java: @Override public void idle() (:115-120).
	void idle();
	// Java: @Override public void jump(int, int, float, float, Callback)
	// (:122-126). The using keeps the 3-arg CharSprite overload visible.
	using CharSprite::jump;
	void jump(int from, int to, float height, float duration,
	          const spd::Ref<watabou::utils::Callback>& callback);

	// Java: public synchronized void read() (:128-138). No locks in the
	// single-threaded port.
	void read();

	// Java: @Override public void bloodBurstA(PointF from, int damage)
	// (:140-149). Intentionally empty: content rating.
	void bloodBurstA(const watabou::utils::PointF& from, int damage) override;

	// Java: @Override public void update() (:151-156).
	void update() override;

	// Java: public void sprint(float speed) (:158-160).
	void sprint(float speed);

	// Java: public static TextureFilm tiers() (:162-171).
	static watabou::noosa::TextureFilm tiers();

	// Port-only stand-in for Java's HeroClass.spritesheet()
	// (HeroClass.java:296-311): the hero class's sheet asset path. Lives here
	// until HeroClass::spritesheet() is declared; HeroSelectScene's class
	// button and MirrorSprite use it too, so the mapping stays single-source.
	static const char* sheetFor(hero::HeroClass cl);

	// Java: public static Image avatar(Hero hero) (:173-179) and
	// avatar(HeroClass cl, int armorTier) (:181-193).
	static spd::Ref<watabou::noosa::Image> avatar(hero::Hero& hero);
	static spd::Ref<watabou::noosa::Image> avatar(hero::HeroClass cl, int armorTier);

private:
	// Java: private Animation fly/read (:44-45). NAME DEVIATION: read_.
	spd::Ref<Animation> fly;
	spd::Ref<Animation> read_;

	// Port-only: the owning Ref of this sprite, recovered from the parent
	// Group's member slot by address, and Java's Camera.main.panFollow(this,
	// intensity) through it. See the header note above.
	spd::Ref<watabou::noosa::Visual> owningRef();
	void panFollow(float intensity);
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
