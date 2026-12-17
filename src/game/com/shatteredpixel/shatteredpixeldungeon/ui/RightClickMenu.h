// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.RightClickMenu (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   RightClickMenu.java
//
// WHAT THIS IS: the context menu shown by a right click. It draws a
// TOAST_TR_HEAVY patch, the item icon and title, a separator and one RedButton
// per available action; a hover outside the menu destroys it. When the item is
// in the hero's inventory an ItemJournalButton is pinned to the top right.
//
// PORT NOTES / SEAMS
//   * `options` is stored in the port-only field `options_`: a C++ nested
//     class cannot capture the constructor parameter the way Java's anonymous
//     classes do.
//   * `childOffset` is a Point plus `hasChildOffset`: Java uses null to mean
//     "not set", Point has no null state.
//   * Java's anonymous PointerArea overrides onSignal (not virtual in the
//     port). MenuBlocker instead overrides the virtual hover hooks:
//     onHoverEnd destroys the menu when the pointer leaves. A hover event that
//     arrives outside before any hover start is not seen -- a documented
//     deviation of the non-virtual onSignal.
//   * InventoryPane.useTargeting() is ported and called on the targeting
//     branch, and GameScene.centerNextWndOnInvPane()/nextWndOffset() are wired
//     (Wave 46).
//   * JournalButton runs ItemJournalButton::onClick() BEFORE destroying the
//     menu. Java destroys first, but in the port destroy() drops the only
//     owning reference to the button, so Java's order would call a method on a
//     freed object.
//
// NAME NOTE: no Java field collides with a method of the same class here, so
// every Java name is kept.
#pragma once

#include <string>
#include <vector>

#include "compat/compat.h"
#include "game/com/watabou/noosa/ColorBlock.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/NinePatch.h"
#include "game/com/watabou/noosa/PointerArea.h"
#include "game/com/watabou/noosa/ui/Component.h"
#include "game/com/watabou/utils/Point.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace items {
class Item;
}  // namespace items

namespace ui {

class Button;
class RedButton;
class RenderedTextBlock;

class RightClickMenu : public watabou::noosa::ui::Component {
public:
	// Java: public RightClickMenu( Item item )
	explicit RightClickMenu(spd::Ref<items::Item> item);
	// Java: public RightClickMenu( Image icon, String title, String... options )
	RightClickMenu(spd::Ref<watabou::noosa::Image> icon,
	               const std::string& title,
	               const std::vector<std::string>& options);

	// Java: public void setChildWindowOffset( Point offset )
	void setChildWindowOffset(const watabou::utils::Point& offset);

	// Java: public void onSelect( int index ) {}
	virtual void onSelect(int index);

	// Port-only test accessors: the title and option labels the menu was
	// built with (Java keeps both as locals of setup()).
	std::string title() const;
	const std::vector<std::string>& optionLabels() const;

protected:
	// Java: @Override protected void layout()
	void layout() override;

private:
	// Java's anonymous PointerArea in setup().
	class MenuBlocker;
	// Java's anonymous ItemJournalButton in setup().
	class JournalButton;
	// Java's anonymous RedButton in setup().
	class ActionButton;

	// Java: private void setup( Image icon, String title, String... options )
	void setup(spd::Ref<watabou::noosa::Image> iconArg, const std::string& title,
	           const std::vector<std::string>& options);

	// Java fields.
	spd::Ref<watabou::noosa::NinePatch> bg;
	spd::Ref<watabou::noosa::PointerArea> blocker;
	spd::Ref<watabou::noosa::Image> icon;
	spd::Ref<RenderedTextBlock> titleText;
	spd::Ref<watabou::noosa::ColorBlock> separator;
	spd::Ref<Button> topRightButton;
	std::vector<spd::Ref<RedButton>> buttons;
	spd::Ref<items::Item> item;
	watabou::utils::Point childOffset;
	bool hasChildOffset = false;

	// Port-only: the options the ActionButtons were created from (see the
	// header note).
	std::vector<std::string> options_;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
