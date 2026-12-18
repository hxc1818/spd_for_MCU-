// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.ScrollingGridPane (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   ScrollingGridPane.java
//
// WHAT THIS IS: a scrollable grid of 17x17 icon cells grouped under headers.
// Groups flow left-to-right; a header only stays on the previous row when the
// next group is small enough, otherwise it starts a new row, and a separator
// line is drawn between neighbouring groups.
//
// PORT NOTES
//   * ScrollPane needs init() after construction (see ScrollPane.h); the
//     create() factory does both.
//   * No RTTI: Java's `instanceof GridHeader/GridItem` becomes an explicit
//     Entry tag kept when the item is added.
//   * `icon instanceof ItemSprite` in GridItem's constructor becomes an
//     ItemSprite overload: overload resolution knows the static type, and
//     createChildren() uses it to run ItemSprite's typed copy (the one that
//     carries the glow across; Image::copy cannot without RTTI).
//   * GridHeader overrides height() in Java. Component::height() is not
//     virtual in the port, so GridHeader keeps its own `height_` field up to
//     date and the base getter returns the same value.
#pragma once

#include <string>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ScrollPane.h"
#include "game/com/watabou/noosa/ColorBlock.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Visual.h"
#include "game/com/watabou/noosa/ui/Component.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class ScrollingGridPane : public ScrollPane {
public:
	// Java: public static class GridItem extends Component
	class GridItem : public watabou::noosa::ui::Component {
	public:
		static spd::Ref<GridItem> create(
		    spd::Ref<watabou::noosa::Image> icon);
		// Port-only overload replacing Java's `icon instanceof ItemSprite`.
		static spd::Ref<GridItem> create(spd::Ref<sprites::ItemSprite> icon);

		// Java: public void addSecondIcon( Visual icon )
		void addSecondIcon(spd::Ref<watabou::noosa::Visual> icon);

		// Java: public void hardLightBG( float r, float g, float b )
		void hardLightBG(float r, float g, float b);

		// Java: public boolean onClick( float x, float y )
		virtual bool onClick(float x, float y);

	protected:
		// Java: protected Image icon; protected Visual secondIcon;
		//         protected ColorBlock bg;
		spd::Ref<watabou::noosa::Image> icon;
		spd::Ref<watabou::noosa::Visual> secondIcon;
		spd::Ref<watabou::noosa::ColorBlock> bg;

		// Java: @Override protected void createChildren()
		void createChildren() override;
		// Java: @Override protected void layout()
		void layout() override;

	public:
		// Java: public GridItem( Image icon )
		// `itemSprite` is Java's `icon instanceof ItemSprite`: without RTTI the
		// caller supplies the answer, and createChildren() downcasts the source
		// to ItemSprite (typed copy, glow included) exactly when it is true.
		GridItem(spd::Ref<watabou::noosa::Image> icon, bool itemSprite);

	private:
		spd::Ref<watabou::noosa::Image> sourceIcon_;
		bool sourceIsItemSprite_ = false;
		bool gridItemInitialized_ = false;
	};

	// Java: public static class GridHeader extends Component
	class GridHeader : public watabou::noosa::ui::Component {
	public:
		static spd::Ref<GridHeader> create(const std::string& text);
		static spd::Ref<GridHeader> create(const std::string& text, int size,
		                                  bool center);

		// Java: boolean center;
		bool center = false;

	protected:
		// Java: protected RenderedTextBlock text;
		spd::Ref<RenderedTextBlock> text;

		// Java: @Override protected void createChildren()
		void createChildren() override;
		// Java: @Override protected void layout()
		void layout() override;

	public:
		// Java: public GridHeader( String text, int size, boolean center )
		GridHeader(const std::string& text, int size, bool center);

	private:
		std::string label_;
		int size_ = 7;
		bool gridHeaderInitialized_ = false;
	};

	ScrollingGridPane();

	// makeRef + init().
	static spd::Ref<ScrollingGridPane> create();

	// Java: @Override public void onClick( float x, float y )
	void onClick(float x, float y) override;

	// Java: public void addItem( ScrollingGridPane.GridItem item )
	void addItem(spd::Ref<GridItem> item);

	// Java: public void addHeader( String text )
	void addHeader(const std::string& text);
	// Java: public void addHeader( String text, int size, boolean center )
	void addHeader(const std::string& text, int size, bool center);

	// Java: @Override public synchronized void clear()
	void clear();

protected:
	// Java: @Override protected void layout()
	void layout() override;

private:
	// Java: private static final int ITEM_SIZE = 17;
	static constexpr int ITEM_SIZE = 17;
	// Java: private static final int MIN_GROUP_SIZE = 3*(ITEM_SIZE+1);
	static constexpr int MIN_GROUP_SIZE = 3 * (ITEM_SIZE + 1);

	// Port-only (no RTTI): what Java's `item instanceof ...` tells the layout.
	struct Entry {
		spd::Ref<watabou::noosa::ui::Component> item;
		spd::Ref<GridItem> gridItem;
		spd::Ref<GridHeader> header;
		bool isHeader = false;
	};

	// Java: private ArrayList<Component> items = new ArrayList<>();
	std::vector<Entry> entries;
	// Java: private ArrayList<ColorBlock> separators = new ArrayList<>();
	std::vector<spd::Ref<watabou::noosa::ColorBlock>> separators;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
