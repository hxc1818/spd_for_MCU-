// Headless HAL parity test for the Wave 37 hal/pc/pico batch.
//
// WHAT THIS PINS
//  1. Compile-time HAL invariants: every semantic action fits the 32-bit held
//     mask (HAL_ACT_COUNT == 32), HAL_ACT_NONE is 0, the input state keeps the
//     documented layout, and the rp2350 parity table (pico_hal.h) covers the
//     pinned hal.h surface with the exact signature of every entry point.
//  2. The HAL contract through the headless stub: display band commits, input
//     latched edges and direction, file helpers, audio voices/pump, time.
//  3. Asset runtime I/O (hal/asset_io.h): manifest lookup, staged-file reads
//     with the manifest size check, the once-per-key loud fallback, and - when
//     miniz is part of the build - a real PNG written through the HAL filesystem,
//     decoded end to end, including a Sub-filtered scanline.
//  4. The audio-mixer helpers shared with the desktop backend
//     (hal/pc_sdl2/audio_mix.h): triangle range, phase step, saturation.
//  5. Noosa HAL glue: NoosaScript lighting, RenderedText measuring,
//     TextInput's buffer + HAL action mapping, Cursor's capture and delta.
//
// No window, no audio device and no SDL: this links spd_hal_stub only.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <system_error>
#include <type_traits>
#include <vector>

#include "compat/asset_manifest.h"
#include "hal/asset_io.h"
#include "hal/hal.h"
#include "hal/pc_sdl2/audio_mix.h"
#include "hal/rp2350/pico_hal.h"
#include "hal_stub.h"

#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Audio.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/NoosaScript.h"
#include "game/com/watabou/noosa/RenderedText.h"
#include "game/com/watabou/noosa/TextInput.h"
#include "game/com/watabou/noosa/ui/Cursor.h"
#include "game/com/watabou/utils/BitmapCache.h"
#include "game/com/watabou/utils/DeviceCompat.h"

#if defined(SPD_HAVE_MINIZ)
#include <miniz.h>
#endif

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

void checkNear(float got, float want, float tol, const char* what) {
	++g_checks;
	float diff = got - want;
	if (diff < 0.0f) diff = -diff;
	if (diff > tol) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             (double)got, (double)want);
		++g_failures;
	}
}

// ------------------------------------------------- 1: compile-time invariants
static_assert(HAL_ACT_COUNT == 32,
              "every HalAction must fit HalInputState.held (32 bits)");
static_assert(HAL_ACT_NONE == 0,
              "a zeroed HalInputState means nothing pressed");
static_assert(HAL_ACT_N == 1, "action enum order is frozen (hal.h)");
static_assert(HAL_ACT_TAG_RESUME == HAL_ACT_COUNT - 1,
              "the last action is the last bit");
static_assert(HAL_DISPLAY_W == 480 && HAL_DISPLAY_H == 320,
              "native panel geometry");
static_assert(HAL_AUDIO_MAX_VOICES == 8, "voice pool size");
static_assert(HAL_AUDIO_RATE == 22050, "mono pull rate");
static_assert(sizeof(HalInputState::pressed) == 8,
              "pressed[] holds 8 actions per frame");
static_assert(sizeof(HalPointer) == 8, "HalPointer stays compact");

// The rp2350 backend declares the whole hal.h surface in one table; the count
// is pinned so a new hal.h entry forces a deliberate update (pico_hal.h).
static_assert(spd::pico::kParityEntryCount == 53,
              "rp2350 parity table must cover all 53 hal.h entry points");

// Representative signatures, including the awkward ones (opaque handle,
// 64-bit seek, pointer return). std::is_same compares the exact function
// pointer type, so a changed parameter or return type fails here.
static_assert(
    std::is_same<decltype(spd::pico::kParityTable.hal_display_commit_band),
                 decltype(&hal_display_commit_band)>::value,
    "display band commit signature");
static_assert(
    std::is_same<decltype(spd::pico::kParityTable.hal_files_open),
                 decltype(&hal_files_open)>::value,
    "files open signature (opaque HalFile*)");
static_assert(
    std::is_same<decltype(spd::pico::kParityTable.hal_files_seek),
                 decltype(&hal_files_seek)>::value,
    "files seek signature (int64 offset)");
