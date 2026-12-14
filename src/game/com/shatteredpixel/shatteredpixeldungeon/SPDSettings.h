// SPD-MCU -- seam for com.shatteredpixel.shatteredpixeldungeon.SPDSettings
// (SPN v4.0.3), quickslotWaterskin only.
//
// The real SPDSettings.java is the Preferences-backed settings singleton. Its
// storage backend (libGDX Preferences), its hundreds of other keys and its
// platform-specific defaults are not ported, so this is deliberately NOT a
// partial SPDSettings class pretending to be the whole thing: it is the one
// pair of accessors the quickslot code needs, with the same names, the same
// public API and Java's default.
//
// Java (SPDSettings.java:185-191):
//   public static void quickslotWaterskin(boolean value) {
//       put(KEY_SLOTWATERSKIN, value);
//   }
//   public static boolean quickslotWaterskin() {
//       return getBoolean(KEY_SLOTWATERSKIN, true);
//   }
// The value lives in a process-wide static, exactly like the Java preference,
// and defaults to true -- the `true` Java passes as the fallback.
//
// SEAM: when the real SPDSettings port lands it owns this key; this class then
// delegates instead of holding the static.
#pragma once

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

class SPDSettings {
public:
	// Java: public static void quickslotWaterskin(boolean value)
	static void quickslotWaterskin(bool value);
	// Java: public static boolean quickslotWaterskin()
	static bool quickslotWaterskin();

private:
	// Java: KEY_SLOTWATERSKIN = "quickslot_waterskin", backed by Preferences.
	static bool quickslotWaterskin_;
};

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
