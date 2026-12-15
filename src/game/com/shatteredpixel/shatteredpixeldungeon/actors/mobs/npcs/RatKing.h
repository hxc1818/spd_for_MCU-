// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.RatKing
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   npcs/RatKing.java (182 lines).
//
// PORTED:
//   * the instance initializer (:43-47): RatKingSprite and the SLEEPING start;
//   * defenseSkill()/speed()/chooseEnemy()/damage()/add()/reset()
//     (:49-77);
//   * onAdd() (:81-87) verbatim -- note that Mob::onAdd() clears firstAdded,
//     so Java's `if (firstAdded ...)` yell is dead code and stays so here;
//   * landmark() (:89-92);
//   * act() (:94-112): the depth-relative walk to the exit/entrance,
//     including destroy() and the sprite tail;
//   * interact()'s branch structure (:116-168) and description()
//     (:170-181) up to the first unported dependency.
//
// GUARDED (loud, never a silent state change):
//   * yell() and GLog: Mob::yell refuses (GLog unported), so every greeting
//     path refuses where Java would print.
//   * WndOptions/WndInfoArmorAbility/Badges and the crown upgrade:
//     `Dungeon.hero.armorAbility instanceof Ratmogrify` is an exact class-name
//     test (Ratmogrify is unported, so it cannot exist today), and the crown UI
//     refuses.
//   * Holiday (:174-177): unported, so description() refuses after the
//     Ratmogrify branch.
//   * sprite.turnTo/killAndErase/resetAnims: CharSprite unported.
#pragma once

#include <cstdint>

#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/NPC.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {
namespace npcs {

class RatKing : public NPC {
public:
	RatKing();
	~RatKing() override = default;

	// Java: @Override public int defenseSkill( Char enemy ) (:49-52)
	int32_t defenseSkill(Char* enemy) override;
	// Java: @Override public float speed() (:54-57)
	float speed() override;
	// Java: @Override protected Char chooseEnemy() (:59-62)
	Char* chooseEnemy() override;
	// Java: @Override public void damage( int dmg, Object src ) (:64-67)
	void damage(int32_t dmg, const Char::DamageSource& src) override;
	// Java: @Override public boolean add( Buff buff ) (:69-72)
	bool add(const spd::Ref<buffs::Buff>& buff) override;
	// Java: @Override public boolean reset() (:74-77)
	bool reset() override;
	// Java: @Override protected void onAdd() (:81-87)
	void onAdd() override;
	// Java: @Override public Notes.Landmark landmark() (:89-92)
	const char* landmark() override;
	// Java: @Override protected boolean act() (:94-112)
	bool act() override;
	// Java: @Override public boolean interact(Char c) (:116-168)
	bool interact(Char* c) override;
	// Java: @Override public String description() (:170-181)
	spd::String description() override;

	const char* javaClassName() const override;
};

}  // namespace npcs
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
