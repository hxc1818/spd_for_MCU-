// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.RedButton
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   RedButton.java
//
// WHAT THIS IS: the RED_BUTTON skinned flavour of StyledButton. It adds no
// behaviour of its own; it only fixes the Chrome type.
#pragma once

#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StyledButton.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class RedButton : public StyledButton {
public:
	explicit RedButton(const std::string& label, int size = 9);

	// Makes a fully initialised red button: makeRef + init().
	static spd::Ref<RedButton> create(const std::string& label, int size = 9);
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
