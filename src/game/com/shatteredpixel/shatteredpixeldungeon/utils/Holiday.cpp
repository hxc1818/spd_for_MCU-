// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.utils.Holiday
// (SPN v4.0.3). See Holiday.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/Holiday.h"

#include <ctime>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace utils {

// Java (:64-65): private static Holiday cached;
bool Holiday::cachedValid_ = false;
Holiday::Type Holiday::cached_ = Holiday::Type::NONE;

// Java (:65-67).
void Holiday::clearCachedHoliday() {
	cachedValid_ = false;
	cached_ = Type::NONE;
}

// Java (:69-74).
Holiday::Type Holiday::getCurrentHoliday() {
	if (!cachedValid_) {
		cached_ = getHolidayForDate(today());
		cachedValid_ = true;
	}
	return cached_;
}

// Java (:77-137).
Holiday::Type Holiday::getHolidayForDate(const Date& cal) {
	// Lunar New Year
	if (isLunarNewYear(cal.year, cal.dayOfYear)) {
		return Type::LUNAR_NEW_YEAR;
	}

	// April Fools
	if (cal.month == APRIL && cal.dayOfMonth == 1) {
		return Type::APRIL_FOOLS;
	}

	// Easter
	if (isEaster(cal.year, cal.dayOfYear, cal.leapYear)) {
		return Type::EASTER;
	}

	// Pride
	if (cal.month == JUNE && cal.dayOfMonth >= 24) {
		return Type::PRIDE;
	}

	// Shattered's Birthday
	if (cal.month == AUGUST && cal.dayOfMonth <= 7) {
		return Type::SHATTEREDPD_BIRTHDAY;
	}

	// Halloween
	if (cal.month == OCTOBER && cal.dayOfMonth >= 24) {
		return Type::HALLOWEEN;
	}

	// Pixel Dungeon's Birthday
	if (cal.month == DECEMBER && cal.dayOfMonth <= 7) {
		return Type::PD_BIRTHDAY;
	}

	// Winter Holidays
	if (cal.month == DECEMBER && cal.dayOfMonth >= 15 && cal.dayOfMonth <= 26) {
		return Type::WINTER_HOLIDAYS;
	}

	// New Years
	if ((cal.month == DECEMBER && cal.dayOfMonth >= 27) ||
	    (cal.month == JANUARY && cal.dayOfMonth <= 2)) {
		return Type::NEW_YEARS;
	}

	return Type::NONE;
}

