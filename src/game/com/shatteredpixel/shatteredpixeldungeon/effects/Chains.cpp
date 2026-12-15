// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Chains.
// See Chains.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Chains.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Effects.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/watabou/noosa/Game.h"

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

namespace {
// Java: (float)(Math.atan2( dy, dx ) * A) with A = 180 / Math.PI.
constexpr double A = 180.0 / 3.14159265358979323846;
}  // namespace

// Java: public Chains(int from, int to, Effects.Type type, Callback callback)
// (:45-51)
Chains::Chains(int from, int to, Effects::Type type,
               const spd::Ref<Callback>& callback)
    : Chains(DungeonTilemap::tileCenterToWorld(from),
             DungeonTilemap::tileCenterToWorld(to), type, callback) {}

// Java: public Chains(PointF from, PointF to, Effects.Type type,
//                      Callback callback) (:53-79)
Chains::Chains(PointF from, PointF to, Effects::Type type,
               const spd::Ref<Callback>& callback)
    : callback(callback), from(from), to(to) {
	float dx = to.x - from.x;
	float dy = to.y - from.y;
	distance = static_cast<float>(std::hypot(static_cast<double>(dx),
	                                        static_cast<double>(dy)));

	// base of 200ms, plus 50ms per tile travelled
	duration = distance / 320.0f + 0.2f;

	rotation = static_cast<float>(std::atan2(static_cast<double>(dy),
	                                        static_cast<double>(dx)) * A) +
	           90.0f;

	// Java: Math.round( distance/6f )+1 -- Math.round(float) is floor(x+0.5).
	numChains = static_cast<int>(std::floor(distance / 6.0f + 0.5f)) + 1;

	chains.reserve(static_cast<size_t>(numChains));
	for (int i = 0; i < numChains; i++) {
		auto chain = spd::makeRef<Image>(*Effects::get(type));
		chain->angle = rotation;
		chain->origin.set(chain->width / 2, chain->height);
		add(chain);
		chains.push_back(chain);
	}
}

// Java: @Override public void update() (:81-101)
void Chains::update() {
	if ((spent += Game::elapsed) > duration) {
		killAndErase();
		if (callback != nullptr) {
			callback->call();
		}
	} else {
		float dx = to.x - from.x;
		float dy = to.y - from.y;
		for (size_t i = 0; i < chains.size(); i++) {
			PointF target(
			    from.x + ((dx * (static_cast<float>(i) /
			                     static_cast<float>(chains.size()))) *
			              (spent / duration)),
			    from.y + ((dy * (static_cast<float>(i) /
			                     static_cast<float>(chains.size()))) *
			              (spent / duration)));
			chains[i]->center(target);
		}
	}
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
