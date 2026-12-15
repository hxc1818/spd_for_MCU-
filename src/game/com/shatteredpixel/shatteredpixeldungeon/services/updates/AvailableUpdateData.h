// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.services.updates.AvailableUpdateData
// (SPN v4.0.3)
//
// Faithful port of
//   services/src/main/java/com/shatteredpixel/shatteredpixeldungeon/services/updates/AvailableUpdateData.java
//
// WHAT THIS IS: the value type an UpdateService hands back when a newer build
// exists. All four fields are plain public members, exactly as in Java.
#pragma once

#include <cstdint>
#include <string>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace services {
namespace updates {

struct AvailableUpdateData {
	std::string versionName;
	int32_t versionCode = 0;

	// Release notes shown in the update prompt.
	std::string desc;

	// Where to download the update.
	std::string URL;
};

}  // namespace updates
}  // namespace services
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
