// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.utils.GLog
// (SPN v4.0.3). See GLog.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace utils {

// Java (:44): public static Signal<String> update = new Signal<>();
spd::game::com::watabou::utils::Signal<spd::String> GLog::update;

// Java (:46-48).
void GLog::newLine() {
	update.dispatch(spd::String(NEW_LINE));
}

}  // namespace utils
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
