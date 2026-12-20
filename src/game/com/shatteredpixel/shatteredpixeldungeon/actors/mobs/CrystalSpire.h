// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalSpire
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   CrystalSpire.java (542 lines)
//
// The crystal spire boss of the Blacksmith's Mining quest: an immobile,
// neutral crystal that only the Pickaxe can hurt. After three pickaxe hits it
// wakes and alternates a diamond AOE and a line attack, marking cells one turn
// ahead and turning them into crystal (damaging and knocking away whoever
// stands there).
//
// PORTED:
//   * the instance initializer (:62-80): HP 300, EXP 20, actPriority
//     MOB_PRIO-1, PASSIVE, NEUTRAL, IMMOVABLE/BOSS/INORGANIC/STATIC, the
//     Blindness immunity (:538-540);
//   * the variant-selecting constructor (:473-486);
//   * act()'s FOV refresh, targeted-cell damage/knockback rounds and the
//     ability cycle (:88-212), minus the unported visuals;
//   * diamondAOEAttack/lineAttack and their spread helpers (:216-282);
//   * beckon()/reset() (:284-292);
//   * damage()'s Pickaxe gate (:294-300) and isInvulnerable() (:302-305);
//   * add() (immune to every buff, :307-310);
//   * interact()'s structure (:314-471) up to the unported Pickaxe/belongings;
//   * spawningWeight() (:488-491);
//   * the "sprite"/"hits"/"ability_cooldown"/"targeted_cells" save keys
//     (:493-536);
//   * SpireSpike, the nested marker class for the magic damage source
//     (:214).
//
// SEAMS / LIMITATIONS:
//   * interact() needs Hero::belongings and the Pickaxe item, both unported:
//     the hero branch refuses loudly. The non-hero branch returns true.
//   * BossHealthBar, GLog, Dungeon.fail, Splash, Sample, CharSprite and the
//     Music fade are unported UI/VFX/SFX: skipped where they have no
//     game-state effect, refused where Java would then run gameplay (hero
//     death). GameScene.targetedCell is wired (a no-op without a scene).
//   * Actor.add(new Pushing(...)) is a visual actor; the position change and
//     occupyCell that Java performs after it are ported.
//   * The "sprite" key is written as Java's Class toString ("class X") but
//     restoring a sprite class is a no-op: sprites are unported.
//   * beckon() is a C++ SHADOW of the non-virtual Mob::beckon.
#pragma once

#include <cstdint>
#include <vector>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class CrystalSpire : public Mob {
public:
	CrystalSpire();

	const char* javaClassName() const override;

	// Java: private float abilityCooldown; (:82). Public for the test.
	float abilityCooldown = 0.0f;
	// Java: private static final int ABILITY_CD = 15; (:83)
	static constexpr int32_t ABILITY_CD = 15;
	// Java: private ArrayList<ArrayList<Integer>> targetedCells (:85).
	// std::vector is the port-wide ArrayList; public for the test.
	std::vector<std::vector<int32_t>> targetedCells;
	// Java: private int hits = 0; (:312). Public for the test.
	int32_t hits = 0;

	// Java: @Override protected boolean act() (:88-212)
	bool act() override;

	// Java: @Override public void beckon(int cell) (:284-287) -- do nothing.
	// C++ SHADOW of the non-virtual Mob::beckon.
	void beckon(int32_t cell);

	// Java: @Override public boolean reset() (:289-292)
	bool reset() override;

	// Java: @Override public void damage(int dmg, Object src) (:294-300)
	void damage(int32_t dmg, const Char::DamageSource& src) override;

	// Java: @Override public boolean isInvulnerable(Class effect) (:302-305)
	bool isInvulnerable(const char* effect) override;

	// Java: @Override public boolean add( Buff buff ) (:307-310)
	bool add(const spd::Ref<buffs::Buff>& buff) override;

	// Java: @Override public boolean interact(Char c) (:314-471). Char has no
	// interact() in the port, so this is a plain member.
	bool interact(Char* c);

	// Java: @Override public float spawningWeight() (:488-491)
	float spawningWeight() override;

	// Java: @Override public void storeInBundle(Bundle bundle) (:499-513)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle(Bundle bundle)
	// (:515-536)
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: public static class SpireSpike{} (:214) -- the magic damage
	// source. Not a Bundlable, so no registry entry.
	class SpireSpike {};

protected:
	// Java: Char.throwItems() (Char.java:211-226), called from act() because
	// this mob is IMMOVABLE. Reproduced for the representable state (no heap
	// on the cell); a HEAP-typed heap refuses at the unported drop.
	void throwItems() override;

private:
	// Java: private void diamondAOEAttack() (:216-232)
	void diamondAOEAttack();

	// Java: private ArrayList<Integer> spreadDiamondAOE(
	//         ArrayList<Integer> currentCells) (:234-245)
	std::vector<int32_t> spreadDiamondAOE(
		const std::vector<int32_t>& currentCells);

	// Java: private void lineAttack() (:247-269)
	void lineAttack();
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
