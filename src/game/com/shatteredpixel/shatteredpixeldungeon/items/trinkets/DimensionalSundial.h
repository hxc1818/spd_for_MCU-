// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// DimensionalSundial (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   trinkets/DimensionalSundial.java (99 lines) on Trinket.h.
//
// PORTED:
//   * the sprite-image initializer is an unported asset id (image_ stays at
//     Item's default);
//   * upgradeEnergyCost() (:37-41) = 6 + 2*level;
//   * statsDesc() (:43-55);
//   * enemySpawnMultiplierDaytime(int) (:80-86) and
//     enemySpawnMultiplierNighttime(int) (:92-98) with their no-arg forms
//     (:76-78, :88-90);
//   * spawnMultiplierAtCurrentTime() (:59-74) except for the clock source.
//
// CLOCK SEAM: java.util.Calendar/GregorianCalendar is not ported. The hour of
// day (0-23) comes from a function pointer; the default returns 12 (noon,
// the daytime branch) because no platform clock exists in the headless core.
// A HAL or a test installs a real clock with setHourOfDayFn(). The GLog.w
// warning is UI-only and is skipped, but sundialWarned is still latched so
// the warning fires once when GLog lands.
//
// -fno-rtti: the Messages chain is DimensionalSundial -> Trinket -> Item ->
// java.lang.Object.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/Trinket.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace trinkets {

class DimensionalSundial : public Trinket {
public:
	// Java's Calendar.HOUR_OF_DAY, reduced to the one number the class reads.
	using HourFn = int32_t (*)();

	DimensionalSundial();
	~DimensionalSundial() override = default;

	// Java (:57): public static boolean sundialWarned = false;
	static bool sundialWarned;

	// Java (:43-55).
	spd::String statsDesc() override;

	// Java (:59-74).
	static float spawnMultiplierAtCurrentTime();

	// Java (:76-78).
	static float enemySpawnMultiplierDaytime();
	// Java (:80-86).
	static float enemySpawnMultiplierDaytime(int32_t level);

	// Java (:88-90).
	static float enemySpawnMultiplierNighttime();
	// Java (:92-98).
	static float enemySpawnMultiplierNighttime(int32_t level);

	// Clock seam, see the header note. nullptr restores the default (noon).
	static void setHourOfDayFn(HourFn fn);
	static HourFn hourOfDayFn();

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:37-41).
	int32_t upgradeEnergyCost() override;

private:
	static HourFn hourOfDayFn_;
};

}  // namespace trinkets
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
