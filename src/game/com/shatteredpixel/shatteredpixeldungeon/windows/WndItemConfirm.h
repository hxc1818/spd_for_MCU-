// SPD-MCU -- port of the nested window
// com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric
// .Trinity$WndItemConfirm (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   abilities/cleric/Trinity.java (:435-497).
//
// WHAT THIS IS: the confirmation window opened from WndItemtypeSelect's item
// buttons. It shows the chosen item (title, icon, description) and a single
// confirm button that stores the item into the matching Trinity form and casts
// the spell.
//
// PORT NOTES / SEAMS
//   * The Java class is Trinity's nested window. The C++ class lives in
//     windows/ (like WndItemtypeSelect) but keeps the JVM binary name in the
//     Messages lookups: "...Trinity$WndItemConfirm".
//   * formSlotFor() is Java's instanceof chain (:455-463) over -fno-rtti
//     isInstanceOf; the confirm button stores the item through
//     Trinity::setForm() (port-only accessors added for these windows).
//   * getText()'s trinityItemUseText(Class) suffix is not ported (Trinity.java
//     :499-531 walks the item class hierarchy and the rare enchant/glyph
//     lists); the description half is real.
//   * getText()'s trinityItemUseText(Class) suffix is not ported (Trinity.java
//     :499-531 walks the item class hierarchy and the rare enchant/glyph
//     lists); the description half is real.
//   * The sprite operate / Enchanting.show / Sample.TELEPORT tail is
//     visual/audio-only.
#pragma once

#include <cstdint>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {
namespace hero {
namespace spells {
class ClericSpell;
}  // namespace spells
}  // namespace hero
}  // namespace actors

namespace items {
namespace artifacts {
class HolyTome;
}  // namespace artifacts
}  // namespace items

namespace ui {
class Window;
}  // namespace ui

namespace windows {

// Java: public static class WndItemConfirm extends WndTitledMessage
// (Trinity.java:435).
class WndItemConfirm : public WndTitledMessage {
public:
	// Which Trinity form field the confirmed item is written to. The two BODY
	// values are Java's `bodyForm = enchantment` vs `bodyForm = glyph`.
	enum class FormSlot { BODY_ENCHANTMENT, BODY_GLYPH, MIND, SPIRIT };

	// Java (:437-476). parentWnd is Java's enclosing WndItemtypeSelect (null
	// is Java's null: it is only hidden).
	WndItemConfirm(ui::Window* parentWnd, spd::Ref<items::Item> item,
	               items::artifacts::HolyTome& tome,
	               actors::hero::spells::ClericSpell& spell);
	~WndItemConfirm() override = default;

	// Java's instanceof chain (:455-463), split out so it is testable
	// without a display.
	static FormSlot formSlotFor(items::Item& item);

	// Java (:478-485).
	static spd::String getName(items::Item& item);
	// Java (:487-495), minus the unported trinityItemUseText() suffix.
	static spd::String getText(items::Item& item);

	// The Messages chain: Java's nested binary name.
	static const messages::MessageClass* itemConfirmMessageClass();
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
