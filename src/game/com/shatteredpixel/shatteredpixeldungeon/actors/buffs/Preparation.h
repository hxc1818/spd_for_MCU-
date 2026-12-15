// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Preparation (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Preparation.java (336 lines): the Rogue's Preparation. A POSITIVE
//   Buff that counts consecutive invisible turns and grades them into an
//   AttackLevel (4 tiers: damage bonus, KO threshold, number of damage rolls
//   and blink distance). It detaches on the first visible turn.
//
// REPRESENTATION: Java's AttackLevel is an enum with per-constant fields and
// methods; C++ keeps it as an enum class plus static functions
// (Preparation::turnsReq(level), koThreshold(level), ...), the same
// enum-plus-free-functions shape HeroClass.h uses. The enum order is Java's.
//
// PORTED: the turn counter, the level tables, canKO()/damageRoll()/getLvl(),
// act()/detach(), the save pair ("turnsInvis"), tintIcon(), desc() and the
// hero-talent reads (with a null-hero refusal, Java's NPE).
//
// SEAMS (documented at each site in the .cpp):
//   * ActionIndicator is unported: setAction/clearAction and the action-bar
//     visuals (primaryVisual/secondaryVisual/actionIcon/doAction) are skipped;
//     actionName()/indicatorColor() keep their pure logic.
//   * doAction()'s CellSelector.Listener (`attack`) needs CellSelector,
//     HeroAction, GameScene, sprites and GLog. It is not ported.
//   * icon() uses BuffIndicator.PREPARATION (42), which ui/BuffIndicator.h
//     does not carry yet (READ-ONLY in this wave); the port returns NONE.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Preparation : public Buff {
public:
	// Java: public enum AttackLevel { LVL_1(...), LVL_2(...), LVL_3(...),
	// LVL_4(...) } (:62-126). Declaration order is the ordinal order.
	enum class AttackLevel { LVL_1, LVL_2, LVL_3, LVL_4 };

	static constexpr int32_t ATTACK_LEVEL_COUNT = 4;

	// Java: the enum's per-constant fields (:63-67) and methods (:70-125).
	static int32_t turnsReq(AttackLevel level);
	static float baseDmgBonus(AttackLevel level);
	static int32_t damageRolls(AttackLevel level);
	// Reads Dungeon.hero.pointsInTalent, so a null hero refuses like Java's
	// NPE.
	static float koThreshold(AttackLevel level);
	static int32_t blinkDistance(AttackLevel level);
	static bool canKO(AttackLevel level, Char& defender);
	static int32_t damageRoll(AttackLevel level, Char& attacker);
	static AttackLevel getLvl(int32_t turnsInvis);

	// Java's instance initializer (:55-59).
	Preparation();

	// Java (:133-144).
	bool act() override;
	// Java (:146-150).
	void detach() override;

	// Java: public int attackLevel() (:152-154)
	int32_t attackLevel() const;
	// Java: public int damageRoll(Char attacker) (:156-158)
	int32_t damageRoll(Char& attacker);
	// Java: public boolean canKO(Char defender) (:160-162)
	bool canKO(Char& defender);

	// Java (:164-186).
	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	// Java (:188-217).
	spd::String desc() override;

	// Java (:234-250).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java (:252-255) / (:280-283).
	spd::String actionName();
	int32_t indicatorColor();

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java: private int turnsInvis = 0; (:128)
	int32_t turnsInvis = 0;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
