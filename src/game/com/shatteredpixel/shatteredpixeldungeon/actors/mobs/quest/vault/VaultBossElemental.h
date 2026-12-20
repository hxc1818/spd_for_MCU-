// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault.
// VaultBossElemental (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   quest/vault/VaultBossElemental.java (1279 lines), including the seven
//   nested Buff classes:
//     PinCushionRemover, FireWall, FrostResist, FrostCone, FrostVortex,
//     ShockResist, LightningChase.
//
// WHAT THIS IS: the dwarven-vault elemental boss. It has 600 HP and cycles
// between the fire, frost and shock forms as damage crosses the five HP
// brackets; each form changes the melee damage range, the resistances and the
// two special attacks (a targeted bolt on spAttackCooldown, an arena effect
// -- a fire wall, a frost vortex or chasing lightning -- on envAttackCooldown).
//
// PORTED (logic identical):
//   * the instance initializer and constructor order (:83-97), including the
//     two cooldown draws and the Random.Int(3) form roll;
//   * damageRoll (:100-107), attackSkill (:109-112), drRoll (:114-117) and
//     defenseSkill's form-dependent branches (:119-135);
//   * the ElementalForm enum, formChances and changeForm (:137-159);
//   * setElementalForm's gameplay half (:165-210): the PinCushionRemover
//     affect, the Chill/Frost or Burning detach, the sp-attack reset, the
//     halved environment cooldown and the weakAnnounced reset;
//   * act (:218-294) including the cooldown ticks, the immediate zap
//     continuation, the hero-cooldown gate and lastEnemyPos bookkeeping;
//   * zap/onZapComplete (:296-319);
//   * defenseProc's shock counter-attack arithmetic (:321-338);
//   * damage (:342-422): the form resistances/weaknesses, the HP-bracket
//     change with Java's discarded second form roll, and the cooldown credits;
//   * die's unseal (:424-429);
//   * add (:443-463), the form properties (:465-476), resist (:478-484),
//     description (:486-502) and the exact save keys (:504-539);
//   * every nested buff's gameplay:
//       PinCushionRemover.act (:552-608) -- the pin cushion is scattered to
//         cells two steps from the boss, filtered by hero distance;
//       FireWall.act (:768-800) -- the 11-step wall moves `direction`, burns
//         every non-boss char in its two rows and ticks the duration down;
//       FrostResist/ShockResist.act (:904-912, :1279-1287);
//       FrostCone.act (:924-965) -- an expanding cone that damages and freezes;
//       FrostVortex.act (:1041-1099) -- the diamond spiral around the hero;
//       LightningChase.act (:1329-1424) -- a bolt that steers towards the hero.
//   * the fire/frost/shock setup and execution methods (:615-757, :872-894,
//     :1025-1028, :1213-1269, :1291-1314) with their RNG draws, cell
//     arithmetic and registry-named blobs/buffs.
//
// SEAMS / LIMITATIONS (unported dependencies, documented at each site in the
// .cpp):
//   * CharSprite / VaultBossElementalSprite / particles / CellEmitter -- the
//     sprite package is unported. Every visual branch is skipped while the
//     headless sprite is null (the only representable state) and refuses
//     loudly if a sprite ever exists. Samples and GLog lines are audio/text
//     only and are skipped with a comment.
//   * BossHealthBar / AttackIndicator -- unported UI. bossBarAssigned is the
//     documented stand-in for assignBoss() (the DM300 convention); the
//     AttackIndicator update is skipped.
//   * AntiMagic.RESISTS is ported, but `src instanceof Wand/ClericSpell` can
//     only be an exact class-name test under -fno-rtti: a CONCRETE wand's own
//     class name does not match the Wand base name. Documented at the site.
//   * Dungeon.hero.belongings.charge(0.2f) is unported -> loud refusal.
//   * Badges/Dungeon.fail on the hero-killed tails -> loud refusal.
//   * GameScene.checkedCell / bossSlain -- GameScene is ported without those;
//     skipped headless and refused when a scene exists. targetedCell is
//     wired (a no-op without a scene).
//   * Dungeon.observe() -- a loud stub; only called when a hero exists.
//
// C++ SHADOWS, NOT OVERRIDES (the frozen base declares them non-virtual):
//   * aggro(Char*)  -- Mob.h:273.
//   * properties()  -- Char.h:406.
//   * resist(Class) -- Char.h:278 (the parameter becomes the dotted class
//     name; Buff statics cannot dispatch here, the Ghoul::isActive limitation).
// Their Java overrides therefore only dispatch on direct VaultBossElemental
// calls, never from base-class code. Each is documented in the .cpp.
//
// NAME DEVIATIONS: setElementalForm's parameter is newForm (Java shadows its
// own `form` field; C++ forbids shadowing here). `form` is std::optional
// because Java's field is null until the constructor or a restore sets it.
#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_map.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {
namespace quest {
namespace vault {

class VaultBossElemental : public Mob {
public:
	// Java: public enum ElementalForm { FIRE, FROST, SHOCK, UNSTABLE }
	// (:137-142). UNSTABLE is currently unused, exactly like Java.
	enum class ElementalForm { FIRE, FROST, SHOCK, UNSTABLE };