// Java (:140-250): hard-coded per year.
bool Holiday::isLunarNewYear(int year, int dayOfYear) {
	int lunarNewYearDayOfYear;
	switch (year) {
		default: lunarNewYearDayOfYear = 31 + 5; break;  // February 5th
		case 2020: lunarNewYearDayOfYear = 25; break;     // January 25th
		case 2021: lunarNewYearDayOfYear = 31 + 12; break;
		case 2022: lunarNewYearDayOfYear = 31 + 1; break;
		case 2023: lunarNewYearDayOfYear = 22; break;
		case 2024: lunarNewYearDayOfYear = 31 + 10; break;
		case 2025: lunarNewYearDayOfYear = 29; break;
		case 2026: lunarNewYearDayOfYear = 31 + 17; break;
		case 2027: lunarNewYearDayOfYear = 31 + 6; break;
		case 2028: lunarNewYearDayOfYear = 26; break;
		case 2029: lunarNewYearDayOfYear = 31 + 13; break;
		case 2030: lunarNewYearDayOfYear = 31 + 3; break;
		case 2031: lunarNewYearDayOfYear = 23; break;
		case 2032: lunarNewYearDayOfYear = 31 + 11; break;
		case 2033: lunarNewYearDayOfYear = 31; break;
		case 2034: lunarNewYearDayOfYear = 31 + 19; break;
		case 2035: lunarNewYearDayOfYear = 31 + 8; break;
		case 2036: lunarNewYearDayOfYear = 28; break;
		case 2037: lunarNewYearDayOfYear = 31 + 15; break;
		case 2038: lunarNewYearDayOfYear = 31 + 4; break;
		case 2039: lunarNewYearDayOfYear = 24; break;
		case 2040: lunarNewYearDayOfYear = 31 + 12; break;
		case 2041: lunarNewYearDayOfYear = 31 + 1; break;
		case 2042: lunarNewYearDayOfYear = 22; break;
		case 2043: lunarNewYearDayOfYear = 31 + 10; break;
		case 2044: lunarNewYearDayOfYear = 30; break;
		case 2045: lunarNewYearDayOfYear = 31 + 17; break;
		case 2046: lunarNewYearDayOfYear = 31 + 6; break;
		case 2047: lunarNewYearDayOfYear = 26; break;
		case 2048: lunarNewYearDayOfYear = 31 + 14; break;
		case 2049: lunarNewYearDayOfYear = 31 + 2; break;
		case 2050: lunarNewYearDayOfYear = 23; break;
		case 2051: lunarNewYearDayOfYear = 31 + 11; break;
		case 2052: lunarNewYearDayOfYear = 31 + 1; break;
		case 2053: lunarNewYearDayOfYear = 31 + 19; break;
		case 2054: lunarNewYearDayOfYear = 31 + 8; break;
		case 2055: lunarNewYearDayOfYear = 28; break;
		case 2056: lunarNewYearDayOfYear = 31 + 15; break;
		case 2057: lunarNewYearDayOfYear = 31 + 4; break;
		case 2058: lunarNewYearDayOfYear = 24; break;
		case 2059: lunarNewYearDayOfYear = 31 + 12; break;
		case 2060: lunarNewYearDayOfYear = 31 + 2; break;
		case 2061: lunarNewYearDayOfYear = 21; break;
		case 2062: lunarNewYearDayOfYear = 31 + 9; break;
		case 2063: lunarNewYearDayOfYear = 29; break;
		case 2064: lunarNewYearDayOfYear = 31 + 17; break;
		case 2065: lunarNewYearDayOfYear = 31 + 5; break;
		case 2066: lunarNewYearDayOfYear = 26; break;
		case 2067: lunarNewYearDayOfYear = 31 + 14; break;
		case 2068: lunarNewYearDayOfYear = 31 + 3; break;
		case 2069: lunarNewYearDayOfYear = 23; break;
		case 2070: lunarNewYearDayOfYear = 31 + 11; break;
		case 2071: lunarNewYearDayOfYear = 31; break;
		case 2072: lunarNewYearDayOfYear = 31 + 19; break;
		case 2073: lunarNewYearDayOfYear = 31 + 7; break;
		case 2074: lunarNewYearDayOfYear = 27; break;
		case 2075: lunarNewYearDayOfYear = 31 + 15; break;
		case 2076: lunarNewYearDayOfYear = 31 + 5; break;
		case 2077: lunarNewYearDayOfYear = 24; break;
		case 2078: lunarNewYearDayOfYear = 31 + 12; break;
		case 2079: lunarNewYearDayOfYear = 31 + 2; break;
		case 2080: lunarNewYearDayOfYear = 22; break;
		case 2081: lunarNewYearDayOfYear = 31 + 9; break;
		case 2082: lunarNewYearDayOfYear = 29; break;
		case 2083: lunarNewYearDayOfYear = 31 + 17; break;
		case 2084: lunarNewYearDayOfYear = 31 + 6; break;
		case 2085: lunarNewYearDayOfYear = 26; break;
		case 2086: lunarNewYearDayOfYear = 31 + 14; break;
		case 2087: lunarNewYearDayOfYear = 31 + 3; break;
		case 2088: lunarNewYearDayOfYear = 24; break;
		case 2089: lunarNewYearDayOfYear = 31 + 10; break;
		case 2090: lunarNewYearDayOfYear = 30; break;
		case 2091: lunarNewYearDayOfYear = 31 + 18; break;
		case 2092: lunarNewYearDayOfYear = 31 + 7; break;
		case 2093: lunarNewYearDayOfYear = 27; break;
		case 2094: lunarNewYearDayOfYear = 31 + 15; break;
		case 2095: lunarNewYearDayOfYear = 31 + 5; break;
		case 2096: lunarNewYearDayOfYear = 25; break;
		case 2097: lunarNewYearDayOfYear = 31 + 12; break;
		case 2098: lunarNewYearDayOfYear = 31 + 1; break;
		case 2099: lunarNewYearDayOfYear = 21; break;
		case 2100: lunarNewYearDayOfYear = 31 + 9; break;
	}

	// Celebrate for 7 days total, with Lunar New Year on the 5th day.
	return dayOfYear >= lunarNewYearDayOfYear - 4 &&
	       dayOfYear <= lunarNewYearDayOfYear + 2;
}

// Java (:253-256).
bool Holiday::isEaster(int year, int dayOfYear, bool isLeapYear) {
	// If we're not in March or April, skip all these calculations.
	if (dayOfYear < 59 || dayOfYear > 121) {
		return false;
	}

	// Anonymous Gregorian Algorithm.
	const int a = year % 19;
	const int b = year / 100;
	const int c = year % 100;
	const int d = b / 4;
	const int e = b % 4;
	const int f = (b + 8) / 25;
	const int g = (b - f + 1) / 3;
	const int h = (a * 19 + b - d - g + 15) % 30;
	const int i = c / 4;
	const int k = c % 4;
	const int l = (32 + 2 * e + 2 * i - h - k) % 7;
	const int m = (a + h * 11 + l * 22) / 451;
	const int n = (h + l - m * 7 + 114) / 31;
	const int o = (h + l - m * 7 + 114) % 31;

	int easterDayOfYear = 0;

	if (n == 3) {
		easterDayOfYear += 59;  // March
	} else {
		easterDayOfYear += 90;  // April
	}

	if (isLeapYear) {
		easterDayOfYear += 1;  // February 29th
	}

	easterDayOfYear += (o + 1);  // day of month

	// Celebrate for 7 days total, with Easter Sunday on the 5th day.
	return dayOfYear >= easterDayOfYear - 4 &&
	       dayOfYear <= easterDayOfYear + 2;
}

// The GregorianCalendar.getInstance() stand-in: the host clock's local date.
Holiday::Date Holiday::today() {
	Date date;
	const std::time_t now = std::time(nullptr);
	// std::localtime is the standard C++ entry point (single-threaded port).
	const std::tm* local = std::localtime(&now);
	if (local == nullptr) return date;
	date.year = local->tm_year + 1900;
	date.month = local->tm_mon;             // 0-based, like Calendar.MONTH
	date.dayOfMonth = local->tm_mday;
	date.dayOfYear = local->tm_yday + 1;    // Calendar is 1-based
	date.leapYear = (date.year % 4 == 0 && date.year % 100 != 0) ||
	                date.year % 400 == 0;
	return date;
}

}  // namespace utils
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
