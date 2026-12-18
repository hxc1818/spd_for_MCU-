// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndRanking (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndRanking.java
//
// WHAT THIS IS: the detail view of one rankings record -- tabs for stats,
// talents, items, badges and challenges, driven by the record's saved game
// data.
//
// PORT NOTES / SEAMS
//   * The constructor runs Java's try body: Badges::loadGlobal() then
//     Rankings::loadGameData( rec ) then createControls(). A record without
//     game data leaves Dungeon.hero null (Java's catch path), so the error
//     StatsTab is shown. Malformed game data aborts loudly instead of being
//     caught (the no-exceptions port's Bundle policy).
//   * StatsTab, TalentsTab (TalentsPane), BadgesTab (BadgesList/BadgesGrid) and
//     the item-slot info window (WndInfoItem) are wired. The ItemsTab quickslot
//     row and the EscapeCrystal vault button stay TODOs: Java's row uses its
//     OWN inner QuickSlotButton (an ItemSlot subclass) over quickslot contents
//     that arrive through Item.quickslotpos, a restore key the port ignores.
//   * StatsTab uses IconTitle; PixelScene::renderTextBlock returns BitmapText
//     in this tree.
//   * java.text.NumberFormat is replaced by an English-grouped integer helper.
#pragma once

#include <string>

#include "compat/compat.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Rankings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTabbed.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndRanking : public WndTabbed {
public:
	explicit WndRanking(const Rankings::Record& rec);

	void destroy() override;

private:
	class RankingTab;
	class StatsTab;
	class TalentsTab;
	class ItemsTab;
	class BadgesTab;
	class ChallengesTab;

	static constexpr int WIDTH = 115;
	static constexpr int HEIGHT = 144;

	void createControls();

	static WndRanking* INSTANCE;

	spd::String gameID;
	Rankings::Record record;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
