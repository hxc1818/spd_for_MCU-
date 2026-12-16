// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndJournalItem.
// See WndJournalItem.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndJournalItem.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/watabou/input/PointerEvent.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/PointerArea.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

namespace {

// Java's anonymous PointerArea: any click inside dismisses the window.
class JournalBlocker : public watabou::noosa::PointerArea {
public:
	JournalBlocker(WndJournalItem* owner, float width, float height)
	    : PointerArea(0.0f, 0.0f, width, height), owner_(owner) {}

protected:
	void onClick(
	    const spd::Ref<watabou::input::PointerEvent>& event) override {
		(void)event;
		if (owner_ != nullptr) owner_->onBackPressed();
	}

private:
	WndJournalItem* owner_;
};

}  // namespace

WndJournalItem::WndJournalItem(spd::Ref<watabou::noosa::Image> icon,
                               const std::string& title,
                               const std::string& message)
    : WndTitledMessage(icon, title, message) {
	const int screenW = scenes::PixelScene::uiCamera
	                        ? scenes::PixelScene::uiCamera->width
	                        : watabou::noosa::Game::width;
	const int screenH = scenes::PixelScene::uiCamera
	                        ? scenes::PixelScene::uiCamera->height
	                        : watabou::noosa::Game::height;

	spd::Ref<JournalBlocker> blocker = spd::makeRef<JournalBlocker>(
	    this, static_cast<float>(screenW), static_cast<float>(screenH));
	blocker->camera_ = scenes::PixelScene::uiCamera
	                       ? scenes::PixelScene::uiCamera.get()
	                       : watabou::noosa::Camera::main.get();
	add(blocker);
}

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
