// SPD C++17 port -- com.watabou.noosa.ui.Cursor. See Cursor.h.
#include "game/com/watabou/noosa/ui/Cursor.h"

#include "game/com/watabou/input/ControllerHandler.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/DeviceCompat.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {
namespace ui {

// Java: private static Type lastType; private static int lastZoom;
Cursor::Type Cursor::lastType_ = Type::DEFAULT;
int Cursor::lastZoom_ = 0;
bool Cursor::hasLastCursor_ = false;

// Java: private static boolean cursorCaptured = false;
bool Cursor::cursorCaptured_ = false;

const char* Cursor::file(Type type) {
	// Java enum constants: DEFAULT("gdx/cursor_mouse.png"),
	//                       CONTROLLER("gdx/cursor_controller.png").
	switch (type) {
	case Type::CONTROLLER:
		return "gdx/cursor_controller.png";
	case Type::DEFAULT:
	default:
		return "gdx/cursor_mouse.png";
	}
}

int Cursor::cursorTextureSize(int scaled) {
	// Java:
	//   int width2 = 2;
	//   while (width2 < scaledWidth) width2 <<= 1;
	int size = 2;
	while (size < scaled) {
		size <<= 1;
	}
	return size;
}

void Cursor::setCustomCursor(Type type, int zoom) {
	// Java: custom cursors are only supported on desktop.
	if (!utils::DeviceCompat::isDesktop()) {
		return;
	}

	// Java: if (currentCursor != null) { if (lastType == type && lastZoom ==
	//         zoom) return; currentCursor.dispose(); currentCursor = null; }
	// The image handle does not exist in the port; the short circuit does.
	if (hasLastCursor_ && lastType_ == type && lastZoom_ == zoom) {
		return;
	}

	// Java: scaledWidth = cursorImg.getWidth()*zoom; width2 = pow2 >= that.
	// The source pixmaps are not decoded here (no cursor backend), so the
	// pure rounding is applied to the zoomed logical size the caller gave.
	// TODO: load `file(type)`, scale it with nearest-neighbour and install it
	// once the HAL grows a cursor API. The asset pipeline is not ported.
	(void)cursorTextureSize(zoom);

	lastType_ = type;
	lastZoom_ = zoom;
	hasLastCursor_ = true;
}

void Cursor::captureCursor(bool captured) {
	cursorCaptured_ = captured;

	// Java: if (captured) Gdx.input.setCursorCatched(true);
	//       else if (ControllerHandler.controllerPointerActive()) { ... }
	//       else Gdx.input.setCursorCatched(false);
	// The OS grab has no HAL entry; the controller pointer path does exist.
	input::ControllerHandler::setCursorCaptured(captured);

	if (!captured && input::ControllerHandler::controllerPointerActive()) {
		const utils::PointF center(Game::width / 2.0f, Game::height / 2.0f);
		input::ControllerHandler::setControllerPointer(true, center);
		input::ControllerHandler::updateControllerPointer(center, false);
	}
}

utils::PointF Cursor::getCursorDelta() {
	// Java: return new PointF(Gdx.input.getDeltaX(), Gdx.input.getDeltaY());
	// TODO: no pointer-delta source is exposed by the HAL or InputHandler.
	return utils::PointF(0, 0);
}

bool Cursor::isCursorCaptured() {
	return cursorCaptured_;
}

Cursor::Type Cursor::lastType() {
	return lastType_;
}

int Cursor::lastZoom() {
	return lastZoom_;
}

bool Cursor::hasLastCursor() {
	return hasLastCursor_;
}

}  // namespace ui
}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
