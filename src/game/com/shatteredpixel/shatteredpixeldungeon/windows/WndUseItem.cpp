// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndUseItem.
// See WndUseItem.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndUseItem.h"

#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ItemJournalButton.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

// Java: public WndUseItem( final Window owner, final Item item )
WndUseItem::WndUseItem(ui::Window* ownerArg, spd::Ref<items::Item> itemArg)
    : WndInfoItem(itemArg, true), owner(ownerArg), item(std::move(itemArg)) {
	// Java: float y = height;
	float y = static_cast<float>(height());

	actors::hero::Hero* hero = Dungeon::hero.get();
	// Java: if (Dungeon.hero.isAlive() && Dungeon.hero.belongings.contains(item))
	if (hero != nullptr && hero->isAlive() &&
	    hero->belongings.contains(item.get())) {
		// Java: y += GAP;
		y += BUTTON_GAP;

		// Java: for (final String action : item.actions(Dungeon.hero))
		const spd::ArrayList<spd::String> actions = item->actions(hero);
		std::vector<spd::Ref<ui::RedButton>> buttons;
		for (const spd::String& action : actions) {
			spd::Ref<ui::RedButton> btn = ui::RedButton::create(
			    item->actionName(action, hero).str(), 8);

			btn->setOnClick([this, action]() {
				// See the header: Java hides first, the port hides last.
				actors::hero::Hero* clickHero = Dungeon::hero.get();
				if (clickHero != nullptr && clickHero->isAlive() &&
				    clickHero->belongings.contains(item.get())) {
					item->execute(clickHero, action);
				}
				items::Item::updateQuickslot();

				// Java: if (action.equals(item.defaultAction())
				//           && item.usesTargeting && owner == null)
				//           InventoryPane.useTargeting();
				if (action == item->defaultAction() &&
				    item->usesTargeting && owner == nullptr) {
					// TODO(InventoryPane): InventoryPane.useTargeting().
				}

				if (owner != nullptr && owner->parent != nullptr) {
					owner->hide();
				}
				hide();
			});

			// Java: btn.setSize(btn.reqWidth(), BUTTON_HEIGHT);
			btn->setSize(btn->reqWidth(), BUTTON_HEIGHT);
			buttons.push_back(btn);
			add(btn);

			// Java: if (action.equals(item.defaultAction()))
			//           btn.textColor(TITLE_COLOR);
			if (action == item->defaultAction()) {
				btn->textColor(TITLE_COLOR);
			}
		}

		// Java: y = layoutButtons(buttons, width, y);
		y = layoutButtons(buttons, static_cast<float>(width()), y);

		// Java: ItemJournalButton btn = new ItemJournalButton(item, this);
		//       btn.setRect(width - 16, 0, 16, 16); add(btn);
		spd::Ref<ui::ItemJournalButton> journalButton =
		    spd::makeRef<ui::ItemJournalButton>(item, this);
		journalButton->setRect(static_cast<float>(width()) - 16.0f, 0.0f, 16.0f,
		                       16.0f);
		add(journalButton);
	}

	// Java: resize( width, (int)(y) );
	resize(width(), static_cast<int>(y));
}

// Port-only hook kept for a faithful per-action shape; the constructor above
// inlines Java's anonymous button body because it captures `action`.
void WndUseItem::addActionButton(const spd::String& action) {
	(void)action;
}

