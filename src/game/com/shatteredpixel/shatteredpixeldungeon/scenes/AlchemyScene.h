// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.AlchemyScene (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/scenes/
//   AlchemyScene.java
//
// WHAT THIS IS: the alchemy workshop screen. Three input slots hold items, the
// matching recipes are shown as combine buttons with their energy cost beside
// one output slot each, and the energy readout at the bottom can be topped up
// from an energy source. Cancel/repeat clear or refill the inputs, and an
// optional side pane shows the alchemy guide.
//
// PORT NOTES / SEAMS
//   * WndJournal.AlchemyTab is the real tab: it is created through
//     WndJournal::createSceneTab(3) (Java constructs it directly) and its
//     updateList() is forwarded through WndJournal::updateAlchemyTab().
//   * windows.IconTitle and ui.ExitButton are the real classes. The icon-title
//     fade subclasses in showIdentify() and the ExitButton that switches to
//     GameScene are local subclasses, exactly like Java's anonymous ones.
//   * RadialMenu, WndBag (including Placeholder and ItemSelector),
//     WndEnergizeItem, WndInfoItem and WndKeyBindings are ported and wired.
//   * SkinnedBlock is ported and used for the water backdrop; Level::waterTex()
//     is the asset path string in the port, resolved through Texture::get().
//     The vignette gradient is still built by hand (TextureCache's gradient
//     helper is not ported).
//   * effects.Speck and SparkParticle are ported: the emitters install the
//     same factories as Java.
//   * TrinketCatalyst.WndTrinket and TrinketCatalyst.Recipe are not ported;
//     those two call sites keep Java's structure and document the gap.
//   * getCommonInsets() is the HAL safe-inset query, which has no equivalent:
//     the desktop/embedded targets have no system bars, cutouts or insets, so
//     every edge is 0.
//   * Messages.get(this, ...) needs a class record: ALCHEMY_SCENE in the .cpp
//     is the binary name with no message superclass (PixelScene declares none).
//   * Java's `synchronized (inputs)` blocks are dropped (single-threaded port).
//   * Dungeon.hero dereferences are guarded: Java NPEs when no hero is
//     installed, the port skips the hero-only step instead.
//   * `item` is both a Java field and a method in InputButton; the field is
//     item_ and the methods keep Java's names (the Item.h rule).
#pragma once

#include <array>
#include <cstdint>

#include "compat/compat.h"
#include "compat/java_list.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/SkinnedBlock.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

// Dependencies forward-declared in their Java packages.
namespace actors {
namespace hero {
class Belongings;
}  // namespace hero
}  // namespace actors
namespace items {
class Item;
class Recipe;
namespace artifacts {
class AlchemistsToolkit;
}  // namespace artifacts
}  // namespace items
namespace ui {
class IconButton;
class RenderedTextBlock;
}  // namespace ui

namespace scenes {

class AlchemyScene : public PixelScene {
public:
	// Java: private static final int BTN_SIZE = 28; (:112). Public for tests.
	static constexpr int BTN_SIZE = 28;

	// PORT ADDITION (no RTTI): Java tests `scene() instanceof AlchemyScene` in
	// WndEnergizeItem.energize() (:155) and elsewhere. The active instance is
	// that identity; create() sets it and destroy() clears it, like
	// GameScene::scene.
	inline static AlchemyScene* instance = nullptr;

	// Game::SceneFactory entry point (Java switches by class token).
	static spd::Ref<watabou::noosa::Scene> createScene();

	// Java: public void create() (:118-532) / public void update() (:534-538) /
	// public void destroy() (:819-837).
	void create() override;
	void update() override;
	// Java: public void onPause() (:803-817).
	void onPause() override;
	void destroy() override;

	// Java: public void craftItem( ArrayList<Item> ingredients, Item result )
	// (:735-774).
	void craftItem(const spd::ArrayList<spd::Ref<items::Item>>& ingredients,
	               spd::Ref<items::Item> result);

	// Java: public void populate( ArrayList<Item> toFind, Belongings inventory )
	// (:776-799).
	void populate(const spd::ArrayList<spd::Ref<items::Item>>& toFind,
	              actors::hero::Belongings& inventory);

	// Java: public void clearSlots() (:839-856).
	void clearSlots();

	// Java: public void createEnergy() (:858-883).
	void createEnergy();

	// Java: public void showIdentify( Item item ) (:885-952).
	void showIdentify(spd::Ref<items::Item> item);

