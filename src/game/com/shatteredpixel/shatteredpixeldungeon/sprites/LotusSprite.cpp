// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.LotusSprite.
// See LotusSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/LotusSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public LotusSprite() (:37-61)
LotusSprite::LotusSprite() {
	perspectiveRaise = 0.0f;

	// Java: texture( Assets.Sprites.LOTUS );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::LOTUS, 19, 16);

	idle_ = headless::animation(1, true, frames, {0});

	run_ = headless::animation(1, true, frames, {0});

	attack_ = headless::animation(1, false, frames, {0});

	die_ = headless::animation(1, false, frames, {0});

	play(idle_);
}

// Java: @Override public void link(Char ch) (:63-80)
void LotusSprite::link(Char& ch) {
	CharSprite::link(ch);

	renderShadow = false;

	// Java: if (grassVfx == null && ch instanceof WandOfRegrowth.Lotus) {
	//         ... CellEmitter.get(i).pour(LeafParticle.LEVEL_SPECIFIC, 0.5f) }
	// WandOfRegrowth::Lotus is only forward-declared and the particles are
	// unported.
}

// Java: @Override public void place(int cell) (:82-85)
void LotusSprite::place(int cell) {
	if (parent != nullptr) {
		parent->sendToBack(this);
	}
	CharSprite::place(cell);
}

// Java: @Override public void turnTo(int from, int to) (:87-90) -- do nothing.
void LotusSprite::turnTo(int from, int to) {
	(void)from;
	(void)to;
}

// Java: @Override public void update() (:92-96)
void LotusSprite::update() {
	visible = true;
	MobSprite::update();
}

// Java: @Override public void die() (:98-108)
void LotusSprite::die() {
	MobSprite::die();

	for (watabou::noosa::particles::Emitter* e : grassVfx) {
		e->on = false;
	}
	grassVfx.clear();
}

// Java: @Override public void kill() (:110-120)
void LotusSprite::kill() {
	MobSprite::kill();

	for (watabou::noosa::particles::Emitter* e : grassVfx) {
		e->on = false;
	}
	grassVfx.clear();
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
