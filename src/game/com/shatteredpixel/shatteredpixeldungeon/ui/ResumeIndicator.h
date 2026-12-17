// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.ResumeIndicator
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   ResumeIndicator.java
//
// WHAT THIS IS: the tag that resumes the hero's last interrupted action. It
// shows an arrow icon, flashes when a resumable action appears, and hides
// itself when the hero is dead or has nothing to resume.
//
// PORT NOTES
//   * Java's constructor runs createChildren() through Component. C++ cannot
//     dispatch to a virtual from a constructor, so makeRef + init() (or the
//     create() factory) is the pattern here, exactly like Tag.
//   * Icons.get(Icons.ARROW) is ported (Icons.cpp), so the icon is real.
//   * hoverText() needs WndKeyBindings, which is not ported. Button has no
//     hover hook in this build anyway; the method is kept with a TODO.
#pragma once

#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Tag.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class ResumeIndicator : public Tag {
public:
	ResumeIndicator();

	// makeRef + init().
	static spd::Ref<ResumeIndicator> create();

	// Java: @Override public void update() (:91-101)
	void update() override;

protected:
	// Java: @Override public GameAction keyAction() (:45-48)
	watabou::input::GameAction keyAction() override;

	// Java: @Override protected void createChildren() (:50-56)
	void createChildren() override;
	// Java: @Override protected void layout() (:58-66)
	void layout() override;

	// Java: @Override protected void onPointerDown() (:68-71)
	void onPointerDown() override;
	// Java: @Override protected void onPointerUp() (:73-76)
	void onPointerUp() override;
	// Java: @Override protected void onClick() (:78-84)
	void onClick() override;

	// Java: @Override protected String hoverText() (:86-89). Port-only
	// declaration: Button has no hover hook yet, and WndKeyBindings (the
	// message source) is not ported.
	std::string hoverText() override;

private:
	// Java: private Image icon; (:34)
	spd::Ref<watabou::noosa::Image> icon;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
