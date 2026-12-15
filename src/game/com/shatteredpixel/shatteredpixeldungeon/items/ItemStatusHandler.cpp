// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.
// ItemStatusHandler (SPN v4.0.3), implementation. ItemStatusHandler.h owns
// the port's scope, the -fno-rtti key and the template bodies.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/ItemStatusHandler.h"

#include <cstddef>
#include <string>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

// Java: Class.getSimpleName(). Java strips everything up to the last '.' for
// a top-level class and up to the last '$' for a nested one; doing both finds
// the same segment for either shape.
spd::String itemStatusSimpleName(const spd::String& className) {
	const std::string& name = className.str();

	size_t cut = std::string::npos;
	const size_t dot = name.find_last_of('.');
	if (dot != std::string::npos) cut = dot;
	const size_t dollar = name.find_last_of('$');
	if (dollar != std::string::npos &&
	    (cut == std::string::npos || dollar > cut)) {
		cut = dollar;
	}

	if (cut == std::string::npos) return className;
	return spd::String(name.substr(cut + 1));
}

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