static_assert(
    std::is_same<decltype(spd::pico::kParityTable.hal_files_root),
                 decltype(&hal_files_root)>::value,
    "files root signature (const char*)");
static_assert(
    std::is_same<decltype(spd::pico::kParityTable.hal_audio_load_sample),
                 decltype(&hal_audio_load_sample)>::value,
    "audio sample bank signature");
static_assert(
    std::is_same<decltype(spd::pico::kParityTable.hal_audio_pump),
                 decltype(&hal_audio_pump)>::value,
    "audio pump signature");
static_assert(
    std::is_same<decltype(spd::pico::kParityTable.hal_audio_music_completed),
                 decltype(&hal_audio_music_completed)>::value,
    "audio music completion signature");
static_assert(
    std::is_same<decltype(spd::pico::kParityTable.hal_audio_music_set_volume),
                 decltype(&hal_audio_music_set_volume)>::value,
    "audio music gain signature");
static_assert(
    std::is_same<decltype(spd::pico::kParityTable.hal_audio_pause_samples),
                 decltype(&hal_audio_pause_samples)>::value,
    "audio sample pause signature");
static_assert(
    std::is_same<decltype(spd::pico::kParityTable.hal_audio_unload_sample),
                 decltype(&hal_audio_unload_sample)>::value,
    "audio sample unload signature");
static_assert(
    std::is_same<decltype(spd::pico::kParityTable.hal_time_ms),
                 decltype(&hal_time_ms)>::value,
    "time signature (uint64 ms)");
static_assert(
    std::is_same<decltype(spd::pico::kParityTable.hal_backend_name),
                 decltype(&hal_backend_name)>::value,
    "backend identity signature");

// -------------------------------------------------------- filesystem sandbox
std::string make_sandbox() {
	std::error_code ec;
	std::filesystem::path base = std::filesystem::temp_directory_path(ec);
	if (ec) {
		ec.clear();
		base = std::filesystem::current_path(ec);
	}
	base /= "spd_wave37_hal_pc_pico";
	std::filesystem::remove_all(base, ec);
	std::filesystem::create_directories(base, ec);
	/* No trailing slash: the stub concatenates "<root>/<relative>", and a
	 * doubled separator is needless risk on the host file API. */
	return base.generic_string();
}

// ---------------------------------------------------------- 2: HAL contract
void testHalContract() {
	checkEq(hal_display_init(HAL_DISPLAY_W, HAL_DISPLAY_H), HAL_OK,
	        "display init accepts the native geometry");
	HalDisplayCaps caps;
	std::memset(&caps, 0x7f, sizeof(caps));
	hal_display_caps(&caps);
	checkEq(caps.width, HAL_DISPLAY_W, "caps width");
	checkEq(caps.height, HAL_DISPLAY_H, "caps height");
	check(caps.band_height >= 1 && caps.band_height <= caps.height,
	      "caps band height is a real band");
	checkEq(caps.pixel_format, HAL_PF_RGB565, "caps pixel format");

	hal_stub_reset_display();
	std::vector<uint16_t> band(40u * (unsigned)HAL_DISPLAY_W, 0x1234u);
	checkEq(hal_display_commit_band(10, 50, band.data()), HAL_OK,
	        "a 40-row band commits");
	checkEq(hal_stub_commit_count(), 1, "one commit was counted");
	int y0 = -1;
	int y1 = -1;
	hal_stub_last_band(&y0, &y1);
	checkEq(y0, 10, "committed band start");
	checkEq(y1, 50, "committed band end");
	checkEq(hal_stub_fb()[10u * (unsigned)HAL_DISPLAY_W], 0x1234,
	        "the band landed in the framebuffer");
	checkEq(hal_display_commit_band(5, 5, band.data()), HAL_ERR_INVAL,
	        "an empty band is rejected");
	checkEq(hal_display_present(), HAL_OK, "present succeeds on the stub");

	// Input: presses are latched one frame, held is continuous, pointer
	// edges are one-shot, direction is derived from held movement bits.
	hal_stub_reset_input();
	checkEq(hal_input_push_action(HAL_ACT_CONFIRM), HAL_OK, "push action");
	HalInputState state;
	checkEq(hal_input_poll(&state), 1, "one pressed action");
	checkEq(state.pressed[0], HAL_ACT_CONFIRM, "the pushed action arrives");
	checkEq(hal_input_poll(&state), 0, "the press is not repeated");

	hal_stub_set_held(HAL_ACT_N, 1);
	hal_stub_set_held(HAL_ACT_E, 1);
	hal_input_poll(&state);
	checkEq(state.direction, HAL_ACT_NE, "north+east gives NE");
	hal_stub_set_held(HAL_ACT_N, 0);
	hal_stub_set_held(HAL_ACT_E, 0);

	hal_input_push_pointer(12, 34, 1, 1, 0);
	hal_input_poll(&state);
	checkEq(state.pointer.x, 12, "pointer x");
	checkEq(state.pointer.y, 34, "pointer y");
	checkEq(state.pointer.pressed, 1, "pointer press edge");
	hal_input_poll(&state);
	checkEq(state.pointer.pressed, 0, "pointer press edge is one-shot");

	hal_input_push_scroll(0.0f, 2.0f);
	hal_input_poll(&state);
	checkNear(state.scroll_y, 2.0f, 1e-5f, "wheel delta is latched");
	hal_input_poll(&state);
	checkNear(state.scroll_y, 0.0f, 1e-5f, "wheel delta is one-shot");

	check(std::strcmp(hal_action_name(HAL_ACT_NONE), "none") == 0,
	      "action name none");
	check(std::strcmp(hal_action_name(HAL_ACT_QUICKSLOT_1), "quickslot_1") == 0,
	      "action name quickslot_1");
	check(std::strcmp(hal_action_name(-1), "invalid") == 0,
	      "out-of-range action name is invalid, never null");
	check(std::strcmp(hal_backend_name(), "stub") == 0,
	      "this test links the headless stub");
}

