// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.BadgesGrid.
// See BadgesGrid.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BadgesGrid.h"

#include <cmath>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BadgeBanner.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Button.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBadge.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

// Java: private static class BadgeButton extends Button (:100-159)
class BadgesGrid::BadgeButton : public Button {
public:
	static spd::Ref<BadgeButton> create(Badges::Badge badge, bool unlocked) {
		auto button = spd::makeRef<BadgeButton>(badge, unlocked);
		button->init();
		// Java constructor tail: setSize( icon.width(), icon.height() );
		// Java's width()/height() are the scaled visual size.
		button->setSize(button->icon->widthScaled(),
		                button->icon->heightScaled());
		return button;
	}

	// Java: public BadgeButton( Badges.Badge badge, boolean unlocked )
	BadgeButton(Badges::Badge badgeArg, bool unlockedArg)
	    : badge(badgeArg), unlocked(unlockedArg) {}

protected:
	// Java constructor: icon = BadgeBanner.image( badge.image );
	//   if (!unlocked) icon.brightness( 0.4f ); add( icon );
	void createChildren() override {
		Button::createChildren();
		if (badgeButtonInitialized_) return;
		badgeButtonInitialized_ = true;

		icon = effects::BadgeBanner::image(Badges::badgeImage(badge));
		if (!unlocked) icon->brightness(0.4f);
		add(icon);
	}

	// Java: @Override protected void layout()
	void layout() override {
		Button::layout();

		icon->x = x_ + (width_ - icon->widthScaled()) / 2.0f;
		icon->y = y_ + (height_ - icon->heightScaled()) / 2.0f;
	}

	// Java: @Override public void update()
	void update() override {
		Button::update();

		if (unlocked &&
		    watabou::utils::Random::Float() <
		        watabou::noosa::Game::elapsed * 0.1) {
			effects::BadgeBanner::highlight(*icon,
			                                Badges::badgeImage(badge));
		}
	}

	// Java: @Override protected void onPointerDown()
	void onPointerDown() override {
		icon->brightness(unlocked ? 1.5f : 0.6f);
		// Java: Sample.INSTANCE.play( Assets.Sounds.CLICK, 0.7f, 0.7f, 1.2f ).
		// The C++ Sample has one volume, not left/right, so the shared 0.7
		// becomes the volume and 1.2 the pitch.
		watabou::noosa::Sample::instance().play(Assets::Sounds::CLICK, 0.7f,
		                                       1.2f);
	}

	// Java: @Override protected void onPointerUp()
	void onPointerUp() override {
		icon->brightness(unlocked ? 1.0f : 0.4f);
	}

	// Java: @Override protected void onClick()
	void onClick() override {
		// Java: Game.scene().addToFront( new WndBadge( badge, unlocked ) ).
		// WndBadge is ported; GameScene::show is the port's addToFront path.
		scenes::GameScene::show(
		    spd::makeRef<windows::WndBadge>(badge, unlocked));
	}

private:
	// Java: private Badges.Badge badge; private boolean unlocked;
	//         private Image icon;
	Badges::Badge badge;
	bool unlocked = false;
	spd::Ref<watabou::noosa::Image> icon;
	bool badgeButtonInitialized_ = false;
};

// Java: public BadgesGrid( boolean global )
BadgesGrid::BadgesGrid(bool global) {
	for (Badges::Badge badge : Badges::filterReplacedBadges(global)) {
		if (Badges::badgeType(badge) == Badges::BadgeType::HIDDEN) {
			continue;
		}

		spd::Ref<BadgeButton> button = BadgeButton::create(badge, true);
		add(button);
		badgeButtons.add(button);
	}

	if (global) {
		spd::ArrayList<Badges::Badge> lockedBadges;
		for (Badges::Badge badge : Badges::badgeValues()) {
			if (Badges::badgeType(badge) != Badges::BadgeType::HIDDEN &&
			    !Badges::isUnlocked(badge)) {
				lockedBadges.add(badge);
			}
		}
		lockedBadges = Badges::filterBadgesWithoutPrerequisites(lockedBadges);

		for (Badges::Badge badge : lockedBadges) {
			spd::Ref<BadgeButton> button = BadgeButton::create(badge, false);
			add(button);
			badgeButtons.add(button);
		}
	}
}

// Java: @Override protected void layout()
void BadgesGrid::layout() {
	watabou::noosa::ui::Component::layout();

	// Java computes with an empty list too (sqrt(0/0) = NaN, the loop is
	// skipped). The guard states the same outcome without non-finite math.
	if (badgeButtons.isEmpty()) return;

	// Java: float badgeArea = (float) Math.sqrt( width * height /
	//                                            badgeButtons.size() );
	const float badgeArea = static_cast<float>(std::sqrt(
	    static_cast<double>(width_ * height_ / badgeButtons.size())));
	// Java: int nCols = Math.round( width / badgeArea );
	if (!(badgeArea > 0.0f)) return;  // port guard, see the header note
	const int nCols = static_cast<int>(std::lround(width_ / badgeArea));
	if (nCols <= 0) return;  // port guard: i % nCols below would divide by 0

	const int nRows =
	    static_cast<int>(std::ceil(badgeButtons.size() / static_cast<float>(nCols)));

	const float badgeWidth = width_ / nCols;
	const float badgeHeight = height_ / nRows;

	for (int i = 0; i < badgeButtons.size(); i++) {
		const int row = i / nCols;
		const int col = i % nCols;
		spd::Ref<BadgeButton> button = badgeButtons.get(i);
		button->setPos(left() + col * badgeWidth +
		                   (badgeWidth - button->width()) / 2.0f,
		               top() + row * badgeHeight +
		                   (badgeHeight - button->height()) / 2.0f);
		scenes::PixelScene::align(button.get());
	}
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
