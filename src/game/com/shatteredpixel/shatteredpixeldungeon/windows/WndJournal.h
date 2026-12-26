// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndJournal (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndJournal.java
//
// WHAT THIS IS: the journal window -- five tabs: Notes, Guide, Alchemy, Catalog
// and Badges. Guide/Alchemy/Badges are populated views; the Catalog draws its
// equipment/consumable/lore/bestiary grids and the Notes tab draws its
// custom-note and per-floor record grid items.
//
// PORT NOTES / SEAMS
//   * The Guide tab is fully ported (ScrollingListPane + Document text); its
//     list items use the region/guide page sprite.
//   * The Alchemy tab keeps the page buttons, IconTitle page title, body,
//     QuickRecipe rows with Java's row layout, and scrolling.
//   * The Notes tab has the grid headers, the real CustomNoteButton and the
//     record grid items. Notes::Record::icon()/secondIcon() are still a seam in
//     journal/Notes (outside this lane), so the same switches are file-local in
//     the .cpp, built from the records' public fields.
//   * The Catalog tab keeps the four category buttons and the real
//     equipment/consumable/lore grids. The equipment/consumable entries are
//     built by instantiating their catalog classes through the registry and
//     drawing ItemSprites (Item::glowing(), and the Wave 47
//     Weapon::Enchantment::glowing()/Armor::Glyph::glowing() overrides), and
//     lore documents render their page grid (found/read states, page-number
//     second icon, story/info windows) with WndDocument::pageSprite. The
//     bestiary draws traps/plants through TerrainFeaturesTilemap and mobs
//     through their CharSprite copied into an Image (17x17 clip, the
//     Mimic/Pylon/CrystalSpire alignment fixups and the Ward tier upgrades
//     included); a mob whose sprite class is not ported is skipped, and a
//     mob's name/description resolve through Mob::messageClass() (the real
//     superclass fallback).
//   * Java's CatalogTab.currentItemIdx (public static, written by MenuPane) is
//     reached through catalogItemIdx()/catalogItemIdx(int).
//   * The Badges tab uses the real BadgesList/BadgesGrid (local/global split
//     with the two RedButtons when a hero exists).
//   * AlchemyTab's title is the real IconTitle; PixelScene::renderTextBlock
//     returns BitmapText in this tree, and ui::RenderedTextBlock is used where
//     token layout is needed.
//   * INSTANCE is a raw pointer like Java's static reference; hide() and the
//     destructor clear it (port safety addition -- Java relies on the next
//     constructor's null check and GC).
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTabbed.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndJournal : public WndTabbed {
public:
	// Java: public static final int WIDTH_P = 126; HEIGHT_P = 180;
	// WIDTH_L = 216; HEIGHT_L = 130.
	static constexpr int WIDTH_P = 126;
	static constexpr int HEIGHT_P = 180;
	static constexpr int WIDTH_L = 216;
	static constexpr int HEIGHT_L = 130;

	// Java binary name (SPD_REGISTER_WINDOW / makeRestorableWindow key).
	static constexpr const char* JAVA_NAME =
	    "com.shatteredpixel.shatteredpixeldungeon.windows.WndJournal";

	WndJournal();
	~WndJournal() override;

	void destroy() override;
	void offset(int xOffset, int yOffset);
	void hide() override;

	// Java: public static int last_index = 0;
	static int last_index;

	// PORT ADDITION for JournalScene: Java constructs one of the nested tab
	// classes directly (WndJournal.BadgesTab etc.), but in C++ their
	// definitions are private to WndJournal.cpp. This factory creates and
	// init()s the tab for `index` (0 badges, 1 catalog, 2 guide, 3 alchemy),
	// adds it to `parent` FIRST, then lays it out at the given rect (Java's
	// JournalScene order: add(tab) before setRect(), because layout() needs
	// the camera inherited from the scene), and runs the updateList() that
	// JournalScene calls after setRect for the catalog and guide tabs.
	static spd::Ref<watabou::noosa::ui::Component> createSceneTab(
		watabou::noosa::Group& parent, int index, float x, float y, float width,
		float height);

	// PORT ADDITION for AlchemyScene: Java keeps a WndJournal.AlchemyTab and
	// calls its updateList() after crafting (:652-654, :730-732, :853-855).
	// The tab's body lives in WndJournal.cpp, so the call is forwarded here
	// (the createSceneTab pattern). `tab` must be an AlchemyTab.
	static void updateAlchemyTab(watabou::noosa::ui::Component& tab);

	// Java: WndJournal.CatalogTab.currentItemIdx is a public static field that
	// MenuPane's journal button writes before opening the window
	// (MenuPane.java:294). CatalogTab's body lives in WndJournal.cpp, so the
	// access is forwarded here (the createSceneTab pattern).
	static int catalogItemIdx();
	static void catalogItemIdx(int index);

	// Java: WndJournal.AlchemyTab.currentPageIdx, written by DocumentPage on
	// pickup (DocumentPage.java:58-60).
	static int alchemyPageIdx();
	static void alchemyPageIdx(int index);

	// PORT ADDITION: Java builds CatalogTab's second icon inline
	// (WndJournal.java:811-814): a small Image over Assets.Sprites.ITEM_ICONS
	// framed by ItemSpriteSheet.Icons.film. CatalogTab's body is private to
	// WndJournal.cpp, so the construction is forwarded here for the window
	// atlas test. Returns null when there is no icon frame to draw.
	static spd::Ref<watabou::noosa::Image> catalogSecondIcon(int icon);

	// Java: WndJournal.BadgesTab.global is a public static field that
	// PixelScene::showBadge writes to select the this-run/overall badge tab
	// (PixelScene.java:403). BadgesTab's body lives in WndJournal.cpp, so the
	// access is forwarded here like catalogItemIdx.
	static bool badgesTabGlobal();
	static void badgesTabGlobal(bool global);

	// Java makes every tab but NotesTab public.
	class GuideTab;
	class AlchemyTab;
	class CatalogTab;
	class BadgesTab;

private:
	class NotesTab;
	class JournalKeyListener;

	// Java: private static final int ITEM_HEIGHT = 18.
	static constexpr int ITEM_HEIGHT = 18;

	spd::Ref<watabou::input::KeyEvent::Listener> journalListener_;
	spd::Ref<GuideTab> guideTab;
	spd::Ref<AlchemyTab> alchemyTab;
	spd::Ref<NotesTab> notesTab;
	spd::Ref<CatalogTab> catalogTab;
	spd::Ref<BadgesTab> badgesTab;

	static WndJournal* INSTANCE;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