	// Java: public static void assignToolkit( AlchemistsToolkit toolkit )
	// (:1188-1190) / public static void clearToolkit() (:1192-1194).
	static void assignToolkit(
	    spd::Ref<items::artifacts::AlchemistsToolkit> toolkit);
	static void clearToolkit();

protected:
	// Java: protected void onBackPressed() (:540-543).
	void onBackPressed() override;

private:
	// Java: private class InputButton extends Component (:954-1059).
	class InputButton;
	// Java: private class CombineButton extends Component (:1061-1144).
	class CombineButton;
	// Java: private class OutputSlot extends Component (:1146-1184).
	class OutputSlot;
	// The anonymous IconButton that blinks the "+" while energy is needed
	// (:429-460).
	class EnergyAddButton;
	// Java's anonymous Button inventory selector (:229-315).
	class InvSelectorButton;
	// Java's itemSelector field (:545-575).
	class ItemSelectorImpl;

	// Java: private void updateState() (:588-656).
	void updateState();
	// Java: private void combine( int slot ) (:658-733).
	void combine(int slot);
	// Java: private<T extends Item> ArrayList<T> filterInput(
	//     Class<? extends T> itemClass ) (:577-586). The only Java caller
	// passes Item.class, so the -fno-rtti port returns every non-null input.
	spd::ArrayList<spd::Ref<items::Item>> filterInput();
	// Java's shared item-insert body: itemSelector.onSelect (:558-574) and the
	// RadialMenu item callback (:286-304).
	void selectItem(spd::Ref<items::Item> item);
	// Java: AlchemyScene.this.addToFront(WndBag.getBag(itemSelector)).
	void openItemSelector();

	// Java: protected WndBag.ItemSelector itemSelector (:545).
	spd::Ref<ItemSelectorImpl> itemSelector;

	// Java: private static final InputButton[] inputs = new InputButton[3];
	// private static final CombineButton[] combines ...
	// private static final OutputSlot[] outputs ... (:87-89).
	inline static std::array<spd::Ref<InputButton>, 3> inputs;
	inline static std::array<spd::Ref<CombineButton>, 3> combines;
	inline static std::array<spd::Ref<OutputSlot>, 3> outputs;

	// Java: private IconButton cancel/repeat; (:91-92)
	spd::Ref<ui::IconButton> cancel;
	spd::Ref<ui::IconButton> repeat;
	// Java: private static ArrayList<Item> lastIngredients (:93)
	// private static Recipe lastRecipe = null; (:94)
	inline static spd::ArrayList<spd::Ref<items::Item>> lastIngredients;
	inline static items::Recipe* lastRecipe = nullptr;

	// Java: private Emitter smokeEmitter/bubbleEmitter/sparkEmitter/
	// lowerBubbles; (:96-100) private SkinnedBlock water; (:101)
	spd::Ref<watabou::noosa::particles::Emitter> smokeEmitter;
	spd::Ref<watabou::noosa::particles::Emitter> bubbleEmitter;
	spd::Ref<watabou::noosa::particles::Emitter> sparkEmitter;
	spd::Ref<watabou::noosa::particles::Emitter> lowerBubbles;
	spd::Ref<watabou::noosa::SkinnedBlock> water;

	// Java: private Image energyIcon; private RenderedTextBlock energyLeft;
	// private IconButton energyAdd; private boolean energyAddBlinking
	// (:103-106).
	spd::Ref<watabou::noosa::Image> energyIcon;
	spd::Ref<ui::RenderedTextBlock> energyLeft;
	spd::Ref<ui::IconButton> energyAdd;
	bool energyAddBlinking = false;

	// Java: private static boolean splitAlchGuide = false; (:108)
	inline static bool splitAlchGuide = false;
	// Java: private WndJournal.AlchemyTab alchGuide = null; (:109). The tab's
	// body is private to WndJournal.cpp, so the reference is the Component
	// base and updateList() goes through WndJournal::updateAlchemyTab().
	spd::Ref<watabou::noosa::ui::Component> alchGuide;
	// Java: private static int centerW; (:110)
	inline static int centerW = 0;

	// Java: private boolean saveNeeded = false; (:801)
	bool saveNeeded = false;

	// Java: private static AlchemistsToolkit toolkit; (:1186)
	inline static spd::Ref<items::artifacts::AlchemistsToolkit> toolkit;
};

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
