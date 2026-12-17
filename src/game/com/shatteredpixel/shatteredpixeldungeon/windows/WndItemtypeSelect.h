// SPD-MCU -- port of the nested window
// com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric
// .Trinity$WndItemtypeSelect (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   abilities/cleric/Trinity.java (:317-433).
//
// WHAT THIS IS: the Cleric form window opened by BodyForm/MindForm/SpiritForm
// onCast. It lists the discovered item types that the chosen form can copy --
// weapon enchantments and armor glyphs for Body Form, wands/thrown weapons/
// tipped darts for Mind Form, rings/artifacts for Spirit Form -- as one
// ItemButton per option.
//
// PORT NOTES / SEAMS
//   * The Java class is Trinity's nested window. The C++ class lives in
//     windows/ (the Wave 40 lane C brief assigns this window file) but keeps
//     Java's JVM binary name in messageClass() so the message lookup is
//     unchanged: "...Trinity$WndItemtypeSelect".
//   * buildOptions() is the constructor's filtering/sorting half, split out so
//     it is testable without a display. Java's `Reflection.newInstance(cls)`
//     is spd::newInstance(cls->name) through the class registry.
//   * The ItemButton click handler opens WndItemConfirm, which writes the
//     choice into Trinity's form fields; the write itself is documented as a
//     seam in WndItemConfirm (Trinity's form fields are private).
//   * The anonymous WornShortsword/ClothArmor subclasses only override
//     name() for button tooltips -- a UI string, skipped.
//   * `btn.item(item).slot().textVisible(false)` and the 20px grid are real;
//     the ItemSprite icon overrides are UI-only.
#pragma once

#include <cstdint>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/ClericSpell.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

// Java: public static class WndItemtypeSelect extends WndTitledMessage
// (Trinity.java:317).
class WndItemtypeSelect : public WndTitledMessage {
public:
	// Java (:320-431). `tome` is only used by the confirm window; the port
	// keeps it for that click handler.
	WndItemtypeSelect(items::artifacts::HolyTome& tome,
	                  actors::hero::spells::ClericSpell& spell);
	~WndItemtypeSelect() override = default;

	// Java's (:323-400) filtering/sorting and instantiation, split out of the
	// constructor so the selection is testable headlessly.
	static spd::ArrayList<spd::Ref<items::Item>> buildOptions(
		actors::hero::spells::ClericSpell& spell);

	// The option list the constructor laid out.
	const spd::ArrayList<spd::Ref<items::Item>>& options() const {
		return options_;
	}

	// The Messages chain for "text": Java's nested binary name.
	static const messages::MessageClass* itemtypeMessageClass();

private:
	// Java's constructor parameter, kept for the item button click handler
	// (Java's anonymous ItemButton opens WndItemConfirm with it).
	items::artifacts::HolyTome* tome_ = nullptr;
	spd::ArrayList<spd::Ref<items::Item>> options_;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
