// SPD C++17 port -- com.watabou.noosa.ui.Cursor. See Cursor.h.
#include "game/com/watabou/noosa/ui/Cursor.h"

#include "game/com/watabou/input/ControllerHandler.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/DeviceCompat.h"
#include "hal/asset_io.h"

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

// Port-only: delta bookkeeping for getCursorDelta().
float Cursor::lastPointerX_ = 0.0f;
float Cursor::lastPointerY_ = 0.0f;
bool Cursor::pointerDeltaValid_ = false;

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
	// The HAL has no cursor-install entry, so the pixmap can only be resolved:
	// when it is staged we still cannot install it, and when it is not the
	// fallback is loud but harmless. The pure rounding is applied either way.
	const char* assetName = file(type);
	if (!spd::hal::asset::assetExists(assetName)) {
		spd::hal::asset::warnOnce(
		    assetName,
		    "cursor pixmap is not staged - keeping the OS default cursor "
		    "(the HAL has no cursor-install entry yet)");
	}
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
	// The HAL pointer snapshot has no delta, but InputHandler publishes the
	// current hover position from it (PointerEvent::currentHoverPos), so the
	// delta since the previous call is the closest honest equivalent. The
	// first call primes the baseline and reports 0 instead of the distance
	// from the origin.
	const utils::PointF now = input::PointerEvent::currentHoverPos();
	if (!pointerDeltaValid_) {
		pointerDeltaValid_ = true;
		lastPointerX_ = now.x;
		lastPointerY_ = now.y;
		return utils::PointF(0, 0);
	}
	const utils::PointF delta(now.x - lastPointerX_, now.y - lastPointerY_);
	lastPointerX_ = now.x;
	lastPointerY_ = now.y;
	return delta;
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