	VaultBossElemental();
	~VaultBossElemental() override = default;

	const char* javaClassName() const override;

	// -----------------------------------------------------------------
	// Stats (:100-135).
	// -----------------------------------------------------------------
	int32_t damageRoll() override;
	int32_t attackSkill(Char* target) override;
	int32_t drRoll() override;
	int32_t defenseSkill(Char* enemy) override;

	// -----------------------------------------------------------------
	// Forms (:152-210).
	// -----------------------------------------------------------------
	void changeForm();
	// Java returns the nullable field; std::nullopt is Java's null.
	std::optional<ElementalForm> curForm() const;
	// Java's parameter shares the field's name; renamed to avoid shadowing.
	void setElementalForm(ElementalForm newForm);

	// Java: @Override public void aggro(Char ch) (:212-216). C++ SHADOW of the
	// non-virtual Mob::aggro (see the header note).
	void aggro(Char* ch);

	// Java: @Override protected boolean act() (:218-294)
	bool act() override;

	// Java: protected void zap() (:296-314) -- public here so the turn code
	// and tests can drive it (Java's sprite callback calls onZapComplete).
	void zap();
	// Java: public void onZapComplete() (:316-319)
	void onZapComplete();

	// Java: @Override public int defenseProc(Char enemy, int damage)
	// (:321-338)
	int32_t defenseProc(Char* enemy, int32_t damage) override;

	// Java: @Override public void damage(int dmg, Object src) (:342-422)
	void damage(int32_t dmg, const Char::DamageSource& src) override;

	// Java: @Override public void die(Object cause) (:424-429). The cause is
	// gone with Char's signature (Char.h documents the same drop).
	void die() override;

	// Java: @Override public CharSprite sprite() (:431-441) -- the sprite
	// package is unported, so this is Mob::sprite()'s documented refusal after
	// Java's initial changeForm().
	actors::sprites::CharSprite* sprite() override;

	// Java: @Override public boolean add(Buff buff) (:443-463)
	bool add(const spd::Ref<buffs::Buff>& buff) override;

	// Java: @Override public HashSet<Property> properties() (:465-476).
	// C++ SHADOW: Char::properties() is non-virtual (see the header note).
	spd::HashSet<Char::Property> properties() const;

	// Java: @Override public float resist(Class effect) (:478-484). C++
	// SHADOW of the non-virtual Char::resist; the Class becomes its dotted
	// Java name (see the header note).
	float resist(const char* effectClassName) const;
	using Char::resist;

	// Java: @Override public String description() (:486-502). Mob's body is
	// already a documented refusal (the mob Messages chain is unported).
	spd::String description() override;

	// Java: storeInBundle (:513-524) / restoreFromBundle (:526-539), Java's
	// exact keys.
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// -----------------------------------------------------------------
	// Fire form (:611-866).
	// -----------------------------------------------------------------
	void setupFireBall(Char* enemy);
	void doFireBall(int cell);
	void setupFireWall();

	// -----------------------------------------------------------------
	// Frost form (:868-1205).
	// -----------------------------------------------------------------
	void setupFrostCone(Char* enemy);
	void doFrostCone(int cell);
	void setupFrostVortex();

	// -----------------------------------------------------------------
	// Shock form (:1207-1504).
	// -----------------------------------------------------------------
	void setupLightningBolt(Char* enemy);
	void doLightningBolt(int cell);
	void setupLightningChase();

	// -----------------------------------------------------------------
	// The nested Buff classes. Java's static nested classes; each is a
	// concrete Bundlable and is registered under its '$' JVM name in the
	// .cpp. Fields Java kept private that the outer class (or the test)
	// reads are public here -- C++ gives an enclosing class no access to a
	// nested class's private members (the Wand::Charger convention).
	// -----------------------------------------------------------------

