// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.ItemSlot
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   ItemSlot.java
//
// WHAT THIS IS: the square button that draws one item: an ItemSprite in the
// middle, a status label top-left (stack count, "cursed", ...), an extra label
// top-right (strength requirement) and the upgrade level bottom-right. The
// colour constants encode degradation/upgrade/curse state and the slot dims
// itself while disabled.
//
// PORT NOTES
//   * Java's constructor already sees the children (Component's constructor
//     runs createChildren()). The port builds them in createChildren() and
//     applies Java's "sprite hidden, disabled" tail there; call init() after
//     construction (see Component.h).
//   * `instanceof` checks go through Item::isInstanceOf(<JVM binary name>)
//     plus a static_cast -- the port has no RTTI.
//   * BitmapText.text(null) (Java clears a label) becomes the empty string.
//   * Java's static "virtual item" constants (CHEST, LOCKED_CHEST, ...) are
//     accessor functions here (C++ has no lazily-initialised static field
//     syntax that keeps Java's shared identity without an init-order
//     hazard). LootIndicator is the first consumer.
//   * hoverText(): Button declares the virtual hook, so ItemSlot overrides it
//     with Java's body (the ported Tooltip reads it).
//   * item.icon: Java assigns the small overlay icon id in each item class's
//     instance initializer; those assignments are still documented as
//     unported asset fields, so updateText() resolves the same id from the
//     JVM class name (ItemSpriteSheet::Icons::iconFor). A real assignment
//     always wins.
#pragma once

#include <cstdint>
#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Button.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/utils/Rect.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace sprites {
class ItemSprite;
}  // namespace sprites

namespace ui {

class ItemSlot : public Button {
public:
	// Java (:43-49).
	static constexpr int DEGRADED = 0xFF4444;
	static constexpr int UPGRADED = 0x44FF44;
	static constexpr int FADED = 0x999999;
	static constexpr int WARNING = 0xFF8800;
	static constexpr int ENHANCED = 0x3399FF;
	static constexpr int MASTERED = 0xFFFF44;
	static constexpr int CURSE_INFUSED = 0x8800FF;

	ItemSlot();
	// Java: public ItemSlot( Item item )
	explicit ItemSlot(spd::Ref<items::Item> item);

	// Java: public void alpha( float value )
	virtual void alpha(float value);

	// Java: public void clear()
	void clear();

	// Java: public void item( Item item ) -- the field is item_.
	virtual void item(spd::Ref<items::Item> item);

	// Java: public void updateText()
	void updateText();

	// Java: public void enable( boolean value )
	void enable(bool value);

	// Java: public void showExtraInfo( boolean show )
	void showExtraInfo(bool show);

	// Java: public void textVisible( boolean visible )
	void textVisible(bool visible);

	// Java: public void setMargins( int left, int top, int right, int bottom )
	void setMargins(int left, int top, int right, int bottom);

	// Java's static "virtual items" (:69-92), used to draw container heaps as
	// their chest/tomb/remains sprite. Java exposes them as fields; the port
	// returns the shared instance from a function (same identity on every
	// call, which LootIndicator's pointer comparison relies on).
	static spd::Ref<items::Item> CHEST();
	static spd::Ref<items::Item> LOCKED_CHEST();
	static spd::Ref<items::Item> CRYSTAL_CHEST();
	static spd::Ref<items::Item> TOMB();
	static spd::Ref<items::Item> SKELETON();
	static spd::Ref<items::Item> REMAINS();

protected:
	// Java: protected ItemSprite sprite; Item item; BitmapText status,
	//         extra; Image itemIcon; BitmapText level;
	spd::Ref<sprites::ItemSprite> sprite;
	spd::Ref<items::Item> item_;
	spd::Ref<watabou::noosa::BitmapText> status;
	spd::Ref<watabou::noosa::BitmapText> extra;
	spd::Ref<watabou::noosa::Image> itemIcon;
	spd::Ref<watabou::noosa::BitmapText> level;

	// Java: @Override protected void createChildren()
	void createChildren() override;
	// Java: @Override protected void layout()
	void layout() override;

	// Java: @Override protected String hoverText()
	std::string hoverText() override;

private:
	// Java: private static final float ENABLED = 1.0f; DISABLED = 0.3f;
	static constexpr float ENABLED = 1.0f;
	static constexpr float DISABLED = 0.3f;

	// Java (:63-66).
	static constexpr const char* TXT_STRENGTH = ":%d";
	static constexpr const char* TXT_TYPICAL_STR = "%d?";
	static constexpr const char* TXT_LEVEL = "%+d";

	// Java: private Rect margin = new Rect();
	watabou::utils::Rect margin;

	// Java: public ItemSlot( Item item ) { this(); item( item ); } -- the item
	// is applied at the end of createChildren(), after the children exist.
	spd::Ref<items::Item> initialItem_;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
