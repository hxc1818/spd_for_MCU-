// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Tengu.java (1142 lines)
//
// The second dungeon boss: a 200 HP (250 under STRONGER_BOSSES) assassin that
// teleports around the arena whenever a hit crosses an HP bracket, and in
// phase 2 -- below half health -- throws bombs, fans of fire, and shocker
// machines at the hero between jumps.
//
// PORTED IN FULL (logic identical):
//   * the instance initializer (:87-99): challenge-aware HP/HT, EXP 20,
//     defenseSkill 15, the TenguSprite dotted name, BOSS, viewDistance 12 and
//     the Hunting replacement; the second initializer (:349-354) adding
//     Roots/Blindness/Dread/Terror to immunities;
//   * damageRoll (:101-104), attackSkill (:106-113), drRoll (:115-118);
//   * add(Buff) (:123-129) -- Tengu is immune to buffs while it is not in the
//     level, except Doom and while a save is loading;
//   * damage (:131-204): the level-membership gate, the HP-bracket clamp, the
//     LockedFloor time credit, the phase-2-over branch and the phase-1
//     transition, and the deferred jump actor;
//   * isAlive (:206-209), die (:211-233), canAttack (:235-238), jump (:240-328),
//     notice (:330-347) and the save format (:356-382);
//   * the Hunting state (:384-429), including its own unreachable-target rules;
//   * the ability machinery (:431-559): lastAbility/abilitiesUsed/arenaJumps/
//     abilityCooldown, canUseAbility, targetAbilityUses and useAbility;
//   * throwBomb/throwFire/throwShocker (:566-605, :749-764, :932-973);
//   * BombAbility (:607-743) + BombItem (:708-742);
//   * FireAbility (:766-925) + FireBlob (:846-924);
//   * ShockerAbility (:975-1141) + ShockerBlob (:1041-1100) + ShockerItem
//     (:1102-1139).
//
// PORT SEAMS / LIMITATIONS (each documented at its site in the .cpp):
//   * PrisonBossLevel is unported. Its State enum is mirrored as
//     PrisonBossState and installable through setPrisonBossStateForTest();
//     progress() is recorded in progressCalls instead of being run. A level
//     that actually claims to be a PrisonBossLevel refuses loudly rather than
//     silently guessing its state.
//   * TengusMask (ported in parallel) is resolved by dotted name through
//     spd::findClass() without including its header; the actual drop needs the
//     unported Level::drop.
//   * The sprite layer (TenguSprite, MissileSprite, Lightning, CellEmitter,
//     FloatingText, particles), audio (Sample/Music), GLog, Badges,
//     BossStatistics UI, BossHealthBar, GameScene and DriedRose are unported.
//     Visual call sites are guarded by the null sprite (the only representable
//     state) and a non-null sprite refuses loudly; the boss-health-bar
//     assignment is modelled with the bossBarAssigned stand-in.
//   * The missile callback in throwBomb/throwShocker is asynchronous VFX in
//     Java. The port performs the representable gameplay synchronously: the
//     item is armed on its target cell and thrower.next() runs immediately.
//   * Hero statistics counters ARE ported: the badge flag is cleared and
//     bossScores[1] adjusted exactly where Java does it, with the same
//     array-bounds refusal DM300 uses.
//
// NAME DEVIATIONS: none in game logic. Java-private fields the unit test
// drives are public here (the Goo/DM300 convention), and bossBarAssigned /
// progressCalls are documented stand-ins for unported UI / level state.
#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_map.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class Tengu : public Mob {
public:
	// PORT SEAM -- PrisonBossLevel is unported. This mirrors
	// PrisonBossLevel.State's declaration order exactly (START, FIGHT_START,
	// FIGHT_PAUSE, FIGHT_ARENA, WON). A test installs it with
	// setPrisonBossStateForTest(); a level whose javaClassName() is the real
	// PrisonBossLevel refuses loudly (its state cannot be read here).
	enum class PrisonBossState {
		START,
		FIGHT_START,
		FIGHT_PAUSE,
		FIGHT_ARENA,
		WON
	};

	static void setPrisonBossStateForTest(PrisonBossState state);
	static void clearPrisonBossStateForTest();

	Tengu();
	~Tengu() override = default;

	const char* javaClassName() const override;

	// -----------------------------------------------------------------
	// Stats (:101-118).
	// -----------------------------------------------------------------
	int32_t damageRoll() override;
	int32_t attackSkill(Char* target) override;
	int32_t drRoll() override;

	// Java: @Override protected boolean canAttack( Char enemy ) (:235-238)
	bool canAttack(Char* enemy) override;

	// Java: @Override public boolean add(Buff buff) (:123-129)
	bool add(const spd::Ref<buffs::Buff>& buff) override;

	// Java: @Override public void damage(int dmg, Object src) (:131-204)
	void damage(int32_t dmg, const Char::DamageSource& src) override;

	// Java: @Override public boolean isAlive() (:206-209)
	bool isAlive() const override;

	// Java: @Override public void die( Object cause ) (:211-233). The cause
	// is gone with Char's parameterless die(); the unported drops are named
	// in the .cpp.
	void die() override;

	// Java: @Override public void notice() (:330-347). C++ SHADOW of Mob's
	// non-virtual notice() (the Goo/DM300 divergence note).
	void notice();

	// Java: private void jump() (:240-328). Public for the unit test.
	void jump();

	// -----------------------------------------------------------------
	// Ability state (:431-559). Java-private, public for the unit test.
	// -----------------------------------------------------------------
	static constexpr int32_t BOMB_ABILITY = 0;
	static constexpr int32_t FIRE_ABILITY = 1;
	static constexpr int32_t SHOCKER_ABILITY = 2;

	// Java: private static Char throwingChar; (:436). Java-private; public
	// here so the nested item classes and the test share it without relying
	// on transitive nesting access (the port's public-for-test rule).
	static Char* throwingChar;

	// Java: private int lastAbility = -1; (:438)
	int32_t lastAbility = -1;
	// Java: private int abilitiesUsed = 0; (:439)
	int32_t abilitiesUsed = 0;
	// Java: private int arenaJumps = 0; (:440)
	int32_t arenaJumps = 0;
	// Java: private int abilityCooldown = 2; (:443)
	int32_t abilityCooldown = 2;
	// Java: boolean loading = false; (:120)
	bool loading = false;

	// Stand-in for the unported BossHealthBar.isAssigned()/assignBoss() pair.
	bool bossBarAssigned = false;

	// Stand-in for PrisonBossLevel.progress(): the unported level owns the
	// real transition, so the port records each request instead. Phase-1
	// transitions increment it synchronously; the arena-death branch does so
	// when its delayed actor runs (exactly Java's ordering).
	int32_t progressCalls = 0;

	// Java: public boolean canUseAbility() (:450-480)
	bool canUseAbility();
	// Java: private int targetAbilityUses() (:482-490)
	int32_t targetAbilityUses() const;
	// Java: public boolean useAbility() (:492-559)
	bool useAbility();

	// Java: public static boolean throwBomb(Char, Char) (:566-605)
	static bool throwBomb(Char* thrower, Char* target);
	// Java: public static boolean throwFire(Char, Char) (:749-764)
	static bool throwFire(Char* thrower, Char* target);
	// Java: public static boolean throwShocker(Char, Char) (:932-973)
	static bool throwShocker(Char* thrower, Char* target);

	// -----------------------------------------------------------------
	// Save (:356-382). Keys are Java's verbatim.
	// -----------------------------------------------------------------
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// -----------------------------------------------------------------
	// Nested classes. Declared here and defined after Tengu's closing brace
	// (the port's nested-class layout).
	// -----------------------------------------------------------------
	class Hunting;
	class BombAbility;
	class FireAbility;
	class ShockerAbility;

