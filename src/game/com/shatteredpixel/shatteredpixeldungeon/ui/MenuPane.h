// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.MenuPane
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/MenuPane.java
//
// WHAT THIS IS: the top-right HUD menu strip -- the menu chrome background, the
// version label with its overflow patch, the depth icon/text/button, the
// challenge counter/button, the journal button (which blinks for an unread
// page) and the menu button.
//
// PORT NOTES
//   * Two-phase construction (Component.h): Java's constructor path runs
//     createChildren(); here the constructor is trivial and create() does
//     makeRef + init().
//   * ASSET SEAM: interfaces/menu_pane.png and menu_button.png have no PNG
//     decoder yet. Cached placeholder Textures with the real sizes
//     (32x32 and 64x16) keep every Java source rect exact.
//   * Game.version does not exist in the C++ shell (DeviceCompat.h documents
//     that), so the version text is just "v" for now.
//   * SEAMS, each marked TODO in the .cpp:
//       - windows.WndJournal is not ported: the journal button and the depth
//         button's NONE branch cannot open it, and the WndJournal tab/index
//         bookkeeping is skipped.
//       - windows.WndGame and windows.WndChallenges are not ported: the menu
//         button and the challenge button do nothing.
//       - windows.WndKeyBindings is not ported: hover texts that look up its
//         message class return an empty string.
//       - ui.Toolbar.PickedUpItem is incomplete in Toolbar.h: pickup() has no
//         animation target yet.
//       - scenes.GameScene::endIntro() is not ported: the intro-ending hide()
//         override only calls the base hide().
//       - Assets.Sounds.CLICK is played as placeholder sample id 0.
#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Document.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Button.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/NinePatch.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace items {
class Item;
}  // namespace items

namespace ui {

class DangerIndicator;

class MenuPane : public watabou::noosa::ui::Component {
public:
	// Java: public static final int WIDTH = 31; (:72)
	static constexpr int WIDTH = 31;

	MenuPane() = default;

	// makeRef + init().
	static spd::Ref<MenuPane> create();

	// Java: public void pickup(Item item, int cell) (:214-219)
	void pickup(spd::Ref<items::Item> item, int cell);

	// Java: public void flashForPage( Document doc, String page )
	// (:221-224)
	void flashForPage(journal::Document::Type doc, const std::string& page);

	// Java: public void updateKeys() (:226-228)
	void updateKeys();

protected:
	// Java: @Override protected void createChildren() (:74-154)
	void createChildren() override;
	// Java: @Override protected void layout() (:156-212)
	void layout() override;

private:
	// Java: private static class JournalButton extends Button (:230-366)
	class JournalButton;
	// Java: private static class MenuButton extends Button (:368-420)
	class MenuButton;

	// Java: private DangerIndicator danger; (:70)
	spd::Ref<DangerIndicator> danger;

	// Java: private Image bg; (:52)
	spd::Ref<watabou::noosa::Image> bg;

	// Java: private Image depthIcon; private BitmapText depthText;
	//         private Button depthButton; (:54-56)
	spd::Ref<watabou::noosa::Image> depthIcon;
	spd::Ref<watabou::noosa::BitmapText> depthText;
	spd::Ref<Button> depthButton;

	// Java: private Image challengeIcon; private BitmapText challengeText;
	//         private Button challengeButton; (:58-60)
	spd::Ref<watabou::noosa::Image> challengeIcon;
	spd::Ref<watabou::noosa::BitmapText> challengeText;
	spd::Ref<Button> challengeButton;

	// Java: private JournalButton btnJournal; private MenuButton btnMenu;
	// (:62-63)
	spd::Ref<JournalButton> btnJournal;
	spd::Ref<MenuButton> btnMenu;

	// Java: private BitmapText version; private NinePatch versionOverflowBG;
	// (:67-68)
	spd::Ref<watabou::noosa::BitmapText> version;
	spd::Ref<watabou::noosa::NinePatch> versionOverflowBG;

	// NOT PORTED here (no field): Toolbar.PickedUpItem pickedUp (:65) --
	// Toolbar is ported but its nested PickedUpItem is incomplete in the
	// header, so it cannot be constructed yet.
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
