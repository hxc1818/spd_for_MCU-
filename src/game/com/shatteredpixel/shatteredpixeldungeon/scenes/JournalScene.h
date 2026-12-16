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
//   * WndJournal and its BadgesTab/CatalogTab/GuideTab/AlchemyTab are not
//     ported. JournalTabPlaceholder is a local stand-in that keeps the tab
//     structure: it shows the Java tab title (from the baked Messages bundle)
//     and a placeholder line. No badge/catalog/guide/alchemy content yet.
//   * ExitButton is not ported. ExitButton below is the local equivalent: an
//     IconButton with the EXIT icon, Java's desktop size (20x20) and the BACK
//     key action, switching no-fade to TitleScene.
//   * windows.IconTitle is the real port now; the scene uses it directly.
//   * ui.ExitButton is not swapped in: its port decides "quit vs return to
//     title" from !PixelScene::inGameScene, which is false in every menu scene,
//     so it would quit instead of returning to the title. The local EXIT
//     control keeps Java's JournalScene behaviour until ExitButton carries a
//     scene-kind check.
//   * PixelScene.getCommonInsets() is not declared in the ported PixelScene.
//     commonInsets() returns an empty rect: the HAL has no system bars or
//     cutouts. Same rectangle, same layout arithmetic.
//   * Potion.clearColors(), Scroll.clearLabels() and Ring.clearGems() are not
//     declared in the headless item bases (their ItemStatusHandler is the
//     identification seam), so those three calls are documented seams here.
//   * TerrainFeaturesTilemap is not ported, so the texture re-initialisation is
//     a seam; the scene does not need it to lay out.
//   * Badges.loadGlobal()/saveGlobal() and Journal.loadGlobal() reach the
//     unported file layer (loud stubs). The host restores/persists the profile;
//     the scene does not abort on a missing file backend.
//   * Music.playTracks(String[], float[], boolean) is not ported: only
//     Music.play(THEME_1) exists, so the second theme and the loop flag are
//     dropped.
//   * StyledButton.hoverText() has no counterpart in the ported Button; the
//     tooltips are therefore not shown.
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
