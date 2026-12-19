// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndTabbed (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndTabbed.java
//
// WHAT THIS IS: the tabbed-window base. It installs a TAB_SET chrome, keeps a
// list of Tab children along the bottom edge, tracks the selected one and
// cycles tabs on the CYCLE key. Tab itself is a Button that paints a
// TAB_SELECTED/TAB_UNSELECTED background; LabeledTab adds a centred label and
// IconTab a centred icon.
//
// PORT NOTES / SEAMS
//   * Java's inner classes capture the outer WndTabbed implicitly; the port
//     passes it explicitly (`owner_`, a non-owning back pointer).
//   * Component construction is two-phase in C++ (see Component.h): Java's
//     constructor already sees createChildren(). Tab subclasses therefore
//     build their children in createChildren() and WndTabbed::add() calls
//     init() once before the tab is used.
//   * Tab::select(), Tab::onClick() and Tab::selected are protected (or
//     package-private) in Java. C++ has no package access and the enclosing
//     WndTabbed/subclasses must drive a tab, so they are public here.
//   * Button::hoverText() is a Tooltip seam that the port's Button does not
//     declare yet; Tab keeps a local virtual hoverText() so subclasses can
//     still provide the text once Tooltip lands.
//   * The click sound uses placeholder sample id 0 (the Assets sound table is
//     not ported -- the same seam StyledButton uses).
//   * WndTabbed::resize SHADOWS Window::resize (not virtual in the port, as in
//     Java's override sense it is); calls through a WndTabbed* behave like
//     Java, calls through a Window* bind the base.
#pragma once

#include <string>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Button.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/watabou/input/KeyEvent.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/NinePatch.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndTabbed : public ui::Window {
public:
	// Java binary name (SPD_REGISTER_WINDOW / makeRestorableWindow key).
	static constexpr const char* JAVA_NAME =
	    "com.shatteredpixel.shatteredpixeldungeon.windows.WndTabbed";

	WndTabbed();
	~WndTabbed() override;

	void destroy() override;

	// Java: @Override public void resize( int w, int h ) -- see the header
	// note about shadowing.
	void resize(int w, int h);

	// Java: protected class Tab extends Button
	class Tab : public ui::Button {
	public:
		explicit Tab(WndTabbed* owner);

		// Java: protected void select( boolean value ). Public here so the
		// enclosing window and WndTabbed subclasses can drive it.
		virtual void select(bool value);

		// Java: protected boolean selected -- public for the same reason.
		bool selected = false;

		// Java: @Override protected void onClick()
		void onClick() override;

		// Local seam for Java's Button.hoverText() (Tooltip unported).
		std::string hoverText() override;

	protected:
		// Java: protected final int CUT = 5;
		static constexpr int CUT = 5;

		void createChildren() override;
		void layout() override;

		// Non-owning back pointer (Java's implicit outer reference).
		WndTabbed* owner_ = nullptr;
		// Java: protected NinePatch bg;
		spd::Ref<watabou::noosa::NinePatch> bg;

		bool tabInitialized_ = false;
	};

	// Java: protected class LabeledTab extends Tab
	class LabeledTab : public Tab {
	public:
		LabeledTab(WndTabbed* owner, const std::string& label);

		void select(bool value) override;

	protected:
		void createChildren() override;
		void layout() override;

	private:
		std::string labelText_;
		spd::Ref<watabou::noosa::BitmapText> btLabel_;
		bool labelInitialized_ = false;
	};

	// Java: protected class IconTab extends Tab
	class IconTab : public Tab {
	public:
		IconTab(WndTabbed* owner, spd::Ref<watabou::noosa::Image> icon);

		void select(bool value) override;

	protected:
		// Java: protected Image icon;
		spd::Ref<watabou::noosa::Image> icon;

		void createChildren() override;
		void layout() override;

	private:
		spd::Ref<watabou::noosa::Image> sourceIcon_;
		watabou::utils::RectF defaultFrame_;
		bool iconInitialized_ = false;
	};

	// Java: protected Tab add( Tab tab )
	spd::Ref<Tab> add(spd::Ref<Tab> tab);
	// Keep Group::add visible for the non-tab children (Java overload
	// resolution does this implicitly).
	using watabou::noosa::Group::add;

	// Java: public void select( int index ) / public void select( Tab tab )
	void select(int index);
	void select(Tab* tab);

	// Java: public void layoutTabs()
	void layoutTabs();

protected:
	// Java: protected int tabHeight()
	virtual int tabHeight();

	// Java: protected void onClick( Tab tab )
	virtual void onClick(Tab* tab);

	// Java: protected ArrayList<Tab> tabs; protected Tab selected;
	std::vector<spd::Ref<Tab>> tabs;
	Tab* selected = nullptr;

private:
	class TabKeyListener;

	// Port-only: index of `selected` in tabs (-1 when none).
	int indexOfSelected() const;

	spd::Ref<watabou::input::KeyEvent::Listener> tabListener_;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
