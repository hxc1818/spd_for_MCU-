// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Lightning.
// See Lightning.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Lightning.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Effects.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/Random.h"

#include <cmath>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using tiles::DungeonTilemap;
using watabou::noosa::Game;
using watabou::noosa::Image;
using watabou::utils::Callback;
using watabou::utils::PointF;
using watabou::utils::Random;

namespace {
// Java: private static final double A = 180 / Math.PI; (:65)
constexpr double A = 180.0 / 3.14159265358979323846;
}  // namespace

// Java: public Lightning(int from, int to, Callback callback) (:37-39)
Lightning::Lightning(int from, int to, const spd::Ref<Callback>& callback)
    : Lightning(std::vector<spd::Ref<Arc>>{spd::makeRef<Arc>(from, to)},
                callback) {}

// Java: public Lightning(PointF from, int to, Callback callback) (:41-43)
Lightning::Lightning(PointF from, int to, const spd::Ref<Callback>& callback)
    : Lightning(std::vector<spd::Ref<Arc>>{spd::makeRef<Arc>(from, to)},
                callback) {}

// Java: public Lightning(int from, PointF to, Callback callback) (:45-47)
Lightning::Lightning(int from, PointF to, const spd::Ref<Callback>& callback)
    : Lightning(std::vector<spd::Ref<Arc>>{spd::makeRef<Arc>(from, to)},
                callback) {}

// Java: public Lightning(PointF from, PointF to, Callback callback) (:49-51)
Lightning::Lightning(PointF from, PointF to, const spd::Ref<Callback>& callback)
    : Lightning(std::vector<spd::Ref<Arc>>{spd::makeRef<Arc>(from, to)},
                callback) {}

// Java: public Lightning( List<Arc> arcs, Callback callback ) (:53-63)
Lightning::Lightning(std::vector<spd::Ref<Arc>> arcs,
                     const spd::Ref<Callback>& callback)
    : arcs(std::move(arcs)), callback(callback) {
	for (const auto& arc : this->arcs) {
		add(arc);
	}

	life = DURATION;
}

// Java: @Override public void update() (:67-85)
void Lightning::update() {
	if ((life -= Game::elapsed) < 0) {
		killAndErase();
		if (callback != nullptr) {
			callback->call();
		}
	} else {
		float alpha = life / DURATION;

		for (const auto& arc : arcs) {
			arc->alpha(alpha);
		}

		Group::update();
	}
}

// Java: @Override public void draw() (:87-92)
void Lightning::draw() {
	// Java: Blending.setLightMode(); super.draw(); Blending.setNormalMode();
	watabou::noosa::Renderer* renderer = Game::renderer();
	if (renderer != nullptr) renderer->setLightMode();
	Group::draw();
	if (renderer != nullptr) renderer->setNormalMode();
}

// Java: public Arc(int from, int to) (:104-107)
Lightning::Arc::Arc(int from, int to)
    : Arc(DungeonTilemap::tileCenterToWorld(from),
          DungeonTilemap::tileCenterToWorld(to)) {}

// Java: public Arc(PointF from, int to) (:109-111)
Lightning::Arc::Arc(PointF from, int to)
    : Arc(from, DungeonTilemap::tileCenterToWorld(to)) {}

// Java: public Arc(int from, PointF to) (:113-115)
Lightning::Arc::Arc(int from, PointF to)
    : Arc(DungeonTilemap::tileCenterToWorld(from), to) {}

// Java: public Arc(PointF from, PointF to) (:117-133)
Lightning::Arc::Arc(PointF from, PointF to) : start(from), end(to) {
	arc1 = spd::makeRef<Image>(*Effects::get(Effects::Type::LIGHTNING));
	arc1->x = start.x - arc1->origin.x;
	arc1->y = start.y - arc1->origin.y;
	arc1->origin.set(0, arc1->height / 2);
	add(arc1);

	arc2 = spd::makeRef<Image>(*Effects::get(Effects::Type::LIGHTNING));
	arc2->origin.set(0, arc2->height / 2);
	add(arc2);

	update();
}

// Java: public void alpha(float alpha) (:135-137)
void Lightning::Arc::alpha(float alpha) {
	arc1->am = arc2->am = alpha;
}

// Java: @Override public void update() (:139-153)
void Lightning::Arc::update() {
	float x2 = (start.x + end.x) / 2 + Random::Float(-4, +4);
	float y2 = (start.y + end.y) / 2 + Random::Float(-4, +4);

	float dx = x2 - start.x;
	float dy = y2 - start.y;
	arc1->angle = static_cast<float>(std::atan2(static_cast<double>(dy),
	                                           static_cast<double>(dx)) * A);
	arc1->scale.x = static_cast<float>(std::sqrt(
	                    static_cast<double>(dx * dx + dy * dy))) /
	                arc1->width;

	dx = end.x - x2;
	dy = end.y - y2;
	arc2->angle = static_cast<float>(std::atan2(static_cast<double>(dy),
	                                           static_cast<double>(dx)) * A);
	arc2->scale.x = static_cast<float>(std::sqrt(
	                    static_cast<double>(dx * dx + dy * dy))) /
	                arc2->width;
	arc2->x = x2 - arc2->origin.x;
	// Java bug preserved: origin.x is used for the y offset too (:152).
	arc2->y = y2 - arc2->origin.x;
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
