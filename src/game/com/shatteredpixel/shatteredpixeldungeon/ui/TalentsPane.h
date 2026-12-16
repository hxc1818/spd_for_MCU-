// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.TalentsPane
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   TalentsPane.java
//
// WHAT THIS IS: the scrollable talent screen. It stacks one TalentTierPane per
// unlocked talent tier (title, star counters, one TalentButton per talent and,
// in UPGRADE mode, a "spend randomly" button), draws a separator between
// tiers, and blocks the locked tiers below with a dark panel plus an unlock
// hint.
//
// PORT NOTES / SEAMS
//   * ScrollPane needs init() after construction (see ScrollPane.h); create()
//     does both.
//   * Java constructs TalentsPane(mode) by delegating to
//     TalentsPane(mode, Dungeon.hero.talents); the C++ delegating constructor
//     reads the same hero field through requireHeroTalents(), which asserts
//     exactly where Java would NPE.
//   * PixelScene.renderTextBlock() returns BitmapText in this tree, so the
//     RenderedTextBlock the Java code needs (maxWidth/align) is constructed
//     directly, as Toast does.
//   * `armorAbility instanceof Ratmogrify` has no RTTI: the port compares the
//     virtual javaClassName() with Ratmogrify's exact binary name (the same
//     seam Ratmogrify.h documents for `ch instanceof Rat`).
//   - The stars are Speck.STAR images in Java. Speck cannot be built here
//     without pinning its static TextureFilm to a placeholder, so a plain 7x7
//     placeholder Image over the effects sheet's real dimensions stands in
//     (documented at starImage() in the .cpp).
#pragma once

#include <cstdint>

#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_map.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ScrollPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TalentButton.h"
#include "game/com/watabou/noosa/ColorBlock.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class IconButton;

class TalentsPane : public ScrollPane {
public:
	// Java: public static class TalentTierPane extends Component
	class TalentTierPane : public watabou::noosa::ui::Component {
	public:
		// Java: public TalentTierPane(LinkedHashMap<Talent, Integer> talents,
		//                             int tier, TalentButton.Mode mode)
		TalentTierPane(
		    const spd::LinkedHashMap<actors::hero::Talent, int32_t>& talents,
		    int tier, TalentButton::Mode mode);

		// Java: public RenderedTextBlock title;
		spd::Ref<RenderedTextBlock> title;
		// Java: ArrayList<TalentButton> buttons;
		spd::ArrayList<spd::Ref<TalentButton>> buttons;

	protected:
		// Java: @Override protected void layout()
		void layout() override;

	private:
		// Java's anonymous IconButton and WndOptions subclasses.
		class RandomButton;
		class RandomOptions;
		// Java's anonymous TalentButton subclass.
		class TierButton;

		// Java: private int tier;
		int tier = 0;

		// Java: ArrayList<Image> stars;
		spd::ArrayList<spd::Ref<watabou::noosa::Image>> stars;
		// Java: IconButton random;
		spd::Ref<IconButton> random;

		// Java: private void setupStars()
		void setupStars();
	};

	// Java: public TalentsPane( TalentButton.Mode mode )
	explicit TalentsPane(TalentButton::Mode mode);
	// Java: public TalentsPane( TalentButton.Mode mode,
	//                           ArrayList<LinkedHashMap<Talent, Integer>> talents )
	TalentsPane(
	    TalentButton::Mode mode,
	    const spd::ArrayList<spd::LinkedHashMap<actors::hero::Talent, int32_t>>&
	        talents);

	// makeRef + init().
	static spd::Ref<TalentsPane> create(TalentButton::Mode mode);

protected:
	// Java: @Override protected void layout()
	void layout() override;

private:
	// Java: ArrayList<TalentTierPane> panes;
	spd::ArrayList<spd::Ref<TalentTierPane>> panes;
	// Java: ArrayList<ColorBlock> separators;
	spd::ArrayList<spd::Ref<watabou::noosa::ColorBlock>> separators;
	// Java: ColorBlock sep; ColorBlock blocker; RenderedTextBlock blockText;
	spd::Ref<watabou::noosa::ColorBlock> sep;
	spd::Ref<watabou::noosa::ColorBlock> blocker;
	spd::Ref<RenderedTextBlock> blockText;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
