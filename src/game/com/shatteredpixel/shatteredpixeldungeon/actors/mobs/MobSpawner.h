// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.MobSpawner (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   MobSpawner.java (278 lines)
//
// WHAT THIS IS: the level respawner. It is an Actor with BUFF_PRIO that, on
// every turn, tops the floor up to Level.mobLimit() and pays the level's
// respawn cooldown. The rest of the file is the per-depth mob rotation:
// getMobRotation() = standardMobRotation() + addRareMobs() + swapMobAlts(),
// shuffled.
//
// REPRESENTATION
//   * Java Class<? extends Mob> is spd::Class* (the save registry entry,
//     compat/Bundle.h). The generic is erased exactly as it is in Java; the
//     classes are Mob subclasses by construction.
//   * RARE_ALTS (Java: public static final HashMap<Class,Class>) becomes a
//     lazily-built accessor, rareAlts(), because C++ static initialisation
//     order across translation units is unspecified and the map needs the
//     registry entries of the mob TUs to exist. Elemental and Shaman are
//     referenced through their real random() factories, so their TUs link
//     directly; every other mob is named only as a dotted string, so a
//     never-called volatile thunk in MobSpawner.cpp keeps its TU alive.
//
// SEAMS (function pointers, installed via set*(); nullptr restores the
// default -- the Random::setErrorHandler style used throughout the port):
//   * Level::spawnMob(int) and Level::respawnCooldown() are LOUD STUBS in
//     Level.cpp (owned by another worker). act()/resetCooldown() call them
//     through two seams so the spawning logic is testable now and Level can
//     install the real calls when it is wired.
//   * Challenge.DuelParticipant is unported. The check is Java's
//     `Dungeon.hero.buff(Challenge.DuelParticipant.class) == null`, expressed
//     as Char::buffs(<the class's dotted name>) -- the assignable-version the
//     Java Class argument means. With no hero it is Java's "hero has nothing"
//     value (no duel), and no ported buff can match the name.
//   * RatSkull.exoticChanceMultiplier() in swapMobAlts(): unported. With no
//     RatSkull equipped Java returns 1f, the only state this port can
//     represent, so the factor is written as 1f with a TODO (the Elemental
//     precedent).
//
// TEST VISIBILITY: standardMobRotation/addRareMobs/swapMobAlts are private in
// Java. They are public here so the rotation pools, rare insertions and alt
// swaps can be tested without depending on a particular seed's RNG stream --
// the same "public for tests and subclasses" decision Mob.h made for its AI
// states.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_map.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class MobSpawner : public Actor {
public:
	MobSpawner();

	// Bundlable: Actor.javaClassName() stays pure (Actor.h), so every
	// concrete actor spells its exact Java name.
	const char* javaClassName() const override;

	// Java: @Override protected boolean act() (:39-57). Public here because
	// the port's mob classes expose act() publicly (Rat.h, Mob.h) and tests
	// drive it directly.
	bool act() override;

	// Java: public void resetCooldown() (:59-62)
	void resetCooldown();

	// Java: public static ArrayList<Class<? extends Mob>> getMobRotation(int)
	// (:64-70): standard rotation, then rare mobs, then alt swaps, shuffled.
	static spd::ArrayList<const spd::Class*> getMobRotation(int depth);

	// Java: private static ArrayList<Class<? extends Mob>>
	// standardMobRotation(int) (:72-214). Public for tests (see the header
	// note). Returns the unshuffled pool for the depth.
	static spd::ArrayList<const spd::Class*> standardMobRotation(int depth);

	// Java: public static void addRareMobs(int, ArrayList<Class<? extends
	// Mob>>) (:216-243). Appends one rarely-spawned mob at depths 4/9/14/19
	// with a 2.5% chance each.
	static void addRareMobs(int depth,
	                        spd::ArrayList<const spd::Class*>& rotation);

	// Java: private static void swapMobAlts(ArrayList<Class<? extends Mob>>)
	// (:245-257). Each entry is independently replaced by its RARE_ALTS
	// entry with a 1/50 chance (x RatSkull's multiplier, unported -> 1).
	static void swapMobAlts(spd::ArrayList<const spd::Class*>& rotation);

	// Java: public static final HashMap<Class<? extends Mob>,
	// Class<? extends Mob>> RARE_ALTS (:259-277). Lazily built; insertion
	// order is Java's static-block order (the port's HashMap order decision).
	static const spd::HashMap<const spd::Class*, const spd::Class*>&
	rareAlts();

	// ------------------------------------------------------------------
	// SEAM: Level::spawnMob(int disLimit) (Level.java:776-800).
	// Default: call Dungeon.level.spawnMob(disLimit) (a loud stub today).
	// ------------------------------------------------------------------
	typedef bool (*SpawnMobFn)(int disLimit);
	static void setSpawnMobFn(SpawnMobFn fn);

	// ------------------------------------------------------------------
	// SEAM: Level::respawnCooldown() (Level.java:758-774).
	// Default: call Dungeon.level.respawnCooldown() (a loud stub today).
	// ------------------------------------------------------------------
	typedef float (*RespawnCooldownFn)();
	static void setRespawnCooldownFn(RespawnCooldownFn fn);
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
