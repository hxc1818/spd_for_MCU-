// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.ChangesScene (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/scenes/
//   ChangesScene.java
//
// WHAT THIS IS: the changelog screen. The left pane lists ChangeInfo entries
// for one release family (selected by the row of buttons below it); on wide
// landscape screens a right pane shows the details of the selected entry.
//
// PORT NOTES / SEAMS
//   * ExitButton and IconTitle are not ported in this tree. The exit control is
//     a StyledButton with the same position/role, and ChangeTitle is a local
//     icon+label component that keeps IconTitle's API surface used here
//     (icon(Image), label(String), layout of an icon beside wrapped text).
//   * PixelScene::getCommonInsets() is not declared in the ported PixelScene.
//     commonInsets() below returns an empty rect (the HAL has no system bars or
//     cutouts), documented per scene.
//   * PixelScene.MIN_HEIGHT_FULL is not declared either; the Java constant is
//     200, kept here verbatim.
//   * Music playback is not wired (asset seam).
//   * Java's `scene instanceof ChangesScene` check becomes activeScene_, the
//     instance registered by create()/destroy() (the port has no RTTI).
//   * Messages.get(this, ...) uses a local MessageClass describing
//     ChangesScene and its PixelScene superclass.
#pragma once

#include <string>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ScrollPane.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/NinePatch.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace scenes {

class ChangesScene : public PixelScene {
public:
	// Java: public static int changesSelected = 0;
	inline static int changesSelected = 0;

	// Game::SceneFactory entry point (Java switches by class token).
	static spd::Ref<watabou::noosa::Scene> createScene();

	// Java: public void create() / protected void onBackPressed()
	void create() override;
	// Port-only: Java has no destroy() here; the scene unregisters itself.
	void destroy() override;

	// Java: public static void showChangeInfo( Image icon, String title,
	//                                          String... messages )
	static void showChangeInfo(spd::Ref<watabou::noosa::Image> icon,
	                           const std::string& title,
	                           const std::vector<std::string>& messages);

protected:
	void onBackPressed() override;

private:
	// Java: private void updateChangesText( Image icon, String title,
	//                                      String... messages )
	void updateChangesText(spd::Ref<watabou::noosa::Image> icon,
	                       const std::string& title,
	                       const std::vector<std::string>& messages);

	// Java: private float setupChangesSelectionButton( int idx, String text,
	//                                                 float left, float top,
	//                                                 float width )
	float setupChangesSelectionButton(int idx, const std::string& text,
	                                  float left, float top, float width);

	// Local stand-in for windows.IconTitle (not ported); defined in the .cpp.
	class ChangeTitle;

	// Java fields: rightPanel, rightScroll, changeTitle, changeBody.
	spd::Ref<watabou::noosa::NinePatch> rightPanel_;
	spd::Ref<ui::ScrollPane> rightScroll_;
	spd::Ref<ChangeTitle> changeTitle_;
	spd::Ref<ui::RenderedTextBlock> changeBody_;

	// Port-only: the live instance, replacing Java's `instanceof`.
	static ChangesScene* activeScene_;
};

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
