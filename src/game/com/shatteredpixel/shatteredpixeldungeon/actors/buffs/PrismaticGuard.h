// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// PrismaticGuard (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/PrismaticGuard.java (184 lines): the Cleric's Prismatic Image
//   support buff. A POSITIVE Buff on the Hero that, each turn, looks for the
//   closest awake visible enemy within 5 cells and -- when it finds one --
//   spawns the PrismaticImage guardian next to the hero. It also tracks the
//   guardian's HP (slowly regenerating) and the remaining Power of Many turns.
//
// PORTED:
//   * the closest-enemy scan (visibleEnemies/visibleEnemy, mind-vision filter,
//     invulnerability query, distance comparison) and the best spawn cell
//     search over NEIGHBOURS8;
//   * the HP regeneration and the powerOfManyTurns countdown;
//   * set(int), maxHP()/maxHP(Hero), isEmpowered(), icon/tintIcon/
//     iconFadePercent/iconTextDisplay/desc and the "hp"/"power_turns" save pair.
//
// SEAMS / REFUSALS (documented at each site in the .cpp):
//   * the actual guardian spawn (PrismaticImage, PowerOfMany.PowerBuff,
//     GameScene.add, ScrollOfTeleportation.appear) is unported: reaching the
//     spawn branch refuses loudly after computing the spawn cell exactly like
//     Java.
//   * the set(PrismaticImage) overload cannot be declared without the class.
//   * BuffIndicator.refreshHero() is UI only.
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

class PrismaticGuard : public Buff {
public:
	// Java's instance initializer (:41-43): POSITIVE only.
	PrismaticGuard();

	// Java (:47-104).
	bool act() override;

	// Java: public void set(int HP) (:108-111). The parameter is renamed hp:
	// C++ cannot carry Java's parameter/field shadowing.
	void set(int32_t hp);

	// Java: public int maxHP() (:125-127) / public static int maxHP(Hero)
	// (:129-131).
	int32_t maxHP();
	static int32_t maxHP(hero::Hero& hero);

	// Java: public boolean isEmpowered() (:133-135)
	bool isEmpowered();

	// Java (:137-160).
	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;
	spd::String iconTextDisplay() override;
	spd::String desc() override;

	// Java (:162-184).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java: private float HP; (:45) -- the guardian's health pool.
	float HP = 0.0f;
	// Java: private float powerOfManyTurns = 0; (:47)
	float powerOfManyTurns = 0.0f;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
