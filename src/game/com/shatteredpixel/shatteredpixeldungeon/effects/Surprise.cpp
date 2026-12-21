// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Surprise.
// See Surprise.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Surprise.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Effects.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Group.h"

#include <cmath>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using actors::Char;
using actors::hero::Hero;
using tiles::DungeonTilemap;
using watabou::noosa::Game;
using watabou::noosa::Group;

// Java: public Surprise() (:36-39)
Surprise::Surprise()
    : watabou::noosa::Image(*Effects::get(Effects::Type::EXCLAMATION)) {
	origin.set(width / 2, height / 2);
}

// Port-only: Group::recycle<Surprise>() reuses a dead instance without
// running the constructor, so it kept the effects sheet it was first built
// with. Effects.get() is late-loading; re-copy the constructor's texture,
// frame and origin on every reset so a sheet installed later wins. A
// still-missing sheet leaves the current state alone.
void Surprise::refreshTexture() {
	const spd::Ref<watabou::noosa::Image> src =
	    Effects::get(Effects::Type::EXCLAMATION);
	if (src->texture == nullptr) {
		return;
	}
	texture = src->texture;
	frame(src->frame());
	origin.set(width / 2, height / 2);
}

// Java: public void reset( int p ) (:41-49)
void Surprise::reset(int p) {
	revive();
	refreshTexture();

	SPD_ASSERT(Dungeon::level != nullptr, "Surprise::reset: no Dungeon.level");
	if (Dungeon::level == nullptr) {
		return;
	}

	x = static_cast<float>(p % Dungeon::level->width()) * DungeonTilemap::SIZE +
	    (DungeonTilemap::SIZE - width) / 2;
	y = static_cast<float>(p / Dungeon::level->width()) * DungeonTilemap::SIZE +
	    (DungeonTilemap::SIZE - height) / 2;

	time = TIME_TO_FADE;
}

// Java: public void reset( Visual v ) (:51-57)
void Surprise::reset(watabou::noosa::Visual& v) {
	revive();
	refreshTexture();

	watabou::utils::PointF p = v.center(*this);
	point(p);

	time = TIME_TO_FADE;
}

// Java: @Override public void update() (:59-72)
void Surprise::update() {
	Image::update();

	if ((time -= Game::elapsed) <= 0) {
		kill();
	} else {
		float p = time / TIME_TO_FADE;
		alpha(static_cast<float>(std::sqrt(static_cast<double>(p))));
		scale.y = 1.0f + p;
		scale.x = 1.0f + p / 4.0f;
	}
}

// Java: public static void hit( Char ch ) (:74-76)
void Surprise::hit(Char& ch) {
	hit(ch, 0);
}

// Java: public static void hit( Char ch, float angle ) (:78-86)
void Surprise::hit(Char& ch, float angle) {
	// Java: if (ch.sprite != null && ch.sprite.parent != null)
	if (ch.sprite == nullptr || ch.sprite->parent == nullptr) {
		return;
	}
	Group* const parent = ch.sprite->parent;
	// Java: Surprise s = (Surprise) ch.sprite.parent.recycle( Surprise.class );
	const spd::Ref<Surprise> s = parent->recycle<Surprise>();
	parent->bringToFront(s.get());
	s->reset(*ch.sprite);
	s->angle = angle;
}

// Java: public static void hit( int pos ) (:88-90)
void Surprise::hit(int pos) {
	hit(pos, 0);
}

// Java: public static void hit( int pos, float angle ) (:92-99)
void Surprise::hit(int pos, float angle) {
	// Java: Group parent = Dungeon.hero.sprite.parent; -- NPEs without a hero.
	if (Dungeon::hero == nullptr || Dungeon::hero->sprite == nullptr ||
	    Dungeon::hero->sprite->parent == nullptr) {
		return;
	}
	Group* const parent = Dungeon::hero->sprite->parent;
	// Java: Surprise s = (Surprise) parent.recycle( Surprise.class );
	const spd::Ref<Surprise> s = parent->recycle<Surprise>();
	parent->bringToFront(s.get());
	s->reset(pos);
	s->angle = angle;
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
