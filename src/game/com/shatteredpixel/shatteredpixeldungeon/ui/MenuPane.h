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
//   * interfaces/menu_pane.png and menu_button.png resolve through UiAtlas
//     (Texture::get with a retry). Without the HAL asset loader, placeholder
//     Textures with the real sizes (32x32 and 64x16) keep every Java source
//     rect exact.
//   * Game.version (the display string) has no C++ counterpart; Dungeon.version
//     and SPDSettings.version are save-format integers, not the label. The
//     version text is just "v".
//   * windows.WndJournal, windows.WndGame, windows.WndChallenges and
//     windows.WndKeyBindings ARE ported now: the journal/depth/menu/challenge
//     buttons open them, and the hover texts look up WndKeyBindings' message
//     class. Toolbar.PickedUpItem is complete in Toolbar.h and wired here.
//   * REMAINING SEAMS, each marked in the .cpp:
//       - Sample ids now come from Assets.Sounds through Sample::play().
//   * The intro-ending hide() override calls GameScene::endIntro() (Wave 45).
#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Document.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Button.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Toolbar.h"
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

	// Port-only test accessors: Java's flashForPage writes JournalButton's
	// private flashingDoc/flashingPage (:221-224); the port keeps them private
	// on JournalButton and exposes the current values here so tests can pin
	// the GameScene::flashForDocument routing without clicking the button.
	std::optional<journal::Document::Type> flashingDocument() const;
	std::optional<std::string> flashingPage() const;

	// Port-only test accessors for the wiring updateKeys()/pickup() drive:
	// the journal button's key count and the picked-up indicator's visibility
	// (Java keeps both private inside JournalButton/PickedUpItem).
	int keyDisplayCount() const;
	bool pickedUpVisible() const;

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

	// Java: private Toolbar.PickedUpItem pickedUp; (:65)
	spd::Ref<Toolbar::PickedUpItem> pickedUp;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
