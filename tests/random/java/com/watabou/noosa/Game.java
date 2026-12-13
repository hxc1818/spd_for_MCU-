package com.watabou.noosa;

/**
 * Minimal stand-in for com.watabou.noosa.Game, used ONLY to make the real
 * SPD-classes/src/main/java/com/watabou/utils/Random.java compile for the
 * parity oracle. The real Game.java drags in the whole engine (OpenGL, audio,
 * scene graph); Random.java only ever touches Game.reportException(Exception).
 *
 * This lets tests/random/gen_java_samples.java drive the UNMODIFIED upstream
 * Random.java instead of a re-implementation, so the oracle verifies the real
 * thing.
 */
public class Game {

	/** Last exception passed to reportException, or null. */
	public static RuntimeException lastReported = null;
	public static int reportCount = 0;

	public static void reportException(Exception e) {
		reportCount++;
		lastReported = (e instanceof RuntimeException) ? (RuntimeException) e
		                                               : new RuntimeException(e);
		// The real Game also logs; the oracle wants silence plus a counter.
	}

	public static void clearReported() {
		lastReported = null;
		reportCount = 0;
	}
}
