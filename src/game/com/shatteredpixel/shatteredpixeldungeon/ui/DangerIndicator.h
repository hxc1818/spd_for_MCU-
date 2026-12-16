// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.DangerIndicator
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   DangerIndicator.java
//
// WHAT THIS IS: the red skull tag that counts the enemies the hero can see.
// Clicking it cycles through those enemies, targeting the next one in the
// quick slot and (when it is attackable) in the attack indicator.
//
// PORT NOTES
//   * Java's constructor runs createChildren() through Component. C++ cannot
//     dispatch to a virtual from a constructor, so makeRef + init() (or the
//     create() factory) is the pattern here, exactly like Tag.
//   * QuickSlotButton is not ported yet (a sibling worker owns it), so
//     onClick() cannot forward the target there; that call is a TODO.
//   * Camera.main.panFollow(target.sprite, 5f) needs a Ref<Visual>, but the
//     char's sprite is a non-owning raw pointer in the port, so the camera pan
//     is a TODO until a non-owning Visual handle exists.
//   * hoverText() needs WndKeyBindings, which is not ported; it is kept as a
//     port-only method with a TODO.
#pragma once

#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Tag.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class DangerIndicator : public Tag {
public:
	// Java: public static final int COLOR = 0xC03838; (:37)
	static constexpr int COLOR = 0xC03838;

	// Java: public static int HEIGHT = 16; (:46)
	inline static int HEIGHT = 16;

	DangerIndicator();

	// makeRef + init().
	static spd::Ref<DangerIndicator> create();

	// Java: @Override public void update() (:88-108)
	void update() override;

protected:
	// Java: @Override public GameAction keyAction() (:56-59)
	watabou::input::GameAction keyAction() override;

	// Java: @Override protected void createChildren() (:61-70)
	void createChildren() override;
	// Java: @Override protected void layout() (:72-80)
	void layout() override;

	// Java: @Override protected void onPointerDown() (:110-113)
	void onPointerDown() override;
	// Java: @Override protected void onPointerUp() (:115-118)
	void onPointerUp() override;
	// Java: @Override protected void onClick() (:120-134)
	void onClick() override;

	// Java: @Override protected String hoverText() (:136-139). Port-only
	// declaration: Button has no hover hook yet, and WndKeyBindings is not
	// ported.
	virtual std::string hoverText();

private:
	// Java: private BitmapText number; (:39)
	spd::Ref<watabou::noosa::BitmapText> number;
	// Java: private Image icon; (:40)
	spd::Ref<watabou::noosa::Image> icon;

	// Java: private int enemyIndex = 0; (:42)
	int enemyIndex = 0;
	// Java: private int lastNumber = -1; (:44)
	int lastNumber = -1;

	// Java: private void placeNumber() (:82-86)
	void placeNumber();
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
