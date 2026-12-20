// SPD C++17 port -- com.watabou.noosa.ui.Cursor. See Cursor.h.
#include "game/com/watabou/noosa/ui/Cursor.h"

#include <cstddef>
#include <cstdint>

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

namespace {

// Java: new Pixmap( FileUtils.getFileHandle( Files.FileType.Internal, type.file ) ).
// Decoded once per type through the HAL asset pipeline (PNG -> ARGB32); null
// when the staging tree is absent, which is the Java "failed decode" outcome
// without the exception. asset_io.h prints the one-line loud fallback.
const spd::Ref<noosa::Bitmap>& cursorImage(Cursor::Type type) {
	static spd::Ref<noosa::Bitmap> images[2];
	spd::Ref<noosa::Bitmap>& slot =
	    images[type == Cursor::Type::CONTROLLER ? 1 : 0];
	if (slot == nullptr) {
		spd::hal::asset::Image image;
		if (spd::hal::asset::loadPng(Cursor::file(type), image) ==
		    spd::hal::asset::Status::Ok) {
			slot = spd::makeRef<noosa::Bitmap>(image.width, image.height);
			std::uint32_t* dst = slot->data();
			for (std::size_t i = 0; i < image.pixels.size(); ++i) {
				dst[i] = image.pixels[i];
			}
		}
	}
	return slot;
}

}  // namespace

// Java: private static Type lastType; private static int lastZoom;
Cursor::Type Cursor::lastType_ = Type::DEFAULT;
int Cursor::lastZoom_ = 0;
bool Cursor::hasLastCursor_ = false;
spd::Ref<noosa::Bitmap> Cursor::scaledCursor_;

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
	if (hasLastCursor_ && lastType_ == type && lastZoom_ == zoom) {
		return;
	}

	// Java's drawPixmap target must be positive; every real caller passes the
	// scene zoom (>= 1), so a bad value is treated as 1 instead of allocating
	// an empty pixmap.
	if (zoom < 1) zoom = 1;

	const spd::Ref<noosa::Bitmap>& cursorImg = cursorImage(type);
	if (cursorImg != nullptr) {
		const int scaledWidth = cursorImg->width() * zoom;
		const int scaledHeight = cursorImg->height() * zoom;
		const int width2 = cursorTextureSize(scaledWidth);
		const int height2 = cursorTextureSize(scaledHeight);

		// Java: scaledImg.setFilter( Pixmap.Filter.NearestNeighbour );
		//       scaledImg.drawPixmap( cursorImg, 0, 0, w, h, 0, 0, sw, sh );
		// The destination stays transparent outside the drawn region, like a
		// fresh Pixmap.
		spd::Ref<noosa::Bitmap> scaled =
		    spd::makeRef<noosa::Bitmap>(width2, height2);
		for (int y = 0; y < scaledHeight; y++) {
			for (int x = 0; x < scaledWidth; x++) {
				scaled->set(x, y, cursorImg->get(x / zoom, y / zoom));
			}
		}

		// Java: currentCursor = Gdx.graphics.newCursor( scaledImg, 0, 0 );
		//       Gdx.graphics.setCursor( currentCursor );
		// The HAL has no cursor-install entry: the prepared image is kept for
		// the backend that eventually installs it.
		scaledCursor_ = scaled;
	}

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

const spd::Ref<noosa::Bitmap>& Cursor::scaledCursor() {
	return scaledCursor_;
}

}  // namespace ui
}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
