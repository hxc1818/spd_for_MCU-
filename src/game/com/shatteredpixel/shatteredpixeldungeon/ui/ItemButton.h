// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.ItemButton
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   ItemButton.java
//
// WHAT THIS IS: a RED_BUTTON chrome patch wrapping an ItemSlot -- essentially
// a RedButton version of ItemSlot. It forwards pointer feedback to the chrome
// (brightened while held) and exposes the slot's item plus Java's
// onClick()/onLongClick() hooks for subclasses.
//
// PORT NOTES
//   * Java's Component constructor calls the virtual createChildren(). C++
//     cannot dispatch to a virtual from a constructor, so the children are
//     built by createChildren() and create() (or a subclass) calls init()
//     after construction.
//   * Java plays Assets.Sounds.CLICK on pointer down. The sound asset pipeline
//     is not ported, so onPointerDown() plays placeholder sample id 0 -- the
//     same seam StyledButton/IconButton use.
//
// NAME NOTE: Java has the field `slot` AND the method `slot()`. C++ cannot
// have both, so the field is `slot_` and the method keeps Java's name.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ItemSlot.h"
#include "game/com/watabou/noosa/NinePatch.h"
#include "game/com/watabou/noosa/ui/Component.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class ItemButton : public watabou::noosa::ui::Component {
public:
	ItemButton();

	// Makes a fully initialised button: makeRef + init().
	static spd::Ref<ItemButton> create();

	// Java: public Item item()
	spd::Ref<items::Item> item() const;
	// Java: public void item( Item item )
	void item(spd::Ref<items::Item> itemArg);
	// Java: public void clear()
	void clear();

	// Java: public ItemSlot slot()
	spd::Ref<ItemSlot> slot() const;

protected:
	// Java: protected NinePatch bg; protected ItemSlot slot;
	spd::Ref<watabou::noosa::NinePatch> bg;
	spd::Ref<ItemSlot> slot_;

	// Java: @Override protected void createChildren()
	void createChildren() override;
	// Java: @Override protected void layout()
	void layout() override;

	// Java: protected void onClick() {}
	virtual void onClick();
	// Java: protected boolean onLongClick() { return false; }
	virtual bool onLongClick();

private:
	// Java's anonymous ItemSlot in createChildren().
	class Slot;

	// Port-only: createChildren() guard (init() may be called more than once).
	bool itemButtonInitialized_ = false;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
