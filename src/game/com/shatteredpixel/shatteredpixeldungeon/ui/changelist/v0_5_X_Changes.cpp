// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.changelist.v0_5_X_Changes
// (SPN v4.0.3), implementation. v0_5_X_Changes.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/v0_5_X_Changes.h"

#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/ChangeButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/ChangeIcons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/ChangeInfo.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {
namespace changelist {

namespace {

// Java: Messages.get(ChangesScene.class, ...). Messages normalises the key to
// "<binary name minus package>.<key>", so only the binary name and the
// superclass chain matter here.
const messages::MessageClass CHANGES_SCENE = {
    "com.shatteredpixel.shatteredpixeldungeon.scenes.ChangesScene", nullptr};

}  // namespace

// Java: public static void addAllChanges( ArrayList<ChangeInfo> changeInfos )
void v0_5_X_Changes::addAllChanges(
	std::vector<spd::Ref<ChangeInfo>>& changeInfos) {
	add_v0_5_0_Changes(changeInfos);
}

// Java: public static void add_v0_5_0_Changes( ArrayList<ChangeInfo> changeInfos )
void v0_5_X_Changes::add_v0_5_0_Changes(
	std::vector<spd::Ref<ChangeInfo>>& changeInfos) {
	spd::Ref<ChangeInfo> changes = spd::makeRef<ChangeInfo>("v0.5.0", true, "");
	changes->hardlight(Window::TITLE_COLOR);
	changeInfos.push_back(changes);
	changes->addButton(spd::makeRef<ChangeButton>(
			ChangeIcons::V021_SHPX,
			"Developer Commentary",
			std::vector<std::string>{
				"_-_ Released February 8th, 2017\n"
				"_-_ 115 days after Shattered v0.4.3\n"
				"_-_ 233 days after Shattered v0.4.0\n"
				"\n"
				"v0.5.0 was the first major update that didn't focus on a category of items, instead it was all about the game's visuals! This visual overhaul was a very important update for Shattered, as it created an immediate visual difference between it and the original Pixel Dungeon. At this stage Shattered was starting to become less of an addition to Pixel Dungeon and more of its own game in the same spirit. Having an updated set of graphics really helped sell people on this idea.\n"
				"\n"
				"v0.5.0 was also Shattered's longest-developed update yet. While I don't think there was much I could do about this for v0.5.0 and v0.6.0, it started an unfortunate trend of major updates taking up to half a year! I eventually broke this trend in v0.9.0 by splitting these larger updates into smaller parts."
			}));
	changes->addButton(spd::makeRef<ChangeButton>(
			ChangeIcons::V050_STAIRS,
			"New Dungeon Visual Style!",
			std::vector<std::string>{
				"_-_ Walls and some terrain now have depth\n"
				"_-_ Characters & items are raised & cast shadows\n"
				"_-_ Added a visible tile grid in the settings menu"
			}));
	changes->addButton(spd::makeRef<ChangeButton>(
			ChangeIcons::V050_QUARTERSTAFF,
			"Equipment Balance Changes",
			std::vector<std::string>{
				"_-_ Quarterstaff armor bonus increased from 2 to 3\n"
				"\n"
				"_-_ Wand of Frost damage against chilled enemies reduced from -7.5% per turn of chill to -10%\n"
				"\n"
				"_-_ Wand of Transfusion self-damage reduced from 15% max hp to 10% max hp per zap\n"
				"\n"
				"_-_ Dried Rose charges 20% faster and the ghost hero is stronger, especially at low levels"
			}));
	changes->addButton(spd::makeRef<ChangeButton>(
			ChangeIcons::V040_STYLUS,
			"Glyph Balance Changes",
			std::vector<std::string>{
				"_-_ Glyph of Entanglement activates less often but grants significantly more herbal armor\n"
				"\n"
				"_-_ Glyph of Stone armor bonus reduced from 2+level to 0+level\n"
				"\n"
				"_-_ Glyph of Antimagic magical damage resist reduced from 50% of armor to 33% of armor\n"
				"\n"
				"_-_ Glyph of Viscosity damage rate increased from 10% of deferred damage to 15%"
			}));
	changes->addButton(spd::makeRef<ChangeButton>(
			ChangeIcons::V034_TRANSLATIONS,
			messages::Messages::get(&CHANGES_SCENE, "language").str(),
			std::vector<std::string>{
				"_-_ Added new Language: Esperanto\n"
				"_-_ Added new Language: Indonesian\n"
				""
			}));
}

}  // namespace changelist
}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