private:
	// The Ref `this` needs wherever Java passed the Tengu into the buff
	// factories or the delayed actors. Unmanaged instances are outside the
	// ownership contract and refuse loudly.
	spd::Ref<Tengu> selfRef();
};

// ---------------------------------------------------------------------------
// Hunting (:384-429): always hunting, with simpler rules because Tengu never
// walks a path -- it jumps.
// ---------------------------------------------------------------------------
class Tengu::Hunting : public Mob::Hunting {
public:
	explicit Hunting(Tengu& tengu);
	bool act(bool enemyInFOV, bool justAlerted) override;

protected:
	// Java: @Override protected boolean handleUnreachableTarget(
	//     boolean enemyInFOV, boolean justAlerted) (:408-428).
	// A C++ SHADOW of the non-virtual Mob::Hunting method: act() above calls
	// this one, while a call from inside Mob::Hunting::act would bind the
	// base (the Golem.h note). Mob::recentlyAttackedBy is private in the
	// frozen Mob.h, so the clear before doAttack is documented in the .cpp.
	bool handleUnreachableTarget(bool enemyInFOV, bool justAlerted);

private:
	Tengu& tengu_;
};

// ---------------------------------------------------------------------------
// BombAbility (:607-743) and its thrown BombItem (:708-742).
// ---------------------------------------------------------------------------
class Tengu::BombAbility : public buffs::Buff {
public:
	// Java: public int bombPos = -1; (:609)
	int32_t bombPos = -1;
	// Java: private int timer = 3; (:610)
	int32_t timer = 3;

