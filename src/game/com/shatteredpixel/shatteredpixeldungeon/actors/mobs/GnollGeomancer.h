// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGeomancer
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   GnollGeomancer.java (917 lines)
//
// The Blacksmith-quest boss: an immobile geomancer encased in RockArmor that
// carves tunnels through the Mining level, dashes between its sappers, throws
// boulders and drops rockfalls. Its HP bar has three brackets; it cannot die
// before the final one.
//
// PORTED:
//   * the instance initializer (:68-88): HP 150, EXP 20, actPriority
//     MOB_PRIO-1, Sleeping/Hunting states, viewDistance 12, BOSS/IMMOVABLE;
//   * act()'s sapper-spawn cache and thrown-rock resolution (:99-131);
//   * isInvulnerable (:133-138), add()'s sleeping immunity (:140-148),
//     damageRoll/attackSkill/drRoll (:150-163), reset/spawningWeight
//     (:165-173), heroShouldInteract (:175-178), getCloser/getFurther
//     (:180-188);
//   * damage()'s HP-bracket clamp and RockArmor refresh (:268-295) and
//     isAlive()'s bracket gate (:299-303);
//   * linkSapper/hasSapper/loseSapper (:305-325);
//   * carveRockAndDash() (:327-485): sapper choice, ballistic dash, terrain
//     carving, flag rebuild and the dash move;
//   * the static rock helpers: prepRockThrowAttack (:657-695),
//     doRockThrowAttack (:700-762), prepRockFallAttack (:771-834);
//   * description() (:499-514), die()'s terrain clearing (:516-543),
//     beckon() (:545-552), the Sleeping/Hunting states (:554-653);
//   * the save keys (:866-916);
//   * the nested classes: Boulder (an Item), GnollRockFall (a
//     DelayedRockFall), RockArmor (a ShieldBuff), each registered under its
//     exact JVM binary name.
//
// SEAMS / LIMITATIONS (each named at its site in the .cpp):
//   * interact() (:192-266) needs Hero::belongings and the Pickaxe item, both
//     unported; Char::interact (the non-hero branch) is unported too. It
//     refuses loudly.
//   * Blacksmith.Quest.beatBoss() in die() is an unported NPC (another
//     Wave 32A worker owns actors/mobs/npcs): documented and skipped; the
//     representable terrain-clearing loop after it is ported.
//   * BossHealthBar (:290, :234, :404, :522), CellEmitter/Speck/Splash,
//     Sample/Music/Game are unported VFX/SFX/UI: skipped where they have no
//     game-state effect. Pushing is ported but visual-only, so its actor add
//     is skipped too. The targeted-cell warnings are wired (no-ops without a
//     scene).
//   * Dungeon.level.drop (the DarkGold drop in carveRockAndDash) and
//     Heap.sprite.drop are loud stubs; the drop site refuses.
//   - heroShouldInteract()/getCloser()/getFurther()/beckon() are C++ SHADOWS:
//     frozen Mob.h declares them non-virtual.
//   * doRockThrowAttack's missile callback is asynchronous in Java; the port
//     runs its body inline (the DM300::dropRocks precedent). The rocksInFlight
//     counter and the callback's source.next()/knockedChars bookkeeping only
//     coordinate the animation, so next() is not called (a SEAM comment at the
//     site); the per-volley knocked set is still honoured.
//   * Actor.add(new Pushing(...)) in carveRockAndDash is a visual actor; the
//     dash's pos change is already applied, so it is skipped.
#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "compat/Bundle.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ShieldBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DelayedRockFall.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class GnollSapper;

class GnollGeomancer : public Mob {
public:
	GnollGeomancer();

	const char* javaClassName() const override;

	// Java's private state, public here so the unit test can drive and
	// observe it (the Goo convention). Names keep the Java spelling.
	int32_t abilityCooldown;
	bool lastAbilityWasRockfall = false;
	// Java: private int[] throwingRocksFromPos = null; (:93)
	std::optional<std::vector<int32_t>> throwingRocksFromPos;
	// Java: private int throwingRockToPos = -1; (:94)
	int32_t throwingRockToPos = -1;
	// Java: private int sapperID = -1; (:96)
	int32_t sapperID = -1;
	// Java: private int[] sapperSpawns = null; (:97)
	std::optional<std::vector<int32_t>> sapperSpawns;
	// Java: int hits = 0; (:190)
	int32_t hits = 0;
	// Java: private boolean inFinalBracket = false; (:297)
	bool inFinalBracket = false;

	// Java: @Override protected boolean act() (:99-131)
	bool act() override;

	// Java: @Override public boolean isInvulnerable(Class effect) (:133-138)
	bool isInvulnerable(const char* effect) override;

	// Java: @Override public boolean add(Buff buff) (:140-148)
	bool add(const spd::Ref<buffs::Buff>& buff) override;

