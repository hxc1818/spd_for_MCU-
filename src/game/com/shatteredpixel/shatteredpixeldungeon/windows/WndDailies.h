// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndDailies
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndDailies.java
//
// WHAT THIS IS: the daily-run history window -- a scrolling column with the
// calendar title, a "date / score" header, then one separator + date + score
// row per recorded daily run, newest first, plus info buttons for the latest
// run and its replay.
//
// PORT NOTES / SEAMS
//   * Java's SimpleDateFormat("yyyy-MM-dd", UTC) is formatUtcDate() over
//     std::time/std::strftime with gmtime (port-only public helper so the
//     headless test can pin it).
//   * Java's NumberFormat.getInstance(locale) is not ported; scores use
//     std::to_string (no thousands grouping) -- a documented text deviation.
//   * Both info buttons open the ported WndRanking through Game::scene()
//     (the replay and latest records, when present).
//   * ScrollPane needs init() after construction (see ScrollPane.h).
#pragma once

#include <cstdint>
#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndDailies : public ui::Window {
public:
	// Java: private static final int WIDTH = 115; HEIGHT = 144;
	static constexpr int WIDTH = 115;
	static constexpr int HEIGHT = 144;

	// Java binary name (SPD_REGISTER_WINDOW / makeRestorableWindow key).
	static constexpr const char* JAVA_NAME =
	    "com.shatteredpixel.shatteredpixeldungeon.windows.WndDailies";

	WndDailies();

	// Port-only: Java's
	//   SimpleDateFormat("yyyy-MM-dd", Locale.ROOT) with the UTC time zone.
	static std::string formatUtcDate(int64_t millis);
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
