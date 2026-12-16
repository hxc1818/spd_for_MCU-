// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.changelist.ChangeButton
// (SPN v4.0.3), implementation. ChangeButton.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/changelist/ChangeButton.h"

#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/ChangesScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/watabou/noosa/audio/Sample.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {
namespace changelist {

// Java: public ChangeButton( ChangeIcons icon, String title,
//                            String... message ) { this( icon.get(), ... ); }
ChangeButton::ChangeButton(ChangeIcons iconType, const std::string& title,
                           const std::vector<std::string>& messages)
    : ChangeButton(ui::changelist::get(iconType), title, messages) {}

// Java: public ChangeButton( Image icon, String title, String... messages )
ChangeButton::ChangeButton(spd::Ref<watabou::noosa::Image> iconArg,
                           const std::string& title,
                           const std::vector<std::string>& messages)
    : icon_(std::move(iconArg)),
      title_(messages::Messages::titleCase(title).str()),
      messages_(messages) {
	add(icon_);

	layout();
}

// Java: protected void onClick()
void ChangeButton::onClick() {
	// Java: Sample.INSTANCE.play( Assets.Sounds.CLICK, 0.7f, 0.7f, 1.2f ).
	// M1 seam: the sound asset pipeline is not ported; 0 is the placeholder id.
	watabou::noosa::Sample::instance().play(0);

	// Java passes `new Image(icon)`: a copy, so the window keeps its own.
	scenes::ChangesScene::showChangeInfo(
	    spd::makeRef<watabou::noosa::Image>(*icon_), title_, messages_);
}

// Java: @Override protected void layout()
void ChangeButton::layout() {
	watabou::noosa::ui::Component::layout();

	icon_->x = x_ + (width_ - icon_->width) / 2.0f;
	icon_->y = y_ + (height_ - icon_->height) / 2.0f;
	scenes::PixelScene::align(icon_.get());
}

}  // namespace changelist
}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
