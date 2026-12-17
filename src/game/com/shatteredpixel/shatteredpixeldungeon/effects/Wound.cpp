// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Wound.
// See Wound.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Wound.h"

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

// Java: public Wound() (:36-41)
Wound::Wound() : watabou::noosa::Image(*Effects::get(Effects::Type::WOUND)) {
	hardlight(1.0f, 0.0f, 0.0f);
	origin.set(width / 2, height / 2);
}

// Java: public void reset( int p ) (:43-50)
void Wound::reset(int p) {
	revive();

	SPD_ASSERT(Dungeon::level != nullptr, "Wound::reset: no Dungeon.level");
	if (Dungeon::level == nullptr) {
		return;
	}

	x = static_cast<float>(p % Dungeon::level->width()) * DungeonTilemap::SIZE +
	    (DungeonTilemap::SIZE - width) / 2;
	y = static_cast<float>(p / Dungeon::level->width()) * DungeonTilemap::SIZE +
	    (DungeonTilemap::SIZE - height) / 2;

	time = TIME_TO_FADE;
}

// Java: public void reset( Visual v ) (:52-58)
void Wound::reset(watabou::noosa::Visual& v) {
	revive();

	watabou::utils::PointF p = v.center(*this);
	point(p);

	time = TIME_TO_FADE;
}

// Java: @Override public void update() (:60-71)
void Wound::update() {
	Image::update();

	if ((time -= Game::elapsed) <= 0) {
		kill();
	} else {
		float p = time / TIME_TO_FADE;
		alpha(static_cast<float>(std::sqrt(static_cast<double>(p))));
		scale.x = 1 + p;
	}
}

// Java: public static void hit( Char ch ) (:73-75)
void Wound::hit(Char& ch) {
	hit(ch, 0);
}

// Java: public static void hit( Char ch, float angle ) (:77-85)
void Wound::hit(Char& ch, float angle) {
	if (ch.sprite == nullptr || ch.sprite->parent == nullptr) {
		return;
	}
	// Java recycles from ch.sprite.parent; see the header note on why the
	// port allocates instead.
	const spd::Ref<Wound> w = spd::makeRef<Wound>();
	ch.sprite->parent->add(w);
	ch.sprite->parent->bringToFront(w.get());
	w->reset(*ch.sprite);
	w->angle = angle;
}

// Java: public static void hit( int pos ) (:87-89)
void Wound::hit(int pos) {
	hit(pos, 0);
}

// Java: public static void hit( int pos, float angle ) (:91-98)
void Wound::hit(int pos, float angle) {
	if (Dungeon::hero == nullptr || Dungeon::hero->sprite == nullptr ||
	    Dungeon::hero->sprite->parent == nullptr) {
		return;
	}
	watabou::noosa::Group* const parent = Dungeon::hero->sprite->parent;
	const spd::Ref<Wound> w = spd::makeRef<Wound>();
	parent->add(w);
	parent->bringToFront(w.get());
	w->reset(pos);
	w->angle = angle;
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
