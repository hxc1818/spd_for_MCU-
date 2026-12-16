// Tests for the wave 35R ui-core batch: RenderedText, RenderedTextBlock and the
// foundational non-HUD widgets.
//
// WHAT THIS PINS
//  1. RenderedText: the 5x7 font metrics (width = N*6-1, height = lines*8-1),
//     size -> scale (size/7), empty text collapsing and hiding, renderOverlapping
//     and the Visual colour math.
//  2. RenderedTextBlock: word layout, wrapping at maxWidth, newline handling,
//     highlight toggling ('_' is consumed, not rendered), manual tokens(),
//     zoom/alpha/hardlight/resetColor/invert and centre alignment.
//  3. BuffIcon: the small (7x7 over 128x64) and large (16x16 over 256x128)
//     TextureFilm frame rectangles.
//  4. HeroIcon: the Java constant values and the 16x16 frame on 128x256.
//  5. BusyIndicator: copies the 8x8 BUSY icon, centres its origin, spins at
//     720 deg/s and hides while there is no hero.
//  6. Toast: content-sized geometry and the close/text layout.
//  7. ScrollingListPane: entries stack at 18 px and clear() empties the content.
//  8. ScrollingGridPane: header then 17x17 cells flow left to right.
//  9. ItemSlot/InventorySlot: the Java colour constants and the item getter.
// 10. KeyDisplay: starts empty and stays at 0 keys with no Notes records.
// 11. BuffIndicator: the icon-id constants.
//
// Uses the headless Game + HAL stub like the other ui tests; no rendering is
// asserted, only geometry and state.

#include <algorithm>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIcon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BusyIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/InventorySlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ItemSlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/KeyDisplay.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ScrollingGridPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ScrollingListPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Toast.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/NinePatch.h"
#include "game/com/watabou/noosa/RenderedText.h"
#include "game/com/watabou/noosa/Scene.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/utils/RectF.h"

using spd::game::com::shatteredpixel::shatteredpixeldungeon::Dungeon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::journal::Notes;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::PixelScene;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::ItemSpriteSheet;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::BuffIcon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::BuffIndicator;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::BusyIndicator;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::HeroIcon;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::IconButton;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::InventorySlot;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::ItemSlot;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::KeyDisplay;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::RenderedTextBlock;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::ScrollingGridPane;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::ScrollingListPane;
using spd::game::com::shatteredpixel::shatteredpixeldungeon::ui::Toast;
using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Camera;
using spd::game::com::watabou::noosa::Game;
using spd::game::com::watabou::noosa::Image;
using spd::game::com::watabou::noosa::NinePatch;
using spd::game::com::watabou::noosa::RenderedText;
using spd::game::com::watabou::noosa::Scene;
using spd::game::com::watabou::noosa::Texture;
using spd::game::com::watabou::utils::RectF;

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

bool near(float a, float b) {
	const float d = a - b;
	return (d < 0.0f ? -d : d) <= 1e-3f;
}

void checkNear(float got, float want, const char* what) {
	++g_checks;
	if (!near(got, want)) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

bool sameRect(const RectF& a, const RectF& b) {
	return near(a.left, b.left) && near(a.top, b.top) &&
	       near(a.right, b.right) && near(a.bottom, b.bottom);
}

// Java TextureFilm's grid rectangle for `id`, computed with the same float
// operations (uw/vh first, then multiplied by the column/row).
RectF filmRect(int id, int cols, float frameW, float frameH, float texW,
               float texH) {
	const float uw = frameW / texW;
	const float vh = frameH / texH;
	const int row = id / cols;
	const int col = id % cols;
	return RectF(col * uw, row * vh, (col + 1) * uw, (row + 1) * vh);
}

// Exposes RenderedTextBlock's protected word list.
class ProbeBlock : public RenderedTextBlock {
public:
	using RenderedTextBlock::RenderedTextBlock;

	const std::vector<spd::Ref<RenderedText>>& wordList() const { return words; }
};

// Exposes Toast's protected children and margins.
class ProbeToast : public Toast {
public:
	explicit ProbeToast(const std::string& text) : Toast(text) {}

	NinePatch* patch() const { return bg.get(); }
	IconButton* closeButton() const { return close.get(); }
	RenderedTextBlock* label() const { return text_.get(); }

	static float marginH() { return MARGIN_HOR; }
	static float marginV() { return MARGIN_VER; }
};

spd::Ref<Scene> g_scene;

spd::Ref<Scene> sceneFactory() {
	g_scene = spd::makeRef<Scene>();
	return g_scene;
}

}  // namespace

