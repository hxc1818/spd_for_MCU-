// SPD C++17 port -- com.watabou.utils.GameMath (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/utils/GameMath.java
//
// JUDGEMENT CALL, documented (see the [done] post): the Java `speed()` reads
// `Game.elapsed`, a static field of the not-yet-ported noosa Game class, which is
// outside this worker's ownership. Rather than inventing a symbol inside
// someone else's header, the clock is injected: `setElapsed()` is called by the
// noosa Game port once per frame with the same value Java's Game.elapsed holds.
// The Java call site `GameMath.speed(speed, acc)` is then spelled
// `GameMath::speed(speed, acc)` verbatim. `speed(speed, acc, elapsed)` is also
// provided for call sites that already have the number in hand (tests, effects
// that captured the frame time) so nothing is forced through global state.
#pragma once

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

class GameMath {
public:
	// Stands in for `Game.elapsed`: milliseconds elapsed this frame, as a float.
	// The noosa Game port owns the real value and must push it here every frame
	// (`Game.elapsed` in Java is written in Game.update()).
	static void setElapsed(float seconds);
	static float elapsed();

	// Java:
	//   public static float speed( float speed, float acc ) {
	//       if (acc != 0) { speed += acc * Game.elapsed; }
	//       return speed;
	//   }
	// `acc * Game.elapsed` is a float multiply; float += float stays float.
	static float speed(float speed, float acc);

	// Same expression with the clock passed in, so callers need not depend on
	// the global. `speed(s, a)` == `speed(s, a, elapsed())`.
	static float speed(float speed, float acc, float elapsed);

	// Java:
	//   public static float gate( float min, float value, float max )
	// Behaviour for NaN: both comparisons are false, so NaN passes through
	// unchanged -- which is exactly what Java does. Deliberately not "fixed"
	// with clamp(), because a caller may rely on the passthrough.
	static float gate(float min, float value, float max) {
		if (value < min) {
			return min;
		} else if (value > max) {
			return max;
		} else {
			return value;
		}
	}
};

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
