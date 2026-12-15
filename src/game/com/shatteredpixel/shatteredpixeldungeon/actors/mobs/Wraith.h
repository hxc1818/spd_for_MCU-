// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Wraith (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Wraith.java (175 lines)
//
// An intangible undead minion: 1 HP, no EXP, flying, never chosen by the
// spawner, whose combat numbers scale with a `level` that is saved and
// re-applied on restore.
//
// PORTED IN FULL (logic identical): the instance initializer (:46-58), the
// level save key and adjustStats-on-restore (:60-73), damageRoll (:75-78),
// attackSkill (:80-83), adjustStats (:85-89), spawningWeight (:91-94),
// reset (:96-100), spawnAround (:102-110) and spawnAt's placement logic
// (:112-173).
//
// SEAMS / LIMITATIONS (documented at each site in the .cpp):
//   * spawnAt's no-class branch needs RatSkull.exoticChanceMultiplier() and
//     TormentedSpirit (both unported): it refuses loudly, before the RNG draw
//     Java makes after the multiplier (the multiplier is evaluated first).
//   * Reflection.newInstance(wraithClass) is the registry in the port; only
//     Wraith itself is ported, so any other Wraith subclass refuses loudly.
//   * GameScene.add(Mob, float) is not in the M1 GameScene port: the level
//     and scheduler halves are reproduced at the call site, exactly like
//     Ghoul.cpp/Swarm.cpp.
//   * WraithSprite's alpha/AlphaTweener/particle burst is rendering only: it
//     is skipped while the headless sprite is null and refuses loudly if a
//     sprite ever exists.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class Wraith : public Mob {
public:
	Wraith();

	const char* javaClassName() const override;

	// Java: protected int level; (:44). Public here because the unit test
	// reads it (the port exposes Java-protected state when a test needs it,
	// compare Guard::chainsUsed).
	int32_t level = 0;

	// Java: @Override public void storeInBundle(Bundle bundle) (:62-66)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle(Bundle bundle) (:68-73)
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: @Override public int damageRoll() (:75-78)
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill(Char target) (:80-83)
	int32_t attackSkill(Char* target) override;

	// Java: public void adjustStats(int level) (:85-89). The parameter is
	// renamed lvl so it cannot shadow the `level` field (Java writes
	// `this.level = level`).
	void adjustStats(int32_t lvl);

	// Java: @Override public float spawningWeight() (:91-94)
	float spawningWeight() override;

	// Java: @Override public boolean reset() (:96-100)
	bool reset() override;

	// Java: public static void spawnAround(int pos) (:102-104) and
	// spawnAround(int pos, Class<? extends Wraith> wraithClass) (:106-110).
	// The Java Class is the dotted registry name; nullptr is Java's null.
	static void spawnAround(int pos);
	static void spawnAround(int pos, const char* wraithClass);

	// Java: public static Wraith spawnAt(int pos) (:112-114) and
	// spawnAt(int pos, Class<? extends Wraith> wraithClass) (:116-118).
	static spd::Ref<Wraith> spawnAt(int pos);
	static spd::Ref<Wraith> spawnAt(int pos, const char* wraithClass);

private:
	// Java: private static Wraith spawnAt(int pos,
	//         Class<? extends Wraith> wraithClass, boolean allowAdjacent)
	// (:120-173)
	static spd::Ref<Wraith> spawnAt(int pos, const char* wraithClass,
	                               bool allowAdjacent);
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
