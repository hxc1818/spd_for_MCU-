// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.utils.GLog
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.java
//   (70 lines)
//
// WHAT THIS IS: the game's message log facade. Every call writes through
// DeviceCompat.log(TAG, text) and then dispatches the text on the static
// Signal<String> update, which the (unported) message-log UI listens to. Both
// halves are ported: DeviceCompat and Signal exist in this tree.
//
// The four prefixes (POSITIVE/NEGATIVE/WARNING/HIGHLIGHT) and NEW_LINE are
// Java's exact strings. i() formats only when arguments are supplied, exactly
// like Java's `if (args.length > 0)`, so an empty argument pack never touches
// Messages.format.
//
// The update signal is a process-wide static, as in Java. Tests can attach a
// listener and observe the dispatched lines.
#pragma once

#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/DeviceCompat.h"
#include "game/com/watabou/utils/Signal.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace utils {

class GLog {
public:
	// Java (:36).
	static constexpr const char* TAG = "GAME";

	// Java (:38-42).
	static constexpr const char* POSITIVE = "++ ";
	static constexpr const char* NEGATIVE = "-- ";
	static constexpr const char* WARNING = "** ";
	static constexpr const char* HIGHLIGHT = "@@ ";
	static constexpr const char* NEW_LINE = "\n";

	// Java (:44): public static Signal<String> update = new Signal<>();
	static spd::game::com::watabou::utils::Signal<spd::String> update;

	// Java (:46-48).
	static void newLine();

	// Java (:50-57): formats with Messages.format only when args are present,
	// then logs and dispatches.
	template <class... A>
	static void i(const spd::String& text, const A&... args) {
		spd::String message = text;
		if constexpr (sizeof...(A) > 0) {
			message = messages::Messages::format(text, args...);
		}
		spd::game::com::watabou::utils::DeviceCompat::log(TAG,
		                                                  message.c_str());
		update.dispatch(message);
	}

	// Java (:59-61).
	template <class... A>
	static void p(const spd::String& text, const A&... args) {
		i(spd::String(POSITIVE) + text, args...);
	}

	// Java (:63-65).
	template <class... A>
	static void n(const spd::String& text, const A&... args) {
		i(spd::String(NEGATIVE) + text, args...);
	}

	// Java (:67-69).
	template <class... A>
	static void w(const spd::String& text, const A&... args) {
		i(spd::String(WARNING) + text, args...);
	}

	// Java (:71-73).
	template <class... A>
	static void h(const spd::String& text, const A&... args) {
		i(spd::String(HIGHLIGHT) + text, args...);
	}
};

}  // namespace utils
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
