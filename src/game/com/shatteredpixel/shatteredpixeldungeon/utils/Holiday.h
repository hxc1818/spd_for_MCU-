// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.utils.Holiday
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/utils/Holiday.java
//   (257 lines)
//
// WHAT THIS IS: the date logic that decides which seasonal event (if any) is
// active. All of it is ported: the cached current holiday, the calendar test
// for each event, the hard-coded Lunar New Year table for 2020-2100 and the
// anonymous Gregorian algorithm for Easter.
//
// REPRESENTATION DECISION -- enum with a Date struct instead of Calendar
//   Java's Holiday is an enum whose constants carry no data, and its only
//   external type is java.util.GregorianCalendar. The port keeps the constants
//   as `Holiday::Type` and replaces the calendar with the small `Holiday::Date`
//   struct below: month is 0-based and dayOfYear is 1-based exactly like
//   Calendar.MONTH / Calendar.DAY_OF_YEAR, so every Java comparison is
//   unchanged. today() fills it from the host clock (std::time/localtime),
//   which is the only platform-facing part and is standard C++.
//
// The cache is Java's: cleared on launch and whenever leaving a game scene.
#pragma once

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace utils {

class Holiday {
public:
	// Java's enum constants, in declaration order.
	enum class Type {
		NONE,
		LUNAR_NEW_YEAR,
		APRIL_FOOLS,
		EASTER,
		PRIDE,
		SHATTEREDPD_BIRTHDAY,
		HALLOWEEN,
		PD_BIRTHDAY,
		WINTER_HOLIDAYS,
		NEW_YEARS,
	};

	// The fields of GregorianCalendar this class reads. month is 0-based
	// (Calendar.MONTH), dayOfYear is 1-based (Calendar.DAY_OF_YEAR).
	struct Date {
		int year = 1970;
		int month = 0;
		int dayOfMonth = 1;
		int dayOfYear = 1;
		bool leapYear = false;
	};

	// Calendar's month constants, same values as Java's.
	static constexpr int JANUARY = 0;
	static constexpr int FEBRUARY = 1;
	static constexpr int MARCH = 2;
	static constexpr int APRIL = 3;
	static constexpr int JUNE = 5;
	static constexpr int AUGUST = 7;
	static constexpr int OCTOBER = 9;
	static constexpr int DECEMBER = 11;

	// Java: public static void clearCachedHoliday()
	static void clearCachedHoliday();

	// Java: public static Holiday getCurrentHoliday()
	static Type getCurrentHoliday();

	// Java: public static Holiday getHolidayForDate(GregorianCalendar cal)
	static Type getHolidayForDate(const Date& cal);

	// Java: public static boolean isLunarNewYear(int year, int dayOfYear)
	static bool isLunarNewYear(int year, int dayOfYear);

	// Java: public static boolean isEaster(int year, int dayOfYear,
	//                                      boolean isLeapYear)
	static bool isEaster(int year, int dayOfYear, bool isLeapYear);

	// The local date from the host clock (the GregorianCalendar.getInstance()
	// stand-in).
	static Date today();

private:
	// Java: private static Holiday cached;
	static bool cachedValid_;
	static Type cached_;
};

}  // namespace utils
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
