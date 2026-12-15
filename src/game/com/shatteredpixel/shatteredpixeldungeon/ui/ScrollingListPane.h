// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.ScrollingListPane (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   ScrollingListPane.java
//
// WHAT THIS IS: a vertical list inside a ScrollPane. Each entry is 18 px tall:
// a ListItem (icon + optional icon label + wrapped text + separator line) or a
// ListTitle (centred title + separator line). The list stacks its entries and
// grows the scroll content to fit.
//
// PORT NOTES
//   * ScrollPane needs init() after construction (see ScrollPane.h); the
//     create() factory does both.
//   * No RTTI: Java's `item instanceof ListItem` in onClick() is done with a
//     parallel list of the clickable list items.
//   * ListItem/ListTitle are Components whose Java constructors already see
//     their children. The port stores the arguments and applies them in
//     createChildren() (run by init()), exposed through create() factories.
#pragma once

#include <string>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ScrollPane.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/ColorBlock.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/ui/Component.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class ScrollingListPane : public ScrollPane {
public:
	// Java: public static class ListItem extends Component
	class ListItem : public watabou::noosa::ui::Component {
	public:
		// makeRef + init(), then Java's constructor body.
		static spd::Ref<ListItem> create(
		    spd::Ref<watabou::noosa::Image> icon, const std::string& iconText,
		    const std::string& text);

		// Java: public boolean onClick( float x, float y )
		virtual bool onClick(float x, float y);

		// Java: public void hardlight( int color )
		void hardlight(int color);
		// Java: public void hardlightIcon( int color )
		void hardlightIcon(int color);

		// Java: public ListItem( Image icon, String iconText, String text )
		ListItem(spd::Ref<watabou::noosa::Image> icon,
		         const std::string& iconText, const std::string& text);

	protected:
		// Java: protected Image icon; BitmapText iconLabel;
		//         RenderedTextBlock label; ColorBlock line;
		spd::Ref<watabou::noosa::Image> icon;
		spd::Ref<watabou::noosa::BitmapText> iconLabel;
		spd::Ref<RenderedTextBlock> label;
		spd::Ref<watabou::noosa::ColorBlock> line;

		// Java: @Override protected void createChildren()
		void createChildren() override;
		// Java: @Override protected void layout()
		void layout() override;

	private:
		spd::Ref<watabou::noosa::Image> sourceIcon_;
		std::string iconText_;
		std::string labelText_;
		bool hasIconText_ = false;
		bool listItemInitialized_ = false;
	};

	// Java: public static class ListTitle extends Component
	class ListTitle : public watabou::noosa::ui::Component {
	public:
		static spd::Ref<ListTitle> create(const std::string& title);

		// Java: public ListTitle( String title )
		explicit ListTitle(const std::string& title);

	protected:
		// Java: protected RenderedTextBlock label; ColorBlock line;
		spd::Ref<RenderedTextBlock> label;
		spd::Ref<watabou::noosa::ColorBlock> line;

		void createChildren() override;
		void layout() override;

	private:
		std::string title_;
		bool listTitleInitialized_ = false;
	};

	ScrollingListPane();

	// makeRef + init().
	static spd::Ref<ScrollingListPane> create();

	// Java: @Override public void onClick( float x, float y )
	void onClick(float x, float y) override;

	// Java: public void addItem( Image icon, String iconText, String text )
	void addItem(spd::Ref<watabou::noosa::Image> icon,
	             const std::string& iconText, const std::string& text);
	// Java: public void addItem( ListItem item )
	void addItem(spd::Ref<ListItem> item);

	// Java: public void addTitle( String text )
	void addTitle(const std::string& text);

	// Java: @Override public synchronized void clear()
	void clear();

protected:
	// Java: @Override protected void layout()
	void layout() override;

private:
	// Java: private static final int ITEM_HEIGHT = 18;
	static constexpr int ITEM_HEIGHT = 18;

	// Java: private ArrayList<Component> items = new ArrayList<>();
	std::vector<spd::Ref<watabou::noosa::ui::Component>> items;
	// Port-only (no RTTI): the ListItems among `items`, for onClick().
	std::vector<spd::Ref<ListItem>> clickable;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
