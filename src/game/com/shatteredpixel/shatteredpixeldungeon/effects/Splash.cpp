// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Splash.
// See Splash.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Splash.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/watabou/noosa/Gizmo.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/noosa/particles/PixelParticle.h"
#include "game/com/watabou/utils/Random.h"

#include <unordered_map>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using scenes::GameScene;
using tiles::DungeonTilemap;
using watabou::noosa::Gizmo;
using watabou::noosa::particles::Emitter;
using watabou::noosa::particles::PixelParticle;
using watabou::utils::PointF;
using watabou::utils::Random;

// Java: private static class SplashFactory extends Emitter.Factory
// (:127-146)
class Splash::SplashFactory : public Emitter::Factory {
public:
	// Java: public int color; public float dir; public float cone; (:129-131)
	int color = 0;
	float dir = 0;
	float cone = 0;

	void emit(Emitter& emitter, int index, float x, float y) override {
		(void)index;
		// Java: PixelParticle p = (PixelParticle)emitter.recycle(
		//           PixelParticle.Shrinking.class );
		spd::Ref<Gizmo> member = emitter.recycle();
		PixelParticle::Shrinking* p = nullptr;
		if (member) {
			p = static_cast<PixelParticle::Shrinking*>(member.get());
		} else {
			auto fresh = spd::makeRef<PixelParticle::Shrinking>();
			emitter.add(fresh);
			p = fresh.get();
		}

		p->reset(x, y, color, 4, Random::Float(0.5f, 1.0f));
		// Java evaluates the arguments left to right; sequence the draws.
		const float splashAngle = Random::Float(dir - cone / 2, dir + cone / 2);
		const float splashSpeed = Random::Float(40, 80);
		p->speed.polar(splashAngle, splashSpeed);
		p->acc.set(0, +100);
	}
};

namespace {
// Java: SplashFactory's static state lives on the Swing/GL thread; there is a
// single game thread here, so no synchronisation is needed (same decision as
// Actor's single-threaded redesign).
}  // namespace

std::unordered_map<int, spd::Ref<Splash::SplashFactory>>& Splash::factories() {
	// Java: private static final HashMap<Integer, SplashFactory> FACTORIES
	// (:126). Keyed by colour so several splashes can run at once.
	static std::unordered_map<int, spd::Ref<SplashFactory>> instance;
	return instance;
}

// Java: public static void at( int cell, final int color, int n ) (:32-34)
void Splash::at(int cell, int color, int n) {
	at(DungeonTilemap::tileCenterToWorld(cell), color, n);
}

// Java: public static void at( PointF p, final int color, int n ) (:36-56)
void Splash::at(PointF p, int color, int n) {
	if (n <= 0) {
		return;
	}

	Emitter* emitter = GameScene::emitter();
	if (emitter == nullptr) return;
	emitter->pos(p);

	auto& map = Splash::factories();
	if (map.find(color) == map.end()) {
		map[color] = spd::makeRef<SplashFactory>();
	}
	spd::Ref<SplashFactory> fact = map[color];
	fact->color = color;
	fact->dir = -3.1415926f / 2;
	fact->cone = 3.1415926f;
	emitter->burst(fact.get(), n);
}

// Java: public static void at( PointF p, final float dir, final float cone,
//                              final int color, int n ) (:58-78)
void Splash::at(PointF p, float dir, float cone, int color, int n) {
	if (n <= 0) {
		return;
	}

	Emitter* emitter = GameScene::emitter();
	if (emitter == nullptr) return;
	emitter->pos(p);

	auto& map = Splash::factories();
	if (map.find(color) == map.end()) {
		map[color] = spd::makeRef<SplashFactory>();
	}
	spd::Ref<SplashFactory> fact = map[color];
	fact->color = color;
	fact->dir = dir;
	fact->cone = cone;
	emitter->burst(fact.get(), n);
}

// Java: public static void around( Visual v, final int color, int n )
// (:80-100)
void Splash::around(watabou::noosa::Visual* v, int color, int n) {
	if (n <= 0) {
		return;
	}

	Emitter* emitter = GameScene::emitter();
	if (emitter == nullptr) return;
	emitter->pos(v);

	auto& map = Splash::factories();
	if (map.find(color) == map.end()) {
		map[color] = spd::makeRef<SplashFactory>();
	}
	spd::Ref<SplashFactory> fact = map[color];
	fact->color = color;
	fact->dir = -3.1415926f / 2;
	fact->cone = 3.1415926f;
	emitter->burst(fact.get(), n);
}

// Java: public static void at( PointF p, final float dir, final float cone,
//                              final int color, int n, float interval )
// (:102-124)
void Splash::at(PointF p, float dir, float cone, int color, int n,
                float interval) {
	if (n <= 0) {
		return;
	}

	Emitter* emitter = GameScene::emitter();
	if (emitter == nullptr) return;
	emitter->pos(p);

	auto& map = Splash::factories();
	if (map.find(color) == map.end()) {
		map[color] = spd::makeRef<SplashFactory>();
	}
	spd::Ref<SplashFactory> fact = map[color];
	fact->color = color;
	fact->dir = dir;
	fact->cone = cone;
	emitter->start(fact.get(), interval, n);
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
