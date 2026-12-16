// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndBadge.
// See WndBadge.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBadge.h"

#include <algorithm>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BadgeBanner.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/PointerArea.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

// Java's anonymous PointerArea: a full-screen click-catcher that closes the
// badge window.
class BadgeBlocker : public watabou::noosa::PointerArea {
public:
	BadgeBlocker(WndBadge* owner, float x, float y, float width, float height)
	    : PointerArea(x, y, width, height), owner_(owner) {}

protected:
	void onClick(
	    const spd::Ref<watabou::input::PointerEvent>& event) override {
		(void)event;
		if (owner_ != nullptr) {
			owner_->onBackPressed();
		}
	}

private:
	WndBadge* owner_;
};

}  // namespace

// Java: public WndBadge( Badges.Badge badge, boolean unlocked )
WndBadge::WndBadge(Badges::Badge badge, bool unlocked) : Window() {
	// Java: Image icon = BadgeBanner.image( badge.image );
	//         icon.scale.set( 2 );
	//         if (!unlocked) icon.brightness(0.4f);
	//         add( icon );
	spd::Ref<watabou::noosa::Image> icon =
	    effects::BadgeBanner::image(Badges::badgeImage(badge));
	icon->scale.set(2.0f, 2.0f);
	if (!unlocked) icon->brightness(0.4f);
	add(icon);

	// Java: RenderedTextBlock title =
	//           PixelScene.renderTextBlock( badge.title(), 9 );
	//         title.maxWidth(MAX_WIDTH - MARGIN * 2);
	//         title.align(RenderedTextBlock.CENTER_ALIGN);
	//         title.hardlight(TITLE_COLOR);
	//         if (!unlocked) title.hardlight( 0x888822 );
	spd::Ref<ui::RenderedTextBlock> title =
	    spd::makeRef<ui::RenderedTextBlock>(
	        Badges::badgeTitle(badge).str(), 9);
	title->maxWidth(MAX_WIDTH - MARGIN * 2);
	title->align(ui::RenderedTextBlock::CENTER_ALIGN);
	title->hardlight(TITLE_COLOR);
	if (!unlocked) title->hardlight(0x888822);
	add(title);

	// Java: String desc = badge.desc();
	//         String unlock = Badges.showCompletionProgress(badge);
	//         if (unlock != null) desc += unlock;
	std::string desc = Badges::badgeDesc(badge).str();
	const std::optional<spd::String> unlock =
	    Badges::showCompletionProgress(badge);
	if (unlock.has_value()) {
		desc += unlock->str();
	}

	// Java: RenderedTextBlock info = PixelScene.renderTextBlock( desc, 6 );
	//         info.maxWidth(MAX_WIDTH - MARGIN * 2);
	//         info.align(RenderedTextBlock.CENTER_ALIGN);
	//         if (!unlocked) {
	//             info.hardlight( 0x888888 );
	//             info.setHightlighting( true, 0x888822 );
	//         }
	//         add(info);
	spd::Ref<ui::RenderedTextBlock> info =
	    spd::makeRef<ui::RenderedTextBlock>(desc, 6);
	info->maxWidth(MAX_WIDTH - MARGIN * 2);
	info->align(ui::RenderedTextBlock::CENTER_ALIGN);
	if (!unlocked) {
		info->hardlight(0x888888);
		info->setHightlighting(true, 0x888822);
	}
	add(info);

	// Java: float w = Math.max( icon.width(),
	//                          Math.max(title.width(), info.width()) )
	//                + MARGIN * 2;
	const float w =
	    std::max(icon->widthScaled(),
	             std::max(title->width(), info->width())) +
	    static_cast<float>(MARGIN * 2);

	// Java: icon.x = (w - icon.width()) / 2f; icon.y = MARGIN;
	//       PixelScene.align(icon);
	icon->x = (w - icon->widthScaled()) / 2.0f;
	icon->y = static_cast<float>(MARGIN);
	scenes::PixelScene::align(icon.get());

	// Java: title.setPos((w - title.width()) / 2,
	//                    icon.y + icon.height() + MARGIN);
	//       PixelScene.align(title);
	title->setPos((w - title->width()) / 2.0f,
	              icon->y + icon->heightScaled() +
	                  static_cast<float>(MARGIN));
	scenes::PixelScene::align(title.get());

	// Java: info.setPos((w - info.width()) / 2, title.bottom() + MARGIN);
	//       PixelScene.align(info);
	info->setPos((w - info->width()) / 2.0f,
	             title->bottom() + static_cast<float>(MARGIN));
	scenes::PixelScene::align(info.get());

	// Java: resize( (int)w, (int)(info.bottom() + MARGIN) );
	resize(static_cast<int>(w),
	       static_cast<int>(info->bottom() + static_cast<float>(MARGIN)));

	// Java: if (unlocked) BadgeBanner.highlight( icon, badge.image );
	if (unlocked) {
		effects::BadgeBanner::highlight(*icon, Badges::badgeImage(badge));
	}

	// Java: PointerArea blocker = new PointerArea(
	//           0, 0, PixelScene.uiCamera.width, PixelScene.uiCamera.height) {
	//           onClick(PointerEvent event) { onBackPressed(); } };
	//       blocker.camera = PixelScene.uiCamera;
	//       add(blocker);
	const float blockerW =
	    scenes::PixelScene::uiCamera
	        ? static_cast<float>(scenes::PixelScene::uiCamera->width)
	        : 0.0f;
	const float blockerH =
	    scenes::PixelScene::uiCamera
	        ? static_cast<float>(scenes::PixelScene::uiCamera->height)
	        : 0.0f;
	spd::Ref<BadgeBlocker> blocker =
	    spd::makeRef<BadgeBlocker>(this, 0.0f, 0.0f, blockerW, blockerH);
	blocker->camera_ = scenes::PixelScene::uiCamera
	                       ? scenes::PixelScene::uiCamera.get()
	                       : nullptr;
	add(blocker);
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
