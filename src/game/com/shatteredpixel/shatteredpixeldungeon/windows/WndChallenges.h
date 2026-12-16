// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndChallenges
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndChallenges.java
//
// WHAT THIS IS: the challenge list -- a title, then one CheckBox per
// Challenges.NAME_IDS entry with a 16 px info button. When editable, closing
// the window writes the checked mask back through SPDSettings.challenges().
//
// PORT NOTES / SEAMS
//   * SEAM: ShatteredPixelDungeon.scene() is not ported. The info button adds
//     its WndMessage to the active GameScene when there is one (the only
//     window host in this tree); otherwise it is a documented no-op.
//   * CheckBox and IconButton are ported; the anonymous IconButton becomes the
//     file-local ChallengeInfoButton.
//   * selectedChallenges() is a port-only extraction of onBackPressed()'s
//     mask loop so the headless test can pin it.
#pragma once

#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/CheckBox.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndChallenges : public ui::Window {
public:
	// Java: private static final int WIDTH = 120; TTL_HEIGHT = 16;
	//         BTN_HEIGHT = 16; GAP = 1;
	static constexpr int WIDTH = 120;
	static constexpr int TTL_HEIGHT = 16;
	static constexpr int BTN_HEIGHT = 16;
	static constexpr int GAP = 1;

	// Java: public WndChallenges( int checked, boolean editable )
	WndChallenges(int checked, bool editable);

	// Java: @Override public void onBackPressed()
	void onBackPressed() override;

	// Port-only: the mask the checked boxes spell (Java inlines this in
	// onBackPressed()).
	int selectedChallenges() const;

	// Java fields (kept readable for tests, same names).
	bool editable = false;
	std::vector<spd::Ref<ui::CheckBox>> boxes;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
