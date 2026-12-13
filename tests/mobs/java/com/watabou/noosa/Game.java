package com.watabou.noosa;

/**
 * Minimal stand-in for com.watabou.noosa.Game, used ONLY to make the real
 * SPD-classes com.watabou.utils.Random compile for the mob golden oracle.
 * Random only touches Game.reportException(Exception). Same stub as
 * tests/random/java/com/watabou/noosa/Game.java (copied because includes
 * across test suites are not allowed).
 */
public class Game {

	public static RuntimeException lastReported = null;
	public static int reportCount = 0;

	public static void reportException(Exception e) {
		reportCount++;
		lastReported = (e instanceof RuntimeException) ? (RuntimeException) e
		                                               : new RuntimeException(e);
	}

	public static void clearReported() {
		lastReported = null;
		reportCount = 0;
	}
}
