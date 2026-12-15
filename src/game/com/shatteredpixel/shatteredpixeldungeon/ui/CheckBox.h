// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.CheckBox
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   CheckBox.java
//
// WHAT THIS IS: a RedButton with a checkbox icon on its right edge. The label
// is packed against the left margin and shrinks (9, 8, 7 ... px) until it no
// longer overlaps the icon; clicking toggles the checked state and swaps the
// icon.
//
// PORT NOTES
//   * Icons is not ported. The two states are drawn as deterministic
//     procedural 12x12 placeholder textures (an outlined box, plus a check
//     mark when checked) -- the same asset seam Chrome uses. The real
//     unchecked/checked icons are 12x12 in Icons.java (:244-249), so layout
//     and hit geometry already match the asset-backed version.
//   * Java's constructor calls icon(...), which cannot run before C++'s
//     virtual createChildren(). createChildren() installs the icon after
//     RedButton's children instead, preserving the Java child order.
//   * The text-shrink loop gets a size > 0 guard: BitmapText clamps its pixel
//     size at 1, so a pathological width would otherwise spin forever.
#pragma once

#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class CheckBox : public RedButton {
public:
	// Java: public CheckBox( String label ) (:30-34)
	explicit CheckBox(const std::string& label, int size = 9);

	// Makes a fully initialised checkbox: makeRef + init().
	static spd::Ref<CheckBox> create(const std::string& label,
	                                int size = 9);

	// Java: public boolean checked() (:63-65)
	bool checked() const;

	// Java: public void checked( boolean value ) (:67-72)
	void checked(bool value);

protected:
	void createChildren() override;
	void layout() override;
	void onClick() override;

private:
	// Java: private boolean checked = false; (:28)
	bool checked_ = false;

	bool checkBoxInitialized_ = false;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
