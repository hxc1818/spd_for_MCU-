// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.AntiMagic
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/armor/
//   glyphs/AntiMagic.java (145 lines): the rare glyph that grants magic DR.
//
//   * RESISTS (:78-133): the Java HashSet<Class> becomes an ArrayList of JVM
//     binary names, in Java's insertion order -- the same representation
//     Buff.resistances()/Char.immunities() use (there is no
//     std::hash<spd::String> in this tree). Char.damage() consults this set in
//     Java; its port documents the omission of that block, and the table is
//     kept here so the data is complete when the caller lands.
//   * drRoll(owner, level) (:138-145): 0 at level -1, otherwise
//     Random.NormalIntRange(round(level * m), round((3 + level*1.5f) * m))
//     with m = genericProcChanceMultiplier(owner) -- two separate evaluations,
//     exactly like Java.
//   * proc() (:135-140): returns damage unchanged (the real effect triggers
//     in Char.damage).
//
// NOT PORTED: the TEAL ItemSprite.Glowing (the sprite layer is not part of the
// C++ Glyph surface).
#pragma once

#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace armor {
namespace glyphs {

class AntiMagic : public Armor::Glyph {
public:
	// Java: public static final HashSet<Class> RESISTS (:78-133).
	// ArrayList<String> of JVM binary names, see the header note.
	static const spd::ArrayList<spd::String> RESISTS;

	// Java (:135-140): no proc effect, triggers in Char.damage.
	int proc(Armor& armor, actors::Char& attacker, actors::Char& defender,
	         int damage) override;

	// Java (:138-145).
	static int drRoll(actors::Char& owner, int level);

	const char* javaClassName() const override;
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace glyphs
}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
