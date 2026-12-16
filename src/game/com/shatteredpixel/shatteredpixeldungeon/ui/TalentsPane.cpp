// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.TalentsPane.
// See TalentsPane.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TalentsPane.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/Ratmogrify.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/IconButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/TextureFilm.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

namespace {

using spd::game::com::watabou::noosa::Bitmap;
using spd::game::com::watabou::noosa::Image;
using spd::game::com::watabou::noosa::Texture;
using spd::game::com::watabou::noosa::TextureFilm;

// Java Math.PI is a double; the random-button tint math is double in Java.
constexpr double PI = 3.14159265358979323846;

// TalentsPane's Messages identity (Java TalentsPane.class). There is no RTTI,
// so the binary name and superclass chain are spelled out (see Messages.h).
const messages::MessageClass* talentsPaneMessageClass() {
	static const messages::MessageClass kTalentsPane{
	    "com.shatteredpixel.shatteredpixeldungeon.ui.TalentsPane", nullptr};
	return &kTalentsPane;
}

// Java: Dungeon.hero.talents -- asserted exactly where Java NPEs.
spd::ArrayList<spd::LinkedHashMap<actors::hero::Talent, int32_t>>&
requireHeroTalents() {
	SPD_ASSERT(Dungeon::hero != nullptr, "TalentsPane: Dungeon.hero is null");
	return Dungeon::hero->talents;
}

// Ratmogrify's binary name; `instanceof Ratmogrify` without RTTI.
const char* const kRatmogrifyClassName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
    "Ratmogrify";

// Java: new Speck().image( Speck.STAR ).
//
// The real effects/specks.png loads through Texture::get when the HAL asset
// loader is installed; the 128x8 placeholder keeps the real sheet's dimensions
// and Speck.STAR is frame 1 of its 7x7 grid headlessly. Speck itself is not
// constructed here: its static TextureFilm is built once from the first Speck,
// so it cannot see a placeholder either.
spd::Ref<Image> starImage() {
	static spd::Ref<Texture> specksAtlas =
	    Texture::get(Assets::Effects::SPECKS);
	static spd::Ref<Texture> specksFallback;
	static spd::Ref<TextureFilm> specksFilm;
	if (specksAtlas == nullptr && specksFallback == nullptr) {
		specksFallback = spd::makeRef<Texture>(
		    spd::makeRef<Bitmap>(128, 8, 0xFF808080u));
	}
	const spd::Ref<Texture>& atlas =
	    specksAtlas != nullptr ? specksAtlas : specksFallback;
	if (specksFilm == nullptr) {
		specksFilm = spd::makeRef<TextureFilm>(atlas, 7, 7);
	}

	spd::Ref<Image> star = spd::makeRef<Image>(atlas);
	const watabou::utils::RectF* frameRect =
	    specksFilm->get(effects::Speck::STAR);
	if (frameRect != nullptr) star->frame(*frameRect);
	return star;
}

}  // namespace

// Java: public TalentsPane( TalentButton.Mode mode ) {
//     this( mode, Dungeon.hero.talents ); }
TalentsPane::TalentsPane(TalentButton::Mode mode)
    : TalentsPane(mode, requireHeroTalents()) {}

