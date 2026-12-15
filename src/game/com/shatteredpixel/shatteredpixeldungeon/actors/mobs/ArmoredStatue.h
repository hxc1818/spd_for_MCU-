// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.ArmoredStatue
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   ArmoredStatue.java (133 lines)
//
// A Statue variant with double health and an armor on top of the weapon. The
// armor contributes its DR roll, its evasion factor to defenseSkill(), its
// proc to defenseProc() and its glyph level to glyphLevel(); it is dropped on
// death exactly like the weapon.
//
// PORTED: the initializer and constructor (:37-48), createWeapon (:50-57), the
// armor save key and bundle round-trip (:59-71), drRoll (:73-76), the armor
// accessor (:78-81), defenseProc (:83-87), glyphLevel (:89-96), defenseSkill
// (:109-112), die (:114-122) and description (:124-131).
//
// SEAMS / LIMITATIONS (unported dependencies, documented at each site in the
// .cpp):
//   * Armor::proc() and Glyph::random() are loud stubs (no glyph is ported),
//     so defenseProc() and createWeapon() refuse when they reach them. Tests
//     drive defenseProc() with a test armor that overrides proc().
//   * sprite(): StatueSprite.setArmor(tier) needs the unported sprite package;
//     Mob::sprite() is the loud refusal for the same visual.
//   * Level::drop() in die() is the same refusal as Statue::die().
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Statue.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class ArmoredStatue : public Statue {
public:
	ArmoredStatue();

	const char* javaClassName() const override;

	// Java: protected Armor armor; (:41). Trailing underscore: Java also has
	// an armor() method.
	spd::Ref<items::armor::Armor> armor_;

	// Java: @Override public void createWeapon(boolean useDecks) (:50-57)
	void createWeapon(bool useDecks) override;

	// Java: storeInBundle (:61-65) / restoreFromBundle (:67-71).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: @Override public int drRoll() (:73-76)
	int32_t drRoll() override;

	// Java: public Armor armor() (:78-81). "used in some glyph calculations".
	items::armor::Armor* armor();

	// Java: @Override public int defenseProc(Char enemy, int damage)
	// (:83-87)
	int32_t defenseProc(Char* enemy, int32_t damage) override;

	// Java: @Override public int glyphLevel(Class<? extends Armor.Glyph> cls)
	// (:89-96). The class is the dotted Java name (-fno-rtti).
	int32_t glyphLevel(const char* glyphClassName) override;

	// Java: @Override public CharSprite sprite() (:98-107). The sprite package
	// is unported; Mob::sprite() refuses.
	actors::sprites::CharSprite* sprite() override;

	// Java: @Override public int defenseSkill(Char enemy) (:109-112)
	int32_t defenseSkill(Char* enemy) override;

	// Java: @Override public void die( Object cause ) (:114-122)
	void die() override;

	// Java: @Override public String description() (:124-131)
	spd::String description() override;

	const messages::MessageClass* messageClass() const override;

private:
	// Java NPEs when the armor is null; the port refuses loudly instead.
	items::armor::Armor& requireArmor();
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
