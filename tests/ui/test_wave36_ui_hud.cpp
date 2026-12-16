// Tests for the wave-36A noosa widgets (Halo, Resizable, SkinnedBlock,
// NoosaScript, TextInput, CameraScrollTweener, Cursor).
//
// WHAT THIS PINS
//  1. Resizable is a working pure-virtual interface (size/width/height).
//  2. Halo's radius() scales the 257x257 glow texture and point() centres it
//     on the requested position; alpha() keeps the Java brightness field.
//  3. SkinnedBlock turns offset/scale/size into the Java UV window, wraps the
//     offsets when autoAdjust is on, and leaves width/height alone.
//  4. CameraScrollTweener interpolates Camera.scroll from its value at
//     construction to the requested end point.
//  5. NoosaScript applies the static brightness multiplier in lighting() and
//     keeps one singleton.
//  6. Cursor's power-of-two rounding, enum file names and captured flag.
//  7. TextInput's text buffer: max length, selection replacement, backspace,
//     select-all/copy, paste at the cursor, single-line Enter vs multiline,
//     and the layout() rectangle math.
//
// Everything is headless: no Game, Scene, HAL or display is required.

#include <cstdio>
#include <cstring>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/QuickSlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/InventoryPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/MenuPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/QuickSlotButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StatusPane.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Halo.h"
#include "game/com/watabou/noosa/NinePatch.h"
#include "game/com/watabou/noosa/NoosaScript.h"
#include "game/com/watabou/noosa/Resizable.h"
#include "game/com/watabou/noosa/SkinnedBlock.h"
#include "game/com/watabou/noosa/TextInput.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/tweeners/CameraScrollTweener.h"
#include "game/com/watabou/noosa/ui/Cursor.h"
#include "game/com/watabou/utils/DeviceCompat.h"
#include "game/com/watabou/utils/PointF.h"

using namespace spd::game::com::watabou;
using namespace spd::game::com::watabou::noosa;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::QuickSlot;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::InventoryPane;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::MenuPane;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::QuickSlotButton;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::StatusPane;

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkEq(int got, int want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
		++g_failures;
	}
}

void checkNear(float got, float want, const char* what) {
	++g_checks;
	const float diff = got - want;
	const float dist = diff < 0.0f ? -diff : diff;
	if (dist > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

void checkStr(const std::string& got, const std::string& want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
		             got.c_str(), want.c_str());
		++g_failures;
	}
}

// A concrete Resizable, to prove the interface dispatches.
class ProbeResizable : public Resizable {
public:
	void size(float w, float h) override {
		w_ = w;
		h_ = h;
	}
	float width() override { return w_; }
	float height() override { return h_; }

private:
	float w_ = 0;
	float h_ = 0;
};

// Exposes CameraScrollTweener::updateValues (protected) so the interpolation
// can be checked without advancing Tweener's frame clock.
class ProbeCameraTweener : public tweeners::CameraScrollTweener {
public:
	ProbeCameraTweener(Camera* cam, const utils::PointF& pos, float time)
	    : CameraScrollTweener(cam, pos, time) {}

	void step(float progress) { updateValues(progress); }
};

// Counts the TextInput callbacks.
class ProbeTextInput : public TextInput {
public:
	ProbeTextInput(bool multiline, int size)
	    : TextInput(spd::Ref<NinePatch>(), multiline, size) {}

	int enters = 0;
	int changes = 0;
	int clipboardUpdates = 0;

	void enterPressed() override { ++enters; }
	void onChanged() override { ++changes; }
	void onClipBoardUpdate() override { ++clipboardUpdates; }
};

}  // namespace

