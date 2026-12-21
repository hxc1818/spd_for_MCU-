// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.InventorySlot (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   InventorySlot.java
//
// WHAT THIS IS: an ItemSlot with a solid colour background that encodes the
// item state: grey while equipped, dark otherwise, red-ish for a known cursed
// item, blue-ish for a known-cursed equippable/wand, magenta for anything
// unidentified. The background brightens while pressed.
//
// PORT NOTES
//   * TextureCache.createSolid() is Texture::solid() in the port.
//   * Java plays Assets.Sounds.CLICK on pointer down; the sound pipeline is
//     ported (Sample), but this call site does not play the click yet (the
//     brightness change is kept).
//   * The getter item() overloads the setter item(Item) from ItemSlot, so the
//     base overload set is pulled in with `using ItemSlot::item;`.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ItemSlot.h"
#include "game/com/watabou/noosa/ColorBlock.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class InventorySlot : public ItemSlot {
public:
	// Java: private static final int NORMAL = 0x9953564D; EQUIPPED = 0x9991938C;
	static constexpr int NORMAL = static_cast<int>(0x9953564Du);
	static constexpr int EQUIPPED = static_cast<int>(0x9991938Cu);

	// Java: public InventorySlot( Item item )
	explicit InventorySlot(spd::Ref<items::Item> item);

	// Java: @Override public void alpha( float value )
	void alpha(float value) override;

	// Java: @Override public void item( Item item )
	void item(spd::Ref<items::Item> item) override;
	// Keep the base setter visible next to InventorySlot's getter.
	using ItemSlot::item;

	// Java: public Item item() -- the getter
	spd::Ref<items::Item> item() const;

protected:
	// Java: @Override protected void createChildren()
	void createChildren() override;
	// Java: @Override protected void layout()
	void layout() override;

	// Java: @Override protected void onPointerDown()
	void onPointerDown() override;
	void onPointerUp() override;

private:
	// Java: private ColorBlock bg;
	spd::Ref<watabou::noosa::ColorBlock> bg;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
