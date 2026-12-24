// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// DimensionalSundial (SPN v4.0.3), implementation. DimensionalSundial.h owns
// the port's scope and its clock seam.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/DimensionalSundial.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace trinkets {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
	"DimensionalSundial";

// Default clock: noon. No platform clock is ported; see the header seam.
int32_t defaultHourOfDay() {
	return 12;
}

}  // namespace

// Java (:57).
bool DimensionalSundial::sundialWarned = false;

DimensionalSundial::HourFn DimensionalSundial::hourOfDayFn_ =
	&defaultHourOfDay;

DimensionalSundial::DimensionalSundial() {
	image_ = sprites::ItemSpriteSheet::SUNDIAL;
	// Java's initializer only sets the sprite image, which is unported.
}

// Java (:37-41).
int32_t DimensionalSundial::upgradeEnergyCost() {
	return 6 + 2 * level();
}

// Java (:43-55).
spd::String DimensionalSundial::statsDesc() {
	if (isIdentified()) {
		return messages::Messages::get(
			messageClass(), "stats_desc",
			static_cast<int32_t>(
				100 * (1.0f - enemySpawnMultiplierDaytime(buffedLvl()))),
			static_cast<int32_t>(
				100 * (enemySpawnMultiplierNighttime(buffedLvl()) - 1.0f)));
	}
	return messages::Messages::get(
		messageClass(), "typical_stats_desc",
		static_cast<int32_t>(
			100 * (1.0f - enemySpawnMultiplierDaytime(0))),
		static_cast<int32_t>(
			100 * (enemySpawnMultiplierNighttime(0) - 1.0f)));
}

// Java (:59-74). The Calendar is the clock seam; GLog.w is UI-only.
float DimensionalSundial::spawnMultiplierAtCurrentTime() {
	if (trinketLevel(kName) != -1) {
		const int32_t hour = hourOfDayFn_();
		if (hour >= 20 || hour <= 7) {
			if (!sundialWarned) {
				// Java: GLog.w(Messages.get(DimensionalSundial.class,
				//                           "warning"));
				// GLog is unported; the latch is kept so the warning still
				// fires exactly once when it lands.
				sundialWarned = true;
			}
			return enemySpawnMultiplierNighttime();
		}
		return enemySpawnMultiplierDaytime();
	}
	return 1.0f;
}

// Java (:76-78).
float DimensionalSundial::enemySpawnMultiplierDaytime() {
	return enemySpawnMultiplierDaytime(trinketLevel(kName));
}

// Java (:80-86).
float DimensionalSundial::enemySpawnMultiplierDaytime(int32_t level) {
	if (level == -1) {
		return 1.0f;
	}
	return 0.95f - 0.05f * level;
}

// Java (:88-90).
float DimensionalSundial::enemySpawnMultiplierNighttime() {
	return enemySpawnMultiplierNighttime(trinketLevel(kName));
}

// Java (:92-98).
float DimensionalSundial::enemySpawnMultiplierNighttime(int32_t level) {
	if (level == -1) {
		return 1.0f;
	}
	return 1.25f + 0.25f * level;
}

// Clock seam.
void DimensionalSundial::setHourOfDayFn(HourFn fn) {
	hourOfDayFn_ = fn != nullptr ? fn : &defaultHourOfDay;
}

DimensionalSundial::HourFn DimensionalSundial::hourOfDayFn() {
	return hourOfDayFn_;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* DimensionalSundial::javaClassName() const {
	return kName;
}

const messages::MessageClass* DimensionalSundial::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Trinket::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* DimensionalSundial::messageClass() const {
	return staticMessageClass();
}

bool DimensionalSundial::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trinket::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
	"DimensionalSundial",
	DimensionalSundial);

}  // namespace

}  // namespace trinkets
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
