// SPD-MCU -- port of ScrollOfMetamorphosis$WndMetamorphReplace.
// See WndMetamorphReplace.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndMetamorphReplace.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfMetamorphosis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TalentsPane.h"
#include "game/com/watabou/utils/Random.h"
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

using actors::hero::HeroClass;
using actors::hero::Talent;

const char* const kScrollOfMetamorphosisName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfMetamorphosis";

// Java: IconTitle( curItem ) -- a null curItem is the NPE Java hits.
spd::Ref<items::Item> requireCurItem(const char* where) {
	const spd::Ref<items::Item> cur =
		exotic::ScrollOfMetamorphosis::currentItem();
	if (cur == nullptr) {
		spd::throwJavaException(
			"NullPointerException", "%s: curItem is null (Java NPE'd)", where);
	}
	return cur;
}

// Java: Random.element(clsTalentsAtTier) over a non-empty set. The port's
// Random::element takes a std::vector, so the ArrayList snapshot is converted.
Talent randomTalent(const spd::ArrayList<Talent>& talents) {
	const std::vector<Talent> list = talents.toArray();
	return *watabou::utils::Random::element(list);
}

// Port-only saved state of the (talent, tier) constructor: Java's no-arg
// restore constructor reads these from INSTANCE, but the port destroys the
// original window with its scene before PixelScene::restoreWindows() runs.
// Snapshotting them keeps the restore data alive past that teardown.
struct MetamorphSavedState {
	bool valid = false;
	Talent replacing = Talent::HEARTY_MEAL;
	int32_t tier = 0;
	spd::LinkedHashMap<Talent, int32_t> replaceOptions;
};

MetamorphSavedState& metamorphSavedState() {
	static MetamorphSavedState state;
	return state;
}

}  // namespace

// Java (:176).
WndMetamorphReplace* WndMetamorphReplace::INSTANCE = nullptr;

// Java (:183-195): the restore constructor.
WndMetamorphReplace::WndMetamorphReplace() : ui::Window() {
	MetamorphSavedState& saved = metamorphSavedState();
	if (INSTANCE != nullptr) {
		replacing = INSTANCE->replacing;
		tier = INSTANCE->tier;
		replaceOptions = INSTANCE->replaceOptions;
	} else if (saved.valid) {
		// Port-only: the original window was destroyed with its scene (the
		// destructor clears INSTANCE), so read the snapshot the
		// (talent, tier) constructor left behind.
		replacing = saved.replacing;
		tier = saved.tier;
		replaceOptions = saved.replaceOptions;
	} else {
		hide();
		return;
	}
	INSTANCE = this;
	setup(replacing, tier, replaceOptions);
}

// Java (:197-237).
WndMetamorphReplace::WndMetamorphReplace(Talent replacingArg, int32_t tierArg)
	: ui::Window() {
	// Java: if (!identifiedByUse && curItem instanceof ScrollOfMetamorphosis)
	//     curItem.detach(curUser.belongings.backpack);
	const spd::Ref<items::Item> cur =
		exotic::ScrollOfMetamorphosis::currentItem();
	if (!exotic::ScrollOfMetamorphosis::identifiedByUseNow() &&
	    cur != nullptr && cur->isInstanceOf(kScrollOfMetamorphosisName)) {
		actors::hero::Hero* const user =
			exotic::ScrollOfMetamorphosis::currentUser();
		if (user == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"WndMetamorphReplace: curUser is null (Java NPE'd at "
				"curUser.belongings)");
		}
		cur->detach(&user->belongings.backpack);
	}
	exotic::ScrollOfMetamorphosis::clearIdentifiedByUse();

	INSTANCE = this;

	replacing = replacingArg;
	tier = tierArg;

	// Java: LinkedHashMap<Talent, Integer> options = new LinkedHashMap<>();
	// Set<Talent> curTalentsAtTier =
	//     Dungeon.hero.talents.get(tier-1).keySet();
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"WndMetamorphReplace: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.talents)");
	}
	spd::LinkedHashMap<Talent, int32_t> options;
	const spd::ArrayList<Talent> curTalentsAtTier =
		Dungeon::hero->talents.get(tier - 1).keySet();

	// Java: for (HeroClass cls : HeroClass.values())
	for (int32_t i = 0; i < actors::hero::HERO_CLASS_COUNT; ++i) {
		const HeroClass cls = static_cast<HeroClass>(i);

		// Java: ArrayList<LinkedHashMap<Talent, Integer>> clsTalents =
		//     new ArrayList<>();
		// Talent.initClassTalents(cls, clsTalents);
		spd::ArrayList<spd::LinkedHashMap<Talent, int32_t>> clsTalents;
		talent::initClassTalents(cls, clsTalents);

		// Java: Set<Talent> clsTalentsAtTier =
		//     clsTalents.get(tier-1).keySet(); -- a LIVE view in Java. The
		// port's keySet() returns a snapshot, so removals go through the map.
		spd::LinkedHashMap<Talent, int32_t>& clsTier =
			clsTalents.get(tier - 1);
		const spd::ArrayList<Talent> clsTalentsAtTier = clsTier.keySet();

		// Java: boolean replacingIsInSet = false;
		bool replacingIsInSet = false;
		for (const Talent t : clsTalentsAtTier) {
			if (t == replacing) {
				replacingIsInSet = true;
				break;
			}
			if (curTalentsAtTier.contains(t)) {
				clsTier.remove(t);
			}
		}

		// Java: if (!replacingIsInSet && !clsTalentsAtTier.isEmpty())
		//     options.put(Random.element(clsTalentsAtTier),
		//                 Dungeon.hero.pointsInTalent(replacing));
		if (!replacingIsInSet && !clsTier.isEmpty()) {
			options.put(randomTalent(clsTier.keySet()),
			             Dungeon::hero->pointsInTalent(replacing));
		}
	}

	replaceOptions = options;
	// Port-only snapshot for PixelScene::restoreWindows(), which rebuilds
	// through the no-arg constructor after this window's scene was torn down.
	MetamorphSavedState& saved = metamorphSavedState();
	saved.valid = true;
	saved.replacing = replacing;
	saved.tier = tier;
	saved.replaceOptions = options;
	setup(replacing, tier, options);
}

