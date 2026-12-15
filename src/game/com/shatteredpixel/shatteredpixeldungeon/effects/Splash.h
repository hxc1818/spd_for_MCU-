// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.Splash
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/effects/
//   Splash.java
//
// WHAT THIS IS: the coloured liquid splash helper. Each call positions the
// scene's shared emitter and bursts a per-colour factory of shrinking
// PixelParticles in a direction cone.
//
// PORT NOTES
//   * GameScene::emitter() is ported and returns nullptr when no scene is
//     active -- the same null check Java has.
//   * Java caches one SplashFactory per colour in a HashMap so several splash
//     effects can run at once; the port does the same with
//     std::unordered_map<int32_t, spd::Ref<SplashFactory>>.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Visual.h"
#include "game/com/watabou/utils/PointF.h"

#include <unordered_map>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

class Splash {
public:
	// Java: public static void at( int cell, final int color, int n )
	// (:32-34)
	static void at(int cell, int color, int n);

	// Java: public static void at( PointF p, final int color, int n )
	// (:36-56)
	static void at(watabou::utils::PointF p, int color, int n);

	// Java: public static void at( PointF p, final float dir, final float cone,
	//                              final int color, int n ) (:58-78)
	static void at(watabou::utils::PointF p, float dir, float cone, int color,
	               int n);

	// Java: public static void around( Visual v, final int color, int n )
	// (:80-100)
	static void around(watabou::noosa::Visual* v, int color, int n);

	// Java: public static void at( PointF p, final float dir, final float cone,
	//                              final int color, int n, float interval )
	// (:102-124)
	static void at(watabou::utils::PointF p, float dir, float cone, int color,
	               int n, float interval);

private:
	// Java: private static class SplashFactory extends Emitter.Factory
	// (:127-146)
	class SplashFactory;

	// Java: private static final HashMap<Integer, SplashFactory> FACTORIES
	// (:126). Kept behind a private accessor so the nested factory can stay
	// private (a free function in the .cpp could not name it).
	static std::unordered_map<int, spd::Ref<SplashFactory>>& factories();
};

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