// Java: public TalentsPane( TalentButton.Mode mode,
//     ArrayList<LinkedHashMap<Talent, Integer>> talents )
TalentsPane::TalentsPane(
    TalentButton::Mode mode,
    const spd::ArrayList<spd::LinkedHashMap<actors::hero::Talent, int32_t>>&
        talents)
    : ScrollPane(spd::makeRef<watabou::noosa::ui::Component>()) {
	actors::hero::Hero* hero = Dungeon::hero.get();

	// Java: Ratmogrify.useRatroicEnergy =
	//     Dungeon.hero != null && Dungeon.hero.armorAbility instanceof Ratmogrify;
	// No RTTI: the exact binary class name stands in for instanceof.
	actors::hero::abilities::Ratmogrify::useRatroicEnergy = false;
	if (hero != nullptr && hero->armorAbility != nullptr) {
		actors::hero::abilities::Ratmogrify::useRatroicEnergy =
		    std::strcmp(hero->armorAbility->javaClassName(),
		                kRatmogrifyClassName) == 0;
	}

	int tiersAvailable = 1;

	if (mode == TalentButton::Mode::INFO) {
		using Badges = shatteredpixeldungeon::Badges;
		if (!Badges::isUnlocked(Badges::Badge::LEVEL_REACHED_1)) {
			tiersAvailable = 1;
		} else if (!Badges::isUnlocked(Badges::Badge::LEVEL_REACHED_2) ||
		           !Badges::isUnlocked(Badges::Badge::BOSS_SLAIN_2)) {
			tiersAvailable = 2;
		} else if (!Badges::isUnlocked(Badges::Badge::BOSS_SLAIN_4)) {
			tiersAvailable = 3;
		} else {
			tiersAvailable = actors::hero::talent::MAX_TALENT_TIERS;
		}
	} else {
		SPD_ASSERT(hero != nullptr, "TalentsPane: Dungeon.hero is null");
		while (tiersAvailable < actors::hero::talent::MAX_TALENT_TIERS &&
		       hero->lvl + 1 >=
		           actors::hero::talent::TALENT_TIER_LEVEL_THRESHOLDS
		               [tiersAvailable + 1]) {
			tiersAvailable++;
		}
		if (tiersAvailable > 2 &&
		    hero->subClass == actors::hero::HeroSubClass::NONE) {
			tiersAvailable = 2;
		} else if (tiersAvailable > 3 && hero->armorAbility == nullptr) {
			tiersAvailable = 3;
		}
	}

	tiersAvailable = std::min(tiersAvailable, talents.size());

	for (int i = 0; i < std::min(tiersAvailable, talents.size()); i++) {
		if (talents.get(i).isEmpty()) continue;

		// Java shadows the `sep` field with a local of the same name in this
		// loop; the local is `sepLine` here.
		auto pane = spd::makeRef<TalentTierPane>(talents.get(i), i + 1, mode);
		panes.add(pane);
		content_->add(pane);

		auto sepLine = spd::makeRef<watabou::noosa::ColorBlock>(
		    0, 1, static_cast<int>(0xFF000000u));
		separators.add(sepLine);
		content_->add(sepLine);
	}

	sep = spd::makeRef<watabou::noosa::ColorBlock>(
	    0, 1, static_cast<int>(0xFF000000u));
	content_->add(sep);

	blocker = spd::makeRef<watabou::noosa::ColorBlock>(
	    0, 0, static_cast<int>(0xFF222222u));
	content_->add(blocker);

	if (tiersAvailable == 1) {
		blockText = spd::makeRef<RenderedTextBlock>(
		    messages::Messages::get(talentsPaneMessageClass(), "unlock_tier2")
		        .str(),
		    6);
		content_->add(blockText);
	} else if (tiersAvailable == 2) {
		blockText = spd::makeRef<RenderedTextBlock>(
		    messages::Messages::get(talentsPaneMessageClass(), "unlock_tier3")
		        .str(),
		    6);
		content_->add(blockText);
	} else if (tiersAvailable == 3) {
		blockText = spd::makeRef<RenderedTextBlock>(
		    messages::Messages::get(talentsPaneMessageClass(), "unlock_tier4")
		        .str(),
		    6);
		content_->add(blockText);
	} else {
		blockText = nullptr;
	}

	for (int i = panes.size() - 1; i >= 0; i--) {
		content_->bringToFront(panes.get(i).get());
	}
}

spd::Ref<TalentsPane> TalentsPane::create(TalentButton::Mode mode) {
	auto pane = spd::makeRef<TalentsPane>(mode);
	pane->init();
	return pane;
}

// Java: @Override protected void layout()
void TalentsPane::layout() {
	ScrollPane::layout();

	float top = 0;
	for (int i = 0; i < panes.size(); i++) {
		top += 2;
		panes.get(i)->setRect(x_, top, width_, 0);
		top = panes.get(i)->bottom();

		separators.get(i)->x = 0;
		separators.get(i)->y = top + 2;
		separators.get(i)->size(width_, 1);

		top += 3;
	}

	float bottom;
	if (blockText != nullptr) {
		bottom = std::max(height_, top + 20);

		blocker->x = 0;
		blocker->y = top;
		blocker->size(width_, bottom - top);

		blockText->maxWidth(static_cast<int>(width_));
		blockText->align(RenderedTextBlock::CENTER_ALIGN);
		blockText->setPos(
		    (width_ - blockText->width()) / 2.0f,
		    blocker->y + (bottom - blocker->y - blockText->height()) / 2.0f);
	} else {
		bottom = std::max(height_, top);

		blocker->visible = false;
	}

	content_->setSize(width_, bottom);
}

