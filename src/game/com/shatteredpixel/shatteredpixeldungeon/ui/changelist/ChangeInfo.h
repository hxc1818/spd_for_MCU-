// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.changelist.ChangeInfo
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/
//   ChangeInfo.java
//
// WHAT THIS IS: one entry of the changelist: a title, an optional body text, a
// hairline separator and a wrapped row of ChangeButtons. A "major" entry gets a
// bigger title and a horizontal line; a minor entry gets a vertical line on
// its left (or right, for the right-hand column of a two-column list).
//
// PORT NOTES / SEAMS
//   * PixelScene::renderTextBlock() returns BitmapText in this tree, but this
//     widget needs RenderedTextBlock's maxWidth()/align()/hardlight() API, so
//     renderText() below constructs a RenderedTextBlock directly and applies
//     Java PixelScene.renderTextBlock()'s zoom, exactly as RenderedTextBlock.h
//     documents for such widgets.
//   * Java's `title`/`text` fields and `text` local variables are members here;
//     the accessors at the bottom exist for the headless test.
#pragma once

#include <string>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/watabou/noosa/ColorBlock.h"
#include "game/com/watabou/noosa/ui/Component.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {
namespace changelist {

class ChangeButton;

class ChangeInfo : public watabou::noosa::ui::Component {
public:
	// Java: public ChangeInfo( String title, boolean majorTitle, String text )
	// Java's null text and "" both mean "no body"; the port takes std::string
	// and treats "" the same way.
	ChangeInfo(const std::string& title, bool majorTitle,
	           const std::string& text);

	// Java: public void hardlight( int color )
	void hardlight(int color);

	// Java: public void addButton( ChangeButton button )
	void addButton(const spd::Ref<ChangeButton>& button);

	// Java: public boolean onClick( float x, float y )
	bool onClick(float x, float y);

	// Java: public boolean major;
	bool major = false;

	// Port-only accessors for the headless test.
	int buttonCount() const { return static_cast<int>(buttons.size()); }
	const std::string& titleText() const;

protected:
	// Java: @Override protected void layout()
	void layout() override;

private:
	// Java: protected ColorBlock line;
	spd::Ref<watabou::noosa::ColorBlock> line;
	// Java: private RenderedTextBlock title;
	spd::Ref<RenderedTextBlock> title;
	// Java: private RenderedTextBlock text;
	spd::Ref<RenderedTextBlock> text;
	// Java: private ArrayList<ChangeButton> buttons = new ArrayList<>();
	std::vector<spd::Ref<ChangeButton>> buttons;
};

}  // namespace changelist
}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