// Java: private static float layoutButtons(ArrayList<RedButton> buttons,
//                                          float width, float y)
float WndUseItem::layoutButtons(
    std::vector<spd::Ref<ui::RedButton>>& buttons, float widthArg, float y) {
	// Java: ArrayList<RedButton> curRow = new ArrayList<>();
	std::vector<spd::Ref<ui::RedButton>> curRow;
	// Java: float widthLeftThisRow = width;
	float widthLeftThisRow = widthArg;

	// Java: while( !buttons.isEmpty() )
	while (!buttons.empty()) {
		// Java: RedButton btn = buttons.get(0);
		spd::Ref<ui::RedButton> btn = buttons.front();

		// Java: widthLeftThisRow -= btn.width();
		widthLeftThisRow -= btn->width();
		if (curRow.empty()) {
			curRow.push_back(btn);
			buttons.erase(buttons.begin());
		} else {
			// Java: widthLeftThisRow -= 1;
			widthLeftThisRow -= 1.0f;
			if (widthLeftThisRow >= 0) {
				curRow.push_back(btn);
				buttons.erase(buttons.begin());
			}
		}

		// Java: if (buttons.isEmpty() || widthLeftThisRow <= 0
		//           || curRow.size() >= 3)
		if (buttons.empty() || widthLeftThisRow <= 0.0f ||
		    curRow.size() >= 3) {
			// Java: widthLeftThisRow = width - (curRow.size()-1);
			widthLeftThisRow =
			    widthArg - static_cast<float>(curRow.size() - 1);
			for (const spd::Ref<ui::RedButton>& b : curRow) {
				widthLeftThisRow -= b->width();
			}

			// Java: while (widthLeftThisRow > 0)
			while (widthLeftThisRow > 0.0f) {
				// Java: ArrayList<RedButton> shortest = new ArrayList<>();
				//       RedButton secondShortest = null;
				std::vector<spd::Ref<ui::RedButton>> shortest;
				spd::Ref<ui::RedButton> secondShortest = nullptr;

				for (const spd::Ref<ui::RedButton>& b : curRow) {
					if (shortest.empty()) {
						shortest.push_back(b);
					} else {
						if (b->width() < shortest[0]->width()) {
							secondShortest = shortest[0];
							shortest.clear();
							shortest.push_back(b);
						} else if (b->width() == shortest[0]->width()) {
							shortest.push_back(b);
						} else if (secondShortest == nullptr ||
						           secondShortest->width() > b->width()) {
							secondShortest = b;
						}
					}
				}

				// Java: float widthToGrow;
				float widthToGrow = 0.0f;

				if (secondShortest == nullptr) {
					// Java: widthToGrow = widthLeftThisRow / shortest.size();
					//       widthLeftThisRow = 0;
					widthToGrow =
					    widthLeftThisRow /
					    static_cast<float>(shortest.size());
					widthLeftThisRow = 0.0f;
				} else {
					// Java: widthToGrow =
					//           secondShortest.width() - shortest.get(0).width();
					widthToGrow =
					    secondShortest->width() - shortest[0]->width();
					// Java: if ((widthToGrow * shortest.size()) >=
					//            widthLeftThisRow) {
					//           widthToGrow = widthLeftThisRow / shortest.size();
					//           widthLeftThisRow = 0;
					//       } else {
					//           widthLeftThisRow -= widthToGrow * shortest.size();
					//       }
					if ((widthToGrow *
					     static_cast<float>(shortest.size())) >=
					    widthLeftThisRow) {
						widthToGrow =
						    widthLeftThisRow /
						    static_cast<float>(shortest.size());
						widthLeftThisRow = 0.0f;
					} else {
						widthLeftThisRow -=
						    widthToGrow *
						    static_cast<float>(shortest.size());
					}
				}

				// Java: for (RedButton toGrow : shortest)
				//           toGrow.setRect(0, 0, toGrow.width()+widthToGrow,
				//                          toGrow.height());
				for (const spd::Ref<ui::RedButton>& toGrow : shortest) {
					toGrow->setRect(0.0f, 0.0f,
					                toGrow->width() + widthToGrow,
					                toGrow->height());
				}
			}

			// Java: float x = 0;
			float x = 0.0f;
			for (const spd::Ref<ui::RedButton>& b : curRow) {
				// Java: b.setRect(x, y, b.width(), b.height());
				b->setRect(x, y, b->width(), b->height());
				x += b->width() + 1.0f;
			}

			// Java: y += BUTTON_HEIGHT+1;
			y += BUTTON_HEIGHT + 1.0f;
			// Java: widthLeftThisRow = width;
			widthLeftThisRow = widthArg;
			// Java: curRow.clear();
			curRow.clear();
		}
	}

	// Java: return y - 1;
	return y - 1.0f;
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
