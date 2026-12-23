// SPD-MCU -- scriptable replay driver (Wave 78 lane B).
//
// WHAT THIS IS
//   A tiny command interpreter that lets an agent play the game by clicks and
//   screenshots: a text script stamps input injections and debug cheats onto
//   frame numbers, and screenshot commands capture the framebuffer at the end
//   of a frame.
//
//   The frame loop in GameMain::runHeadlessFrames calls onFrameStart() before
//   rendering a frame and onFrameEnd() after it. main_pc.cpp parses the CLI
//   flags (--replay / --shots / --shot-every), installs the platform capture
//   function and loads the script.
//
// SCRIPT GRAMMAR
//   One command per line:   <frame> <command> [args...]
//   '#' starts a comment (rest of the line), blank lines are ignored.
//
//     120 click 240 160      pointer DOWN then UP at screen coordinates
//     130 key ENTER down     HAL semantic key press (ENTER = confirm, ...)
//     131 key ENTER up
//     140 shot title         capture <shotsDir>/title.png at frame end
//     150 give <java class>  instantiate via the class registry and collect
//     151 upgrade 3          upgrade the equipped weapon and armor by 3
//     152 heal               hero HP = HT
//     153 god on             clamp the hero to full HP every frame (god off)
//     160 reveal             map the whole level and repaint
//     170 teleport 5 7       hero to cell y*width+x, sprite placed, observe
//     180 dump hello         log a marker line
//
//   A malformed line is reported with its 1-based line number and load()
//   returns false; nothing from that script is kept.
//
// PORT NOTES
//   * The frame number is the 0-based index of the rendered frame: frame 120
//     runs on the 121st Game::render() call. A replay run ends after
//     lastFrame() plus a small margin (an explicit --frames can extend it, a
//     quit ends it earlier); see GameMain::runHeadlessFrames.
//   * Input is injected at the START of the frame, so the game's own update
//     (which dispatches the queued pointer/key events) processes it in that
//     same frame. Shots run at the END of the frame, after it was drawn.
//   * Key names: friendly aliases (ENTER, ESC, TAB, SPACE, UP/DOWN/LEFT/RIGHT,
//     I, R, M, ...) plus every canonical hal_action_name(), in any case.
//   * Cheats never crash without a hero: each one logs one line and returns.
//   * Everything here is portable game code. The screenshot encoder
//     (src/compat/png_write.h) and the SDL2 capture hook
//     (src/hal/pc_sdl2/hal_pc_internal.h) come from the parallel capture lane;
//     see Replay.cpp for how they are referenced.
#pragma once

#include <cstdint>
#include <string>

namespace spd {
namespace debug {

class Replay {
public:
	// Platform framebuffer read-back: fills width*height ARGB pixels and
	// returns HAL_OK / HAL_ERR_IO. On the PC build this is
	// hal_pc_capture_argb() (hal_pc_internal.h); tests may install their own.
	using CaptureFn = int (*)(std::uint32_t* out, int width, int height);

	// One parsed script command. Only the fields of its kind are meaningful:
	//   Click    a=x b=y
	//   Key      a=HalAction pressed
	//   Shot     text=name
	//   Give     text=dotted Java class name
	//   Upgrade  a=levels
	//   God      on
	//   Teleport a=x b=y
	//   Dump     text=marker
	//   Heal / Reveal: no arguments.
	enum class CommandKind {
		Click,
		Key,
		Shot,
		Give,
		Upgrade,
		Heal,
		God,
		Reveal,
		Teleport,
		Dump,
	};

	struct Command {
		int frame = 0;
		CommandKind kind = CommandKind::Dump;
		int a = 0;
		int b = 0;
		bool pressed = false;
		bool on = false;
		std::string text;
	};

	// ---- the driver API --------------------------------------------------
	static void setCapture(CaptureFn fn);

	// Parses scriptPath (read through the HAL filesystem) into the frame
	// timeline. shotsDir is where `shot` and --shot-every write their PNGs
	// ("" = the current HAL directory). Returns false on a read error or a
	// malformed line, after printing "<path>:<line>: <reason>".
	static bool load(const char* scriptPath, const char* shotsDir);

	static bool active();
	static int lastFrame();          // highest frame stamp, -1 when none
	static void onFrameStart(int frame);
	static void onFrameEnd(int frame);
	static void clear();

	// --shot-every N CLI seam: also capture frame_<n>.png every N frames at
	// frame end. 0 disables it (the default).
	static void setShotEvery(int frames);

	// ---- parser test seams (tests/scenes/test_wave78_replay_parse.cpp) ----
	static int commandCount();
	// Out-of-range indices return a shared empty command.
	static const Command& commandAt(int index);
	// 1-based line number of the last load() error, 0 when it succeeded.
	static int lastErrorLine();
};

}  // namespace debug
}  // namespace spd
