// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.CrystalWispSprite.
// See CrystalWispSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CrystalWispSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include <cmath>

#include "game/com/watabou/noosa/Game.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public CrystalWispSprite() (:39-62)
CrystalWispSprite::CrystalWispSprite(int texOffset) {
	const int c = texOffset;

	// Java: texture( Assets.Sprites.CRYSTAL_WISP );

	// Java: TextureFilm frames = new TextureFilm( texture, 12, 14 );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::CRYSTAL_WISP, 12, 14);

	idle_ = headless::animation(1, true, frames, {c + 0});

	run_ = headless::animation(12, true, frames, {c + 0, c + 0, c + 0, c + 1});

	attack_ = headless::animation(16, false, frames,
	                             {c + 2, c + 3, c + 4, c + 5});

	zap_ = headless::clone(attack_);

	die_ = headless::animation(15, false, frames,
	                          {c + 6, c + 7, c + 8, c + 9, c + 10, c + 11,
	                           c + 12, c + 11});

	play(idle_);
}

// Java: public void zap(int cell) (:44-63)
void CrystalWispSprite::zap(int cell) {
	CharSprite::zap(cell);
	// Java: parent.add(new AlphaTweener(light, 1f, 0.2f) { onComplete ->
	//   light.alpha(0.3f); ((CrystalWisp)ch).onZapComplete();
	//   Beam.LightRay(...); Sample...; ray.hardlight(...); parent.add(ray); });
	// TorchHalo, Beam and Sample are unported.
}

// Java: @Override public void attack(int cell) (:65-75)
void CrystalWispSprite::attack(int cell) {
	CharSprite::attack(cell);
	// Java: parent.add(new AlphaTweener(light, 1f, 0.2f) { onComplete ->
	//   light.alpha(0.3f); }); -- the halo is unported.
}

// Java: @Override public void link(Char ch) (:77-89)
void CrystalWispSprite::link(Char& ch) {
	CharSprite::link(ch);
	// Java: light = new TorchHalo(this); light.hardlight(...);
	//       light.alpha(0.3f); light.radius(10); GameScene.effect(light);
	// TorchHalo is unported.
}

// Java: @Override public void die() (:91-97)
void CrystalWispSprite::die() {
	MobSprite::die();
	// Java: if (light != null) light.putOut(); -- no halo exists here.
}

// Java: @Override public void kill() (:99-105)
void CrystalWispSprite::kill() {
	MobSprite::kill();
	// Java: if (light != null) light.killAndErase(); -- no halo exists here.
}

// Java: @Override public void onComplete(Animation anim) (:107-114)
void CrystalWispSprite::onComplete(Animation& anim) {
	if (&anim == zap_.get()) {
		idle();
	}
	MobSprite::onComplete(anim);
}

// Java: @Override public void place(int cell) (:118-122)
void CrystalWispSprite::place(int cell) {
	CharSprite::place(cell);
	baseY = y;
	baseYSet = true;
}

// Java: @Override public PointF point(PointF p) (:124-129)
watabou::utils::PointF& CrystalWispSprite::point(watabou::utils::PointF& p) {
	watabou::noosa::Visual::point(p);
	baseY = y;
	baseYSet = true;
	return p;
}

// Java: @Override public void update() (:131-145)
void CrystalWispSprite::update() {
	MobSprite::update();

	if (!paused && curAnim != die_) {
		if (!baseYSet) {
			baseY = y;
			baseYSet = true;
		}
		const float bob = std::fabs(static_cast<float>(
		    std::sin(static_cast<double>(watabou::noosa::Game::timeTotal))));
		y = baseY + bob;
		shadowOffset = 0.25f - 0.8f * bob;
	}

	// Java: if (light != null) { light.visible = visible; light.point(center()); }
	// The halo is unported.
}

// Java: @Override public void turnTo(int from, int to) (:147-150) -- nothing.
void CrystalWispSprite::turnTo(int from, int to) {
	(void)from;
	(void)to;
}

// Java: public static class Blue (:152-160)
CrystalWispSprite::Blue::Blue() : CrystalWispSprite(0) {}

int CrystalWispSprite::Blue::texOffset() {
	return 0;
}

int CrystalWispSprite::Blue::blood() {
	return 0xFF66B3FF;
}

// Java: public static class Green (:162-170)
CrystalWispSprite::Green::Green() : CrystalWispSprite(13) {}

int CrystalWispSprite::Green::texOffset() {
	return 13;
}

int CrystalWispSprite::Green::blood() {
	return 0xFF2EE62E;
}

// Java: public static class Red (:172-180)
CrystalWispSprite::Red::Red() : CrystalWispSprite(26) {}

int CrystalWispSprite::Red::texOffset() {
	return 26;
}

int CrystalWispSprite::Red::blood() {
	return 0xFFFF7F00;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
