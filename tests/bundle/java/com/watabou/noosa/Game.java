// STUB of com.watabou.noosa.Game for the save-layer golden harness.
//
// Why a stub: the real com.watabou.noosa.Game lives in the libGDX/noosa layer
// (Gdx.app, audio, graphics) and cannot compile outside the game project.
// Bundle.java needs exactly one member from it, Game.reportException(),
// which in the real game logs the stack trace and carries on. That is what
// this stub does too, so Bundle's catch-and-continue paths behave the same.
//
// Not compiled into the C++ build in any way; see tests/bundle/java/README.md.
package com.watabou.noosa;

public class Game {

    public static void reportException(Exception e) {
        System.err.println("stub Game.reportException: " + e);
    }
}