	// Java: @Override public int damageRoll() (:150-153)
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill( Char target ) (:155-158)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int drRoll() (:160-163)
	int32_t drRoll() override;

	// Java: @Override public boolean reset() (:165-168)
	bool reset() override;

	// Java: @Override public float spawningWeight() (:170-173)
	float spawningWeight() override;

	// Java: @Override public boolean heroShouldInteract() (:175-178).
	// C++ SHADOW of the non-virtual Mob::heroShouldInteract.
	bool heroShouldInteract();

	// Java: @Override protected boolean getCloser(int target) (:180-183).
	// C++ SHADOW of the non-virtual Mob::getCloser.
	bool getCloser(int target);

	// Java: @Override protected boolean getFurther(int target) (:185-188).
	// C++ SHADOW of the non-virtual Mob::getFurther.
	bool getFurther(int target);

	// Java: @Override public boolean interact(Char c) (:192-266). Char has no
	// interact() in the port, so this is a plain member.
	bool interact(Char* c);

	// Java: @Override public void damage(int dmg, Object src) (:268-295)
	void damage(int32_t dmg, const Char::DamageSource& src) override;

	// Java: @Override public boolean isAlive() (:299-303). const because the
	// frozen Char.h declares it const (Brute's documented divergence).
	bool isAlive() const override;

	// Java: public void linkSapper( GnollSapper sapper ) (:305-310)
	void linkSapper(GnollSapper* sapper);

	// Java: public boolean hasSapper() (:312-316)
	bool hasSapper();

	// Java: public void loseSapper() (:318-325)
	void loseSapper();

	// Java: @Override public String description() (:499-514)
	spd::String description() override;

	// Java: @Override public void die(Object cause) (:516-543). The cause is
	// gone with Char's parameterless die() (Char.h).
	void die() override;

	// Java: @Override public void beckon(int cell) (:545-552). C++ SHADOW.
	void beckon(int32_t cell);

	// Java: private class Sleeping extends Mob.Sleeping (:554-560)
	class Sleeping : public Mob::Sleeping {
	public:
		explicit Sleeping(GnollGeomancer& g) : Mob::Sleeping(g) {}

	protected:
		void awaken(bool enemyInFOV) override;
	};

	// Java: private class Hunting extends Mob.Hunting (:562-653)
	class Hunting : public Mob::Hunting {
	public:
		explicit Hunting(GnollGeomancer& g) : Mob::Hunting(g), geomancer_(g) {}
		bool act(bool enemyInFOV, bool justAlerted) override;

	private:
		GnollGeomancer& geomancer_;
	};

	// Java: public static class Boulder extends Item (:764-768). The image
	// is a sprite-sheet constant (unported), so only identity is ported.
	class Boulder : public items::Item {
	public:
		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;
		const messages::MessageClass* messageClass() const override;
	};

	// Java: public static class GnollRockFall extends DelayedRockFall
	// (:836-862), registered as "...$GnollRockFall".
	class GnollRockFall : public DelayedRockFall {
	public:
		void affectChar(Char* ch) override;
		void affectCell(int32_t cell) override;
		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;
		const messages::MessageClass* messageClass() const override;
	};

	// Java: public static class RockArmor extends ShieldBuff (:864),
	// registered as "...$RockArmor".
	class RockArmor : public buffs::ShieldBuff {
	public:
		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;
		const messages::MessageClass* messageClass() const override;
	};

	// Java: public static Ballistica prepRockThrowAttack( Char target,
	//         Char source ) (:657-695). Java's null result is std::nullopt.
	static std::optional<mechanics::Ballistica> prepRockThrowAttack(
		Char* target, Char* source);

	// Java: public static void doRockThrowAttack( Char source, int from,
	//         int to ) (:700-762)
	static void doRockThrowAttack(Char* source, int32_t from, int32_t to);

	// Java: public static boolean prepRockFallAttack( Char target,
	//         Char source, int range, boolean avoidBarricades ) (:771-834)
	static bool prepRockFallAttack(Char* target, Char* source, int32_t range,
	                               bool avoidBarricades);

	// Java: @Override public void storeInBundle(Bundle bundle) (:877-894)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle(Bundle bundle) (:896-916)
	void restoreFromBundle(spd::Bundle& bundle) override;

protected:
	// Java: Char.throwItems() (Char.java:211-226), called from Char::act()
	// because this mob is IMMOVABLE. Reproduced for the representable state
	// (no heap on the cell); a HEAP-typed heap refuses at the unported drop.
	void throwItems() override;

private:
	// Java: private void carveRockAndDash() (:327-485)
	void carveRockAndDash();

	// Java: private ArrayList<Integer> spreadDiamondAOE(
	//         ArrayList<Integer> currentCells) (:487-497)
	std::vector<int32_t> spreadDiamondAOE(const std::vector<int32_t>& cells);
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