// -------------------------------------------------------------- 3: files
void testFiles(const std::string& sandbox) {
	hal_stub_files_reset(sandbox.c_str());
	checkEq(hal_files_init(), HAL_OK, "files init");
	hal_files_mkdirs("hal/sub");
	check(hal_files_exists("hal/sub") == 1, "mkdirs made a nested dir");

	const char payload[] = "wave37";
	checkEq(hal_files_write("hal/sub/data.bin", payload, 6), 6,
	        "whole-file write");
	checkEq(hal_files_size("hal/sub/data.bin"), 6, "size agrees");
	char buffer[16] = {};
	checkEq(hal_files_read("hal/sub/data.bin", buffer, 16), 6, "whole read");
	check(std::memcmp(buffer, payload, 6) == 0, "bytes round-trip");

	HalFile* file = hal_files_open("hal/sub/data.bin", "r+b");
	check(file != nullptr, "chunked open");
	char first[3] = {};
	checkEq(hal_files_read_at(file, first, 3), 3, "chunked read");
	checkEq(hal_files_tell(file), 3, "tell after read");
	checkEq((int)hal_files_seek(file, -2, 1), 1, "relative seek");
	checkEq(hal_files_write_at(file, "XY", 2), 2, "chunked write");
	checkEq(hal_files_close(file), HAL_OK, "close");
	checkEq(hal_files_size("hal/sub/data.bin"), 6, "overwrite kept the size");

	checkEq(hal_files_rename("hal/sub/data.bin", "hal/sub/moved.bin"), HAL_OK,
	        "rename");
	check(hal_files_exists("hal/sub/moved.bin") == 1, "renamed file exists");
	checkEq(hal_files_remove("hal/sub/moved.bin"), HAL_OK, "remove");
	check(hal_files_exists("hal/sub/moved.bin") == 0, "removed file is gone");
	checkEq(hal_files_remove("hal/sub/moved.bin"), HAL_ERR_NOENT,
	        "removing twice reports NOENT");
}