int main() {
	Game game(sceneFactory, 480, 320);
	game.create();
	game.render();

	check(g_scene != nullptr, "scene factory ran");
	PixelScene::defaultZoom = 1.0f;

	// ------------------------------------ 1: RenderedText metrics/colour
	{
		RenderedText t("AB", 7);
		check(t.text() == "AB", "text round-trips");
		checkNear(t.width, 11.0f, "two glyphs are 2*6-1 wide");
		checkNear(t.height, 7.0f, "one line is 8-1 tall");
		checkNear(t.scale.x, 1.0f, "size 7 is scale 1");
		checkNear(t.scale.y, 1.0f, "size 7 is scale 1 vertically");

		RenderedText big("AB", 14);
		checkNear(big.scale.x, 2.0f, "size 14 is scale 2");
		checkNear(big.scale.y, 2.0f, "size 14 is scale 2 vertically");

		big.text("");
		check(!big.visible, "empty text hides the visual");
		checkNear(big.width, 0.0f, "empty text is 0 wide");
		checkNear(big.height, 0.0f, "empty text is 0 tall");

		big.text("A\nBC");
		check(big.visible, "non-empty text shows the visual again");
		checkNear(big.width, 11.0f, "width is the widest line");
		checkNear(big.height, 15.0f, "two lines are 2*8-1 tall");

		check(!big.renderOverlapping(), "renderOverlapping defaults false");
		big.renderOverlapping(true);
		check(big.renderOverlapping(), "renderOverlapping stores the value");

		big.hardlight(static_cast<int>(0x00FF00u));
		checkNear(big.rm, 0.0f, "hardlight clears the red multiplier");
		checkNear(big.gm, 1.0f, "hardlight sets the green multiplier");
		checkNear(big.ra, 0.0f, "hardlight clears the additive tint");
	}

	// ----------------------------------------- 2: RenderedTextBlock layout
	{
		ProbeBlock b("Hi", 7);
		check(b.nLines == 1, "one line for one word");
		checkNear(b.width(), 11.0f, "block width is the word width");
		checkNear(b.height(), 7.0f, "block height is the line height");
		check(b.wordList().size() == 1, "one word visual");

		// Wrap "a b" at 10 px: the space advances 1.667, so "b" starts a new
		// line at y = 7 + 2.
		b.text("a b", 10);
		check(b.nLines == 2, "narrow maxWidth wraps");
		checkNear(b.height(), 16.0f, "two wrapped lines are 16 tall");
		check(b.wordList().size() == 3, "space is a word entry");
		checkNear(b.wordList()[2]->x, 0.0f, "wrapped word restarts at x");
		checkNear(b.wordList()[2]->y, 9.0f, "wrapped word drops by height+2");

		// Highlighting: '_' toggles and is not rendered.
		ProbeBlock hl("", 7);
		hl.text("a _b_ c", 100);
		check(hl.wordList().size() == 5,
		      "highlight markers are consumed, spaces kept");
		checkNear(hl.wordList()[0]->bm, 1.0f, "plain word keeps its colour");
		checkNear(hl.wordList()[2]->bm, 0x44 / 255.0f,
		          "highlighted word uses Window.TITLE_COLOR");

		// Manual tokens: "ab" then "cd" with no space, minus the 0.667 gap.
		ProbeBlock tk("", 7);
		tk.tokens({"ab", "cd"});
		check(tk.text() == "abcd", "tokens() concatenates the full text");
		check(tk.wordList().size() == 2, "tokens() makes one visual per token");
		// Layout advances 11 - 0.667 = 10.333, then PixelScene.align rounds
		// the visual's x to the pixel grid (zoom 1): 10.
		checkNear(tk.wordList()[1]->x, 10.0f,
		          "next token starts after the word minus the gap, aligned");
		checkNear(tk.width(), 11.0f + 11.0f - 0.667f,
		          "block width spans both tokens");

		// zoom / hardlight / resetColor / invert / alpha.
		ProbeBlock z("Hi", 7);
		z.zoom(2.0f);
		checkNear(z.wordList()[0]->scale.x, 2.0f, "zoom scales every word");
		z.hardlight(static_cast<int>(0xFF0000u));
		checkNear(z.wordList()[0].get()->rm, 1.0f, "hardlight red");
		checkNear(z.wordList()[0].get()->gm, 0.0f, "hardlight kills green");
		z.resetColor();
		checkNear(z.wordList()[0]->gm, 1.0f, "resetColor restores green");
		z.invert();
		checkNear(z.wordList()[0]->ra, 0.77f, "invert sets the red add");
		checkNear(z.wordList()[0]->gm, -0.73f, "invert sets the green mul");
		z.alpha(0.5f);
		checkNear(z.wordList()[0]->am, 0.5f, "alpha forwards to words");

		// Centre alignment: "a" (5 wide) on a line with "bb" (11 wide) moves
		// by (11 - 5) / 2 = 3.
		ProbeBlock al("a\nbb", 7);
		check(al.nLines == 2, "newline makes a second line");
		al.align(RenderedTextBlock::CENTER_ALIGN);
		checkNear(al.width(), 11.0f, "aligned width is the widest line");
		checkNear(al.wordList()[0]->x, 3.0f, "short line is centred");
		checkNear(al.wordList()[2]->x, 0.0f, "widest line stays at x");
	}

	// ------------------------------------------------------- 3: BuffIcon
	{
		BuffIcon small(19, false);
		check(sameRect(small.frame(), filmRect(19, 128 / 7, 7, 7, 128, 64)),
		      "small buff frame is the 7x7 grid cell");

		BuffIcon large(19, true);
		check(sameRect(large.frame(), filmRect(19, 256 / 16, 16, 16, 256, 128)),
		      "large buff frame is the 16x16 grid cell");

		large.refresh(5);
		check(sameRect(large.frame(), filmRect(5, 256 / 16, 16, 16, 256, 128)),
		      "refresh(int) re-slices the large film");
	}

	// ------------------------------------------------------- 4: HeroIcon
	{
		check(HeroIcon::NONE == 127, "HeroIcon.NONE is 127");
		check(HeroIcon::BERSERKER == 0, "HeroIcon.BERSERKER is 0");
		check(HeroIcon::PALADIN == 11, "HeroIcon.PALADIN is 11");
		check(HeroIcon::HEROIC_LEAP == 16, "HeroIcon.HEROIC_LEAP is 16");
		check(HeroIcon::GUIDING_LIGHT == 40, "HeroIcon.GUIDING_LIGHT is 40");
		check(HeroIcon::SPELL_ACTION_OFFSET == 32,
		      "HeroIcon.SPELL_ACTION_OFFSET is 32");
		check(HeroIcon::MONK_ABILITIES == 110, "HeroIcon.MONK_ABILITIES is 110");

		HeroIcon icon(19);
		check(sameRect(icon.frame(), filmRect(19, 128 / 16, 16, 16, 128, 256)),
		      "hero icon frame is the 16x16 grid cell");
		checkNear(icon.width, 16.0f, "hero icon is 16 wide");
		checkNear(icon.height, 16.0f, "hero icon is 16 tall");
	}

	// -------------------------------------------------- 5: BusyIndicator
	{
		BusyIndicator busy;
		checkNear(busy.width, 8.0f, "busy icon is the 8x8 BUSY frame");
		checkNear(busy.height, 8.0f, "busy icon is the 8x8 BUSY frame");
		checkNear(busy.origin.x, 4.0f, "origin is centred horizontally");
		checkNear(busy.origin.y, 4.0f, "origin is centred vertically");
		checkNear(busy.angularSpeed, 720.0f, "spins at 720 degrees/second");

		Dungeon::hero = nullptr;
		busy.update();
		check(!busy.visible, "hidden while there is no hero");
	}

	// ---------------------------------------------------------- 6: Toast
	{
		ProbeToast toast("hello");
		toast.init();

		check(toast.patch() != nullptr, "toast owns its chrome patch");
		check(toast.closeButton() != nullptr, "toast owns its close button");
		check(toast.label() != nullptr, "toast owns its text block");

		const float wantWidth = toast.label()->width() +
		                        toast.closeButton()->width() +
		                        toast.patch()->marginHor() +
		                        ProbeToast::marginH() * 3;
		const float wantHeight = std::max(toast.label()->height(),
		                                 toast.closeButton()->height()) +
		                         toast.patch()->marginVer() +
		                         ProbeToast::marginV() * 2;
		checkNear(toast.width(), wantWidth, "toast width fits the content");
		checkNear(toast.height(), wantHeight, "toast height fits the content");

		toast.setPos(10.0f, 20.0f);
		checkNear(toast.closeButton()->left(),
		          10.0f + toast.patch()->width -
		              toast.patch()->marginHor() / 2.0f -
		              ProbeToast::marginH() - toast.closeButton()->width(),
		          "close button is at the right inner edge");
		checkNear(toast.label()->left(),
		          toast.closeButton()->left() - ProbeToast::marginH() -
		              toast.label()->width(),
		          "text sits left of the close button");
	}

	// --------------------------------------------- 7: ScrollingListPane
	{
		Camera::reset();
		auto scene = spd::makeRef<Scene>();
		auto pane = ScrollingListPane::create();
		scene->add(pane);
		pane->setRect(10, 20, 100, 100);

		checkNear(pane->content()->height(), 0.0f, "empty list content");

		auto item = ScrollingListPane::ListItem::create(
		    spd::makeRef<Image>(), "", "hi");
		pane->addItem(item);
		checkNear(pane->content()->height(), 18.0f, "one item is 18 tall");
		checkNear(item->height(), 18.0f, "item rect is 18 tall");

		pane->addTitle("Title");
		checkNear(pane->content()->height(), 36.0f, "two entries are 36 tall");
		check(pane->content()->length == 2, "two children in the content");

		pane->clear();
		check(pane->content()->length == 0, "clear() empties the content");
	}

	// --------------------------------------------- 8: ScrollingGridPane
	{
		Camera::reset();
		auto scene = spd::makeRef<Scene>();
		auto pane = ScrollingGridPane::create();
		scene->add(pane);
		pane->setRect(0, 0, 100, 100);

		pane->addHeader("H");
		auto first = ScrollingGridPane::GridItem::create(spd::makeRef<Image>());
		pane->addItem(first);
		auto second = ScrollingGridPane::GridItem::create(spd::makeRef<Image>());
		pane->addItem(second);

		pane->setSize(100, 100);

		// Header is text height (7) + 2 = 9, then a row of 17x17 cells.
		checkNear(first->left(), 0.0f, "first grid cell at the left");
		checkNear(first->top(), 10.0f, "first grid cell below the header");
		checkNear(first->width(), 17.0f, "grid cell is 17 wide");
		checkNear(second->left(), 18.0f, "second cell is one cell to the right");
		checkNear(pane->content()->height(), 28.0f,
		          "content height includes the trailing cell row");
	}

	// ------------------------------------------- 9: ItemSlot/InventorySlot
	{
		check(ItemSlot::DEGRADED == static_cast<int>(0xFF4444u),
		      "ItemSlot.DEGRADED is Java's colour");
		check(ItemSlot::UPGRADED == static_cast<int>(0x44FF44u),
		      "ItemSlot.UPGRADED is Java's colour");
		check(ItemSlot::FADED == static_cast<int>(0x999999u),
		      "ItemSlot.FADED is Java's colour");
		check(ItemSlot::WARNING == static_cast<int>(0xFF8800u),
		      "ItemSlot.WARNING is Java's colour");
		check(ItemSlot::ENHANCED == static_cast<int>(0x3399FFu),
		      "ItemSlot.ENHANCED is Java's colour");
		check(ItemSlot::MASTERED == static_cast<int>(0xFFFF44u),
		      "ItemSlot.MASTERED is Java's colour");
		check(ItemSlot::CURSE_INFUSED == static_cast<int>(0x8800FFu),
		      "ItemSlot.CURSE_INFUSED is Java's colour");
		check(InventorySlot::NORMAL == static_cast<int>(0x9953564Du),
		      "InventorySlot.NORMAL is Java's colour");
		check(InventorySlot::EQUIPPED == static_cast<int>(0x9991938Cu),
		      "InventorySlot.EQUIPPED is Java's colour");

		ItemSpriteSheet::init(
		    spd::makeRef<Texture>(spd::makeRef<Bitmap>(256, 512)),
		    spd::makeRef<Texture>(spd::makeRef<Bitmap>(128, 64)));

		auto item = spd::makeRef<
		    spd::game::com::shatteredpixel::shatteredpixeldungeon::items::Item>();
		item->image_ = ItemSpriteSheet::SOMETHING;

		InventorySlot slot(item);
		slot.init();
		slot.setRect(0, 0, 20, 20);

		check(slot.item() == item, "InventorySlot::item() returns the item");
	}

	// ------------------------------------------------------ 10: KeyDisplay
	{
		// KeyDisplay.updateKeys() reads Notes' journal records; Java would
		// NPE until the journal is initialised (Notes.reset/restoreFromBundle).
		Notes::reset();
		KeyDisplay keys;
		check(keys.keyCount() == 0, "no keys before updateKeys()");
		keys.updateKeys();
		check(keys.keyCount() == 0, "no Notes records means no keys");
	}

	// --------------------------------------------------- 11: BuffIndicator
	{
		check(BuffIndicator::NONE == 127, "BuffIndicator.NONE is 127");
		check(BuffIndicator::MIND_VISION == 0,
		      "BuffIndicator.MIND_VISION is 0");
		check(BuffIndicator::TIME == 7, "BuffIndicator.TIME is 7");
		check(BuffIndicator::SEAL_SHIELD == 84,
		      "BuffIndicator.SEAL_SHIELD is 84");
	}

	game.destroy();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave35r_ui_core: all %d checks passed\n", g_checks);
	return 0;
}
