// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.changelist.WndChanges
// (SPN v4.0.3), implementation. WndChanges.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/WndChanges.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/watabou/noosa/PointerArea.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {
namespace changelist {

namespace {

using spd::game::com::watabou::noosa::PointerArea;
using spd::game::com::watabou::input::PointerEvent;

// Java's anonymous `new PointerArea(...) { onClick -> onBackPressed(); }`.
class Blocker : public PointerArea {
public:
	Blocker(WndChanges* owner, float w, float h)
	    : PointerArea(0, 0, w, h), owner_(owner) {}

protected:
	void onClick(const spd::Ref<PointerEvent>& event) override {
		(void)event;
		owner_->onBackPressed();
	}

private:
	WndChanges* owner_;
};

}  // namespace

// Java: public WndChanges( Image icon, String title, String message )
WndChanges::WndChanges(spd::Ref<watabou::noosa::Image> icon,
                       const std::string& title,
                       const std::string& message)
    : WndTitledMessage(icon, title, message) {
	const float w = scenes::PixelScene::uiCamera
	                    ? static_cast<float>(scenes::PixelScene::uiCamera->width)
	                    : 0.0f;
	const float h = scenes::PixelScene::uiCamera
	                    ? static_cast<float>(scenes::PixelScene::uiCamera->height)
	                    : 0.0f;
	auto blocker = spd::makeRef<Blocker>(this, w, h);
	blocker->camera_ = scenes::PixelScene::uiCamera.get();
	add(blocker);
}

}  // namespace changelist
}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
