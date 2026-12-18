// SPD-MCU -- shared support for the armor-curse glyphs.
//
// This file has NO Java counterpart: it is the small amount of boilerplate
// the eight Armor.Glyph subclasses in this package share.
//
//   * glyphMessageClass() -- the MessageClass chain Java's reflection walked
//     for a glyph: Object <- Armor$Glyph. Each curse prepends itself.
//   * procChanceMultiplier() -- Java's genericProcChanceMultiplier(defender):
//     RingOfArcana, AuraOfProtection, LifeLink and Talent. The multiplier is
//     ported (Armor::Glyph::genericProcChanceMultiplier), so this delegates to
//     it; like Java it reads Dungeon.hero unconditionally and refuses when it
//     is null.
//   * refOf() -- Buff::affect takes a Ref<Char> because Char is Ref-owned.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace armor {
namespace curses {
namespace support {

// Java's armour-glyph class, JVM binary name ('$' for the nested class).
inline const char* glyphClassName() {
	return "com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor$Glyph";
}

// The MessageClass chain for a Glyph: Object <- Armor$Glyph.
inline const messages::MessageClass* glyphMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kGlyphClass{glyphClassName(),
	                                                &kObjectClass};
	return &kGlyphClass;
}

// Java: Armor.Glyph.genericProcChanceMultiplier(defender). See the header note.
inline float procChanceMultiplier(actors::Char& defender) {
	return Armor::Glyph::genericProcChanceMultiplier(defender);
}

// Buff::affect takes a Ref<Char>. A Char without a shared owner cannot yield
// one (shared_from_this would hit bad_weak_ptr and terminate), so refuse first
// -- the Guard.cpp convention.
inline spd::Ref<actors::Char> refOf(actors::Char& ch, const char* where) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner, so Buff::affect cannot take a "
			"Ref<Char>",
			where, ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace support
}  // namespace curses
}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