int main() {
	// ------------------------------------------------ 1: Resizable interface
	{
		ProbeResizable r;
		Resizable& asInterface = r;
		asInterface.size(12.0f, 34.0f);
		checkNear(asInterface.width(), 12.0f, "Resizable width dispatches");
		checkNear(asInterface.height(), 34.0f, "Resizable height dispatches");
	}

	// ------------------------------------------------------------- 2: Halo
	{
		Halo halo;
		checkNear(halo.width, 257.0f, "Halo texture is 2*RADIUS+1 wide");
		checkNear(halo.height, 257.0f, "Halo texture is 2*RADIUS+1 tall");

		halo.radius(128.0f);
		checkNear(halo.scale.x, 1.0f, "radius 128 means scale 1");
		halo.point(100.0f, 100.0f);
		checkNear(halo.x, 100.0f - 128.5f, "point centres x on the halo");
		checkNear(halo.y, 100.0f - 128.5f, "point centres y on the halo");

		halo.radius(64.0f);
		checkNear(halo.scale.x, 0.5f, "radius 64 means scale 0.5");
		halo.point(100.0f, 100.0f);
		checkNear(halo.x, 100.0f - 64.25f, "point uses the scaled width");

		halo.alpha(0.25f);
		checkNear(halo.haloBrightness(), 0.25f, "alpha stores brightness");
		checkNear(halo.alpha(), 0.25f, "alpha reaches Visual");
	}

	// ----------------------------------------------------- 3: SkinnedBlock
	{
		auto bmp = spd::makeRef<Bitmap>(16, 8);
		auto tex = spd::makeRef<Texture>(bmp);

		SkinnedBlock block(1.0f, 1.0f, tex);
		checkNear(block.width, 1.0f, "SkinnedBlock size sets width");
		checkNear(block.height, 1.0f, "SkinnedBlock size sets height");

		block.size(32.0f, 16.0f);
		block.offsetTo(8.0f, 4.0f);
		block.scaleUV(2.0f, 1.0f);

		const utils::RectF uv = block.frame();
		checkNear(uv.left, 0.5f, "u0 = offsetX / texture width");
		checkNear(uv.top, 0.5f, "v0 = offsetY / texture height");
		checkNear(uv.right, 1.5f, "u1 = u0 + width/tw/scaleX");
		checkNear(uv.bottom, 2.5f, "v1 = v0 + height/th/scaleY");

		// autoAdjust wraps each offset into (-texture size, texture size].
		block.autoAdjust = true;
		block.offsetTo(-20.0f, 20.0f);
		checkNear(block.offsetX(), -4.0f, "autoAdjust wraps offsetX");
		checkNear(block.offsetY(), 4.0f, "autoAdjust wraps offsetY");

		block.offset(4.0f, -4.0f);
		checkNear(block.offsetX(), 0.0f, "offset adds to offsetX");
		checkNear(block.offsetY(), 0.0f, "offset adds to offsetY");

		// frame() resets the skin and restores the full texture window.
		block.frame(utils::RectF(0.25f, 0.25f, 0.5f, 0.5f));
		checkNear(block.offsetX(), 0.0f, "frame resets offsetX");
		checkNear(block.frame().right, 1.0f, "frame restores the full UV rect");
	}

	// ------------------------------------------- 4: CameraScrollTweener
	{
		Camera cam(0, 0, 480, 320, 1.0f);
		cam.scroll.x = 10.0f;
		cam.scroll.y = 20.0f;

		ProbeCameraTweener tweener(&cam, utils::PointF(30.0f, 60.0f), 1.0f);
		checkNear(tweener.start.x, 10.0f, "tweener start captures scroll.x");
		checkNear(tweener.start.y, 20.0f, "tweener start captures scroll.y");
		checkNear(tweener.end.x, 30.0f, "tweener end is the requested point");

		tweener.step(0.5f);
		checkNear(cam.scroll.x, 20.0f, "half-way scroll.x");
		checkNear(cam.scroll.y, 40.0f, "half-way scroll.y");

		tweener.step(1.0f);
		checkNear(cam.scroll.x, 30.0f, "finished scroll.x");
		checkNear(cam.scroll.y, 60.0f, "finished scroll.y");
	}

	// ------------------------------------------------------ 5: NoosaScript
	{
		const float saved = NoosaScript::brightnessMulti;
		NoosaScript::brightness(2.0f);

		Lighting l = NoosaScript::get().lighting(0.5f, 0.25f, 1.0f, 0.8f,
		                                        0.1f, 0.2f, 0.3f, 0.4f);
		checkNear(l.rm, 1.0f, "lighting multiplies rm by brightness");
		checkNear(l.gm, 0.5f, "lighting multiplies gm by brightness");
		checkNear(l.bm, 2.0f, "lighting multiplies bm by brightness");
		checkNear(l.am, 0.8f, "lighting keeps am");
		checkNear(l.ra, 0.1f, "lighting keeps ra");
		checkNear(l.ga, 0.2f, "lighting keeps ga");
		checkNear(l.ba, 0.3f, "lighting keeps ba");
		checkNear(l.aa, 0.4f, "lighting keeps aa");

		check(&NoosaScript::get() == &NoosaScript::get(),
		      "NoosaScript::get is a singleton");

		NoosaScript::get().resetCamera();
		NoosaScript::get().camera(nullptr);  // Camera.main may be null: no-op
		NoosaScript::brightness(saved);
	}

	// ----------------------------------------------------------- 6: Cursor
	{
		checkEq(ui::Cursor::cursorTextureSize(0), 2,
		        "pow2 rounding has a floor of 2");
		checkEq(ui::Cursor::cursorTextureSize(2), 2, "pow2 keeps exact powers");
		checkEq(ui::Cursor::cursorTextureSize(3), 4, "pow2 rounds up");
		checkEq(ui::Cursor::cursorTextureSize(100), 128, "pow2 rounds large");

		check(std::strcmp(ui::Cursor::file(ui::Cursor::Type::DEFAULT),
		                  "gdx/cursor_mouse.png") == 0,
		      "DEFAULT cursor file");
		check(std::strcmp(ui::Cursor::file(ui::Cursor::Type::CONTROLLER),
		                  "gdx/cursor_controller.png") == 0,
		      "CONTROLLER cursor file");

		ui::Cursor::captureCursor(true);
		check(ui::Cursor::isCursorCaptured(), "captureCursor(true) stores it");
		ui::Cursor::captureCursor(false);
		check(!ui::Cursor::isCursorCaptured(), "captureCursor(false) clears it");

		if (utils::DeviceCompat::isDesktop()) {
			ui::Cursor::setCustomCursor(ui::Cursor::Type::CONTROLLER, 3);
			check(ui::Cursor::hasLastCursor(), "desktop records the cursor");
			check(ui::Cursor::lastType() == ui::Cursor::Type::CONTROLLER,
			      "last cursor type");
			checkEq(ui::Cursor::lastZoom(), 3, "last cursor zoom");
		}
	}

	// -------------------------------------------------------- 7: TextInput
	{
		TextInput::clipboard().clear();

		ProbeTextInput input(false, 9);
		checkStr(input.getText(), "", "new input is empty");
		checkEq(input.cursorPosition(), 0, "new input cursor at 0");

		input.setMaxLength(5);
		input.insertText("abc");
		checkEq(input.cursorPosition(), 3, "insert moves the cursor");
		checkEq(input.changes, 1, "insert fires onChanged");

		input.insertText("def");
		checkStr(input.getText(), "abcde", "max length truncates insertion");
		checkEq(input.cursorPosition(), 5, "cursor stops at max length");

		input.insertText("x");
		checkStr(input.getText(), "abcde", "full buffer rejects more text");

		input.backspace();
		checkStr(input.getText(), "abcd", "backspace removes before cursor");
		checkEq(input.cursorPosition(), 4, "backspace moves cursor back");

		input.moveCursor(-2);
		input.insertText("Z");
		checkStr(input.getText(), "abZcd", "insert at a moved cursor");

		input.selectAll();
		check(input.hasSelection(), "selectAll selects");
		checkStr(input.selectedText(), "abZcd", "selectedText is the whole text");

		input.copyToClipboard();
		checkStr(TextInput::clipboard(), "abZcd", "copy fills the clipboard");
		checkEq(input.clipboardUpdates, 1, "copy fires onClipBoardUpdate");

		input.setText("xy");
		checkEq(input.cursorPosition(), 2, "setText puts the cursor at the end");

		input.pasteFromClipboard();
		checkStr(input.getText(), "xyabZcd", "paste inserts at the cursor");
		checkEq(input.cursorPosition(), 7, "paste moves the cursor past the text");

		// Single-line: Enter is intercepted, text is unchanged.
		ProbeTextInput single(false, 9);
		const int entersBefore = single.enters;
		single.insertText("\n");
		checkEq(single.enters, entersBefore + 1, "single line fires enterPressed");
		checkStr(single.getText(), "", "single line does not insert newline");

		// Multiline: newlines are ordinary characters.
		ProbeTextInput multi(true, 9);
		multi.insertText("a\nb");
		checkStr(multi.getText(), "a\nb", "multiline keeps newlines");
		checkEq(multi.enters, 0, "multiline does not fire enterPressed");

		// layout(): background margins are absent, camera zoom is 1.
		Camera::main = nullptr;
		Game::height = 320;
		input.setRect(10.0f, 20.0f, 100.0f, 40.0f);
		checkNear(input.containerX(), 10.0f, "container x");
		checkNear(input.containerY(), 300.0f, "container y is flipped");
		checkNear(input.containerWidth(), 100.0f, "container width");
		checkNear(input.containerHeight(), 40.0f, "container height");
	}

	// ------------------------------------------------ 8: UI class constants
	{
		// Java constants kept by the ported widgets. These are header-only
		// (constexpr/inline statics), so the test needs no widget instance.
		checkEq(MenuPane::WIDTH, 31, "MenuPane.WIDTH");
		checkEq(InventoryPane::WIDTH, 187, "InventoryPane.WIDTH");
		checkEq(InventoryPane::HEIGHT, 82, "InventoryPane.HEIGHT");
		checkNear(StatusPane::FLASH_RATE,
		          static_cast<float>(3.14159265358979323846 * 1.5f),
		          "StatusPane.FLASH_RATE");

		checkEq(QuickSlotButton::targetingSlot, -1,
		        "QuickSlotButton.targetingSlot starts unset");
		check(QuickSlotButton::lastTarget == nullptr,
		      "QuickSlotButton.lastTarget starts null");
		checkEq(QuickSlotButton::lastVisible, QuickSlot::SIZE,
		        "QuickSlotButton.lastVisible starts at QuickSlot.SIZE");
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "%d/%d checks failed\n", g_failures, g_checks);
		return 1;
	}
	std::printf("%d checks passed\n", g_checks);
	return 0;
}
