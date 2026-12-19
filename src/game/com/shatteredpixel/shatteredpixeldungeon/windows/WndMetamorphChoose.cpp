// SPD-MCU -- port of ScrollOfMetamorphosis$WndMetamorphChoose.
// See WndMetamorphChoose.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndMetamorphChoose.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfMetamorphosis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/IconTitle.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

namespace exotic = items::scrolls::exotic;
namespace talent = actors::hero::talent;

const char* const kScrollOfMetamorphosisName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfMetamorphosis";

// Java: IconTitle( curItem ) -- a null curItem is the NPE Java hits.
spd::Ref<items::Item> requireCurItem(const char* where) {
	const spd::Ref<items::Item> cur = exotic::ScrollOfMetamorphosis::currentItem();
	if (cur == nullptr) {
		spd::throwJavaException(
			"NullPointerException", "%s: curItem is null (Java NPE'd)", where);
	}
	return cur;
}

// Java: ((ScrollOfMetamorphosis) curItem) ...
exotic::ScrollOfMetamorphosis& requireCurScroll(const char* where) {
	const spd::Ref<items::Item> cur = requireCurItem(where);
	if (!cur->isInstanceOf(kScrollOfMetamorphosisName)) {
		spd::throwJavaException(
			"ClassCastException",
			"%s: curItem is %s, not ScrollOfMetamorphosis", where,
			cur->javaClassName());
	}
	return static_cast<exotic::ScrollOfMetamorphosis&>(*cur);
}

}  // namespace

// Java (:109).
WndMetamorphChoose* WndMetamorphChoose::INSTANCE = nullptr;

// Java (:113-149).
WndMetamorphChoose::WndMetamorphChoose() : ui::Window() {
	INSTANCE = this;

	float top = 0;

	// Java: IconTitle title = new IconTitle( curItem );
	//         title.color( TITLE_COLOR ); title.setRect(0, 0, 120, 0);
	const spd::Ref<IconTitle> title = spd::makeRef<IconTitle>(
		requireCurItem("WndMetamorphChoose"));
	title->color(TITLE_COLOR);
	title->setRect(0, 0, 120, 0);
	add(title);

	top = title->bottom() + 2;

	// Java: RenderedTextBlock text = PixelScene.renderTextBlock(
	//     Messages.get(ScrollOfMetamorphosis.class, "choose_desc"), 6);
	//     text.maxWidth(120); text.setPos(0, top);
	const spd::Ref<ui::RenderedTextBlock> text =
		spd::makeRef<ui::RenderedTextBlock>(
			messages::Messages::get(
				exotic::ScrollOfMetamorphosis::staticMessageClass(),
				"choose_desc")
				.str(),
			6);
	text->maxWidth(120);
	text->setPos(0, top);
	add(text);

	top = text->bottom() + 2;

	// Java: ArrayList<LinkedHashMap<Talent, Integer>> talents = new
	//     ArrayList<>();
	// Talent.initClassTalents(Dungeon.hero.heroClass, talents,
	//     Dungeon.hero.metamorphedTalents);
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"WndMetamorphChoose: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.heroClass)");
	}
	spd::ArrayList<spd::LinkedHashMap<actors::hero::Talent, int32_t>> talents;
	talent::initClassTalents(Dungeon::hero->heroClass, talents,
	                         Dungeon::hero->metamorphedTalents);

	// Java: for (LinkedHashMap<Talent, Integer> tier : talents)
	//     for (Talent talent : tier.keySet())
	//         tier.put(talent, Dungeon.hero.pointsInTalent(talent));
	for (spd::LinkedHashMap<actors::hero::Talent, int32_t>& tier : talents) {
		// keySet() is a snapshot in this port, so updating the map while
		// iterating it is exactly Java's safe put-on-existing-key.
		for (const actors::hero::Talent t : tier.keySet()) {
			tier.put(t, Dungeon::hero->pointsInTalent(t));
		}
	}

	// Java: pane = new TalentsPane(TalentButton.Mode.METAMORPH_CHOOSE, talents);
	pane = spd::makeRef<ui::TalentsPane>(
		ui::TalentButton::Mode::METAMORPH_CHOOSE, talents);
	pane->init();
	add(pane);

	pane->setPos(0, top);
	pane->setSize(120, pane->content()->height());
	resize(static_cast<int>(pane->width()),
	       static_cast<int>(pane->bottom()));
	pane->setPos(0, top);
}

// Java (:151-155).
WndMetamorphChoose::~WndMetamorphChoose() {
	if (INSTANCE == this) {
		INSTANCE = nullptr;
	}
}

// Java (:151-155): super.hide(); INSTANCE = null. The port clears first
// because Window::hide() may drop the last owning reference.
void WndMetamorphChoose::hide() {
	if (INSTANCE == this) {
		INSTANCE = nullptr;
	}
	ui::Window::hide();
}

// Java (:157-165).
void WndMetamorphChoose::onBackPressed() {
	if (exotic::ScrollOfMetamorphosis::identifiedByUseNow()) {
		requireCurScroll("WndMetamorphChoose::onBackPressed")
			.confirmCancelation(this, true);
	} else {
		ui::Window::onBackPressed();
	}
}

// Java (:167-171): super.offset(...); pane.setPos(pane.left(), pane.top()).
void WndMetamorphChoose::offset(int dx, int dy) {
	ui::Window::offset(dx, dy);
	if (pane != nullptr) {
		pane->setPos(pane->left(), pane->top());  // triggers layout
	}
}

namespace {

const bool kRegisteredWndMetamorphChoose =
	SPD_REGISTER_WINDOW(WndMetamorphChoose::JAVA_NAME, WndMetamorphChoose);

}  // namespace

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