	bool act() override;

	// Java: @Override public void fx(boolean on) (:673-689) -- particle VFX.
	void fx(bool on) override;

	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

	// Java: public static class BombItem extends Item (:708-742)
	class BombItem;
};

// Java (:708): public static class BombItem extends Item.
class Tengu::BombAbility::BombItem : public items::Item {
public:
	BombItem();
	~BombItem() override = default;

	// Java: @Override public boolean doPickUp(Hero hero, int pos)
	// (:717-721). GLog.w is unported; the refusal result is Java's.
	bool doPickUp(actors::hero::Hero* hero, int32_t pos) override;

	// Java: @Override protected void onThrow(int cell) (:723-732).
	// Public here: Java's protected access was satisfied by nesting inside
	// Tengu; C++ protected access is not, and throwBomb is the Java caller.
	void onThrow(int32_t cell) override;

	// Java: @Override public Emitter emitter() (:734-741) -- smoke spew.
	watabou::noosa::particles::Emitter* emitter() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// ---------------------------------------------------------------------------
// FireAbility (:766-925) and its FireBlob (:846-924).
// ---------------------------------------------------------------------------
class Tengu::FireAbility : public buffs::Buff {
public:
	// Java: public int direction; (:768) -- CIRCLE8 index.
	int32_t direction = 0;
	// Java: private int[] curCells; (:769). std::nullopt is Java's null.
	std::optional<std::vector<int32_t>> curCells;

	// Java: HashSet<Integer> toCells = new HashSet<>(); (:771)
	spd::HashSet<int32_t> toCells;

	bool act() override;

	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

	// Java: private void spreadFromCell( int cell ) (:809-819)
	void spreadFromCell(int32_t cell);
	// Java: private int left(int direction) (:821-823)
	static int32_t left(int32_t direction);
	// Java: private int right(int direction) (:825-827)
	static int32_t right(int32_t direction);

	// Java: public static class FireBlob extends Blob (:846-924)
	class FireBlob;
};

// Java (:846): public static class FireBlob extends Blob.
class Tengu::FireAbility::FireBlob : public blobs::Blob {
public:
	FireBlob();

	// Java: @Override public void use(BlobEmitter emitter) (:913-918)
	void use(effects::BlobEmitter* emitter) override;

	// Java: @Override public String tileDesc() (:920-923)
	spd::String tileDesc() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java: @Override protected void evolve() (:853-911)
	void evolve() override;
};

// ---------------------------------------------------------------------------
// ShockerAbility (:975-1141), its ShockerBlob (:1041-1100) and ShockerItem
// (:1102-1139).
// ---------------------------------------------------------------------------
class Tengu::ShockerAbility : public buffs::Buff {
public:
	// Java: public int shockerPos; (:977)
	int32_t shockerPos = 0;
	// Java: private Boolean shockingOrdinals = null; (:978). std::nullopt is
	// Java's null.
	std::optional<bool> shockingOrdinals;

	bool act() override;

	// Java: private void spreadblob() (:1015-1022)
	void spreadblob();

	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

	// Java: public static class ShockerBlob extends Blob (:1041-1100)
	class ShockerBlob;
	// Java: public static class ShockerItem extends Item (:1102-1139)
	class ShockerItem;
};

// Java (:1041): public static class ShockerBlob extends Blob.
class Tengu::ShockerAbility::ShockerBlob : public blobs::Blob {
public:
	ShockerBlob();

	// Java: @Override public void use(BlobEmitter emitter) (:1089-1094)
	void use(effects::BlobEmitter* emitter) override;

	// Java: @Override public String tileDesc() (:1096-1099)
	spd::String tileDesc() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java: @Override protected void evolve() (:1048-1087)
	void evolve() override;
};

// Java (:1102): public static class ShockerItem extends Item.
class Tengu::ShockerAbility::ShockerItem : public items::Item {
public:
	ShockerItem();
	~ShockerItem() override = default;

	// Java: @Override public boolean doPickUp(Hero hero, int pos)
	// (:1111-1115). GLog.w is unported; the refusal result is Java's.
	bool doPickUp(actors::hero::Hero* hero, int32_t pos) override;

	// Java: @Override protected void onThrow(int cell) (:1117-1129).
	// Public here for the same reason as BombItem::onThrow.
	void onThrow(int32_t cell) override;

	// Java: @Override public Emitter emitter() (:1131-1138) -- spark pour.
	watabou::noosa::particles::Emitter* emitter() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