// -------------------------------------------------------------- 4: audio
void testAudio() {
	hal_audio_set_enabled(1);
	hal_audio_set_volume(1.0f);
	checkEq(hal_audio_enabled(), 1, "audio enabled");
	check(hal_audio_play_sample(3, 1.0f, 1.0f) >= 0, "a voice starts");
	checkEq(hal_audio_play_sample(-1, 1.0f, 1.0f), HAL_ERR_INVAL,
	        "a negative sample id is rejected");
	checkEq(hal_audio_play_sample(1, 0.0f, 1.0f), HAL_ERR_INVAL,
	        "a zero volume is rejected");

	int16_t pcm[8];
	std::memset(pcm, 0x7f, sizeof(pcm));
	checkEq(hal_audio_pump(pcm, 8), 8, "pump reports the frames written");
	bool silent = true;
	for (int i = 0; i < 8; ++i) {
		if (pcm[i] != 0) silent = false;
	}
	check(silent, "the stub pump writes silence");
	checkEq(hal_audio_pump(nullptr, 4), HAL_ERR_INVAL,
	        "a null pump buffer is rejected");

	checkEq(hal_audio_music_stream_open("music/title.ogg"), HAL_OK,
	        "music stream opens through the stub");
	check(std::strcmp(hal_stub_music_path(), "music/title.ogg") == 0,
	      "the stub remembers the music path");
	checkEq(hal_audio_music_stop(), HAL_OK, "music stops");
	checkEq(hal_stub_music_path()[0], '\0', "the music path is cleared");

	hal_audio_set_volume(2.0f);
	checkNear(hal_audio_volume(), 1.0f, 1e-5f, "volume clamps high");
	hal_audio_set_volume(-1.0f);
	checkNear(hal_audio_volume(), 0.0f, 1e-5f, "volume clamps low");
	hal_audio_set_volume(1.0f);

	// The pure mixer helpers the rp2350 and pc_sdl2 backends both rely on.
	using spd::hal::pc_audio::clamp16;
	using spd::hal::pc_audio::phase_increment;
	using spd::hal::pc_audio::triangle_wave;
	checkEq(clamp16(40000), 32767, "clamp16 saturates high");
	checkEq(clamp16(-40000), -32768, "clamp16 saturates low");
	checkEq(clamp16(1234), 1234, "clamp16 passes in-range values");
	for (uint32_t phase = 0; phase < 0x10000; phase += 0x100) {
		const int32_t value = triangle_wave(phase << 16);
		check(value >= -16384 && value < 16384,
		      "the triangle wave stays in range");
	}
	const uint32_t base = phase_increment(440, 1.0f);
	check(phase_increment(880, 1.0f) > base, "higher pitch is a bigger step");
	check(phase_increment(440, 0.0f) == base,
	      "an invalid pitch falls back to 1.0");
}

// ---------------------------------------------------------------- 5: noosa
class ProbeTextInput : public spd::game::com::watabou::noosa::TextInput {
public:
	ProbeTextInput(bool multiline, int size)
	    : TextInput(spd::Ref<spd::game::com::watabou::noosa::NinePatch>(),
	                multiline, size) {}

	int enters = 0;
	int changes = 0;
	int clipboardUpdates = 0;

	void enterPressed() override { ++enters; }
	void onChanged() override { ++changes; }
	void onClipBoardUpdate() override { ++clipboardUpdates; }
};

