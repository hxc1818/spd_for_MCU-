// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.curses.Multiplicity
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/armor/
//   curses/Multiplicity.java (158 lines), an Armor.Glyph curse.
//
// PORTED:
//   * proc() (:53-113): the 1/20 chance gate, the NEIGHBOURS8 spawn-point
//     collection (empty cell AND passable-or-avoid), the MirrorImage roll,
//     the "can this be duplicated?" gate (Mob, BOSS/MINIBOSS, Mimic, Statue,
//     NPC), Dungeon.level.createMob() for the fallback, the LARGE open-space
//     filter and the final Random.element + Actor.add + appear.
//   * duplicate(Mob) (:115-147): the Bundle store/restore clone, pos = 0,
//     HP = HT and the four "do not duplicate" removals (PinCushion,
//     DwarfKing$KingDamager, Ghoul$GhoulLifeLink, a Thief's stolen item).
//   * curse() (:154-157) -- true.
//
// GUARDED, by dotted class name:
//   * MirrorImage (:71-72) is NOT ported in this worktree; the branch refuses
//     loudly instead of spawning something else.
//   * Ratmogrify$TransmogRat (:77-79, :117-119) is NOT ported; an instance
//     cannot exist today, but the name check is kept and refuses loudly.
//   * GameScene.add(m) (:104) is ported as its real half, Actor.add(m); the
//     mob sprite is rendering and is skipped.
//
// glowing() (:149-152) is ItemSprite.Glowing, which the C++ Glyph base does
// not declare.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

// duplicate() only names Mob by reference, so forward-declare it in its
// Java package instead of pulling in actors/mobs/Mob.h.
namespace actors {
namespace mobs {
class Mob;
}  // namespace mobs
}  // namespace actors

namespace items {
namespace armor {
namespace curses {

class Multiplicity : public Armor::Glyph {
public:
	// Java: @Override public int proc(Armor, Char, Char, int) (:53-113).
	int proc(Armor& armor, actors::Char& attacker, actors::Char& defender,
	         int damage) override;

	// Java: public static Mob duplicate( Mob toDuplicate ) (:115-147).
	static spd::Ref<actors::mobs::Mob> duplicate(
		actors::mobs::Mob& toDuplicate);

	// Java: @Override public boolean curse() (:154-157).
	bool curse() override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace curses
}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