// Java (:266-272): super.hide(); if (INSTANCE == this) INSTANCE = null.
// The port clears first because Window::hide() may drop the last reference.
WndMetamorphReplace::~WndMetamorphReplace() {
	if (INSTANCE == this) {
		INSTANCE = nullptr;
	}
}

void WndMetamorphReplace::hide() {
	if (INSTANCE == this) {
		INSTANCE = nullptr;
	}
	// Java only clears INSTANCE; the port's snapshot follows it so a closed
	// window is never restored.
	clearSaved();
	ui::Window::hide();
}

// Port-only; see the header. The destructor deliberately does NOT call this:
// a window destroyed by its scene's teardown must keep the snapshot for
// PixelScene::restoreWindows().
void WndMetamorphReplace::clearSaved() {
	metamorphSavedState() = MetamorphSavedState{};
}

// Java (:274-281).
void WndMetamorphReplace::onBackPressed() {
	const spd::Ref<items::Item> cur =
		exotic::ScrollOfMetamorphosis::currentItem();
	if (cur != nullptr && cur->isInstanceOf(kScrollOfMetamorphosisName)) {
		static_cast<exotic::ScrollOfMetamorphosis*>(cur.get())
			->confirmCancelation(this, false);
	} else {
		ui::Window::onBackPressed();
	}
}

// Java (:239-264).
void WndMetamorphReplace::setup(
	Talent /*replacing*/, int32_t tierArg,
	const spd::LinkedHashMap<Talent, int32_t>& options) {
	float top = 0;

	// Java: IconTitle title = new IconTitle( curItem );
	//         title.color( TITLE_COLOR ); title.setRect(0, 0, 120, 0);
	const spd::Ref<IconTitle> title = spd::makeRef<IconTitle>(
		requireCurItem("WndMetamorphReplace::setup"));
	title->color(TITLE_COLOR);
	title->setRect(0, 0, 120, 0);
	add(title);

	top = title->bottom() + 2;

	// Java: RenderedTextBlock text = PixelScene.renderTextBlock(
	//     Messages.get(ScrollOfMetamorphosis.class, "replace_desc"), 6);
	//     text.maxWidth(120); text.setPos(0, top);
	const spd::Ref<ui::RenderedTextBlock> text =
		spd::makeRef<ui::RenderedTextBlock>(
			messages::Messages::get(
				exotic::ScrollOfMetamorphosis::staticMessageClass(),
				"replace_desc")
				.str(),
			6);
	text->maxWidth(120);
	text->setPos(0, top);
	add(text);

	top = text->bottom() + 2;

	// Java: TalentsPane.TalentTierPane optionsPane =
	//     new TalentsPane.TalentTierPane(replaceOptions, tier,
	//                                   TalentButton.Mode.METAMORPH_REPLACE);
	const spd::Ref<ui::TalentsPane::TalentTierPane> optionsPane =
		spd::makeRef<ui::TalentsPane::TalentTierPane>(
			options, tierArg, ui::TalentButton::Mode::METAMORPH_REPLACE);
	add(optionsPane);
	optionsPane->init();
	optionsPane->title->text(" ");
	optionsPane->setPos(0, top);
	optionsPane->setSize(120, optionsPane->height());
	resize(static_cast<int>(optionsPane->width()),
	       static_cast<int>(optionsPane->bottom()));
	resize(120, static_cast<int>(optionsPane->bottom()));
}

namespace {

const bool kRegisteredWndMetamorphReplace =
	SPD_REGISTER_WINDOW(WndMetamorphReplace::JAVA_NAME, WndMetamorphReplace);

}  // namespace

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