void testNoosaGlue() {
	using namespace spd::game::com::watabou;

	// NoosaScript: only the colour-multiplier uniforms take brightness.
	{
		noosa::NoosaScript& script = noosa::NoosaScript::get();
		const float saved = noosa::NoosaScript::brightnessMulti;
		noosa::NoosaScript::brightness(2.0f);
		const noosa::Lighting light =
		    script.lighting(0.5f, 0.25f, 1.0f, 0.8f, 0.1f, 0.2f, 0.3f, 0.4f);
		checkNear(light.rm, 1.0f, 1e-5f, "brightness scales rm");
		checkNear(light.gm, 0.5f, 1e-5f, "brightness scales gm");
		checkNear(light.bm, 2.0f, 1e-5f, "brightness scales bm");
		checkNear(light.am, 0.8f, 1e-5f, "brightness leaves am");
		checkNear(light.aa, 0.4f, 1e-5f, "brightness leaves aa");
		noosa::NoosaScript::brightness(saved);
	}

	// RenderedText: empty text collapses and hides, a size sets the font
	// scale, and a real string measures visibly.
	{
		noosa::RenderedText text;
		text.text("");
		check(!text.visible, "empty RenderedText hides");
		checkEq((int)text.width, 0, "empty RenderedText width");
		checkEq((int)text.height, 0, "empty RenderedText height");

		text.size(14);
		checkEq(text.size(), 14, "size() round-trips");
		text.text("ABC");
		check(text.visible, "non-empty RenderedText is visible");
		check(text.width > 0 && text.height > 0, "non-empty text measures");

		noosa::RenderedText overlapping("XY", 7, true);
		check(overlapping.renderOverlapping(),
		      "renderOverlapping() is stored");
	}

	// TextInput: the buffer state machine plus the HAL action mapping.
	{
		noosa::TextInput::clipboard().clear();
		ProbeTextInput input(false, 9);
		input.setMaxLength(4);
		input.insertText("ab");
		checkEq(input.changes, 1, "insert fires onChanged");
		input.insertText("cde");
		check(input.getText() == "abcd", "max length truncates");
		input.moveCursor(-2);
		checkEq(input.cursorPosition(), 2, "cursor moved");
		input.backspace();
		check(input.getText() == "acd", "backspace removes before cursor");
		input.selectAll();
		check(input.hasSelection(), "selectAll selects");
		input.copyToClipboard();
		checkEq(input.clipboardUpdates, 1, "copy fires onClipBoardUpdate");
		check(noosa::TextInput::clipboard() == "acd", "clipboard holds text");

		check(input.handleAction(HAL_ACT_CYCLE), "CYCLE is consumed");
		check(input.hasSelection(), "CYCLE selects all");
		check(input.handleAction(HAL_ACT_BACK), "BACK is consumed");
		check(input.getText() == "", "BACK deleted the selection");
		check(!input.handleAction(HAL_ACT_N), "movement is not text input");

		ProbeTextInput single(false, 9);
		check(single.handleAction(HAL_ACT_CONFIRM), "CONFIRM is consumed");
		checkEq(single.enters, 1, "single-line CONFIRM fires enterPressed");
		check(single.getText().empty(), "single-line CONFIRM inserts nothing");

		ProbeTextInput multi(true, 9);
		multi.insertText("a");
		check(multi.handleAction(HAL_ACT_CONFIRM), "multiline CONFIRM");
		check(multi.getText() == "a\n", "multiline CONFIRM inserts a newline");
		checkEq(multi.enters, 0, "multiline CONFIRM never enters");
	}

	// Cursor: the pow2 math, capture state and the HAL-backed delta.
	{
		checkEq(noosa::ui::Cursor::cursorTextureSize(0), 2, "pow2 floor");
		checkEq(noosa::ui::Cursor::cursorTextureSize(3), 4, "pow2 rounds up");
		checkEq(noosa::ui::Cursor::cursorTextureSize(100), 128, "pow2 large");

		noosa::ui::Cursor::captureCursor(true);
		check(noosa::ui::Cursor::isCursorCaptured(), "capture(true)");
		noosa::ui::Cursor::captureCursor(false);
		check(!noosa::ui::Cursor::isCursorCaptured(), "capture(false)");

		input::PointerEvent::setHoverPos(utils::PointF(10.0f, 20.0f));
		const utils::PointF primed = noosa::ui::Cursor::getCursorDelta();
		checkNear(primed.x, 0.0f, 1e-5f, "first delta primes x");
		checkNear(primed.y, 0.0f, 1e-5f, "first delta primes y");
		input::PointerEvent::setHoverPos(utils::PointF(13.0f, 18.0f));
		const utils::PointF delta = noosa::ui::Cursor::getCursorDelta();
		checkNear(delta.x, 3.0f, 1e-5f, "delta x follows the HAL pointer");
		checkNear(delta.y, -2.0f, 1e-5f, "delta y follows the HAL pointer");

		if (utils::DeviceCompat::isDesktop()) {
			noosa::ui::Cursor::setCustomCursor(
			    noosa::ui::Cursor::Type::CONTROLLER, 3);
			check(noosa::ui::Cursor::hasLastCursor(),
			      "desktop records the cursor request");
			check(noosa::ui::Cursor::lastType() ==
			          noosa::ui::Cursor::Type::CONTROLLER,
			      "last cursor type");
			checkEq(noosa::ui::Cursor::lastZoom(), 3, "last cursor zoom");
		}
	}

	// BitmapCache: the HAL-backed loader is installable and a failed load is
	// never cached (Java's null-Pixmap outcome).
	{
		utils::BitmapCache::installHalAssetLoader();
		check(utils::BitmapCache::get("not/in/manifest.png") == nullptr,
		      "a missing asset loads as null");
		checkEq(utils::BitmapCache::loadedCount(), 0,
		        "a failed load is not cached");
		utils::BitmapCache::setLoader(nullptr);
		utils::BitmapCache::clear();
	}
}