// ----------------------------------------------------------- TalentTierPane --

// Java's anonymous WndOptions inside the random button (:187-217).
class TalentsPane::TalentTierPane::RandomOptions
    : public windows::WndOptions {
public:
	explicit RandomOptions(TalentTierPane* pane)
	    : WndOptions(
	          // Java: Icons.SHUFFLE.get(). The enum has no methods in C++, so
	          // the free function is called with an explicit namespace
	          // qualifier (an unqualified `get` would find Group::get).
	          ui::get(Icons::SHUFFLE),
	          messages::Messages::get(talentsPaneMessageClass(), "random_title")
	              .str(),
	          messages::Messages::get(talentsPaneMessageClass(), "random_sure")
	              .str(),
	          std::vector<std::string>{
	              messages::Messages::get(talentsPaneMessageClass(), "random_yes")
	                  .str(),
	              messages::Messages::get(talentsPaneMessageClass(), "random_one")
	                  .str(),
	              messages::Messages::get(talentsPaneMessageClass(), "random_no")
	                  .str()}),
	      pane_(pane) {}

protected:
	// Java: @Override protected void onSelect(int index)
	void onSelect(int index) override {
		WndOptions::onSelect(index);

		// Java: if (TalentTierPane.this.parent == null) return;
		if (pane_->parent == nullptr) {
			return;
		}
		if (index == 0 || index == 1) {
			actors::hero::Hero* hero = Dungeon::hero.get();
			SPD_ASSERT(hero != nullptr,
			           "TalentsPane: Dungeon.hero is null");
			while (hero->talentPointsAvailable(pane_->tier) > 0) {
				// Java: Random.element(buttons). The port's
				// Random::element only takes std::vector, so index the
				// ArrayList directly (same uniform choice).
				spd::Ref<TalentButton> button = pane_->buttons.get(
				    watabou::utils::Random::Int(pane_->buttons.size()));
				if (hero->pointsInTalent(button->talent) <
				    actors::hero::talentMaxPoints(button->talent)) {
					button->upgradeTalent();
					if (index == 1) {
						break;
					}
				}
			}
			pane_->setupStars();
			pane_->layout();
		}
	}

private:
	TalentTierPane* pane_;
};

// Java's anonymous IconButton inside TalentTierPane (:185-227).
class TalentsPane::TalentTierPane::RandomButton : public IconButton {
public:
	static spd::Ref<RandomButton> create(TalentTierPane* pane) {
		auto button = spd::makeRef<RandomButton>(pane);
		button->init();
		return button;
	}

	explicit RandomButton(TalentTierPane* pane)
	    // Java: Icons.SHUFFLE.get(); see the qualifier note above.
	    : IconButton(ui::get(Icons::SHUFFLE)), pane_(pane) {}

protected:
	// Java: @Override protected void onClick()
	void onClick() override {
		IconButton::onClick();
		scenes::GameScene::show(spd::makeRef<RandomOptions>(pane_));
	}

	// Java: @Override public void update()
	void update() override {
		actors::hero::Hero* hero = Dungeon::hero.get();
		if (hero != nullptr && hero->lvl >= 3 &&
		    Statistics::qualifiedForRandomVictoryBadge) {
			const double angle =
			    1.5 * PI *
			    static_cast<double>(watabou::noosa::Game::timeTotal);
			if (icon_) {
				icon_->tint(1.0f, 1.0f, 1.0f,
				            static_cast<float>(std::abs(std::cos(angle) /
				                                        2.0)));
			}
		}
		IconButton::update();
	}

private:
	TalentTierPane* pane_;
};

// Java's anonymous TalentButton inside TalentTierPane (:234-243).
class TalentsPane::TalentTierPane::TierButton : public TalentButton {
public:
	TierButton(TalentTierPane* pane, int tier,
	           actors::hero::Talent talent, int points,
	           TalentButton::Mode mode)
	    : TalentButton(tier, talent, points, mode), pane_(pane) {}

	// Java: @Override public void upgradeTalent()
	void upgradeTalent() override {
		TalentButton::upgradeTalent();
		if (parent != nullptr) {
			pane_->setupStars();
			pane_->layout();
		}
	}

private:
	TalentTierPane* pane_;
};

