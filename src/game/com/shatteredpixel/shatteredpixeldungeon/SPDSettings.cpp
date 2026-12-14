// SPD-MCU -- seam for com.shatteredpixel.shatteredpixeldungeon.SPDSettings
// (SPN v4.0.3), quickslotWaterskin only. See SPDSettings.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

// Java: getBoolean(KEY_SLOTWATERSKIN, true), where
// KEY_SLOTWATERSKIN = "quickslot_waterskin". The Preferences backend is
// unported, so that key has no storage to name here.
bool SPDSettings::quickslotWaterskin_ = true;

// Java (SPDSettings.java:185-187): put(KEY_SLOTWATERSKIN, value).
void SPDSettings::quickslotWaterskin(bool value) {
	quickslotWaterskin_ = value;
}

// Java (SPDSettings.java:189-191): getBoolean(KEY_SLOTWATERSKIN, true).
bool SPDSettings::quickslotWaterskin() {
	return quickslotWaterskin_;
}

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
