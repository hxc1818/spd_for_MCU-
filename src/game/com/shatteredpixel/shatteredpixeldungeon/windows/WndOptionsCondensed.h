// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndOptionsCondensed
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndOptionsCondensed.java
//
// WHAT THIS IS: a WndOptions variant that packs several short buttons per row
// (at most 5), then grows the shortest buttons until the row is full.
//
// PORT NOTES
//   * Java's String... options is std::vector<std::string>.
//   * The two icon constructors keep Java's shape; the icon itself is dropped
//     by WndOptions (IconTitle unported) -- see WndOptions.h.
//   * hasInfo() is forced false: Java does the same ("no room").
#pragma once

#include <string>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndOptionsCondensed : public WndOptions {
public:
	WndOptionsCondensed(const std::string& title, const std::string& message,
	                    const std::vector<std::string>& options);

	WndOptionsCondensed(spd::Ref<watabou::noosa::Image> icon,
	                    const std::string& title,
	                    const std::string& message,
	                    const std::vector<std::string>& options);

protected:
	void layoutBody(float pos, const std::string& message,
	                const std::vector<std::string>& options) override;

	bool hasInfo(int index) override;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
