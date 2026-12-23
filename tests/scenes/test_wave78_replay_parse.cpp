// Tests for Wave 78 lane B: the replay script parser.
//
// WHAT THIS PINS
//  1. load() reads the script through the HAL filesystem and parses the frame
//     stamps and every command field (click, key, shot, give, god, ...).
//  2. Comments ('#', whole-line and trailing) and blank lines are ignored.
//  3. A malformed line is rejected with its 1-based line number, and nothing
//     from that script is kept.
//
// Parser only: no display, no capture function, no game loop.
//
// No gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "hal/hal.h"
#include "hal_stub.h"

#include "debug/Replay.h"

using spd::debug::Replay;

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

bool writeScript(const char* path, const char* text) {
	const int32_t len = static_cast<int32_t>(std::strlen(text));
	return hal_files_write(path, text, len) == len;
}

int finish() {
	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave78 replay parse: all %d checks passed\n", g_checks);
	return 0;
}

}  // namespace

int main() {
	hal_stub_files_reset("spd_wave78_replay");
	Replay::clear();

	const char* const script =
	    "# wave78 replay parser fixture\n"
	    "\n"
	    "120 click 240 160\n"
	    "130 key ENTER down\n"
	    "131 key ENTER up\n"
	    "140 shot title\n"
	    "150 give com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
	    "ScrollOfUpgrade\n"
	    "153 god on\n"
	    "154 god off\n"
	    "160 reveal\n"
	    "170 teleport 5 7\n"
	    "180 upgrade 3\n"
	    "181 heal\n"
	    "190 dump hello # trailing comment\n";

	check(writeScript("replay.txt", script), "script written to the stub FS");
	check(Replay::load("replay.txt", "shots"), "load() accepts the script");
	check(Replay::active(), "active() after a successful load");
	check(Replay::lastFrame() == 190, "lastFrame() is the highest stamp");
	check(Replay::commandCount() == 12, "every command parsed");
	check(Replay::lastErrorLine() == 0, "no error line on success");

	if (Replay::commandCount() == 12) {
		const Replay::Command& click = Replay::commandAt(0);
		check(click.frame == 120 && click.kind == Replay::CommandKind::Click &&
		          click.a == 240 && click.b == 160,
		      "120 click 240 160");

		const Replay::Command& keyDown = Replay::commandAt(1);
		check(keyDown.frame == 130 && keyDown.kind == Replay::CommandKind::Key &&
		          keyDown.a == HAL_ACT_CONFIRM && keyDown.pressed,
		      "130 key ENTER down -> confirm pressed");
		const Replay::Command& keyUp = Replay::commandAt(2);
		check(keyUp.frame == 131 && keyUp.kind == Replay::CommandKind::Key &&
		          keyUp.a == HAL_ACT_CONFIRM && !keyUp.pressed,
		      "131 key ENTER up -> confirm released");

		const Replay::Command& shot = Replay::commandAt(3);
		check(shot.frame == 140 && shot.kind == Replay::CommandKind::Shot &&
		          shot.text == "title",
		      "140 shot title");

		const Replay::Command& give = Replay::commandAt(4);
		check(give.frame == 150 && give.kind == Replay::CommandKind::Give &&
		          give.text ==
		              "com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
		              "ScrollOfUpgrade",
		      "150 give keeps the dotted class name");

		const Replay::Command& godOn = Replay::commandAt(5);
		check(godOn.frame == 153 && godOn.kind == Replay::CommandKind::God &&
		          godOn.on,
		      "153 god on");
		const Replay::Command& godOff = Replay::commandAt(6);
		check(godOff.frame == 154 && godOff.kind == Replay::CommandKind::God &&
		          !godOff.on,
		      "154 god off");

		const Replay::Command& reveal = Replay::commandAt(7);
		check(reveal.frame == 160 &&
		          reveal.kind == Replay::CommandKind::Reveal,
		      "160 reveal");

		const Replay::Command& teleport = Replay::commandAt(8);
		check(teleport.frame == 170 &&
		          teleport.kind == Replay::CommandKind::Teleport &&
		          teleport.a == 5 && teleport.b == 7,
		      "170 teleport 5 7");

		const Replay::Command& upgrade = Replay::commandAt(9);
		check(upgrade.frame == 180 &&
		          upgrade.kind == Replay::CommandKind::Upgrade && upgrade.a == 3,
		      "180 upgrade 3");

		const Replay::Command& heal = Replay::commandAt(10);
		check(heal.frame == 181 && heal.kind == Replay::CommandKind::Heal,
		      "181 heal");

		const Replay::Command& dump = Replay::commandAt(11);
		check(dump.frame == 190 && dump.kind == Replay::CommandKind::Dump &&
		          dump.text == "hello",
		      "190 dump takes the rest of the line");
	}

	// ------------------------------------------------ malformed line -> line 4
	const char* const bad =
	    "# a comment line\n"
	    "\n"
	    "10 click 1 2\n"
	    "20 bogus 3\n"
	    "30 heal\n";
	check(writeScript("replay_bad.txt", bad), "bad script written");
	check(!Replay::load("replay_bad.txt", "shots"),
	      "a malformed line makes load() fail");
	check(Replay::lastErrorLine() == 4, "the error names line 4");
	check(!Replay::active(), "a rejected script is not active");
	check(Replay::commandCount() == 0, "nothing from a rejected script is kept");

	// --------------------------------------- malformed arguments -> line 1
	check(writeScript("replay_bad_args.txt", "40 click 1\n"),
	      "bad-args script written");
	check(!Replay::load("replay_bad_args.txt", "shots"),
	      "missing click coordinates are rejected");
	check(Replay::lastErrorLine() == 1, "the error names line 1");

	// --------------------------------------------- comments-only script
	check(writeScript("replay_empty.txt", "# only a comment\n\n"),
	      "comments-only script written");
	check(Replay::load("replay_empty.txt", nullptr),
	      "a comments-only script loads");
	check(!Replay::active(), "a comments-only script has no commands");
	check(Replay::lastFrame() == -1, "no commands -> lastFrame() == -1");
	check(Replay::commandAt(0).kind == Replay::CommandKind::Dump,
	      "commandAt() out of range returns the shared empty command");

	check(hal_files_remove("replay.txt") == HAL_OK, "cleanup replay.txt");
	check(hal_files_remove("replay_bad.txt") == HAL_OK, "cleanup bad script");
	check(hal_files_remove("replay_bad_args.txt") == HAL_OK,
	      "cleanup bad-args script");
	check(hal_files_remove("replay_empty.txt") == HAL_OK,
	      "cleanup empty script");

	return finish();
}