// ------------------------------------------------------- 6: asset runtime

// Set/unset SPD_ASSET_STAGE_DIR portably (each test is its own process, and
// the previous value is restored before returning).
void setStageEnv(const char* value) {
#if defined(_WIN32)
	_putenv_s("SPD_ASSET_STAGE_DIR", value != nullptr ? value : "");
#else
	if (value != nullptr) {
		setenv("SPD_ASSET_STAGE_DIR", value, 1);
	} else {
		unsetenv("SPD_ASSET_STAGE_DIR");
	}
#endif
}

// The documented order of hal/asset_io.h: setStageRoot() override, then
// $SPD_ASSET_STAGE_DIR, then the relative "assets/generated" default. On PC a
// relative default is resolved by the backend (working directory first, then
// the writable root); that branch lives in pc_sdl2 and is not linked here.
void testStageRootOrder() {
	using spd::hal::asset::setStageRoot;
	using spd::hal::asset::stageRoot;

	const char* const old = std::getenv("SPD_ASSET_STAGE_DIR");
	const std::string saved = old != nullptr ? old : "";

	setStageRoot(nullptr);
	setStageEnv(nullptr);
	check(stageRoot() == "assets/generated",
	      "the default stage root is the repo-relative assets/generated");

	setStageEnv("env_stage");
	check(stageRoot() == "env_stage",
	      "SPD_ASSET_STAGE_DIR overrides the default");

	setStageRoot("explicit_stage");
	check(stageRoot() == "explicit_stage",
	      "the setStageRoot() override wins over the environment");

	setStageRoot(nullptr);
	setStageEnv(saved.empty() ? nullptr : saved.c_str());
}

#if defined(SPD_HAVE_MINIZ)

void putBe32(std::vector<uint8_t>& out, uint32_t value) {
	out.push_back((uint8_t)(value >> 24));
	out.push_back((uint8_t)(value >> 16));
	out.push_back((uint8_t)(value >> 8));
	out.push_back((uint8_t)value);
}

void putChunk(std::vector<uint8_t>& out, const char type[4],
              const std::vector<uint8_t>& body) {
	putBe32(out, (uint32_t)body.size());
	out.insert(out.end(), type, type + 4);
	out.insert(out.end(), body.begin(), body.end());
	// The decoder does not validate the CRC; zeros keep this helper short.
	putBe32(out, 0u);
}

// A 2x2 RGBA PNG: row 0 unfiltered, row 1 Sub-filtered, so the decoder's
// unfilter path is exercised too.
std::vector<uint8_t> makeTestPng() {
	const uint8_t row0[9] = { 0, 10, 20, 30, 40, 50, 60, 70, 80 };
	const uint8_t row1[9] = { 1, 100, 110, 120, 130, 40, 40, 40, 40 };
	std::vector<uint8_t> raw;
	raw.insert(raw.end(), row0, row0 + sizeof(row0));
	raw.insert(raw.end(), row1, row1 + sizeof(row1));

	mz_ulong packedLen = mz_compressBound((mz_ulong)raw.size());
	std::vector<uint8_t> packed(packedLen);
	const int rc = mz_compress(packed.data(), &packedLen, raw.data(),
	                          (mz_ulong)raw.size());
	if (rc != MZ_OK) return std::vector<uint8_t>();
	packed.resize(packedLen);

	std::vector<uint8_t> png = { 0x89, 0x50, 0x4E, 0x47,
		                        0x0D, 0x0A, 0x1A, 0x0A };
	std::vector<uint8_t> ihdr;
	putBe32(ihdr, 2);  // width
	putBe32(ihdr, 2);  // height
	ihdr.push_back(8);  // bit depth
	ihdr.push_back(6);  // RGBA
	ihdr.push_back(0);  // compression
	ihdr.push_back(0);  // filter
	ihdr.push_back(0);  // interlace
	putChunk(png, "IHDR", ihdr);
	putChunk(png, "IDAT", packed);
	putChunk(png, "IEND", std::vector<uint8_t>());
	return png;
}

