// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.JournalScene (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/scenes/
//   JournalScene.java
//
// WHAT THIS IS: the journal screen. A title, a toast-chrome panel and four tab
// buttons (badges, catalog, guide, alchemy) switch between the journal pages;
// the selected index is remembered statically across visits.
//
// PORT NOTES / SEAMS
//   * WndJournal and its BadgesTab/CatalogTab/GuideTab/AlchemyTab are built in
//     WndJournal.cpp; JournalScene.cpp constructs the selected one through
//     WndJournal::createSceneTab.
//   * ui::ExitButton is the real port and is used directly: from any live
//     scene it switches no-fade to TitleScene (Java's non-TitleScene branch,
//     which is JournalScene), and it sizes itself 20x20 on desktop.
//   * windows.IconTitle is the real port now; the scene uses it directly.
//   * PixelScene.getCommonInsets() is not declared in the ported PixelScene.
//     commonInsets() returns an empty rect: the HAL has no system bars or
//     cutouts. Same rectangle, same layout arithmetic.
//   * Potion.clearColors(), Scroll.clearLabels() and Ring.clearGems() are
//     called, matching Java.
//   * Java's `new TerrainFeaturesTilemap(...)` texture re-initialisation is
//     omitted: the feature atlas is a cached Texture::get and the tilemap
//     instance is owned by GameScene, so there is no texture-loss path here.
//   * Badges.loadGlobal()/saveGlobal() and Journal.loadGlobal() are wired
//     through the ported FileUtils; a missing save file is an empty profile.
//   * Music.playTracks(THEME_1, THEME_2) with the loop flag off matches Java.
//   * StyledButton.hoverText() feeds Button's Tooltip hook (Tooltip is
//     ported), so the tooltips are shown.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace scenes {

class JournalScene : public PixelScene {
public:
	// Java: public static final int WIDTH_P = 126; WIDTH_L = 216;
	static constexpr int WIDTH_P = 126;
	static constexpr int WIDTH_L = 216;

	// Game::SceneFactory entry point (Java switches by class token).
	static spd::Ref<watabou::noosa::Scene> createScene();

	// Java: public void create() / public void destroy()
	void create() override;
	void destroy() override;

protected:
	// Java: protected void onBackPressed()
	void onBackPressed() override;

private:
	// Java: private static int lastIDX = 0;
	static int lastIDX;
};

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
