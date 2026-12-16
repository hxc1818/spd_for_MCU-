// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndJournal (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndJournal.java
//
// WHAT THIS IS: the journal window -- five tabs: Notes, Guide, Alchemy, Catalog
// and Badges, each a scrolling view over the Document/Catalog/Bestiary/Notes
// data.
//
// PORT NOTES / SEAMS
//   * The Guide tab is fully ported (ScrollingListPane + Document text); page
//     sprites are not representable (pageSprite() is not declared), so its
//     list items have no icon.
//   * The Alchemy tab keeps the page buttons, page title/body and scrolling;
//     QuickRecipe is not ported, so the recipe grid is a TODO.
//   * The Notes tab keeps the grid headers; Notes' record icon() is a loud
//     stub and CustomNoteButton is not ported, so record entries are a TODO.
//   * The Catalog tab keeps the four category buttons and the summary
//     headers; the per-entry grid items need Reflection/ItemSprite creation
//     and are a TODO. Bestiary entries are a TODO for the same reason.
//   * The Badges tab is a title/message shell: BadgesList/BadgesGrid are not
//     ported.
//   * IconTitle is not ported (TextTitleBar stands in) and RenderedTextBlock
//     is replaced by BitmapText.
//   * INSTANCE is a raw pointer like Java's static reference; hide() clears it
//     (port safety addition -- Java relies on the next constructor's null
//     check and GC).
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

	WndJournal();

	void offset(int xOffset, int yOffset);
	void hide() override;

	// Java: public static int last_index = 0;
	static int last_index;

private:
	class GuideTab;
	class AlchemyTab;
	class NotesTab;
	class CatalogTab;
	class BadgesTab;

	// Java: private static final int ITEM_HEIGHT = 18.
	static constexpr int ITEM_HEIGHT = 18;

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