// Java: public TalentTierPane(LinkedHashMap<Talent, Integer> talents,
//                             int tier, TalentButton.Mode mode)
TalentsPane::TalentTierPane::TalentTierPane(
    const spd::LinkedHashMap<actors::hero::Talent, int32_t>& talents, int tier,
    TalentButton::Mode mode)
    : tier(tier) {
	// Java: title = PixelScene.renderTextBlock(
	//     Messages.titleCase(Messages.get(TalentsPane.class, "tier", tier)), 9);
	// PixelScene.renderTextBlock returns BitmapText in this tree, so the
	// RenderedTextBlock is constructed directly (Toast's pattern).
	title = spd::makeRef<RenderedTextBlock>(
	    messages::Messages::titleCase(
	        messages::Messages::get(talentsPaneMessageClass(), "tier", tier))
	        .str(),
	    9);
	title->hardlight(Window::TITLE_COLOR);
	add(title);

	if (mode == TalentButton::Mode::UPGRADE) {
		setupStars();
		SPD_ASSERT(Dungeon::hero != nullptr,
		           "TalentsPane: Dungeon.hero is null");
		if (Dungeon::hero->talentPointsAvailable(tier) > 0) {
			random = RandomButton::create(this);
			add(random);
		}
	}

	for (actors::hero::Talent talentValue : talents.keySet()) {
		auto btn = spd::makeRef<TierButton>(this, tier, talentValue,
		                                   talents.get(talentValue), mode);
		btn->init();
		buttons.add(btn);
		add(btn);
	}
}

// Java: private void setupStars()
void TalentsPane::TalentTierPane::setupStars() {
	actors::hero::Hero* hero = Dungeon::hero.get();
	SPD_ASSERT(hero != nullptr, "TalentsPane: Dungeon.hero is null");

	if (!stars.isEmpty()) {
		for (spd::Ref<Image>& im : stars) {
			im->killAndErase();
		}
		stars.clear();
	}

	// Java: int totStars = Talent.tierLevelThresholds[tier+1]
	//         - Talent.tierLevelThresholds[tier]
	//         + Dungeon.hero.bonusTalentPoints(tier);
	const int totStars =
	    actors::hero::talent::TALENT_TIER_LEVEL_THRESHOLDS[tier + 1] -
	    actors::hero::talent::TALENT_TIER_LEVEL_THRESHOLDS[tier] +
	    hero->bonusTalentPoints(tier);
	const int openStars = hero->talentPointsAvailable(tier);
	const int usedStars = hero->talentPointsSpent(tier);
	for (int i = 0; i < totStars; i++) {
		spd::Ref<Image> im = starImage();
		stars.add(im);
		add(im);
		if (i >= openStars && i < (openStars + usedStars)) {
			im->tint(0.75f, 0.75f, 0.75f, 0.9f);
		} else if (i >= (openStars + usedStars)) {
			im->tint(0.0f, 0.0f, 0.0f, 0.9f);
		}
	}

	if (random != nullptr && openStars == 0) {
		random->killAndErase();
		random->destroy();
		random = nullptr;
	}
}

// Java: @Override protected void layout()
void TalentsPane::TalentTierPane::layout() {
	watabou::noosa::ui::Component::layout();

	const int regStars =
	    actors::hero::talent::TALENT_TIER_LEVEL_THRESHOLDS[tier + 1] -
	    actors::hero::talent::TALENT_TIER_LEVEL_THRESHOLDS[tier];

	float titleWidth = title->width();
	titleWidth += 2 + std::min(stars.size(), regStars) * 6;
	title->setPos(x_ + (width_ - titleWidth) / 2.0f, y_);

	float left = title->right() + 2;

	float starTop = title->top();
	if (regStars < stars.size()) starTop -= 2;

	int regStarsLeft = regStars;
	for (spd::Ref<Image>& star : stars) {
		star->x = left;
		star->y = starTop;
		scenes::PixelScene::align(star.get());
		left += 6;
		regStarsLeft--;
		if (regStarsLeft == 0) {
			starTop += 6;
			left = title->right() + 2;
		}
	}

	if (random != nullptr) {
		random->setRect(width_ - 16, y_ - 2, 16, 14);
	}

	const float gap = (width_ - buttons.size() * TalentButton::WIDTH) /
	                  static_cast<float>(buttons.size() + 1);
	left = x_ + gap;
	for (spd::Ref<TalentButton>& btn : buttons) {
		btn->setPos(left, title->bottom() + 4);
		scenes::PixelScene::align(btn.get());
		left += btn->width() + gap;
	}

	height_ = buttons.get(0)->bottom() - y_;
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