void testAssetRuntime(const std::string& sandbox) {
	using namespace spd::hal::asset;

	hal_stub_files_reset(sandbox.c_str());
	hal_files_init();

	check(spd::compat::ASSET_MANIFEST_COUNT > 0, "the manifest is non-empty");
	const char* firstName = spd::compat::ASSET_MANIFEST[0].path;
	check(spd::compat::findAsset(firstName) != nullptr,
	      "the first manifest entry resolves");

	// The loud fallback: a missing staging tree warns once per key, not per
	// request, and reports MissingFile instead of crashing.
	resetWarnings();
	setStageRoot("w37_absent_stage");
	Blob blob;
	check(readAsset(firstName, blob) == Status::MissingFile,
	      "missing staged asset reports MissingFile");
	const int warnings = warningCount();
	check(warnings > 0, "the missing tree was reported loudly");
	check(readAsset(firstName, blob) == Status::MissingFile,
	      "the second miss has the same status");
	checkEq(warningCount(), warnings, "the warning is once per key");
	check(readAsset("not/in/the/manifest.png", blob) ==
	          Status::NotInManifest,
	      "an unknown name reports NotInManifest");

	// A PNG written through the HAL at a real manifest path, padded to the
	// manifest size (bytes after IEND are ignored by the decoder), so the
	// whole manifest -> HAL read -> decode loop runs for real.
	const std::vector<uint8_t> png = makeTestPng();
	check(!png.empty(), "the test PNG was built");
	int target = -1;
	for (int i = 0; i < spd::compat::ASSET_MANIFEST_COUNT; ++i) {
		const std::string path = spd::compat::ASSET_MANIFEST[i].path;
		const bool isPng = path.size() > 4 &&
		                   path.compare(path.size() - 4, 4, ".png") == 0;
		if (!isPng || spd::compat::ASSET_MANIFEST[i].size < (int)png.size()) {
			continue;
		}
		/* Smallest entry that fits: the padding stays short and the test
		 * does not allocate a multi-megabyte buffer. */
		if (target < 0 ||
		    spd::compat::ASSET_MANIFEST[i].size <
		        spd::compat::ASSET_MANIFEST[target].size) {
			target = i;
		}
	}
	if (target < 0) {
		std::printf("note: no manifest PNG large enough for the decode test; "
		            "skipped\n");
	} else {
		const char* name = spd::compat::ASSET_MANIFEST[target].path;
		const int wantSize = spd::compat::ASSET_MANIFEST[target].size;
		std::vector<uint8_t> padded = png;
		padded.resize((size_t)wantSize, 0);

		setStageRoot("assets/generated");
		std::string full = assetPath(name);
		const std::string::size_type slash = full.rfind('/');
		if (slash != std::string::npos) {
			hal_files_mkdirs(full.substr(0, slash).c_str());
		}
		checkEq(hal_files_write(full.c_str(), padded.data(),
		                        (int32_t)padded.size()),
		        wantSize, "the padded PNG was written through the HAL");

		Image image;
		check(loadPng(name, image) == Status::Ok, "the PNG decodes");
		checkEq(image.width, 2, "decoded width");
		checkEq(image.height, 2, "decoded height");
		if (image.pixels.size() == 4) {
			check(image.pixels[0] == 0x280A141Eu,
			      "unfiltered pixel is ARGB (a=40,r=10,g=20,b=30)");
			check(image.pixels[2] == 0x82646E78u,
			      "Sub-filtered pixel is ARGB (a=130,r=100,g=110,b=120)");
		} else {
			check(false, "decoded pixel count");
		}

		// Wrong bytes at a manifest path: the read succeeds, the decode is a
		// documented null result, and the cache is not poisoned.
		checkEq(hal_files_write(full.c_str(), padded.data(),
		                        (int32_t)padded.size()),
		        wantSize, "rewrite for the corrupt case");
		std::vector<uint8_t> garbage((size_t)wantSize, 0x5A);
		checkEq(hal_files_write(full.c_str(), garbage.data(),
		                        (int32_t)garbage.size()),
		        wantSize, "garbage written at the same size");
		check(loadPng(name, image) == Status::DecodeError,
		      "a corrupt PNG reports DecodeError");
		checkEq(image.width, 0, "the failed decode left no image");

		// 1-bit grayscale + tRNS: sample 1 is transparent, sample 0 is opaque
		// black (matches environment/wall_blocking.png).
		{
			const uint8_t rawGray[2] = { 0, 0x40 };  // row 0: [0, 1]
			mz_ulong gLen = mz_compressBound(sizeof(rawGray));
			std::vector<uint8_t> gPack(gLen);
			check(mz_compress(gPack.data(), &gLen, rawGray, sizeof(rawGray)) ==
			          MZ_OK,
			      "gray1 tRNS compress");
			gPack.resize(gLen);
			std::vector<uint8_t> gPng = { 0x89, 0x50, 0x4E, 0x47,
				                          0x0D, 0x0A, 0x1A, 0x0A };
			std::vector<uint8_t> ihdr;
			putBe32(ihdr, 2);
			putBe32(ihdr, 1);
			ihdr.push_back(1);  // bit depth 1
			ihdr.push_back(0);  // grayscale
			ihdr.push_back(0);
			ihdr.push_back(0);
			ihdr.push_back(0);
			putChunk(gPng, "IHDR", ihdr);
			putChunk(gPng, "tRNS", { 0x00, 0x01 });
			putChunk(gPng, "IDAT", gPack);
			putChunk(gPng, "IEND", {});
			Image gImg;
			check(pngDecode(gPng.data(), gPng.size(), gImg),
			      "1-bit gray + tRNS decodes");
			checkEq(gImg.width, 2, "gray1 width");
			checkEq(gImg.height, 1, "gray1 height");
			if (gImg.pixels.size() == 2) {
				check(gImg.pixels[0] == 0xFF000000u,
				      "gray1 sample 0 is opaque black");
				check(gImg.pixels[1] == 0x00000000u,
				      "gray1 sample 1 matches tRNS and is transparent");
			}
		}

		// 8-bit RGB + tRNS: (0,0,0) is transparent, (1,2,3) is opaque (matches
		// environment/custom_tiles/prison_quest.png).
		{
			const uint8_t rawRgb[7] = { 0, 0, 0, 0, 1, 2, 3 };
			mz_ulong rLen = mz_compressBound(sizeof(rawRgb));
			std::vector<uint8_t> rPack(rLen);
			check(mz_compress(rPack.data(), &rLen, rawRgb, sizeof(rawRgb)) ==
			          MZ_OK,
			      "rgb8 tRNS compress");
			rPack.resize(rLen);
			std::vector<uint8_t> rPng = { 0x89, 0x50, 0x4E, 0x47,
				                          0x0D, 0x0A, 0x1A, 0x0A };
			std::vector<uint8_t> ihdr;
			putBe32(ihdr, 2);
			putBe32(ihdr, 1);
			ihdr.push_back(8);  // bit depth 8
			ihdr.push_back(2);  // RGB
			ihdr.push_back(0);
			ihdr.push_back(0);
			ihdr.push_back(0);
			putChunk(rPng, "IHDR", ihdr);
			putChunk(rPng, "tRNS", { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 });
			putChunk(rPng, "IDAT", rPack);
			putChunk(rPng, "IEND", {});
			Image rImg;
			check(pngDecode(rPng.data(), rPng.size(), rImg),
			      "8-bit RGB + tRNS decodes");
			checkEq(rImg.width, 2, "rgb8 width");
			checkEq(rImg.height, 1, "rgb8 height");
			if (rImg.pixels.size() == 2) {
				check(rImg.pixels[0] == 0x00000000u,
				      "rgb8 color key is transparent");
				check(rImg.pixels[1] == 0xFF010203u,
				      "rgb8 non-key pixel is opaque");
			}
		}
	}
	hal_files_shutdown();
}

#endif  // SPD_HAVE_MINIZ

}  // namespace

int main() {
	const std::string sandbox = make_sandbox();

	testHalContract();
	testFiles(sandbox);
	testAudio();
	testNoosaGlue();
	testStageRootOrder();
#if defined(SPD_HAVE_MINIZ)
	testAssetRuntime(sandbox);
#else
	// Without miniz the manifest half still runs: lookup and the loud
	// fallback need no decoder.
	spd::hal::asset::setStageRoot("w37_absent_stage");
	spd::hal::asset::Blob blob;
	check(spd::hal::asset::readAsset("no/such/asset.png", blob) ==
	          spd::hal::asset::Status::NotInManifest,
	      "manifest lookup works without a decoder");
#endif

	std::error_code ec;
	std::filesystem::remove_all(std::filesystem::path(sandbox), ec);

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave37 hal pc/pico: all %d checks passed\n", g_checks);
	return 0;
}
