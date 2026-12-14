// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.RedButton
// (SPN v4.0.3). See RedButton.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

RedButton::RedButton(const std::string& label, int size)
    : StyledButton(Chrome::Type::RED_BUTTON, label, size) {}

spd::Ref<RedButton> RedButton::create(const std::string& label, int size) {
	auto button = spd::makeRef<RedButton>(label, size);
	button->init();
	return button;
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
