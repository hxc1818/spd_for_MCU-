// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.QuickRecipe
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   QuickRecipe.java
//
// WHAT THIS IS: one row of the alchemy guide: the ingredient slots, an arrow
// (optionally showing the energy cost) and the output slot. The row is exactly
// 16 px tall; a single ingredient is padded on both sides.
//
// PORT NOTES / SEAMS
//   * Java's `width`/`height` fields are the port's width_/height_.
//   * The arrow's onClick opens no window here: AlchemyScene (the scene it
//     populates) and ShatteredPixelDungeon.scene() are not ported. The parent
//     Window search before that call is ported.
//   * In this build no scene can be an AlchemyScene, so Java's
//     `!(scene instanceof AlchemyScene)` is always true; the arrow is disabled
//     exactly as Java would.
//   * The ItemInfo window (WndInfoItem) is not ported: clicking an ingredient
//     or the output is a documented TODO.
//   * Dungeon.hero.belongings.getAllSimilar() is not in the ported Belongings:
//     its Java body is inlined here (see getAllSimilar in the .cpp).
//   * getRecipes(): most recipe classes (Potion.SeedToPotion, ScrollToStone,
//     StewedMeat.oneMeat, ...) are not ported. Each case keeps Java's shape and
//     documents the missing classes; the one entry that can be built with
//     ported classes (ArcaneResin.Recipe) is real.
//   * Java's inner class `arrow` keeps its lowercase name. Java's field
//     `arrow` is `arrow_` here: a C++ data member hides a nested type of the
//     same name even under qualification, so `makeRef<arrow>` would not
//     compile with the Java spelling.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Recipe.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ItemSlot.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace items {
class Item;
}  // namespace items

namespace ui {

class QuickRecipe : public watabou::noosa::ui::Component {
public:
	// Java: public QuickRecipe( Recipe.SimpleRecipe r )
	explicit QuickRecipe(items::Recipe::SimpleRecipe& r);

	// Java: public QuickRecipe( Recipe r, ArrayList<Item> inputs,
	//                           final Item output )
	QuickRecipe(items::Recipe& r,
	            const spd::ArrayList<spd::Ref<items::Item>>& inputsArg,
	            spd::Ref<items::Item> outputArg);

	// Java: public static ArrayList<QuickRecipe> getRecipes( int pageIdx )
	// A null entry (a Ref with no object) is Java's section break.
	static spd::ArrayList<spd::Ref<QuickRecipe>> getRecipes(int pageIdx);

	// Java: @Override protected void layout()
	void layout() override;

private:
	// Java's anonymous ItemSlot subclasses in the constructor.
	class InputSlot;
	class OutputSlot;
	// Java: public class arrow extends IconButton (:229-287)
	class arrow;

	// Java: private void anonymize( Item item )
	void anonymize(const spd::Ref<items::Item>& item);

	// Java fields.
	spd::ArrayList<spd::Ref<items::Item>> ingredients;
	spd::ArrayList<spd::Ref<ItemSlot>> inputs;
	// Java: private QuickRecipe.arrow arrow; -- renamed, see the header note.
	spd::Ref<arrow> arrow_;
	spd::Ref<ItemSlot> output;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
