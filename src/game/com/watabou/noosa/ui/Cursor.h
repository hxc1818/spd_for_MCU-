// SPD C++17 port -- com.watabou.noosa.ui.Cursor (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/noosa/ui/Cursor.java
//
// PORT NOTES
//   * The OS mouse cursor (libGDX Gdx.graphics.newCursor/setCursor) has no HAL
//     entry: hal.h exposes pointer position/buttons only. setCustomCursor()
//     therefore keeps Java's decision logic (desktop-only, "already this
//     cursor" short circuit, scaled size rounded up to a power of two, nearest
//     neighbour scaling) and prepares the exact scaled Bitmap, but installing
//     it on the OS is a documented TODO (scaledCursor() is that image).
//   * captureCursor() drives ControllerHandler::setCursorCaptured(), the
//     existing C++ seam for Java's cursorCaptured flag (see
//     ControllerHandler.h). Actually grabbing the OS pointer is a platform
//     action with no HAL entry; the controller-pointer fallback is kept.
//   * getCursorDelta() reads Gdx.input.getDeltaX/Y in Java. The HAL pointer
//     snapshot has no delta, so the port diffs PointerEvent::currentHoverPos()
//     between calls (the first call primes the baseline and reports 0).
//   * Type is a Java enum with a `file` field; C++ enum classes cannot carry
//     data, so file(Type) supplies the same strings.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {
namespace ui {

class Cursor {
public:
	// Java: public enum Type { DEFAULT("gdx/cursor_mouse.png"),
	//                           CONTROLLER("gdx/cursor_controller.png") }
	enum class Type { DEFAULT, CONTROLLER };

	// Java: Type.file (the enum field).
	static const char* file(Type type);

	// Java: public static void setCustomCursor( Type type, int zoom )
	static void setCustomCursor(Type type, int zoom);

	// Java: public static void captureCursor( boolean captured )
	static void captureCursor(bool captured);

	// Java: public static PointF getCursorDelta()
	static utils::PointF getCursorDelta();

	// Java: public static boolean isCursorCaptured()
	static bool isCursorCaptured();

	// Port-only: the power-of-two rounding Java does inline for the scaled
	// cursor pixmap (width2/height2 loops). Exposed so the pure math is
	// testable without a display.
	static int cursorTextureSize(int scaled);

	// Port-only: state Java keeps private, for tests and for the eventual
	// platform cursor backend.
	static Type lastType();
	static int lastZoom();
	static bool hasLastCursor();
	// Port-only: the scaled power-of-two cursor image Java hands to
	// Gdx.graphics.newCursor(). Null until the cursor PNG is staged; no HAL
	// entry can install it yet.
	static const spd::Ref<noosa::Bitmap>& scaledCursor();

private:
	// Java: private static Cursor currentCursor;
	// (no C++ counterpart -- see PORT NOTES; the prepared image is kept in
	// scaledCursor_ instead)
	// Java: private static Type lastType; private static int lastZoom;
	static Type lastType_;
	static int lastZoom_;
	static bool hasLastCursor_;
	static spd::Ref<noosa::Bitmap> scaledCursor_;

	// Java: private static boolean cursorCaptured = false;
	static bool cursorCaptured_;

	// Port-only: last hover position handed out by getCursorDelta(), so the
	// HAL pointer stream (PointerEvent::currentHoverPos) becomes a real delta.
	static float lastPointerX_;
	static float lastPointerY_;
	static bool pointerDeltaValid_;
};

}  // namespace ui
}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