	// Java: public static class PinCushionRemover extends Buff (:542-609)
	class PinCushionRemover : public buffs::Buff {
	public:
		PinCushionRemover();
		bool act() override;
		const char* javaClassName() const override;

		// Java: public boolean preferGrouping = false; (:549)
		bool preferGrouping = false;
	};

	// Java: public static class FireWall extends Buff (:759-866)
	class FireWall : public buffs::Buff {
	public:
		FireWall();
		bool act() override;
		void fx(bool on) override;
		void storeInBundle(spd::Bundle& bundle) const override;
		void restoreFromBundle(spd::Bundle& bundle) override;
		const char* javaClassName() const override;

		// Java-private, public for the outer class and the test.
		std::vector<int32_t> cells;
		int32_t direction = 0;
		int32_t left = 11;

	private:
		void updateFX();
	};

	// Java: public static class FrostResist extends Buff (:897-913)
	class FrostResist : public buffs::Buff {
	public:
		FrostResist();
		bool act() override;
		const char* javaClassName() const override;
	};

	// Java: public static class FrostCone extends Buff (:915-1023)
	class FrostCone : public buffs::Buff {
	public:
		FrostCone();
		bool act() override;
		void fx(bool on) override;
		void storeInBundle(spd::Bundle& bundle) const override;
		void restoreFromBundle(spd::Bundle& bundle) override;
		const char* javaClassName() const override;

		// Java-private, public for the outer class and the test.
		int32_t startPos = 0;
		spd::HashSet<int32_t> cells;
		int32_t distance = 2;

	private:
		void updateFX();
	};

	// Java: public static class FrostVortex extends Buff (:1030-1205)
	class FrostVortex : public buffs::Buff {
	public:
		FrostVortex();
		bool act() override;
		void fx(bool on) override;
		void storeInBundle(spd::Bundle& bundle) const override;
		void restoreFromBundle(spd::Bundle& bundle) override;
		const char* javaClassName() const override;

		// Java-private, public for the outer class and the test.
		int32_t targetCell = -1;
		int32_t distance = -1000;
		bool fullVortex = false;
		bool altDirection = false;

	private:
		void updateFX();
		int32_t getFurthestValid(int32_t start, int32_t dirX, int32_t dirY);
		spd::HashSet<int32_t> getCells(int32_t start, int32_t dist,
		                              int32_t dirX, int32_t dirY);
	};

	// Java: public static class ShockResist extends Buff (:1272-1288)
	class ShockResist : public buffs::Buff {
	public:
		ShockResist();
		bool act() override;
		const char* javaClassName() const override;
	};

	// Java: public static class LightningChase extends Buff (:1316-1504)
	class LightningChase : public buffs::Buff {
	public:
		LightningChase();
		bool act() override;
		void fx(bool on) override;
		void storeInBundle(spd::Bundle& bundle) const override;
		void restoreFromBundle(spd::Bundle& bundle) override;
		const char* javaClassName() const override;

		// Java-private (except direction), public for the outer class and the
		// test.
		float direction = -1.0f;
		int32_t curCell = -1;
		int32_t midCell = -1;
		int32_t endCell = -1;

	private:
		void shockChar(Char* ch);
		void updateFX();

		// Java: private static float lastSFXTime = -1; (:1318)
		static float lastSFXTime;
	};

	// -----------------------------------------------------------------
	// State. Java-protected/private fields are public where the unit test
	// must read or drive them (the Guard::chainsUsed convention).
	// -----------------------------------------------------------------

	// Java: private ElementalForm form = null; (:143) -- null only initially.
	std::optional<ElementalForm> form;
	// Java: private float[] formChances = new float[]{2, 2, 2}; (:144)
	float formChances[3] = {2.0f, 2.0f, 2.0f};

	// Java: protected int envAttackCooldown = Random.NormalIntRange(10, 15);
	// (:146), spAttackCooldown (:147), spTargetCell (:148), lastEnemyPos
	// (:149). The draws happen in the constructor, in Java's field order.
	int32_t envAttackCooldown = 0;
	int32_t spAttackCooldown = 0;
	int32_t spTargetCell = -1;
	int32_t lastEnemyPos = -1;

	// Stand-in for the unported BossHealthBar.assignBoss(this) bookkeeping
	// (the DM300 convention).
	bool bossBarAssigned = false;

private:
	// Java: private boolean weakAnnounced = false; (:340)
	bool weakAnnounced = false;
	// Java: private int lightningOfs; (:1211)
	int32_t lightningOfs = 0;
};

}  // namespace vault
}  // namespace quest
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
