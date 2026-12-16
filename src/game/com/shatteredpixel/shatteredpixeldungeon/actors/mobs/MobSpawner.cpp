// SPD-MCU -- port of ...actors.mobs.MobSpawner. See MobSpawner.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/MobSpawner.h"

#include <string>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_map.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Acidic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Albino.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/ArmoredBrute.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Bandit.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Bat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Brute.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/CausticSlime.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Crab.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DM100.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DM200.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DM201.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Elemental.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Eye.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Ghoul.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Gnoll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/GnollExile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Golem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Guard.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/HermitCrab.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Monk.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Necromancer.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Scorpio.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Senior.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Shaman.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Skeleton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Slime.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Snake.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/SpectralNecromancer.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Spinner.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Succubus.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Swarm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Thief.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Warlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/RatSkull.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

namespace {

using spd::game::com::watabou::utils::Random;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.MobSpawner";

// Java: Challenge.DuelParticipant's binary name. The class is ported
// (abilities/duelist/Challenge.h); Char::buffs(Class.isInstance) is name-based
// in this port, so the binary name is all the check needs.
const char* const kDuelParticipantName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist."
	"Challenge$DuelParticipant";

// The package shared by every mob in the rotation.
const char* const kMobPackage =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.";

// Java: Reflection resolves a Class by name; the registry is this port's
// equivalent. A missing entry is a dropped registration, never a game state
// (Shaman::random's precedent), so it is loud.
const spd::Class* classNamed(const char* simpleName) {
	const std::string name = std::string(kMobPackage) + simpleName;
	const spd::Class* const cls = spd::findClass(name.c_str());
	if (cls == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"MobSpawner: %s is not registered", name.c_str());
	}
	return cls;
}

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.MobSpawner",
	MobSpawner);

// Every mob below is named only as a string, so a static library would drop
// its translation unit and its SPD_REGISTER_CLASS initialiser would never run.
// These never-called thunks supply the missing references; the volatile reads
// in getMobRotation() stop the optimiser discarding them (Inferno.cpp pattern).
spd::Ref<Acidic> (*volatile const kLinkAcidic)() = []() {
	return spd::makeRef<Acidic>();
};
spd::Ref<Albino> (*volatile const kLinkAlbino)() = []() {
	return spd::makeRef<Albino>();
};
spd::Ref<ArmoredBrute> (*volatile const kLinkArmoredBrute)() = []() {
	return spd::makeRef<ArmoredBrute>();
};
spd::Ref<Bandit> (*volatile const kLinkBandit)() = []() {
	return spd::makeRef<Bandit>();
};
spd::Ref<Bat> (*volatile const kLinkBat)() = []() {
	return spd::makeRef<Bat>();
};
spd::Ref<Brute> (*volatile const kLinkBrute)() = []() {
	return spd::makeRef<Brute>();
};
spd::Ref<CausticSlime> (*volatile const kLinkCausticSlime)() = []() {
	return spd::makeRef<CausticSlime>();
};
spd::Ref<Crab> (*volatile const kLinkCrab)() = []() {
	return spd::makeRef<Crab>();
};
spd::Ref<DM100> (*volatile const kLinkDM100)() = []() {
	return spd::makeRef<DM100>();
};
spd::Ref<DM200> (*volatile const kLinkDM200)() = []() {
	return spd::makeRef<DM200>();
};
spd::Ref<DM201> (*volatile const kLinkDM201)() = []() {
	return spd::makeRef<DM201>();
};
spd::Ref<Eye> (*volatile const kLinkEye)() = []() {
	return spd::makeRef<Eye>();
};
spd::Ref<Ghoul> (*volatile const kLinkGhoul)() = []() {
	return spd::makeRef<Ghoul>();
};
spd::Ref<Gnoll> (*volatile const kLinkGnoll)() = []() {
	return spd::makeRef<Gnoll>();
};
spd::Ref<GnollExile> (*volatile const kLinkGnollExile)() = []() {
	return spd::makeRef<GnollExile>();
};
spd::Ref<Golem> (*volatile const kLinkGolem)() = []() {
	return spd::makeRef<Golem>();
};
spd::Ref<Guard> (*volatile const kLinkGuard)() = []() {
	return spd::makeRef<Guard>();
};
spd::Ref<HermitCrab> (*volatile const kLinkHermitCrab)() = []() {
	return spd::makeRef<HermitCrab>();
};
spd::Ref<Monk> (*volatile const kLinkMonk)() = []() {
	return spd::makeRef<Monk>();
};
spd::Ref<Necromancer> (*volatile const kLinkNecromancer)() = []() {
	return spd::makeRef<Necromancer>();
};
spd::Ref<Rat> (*volatile const kLinkRat)() = []() {
	return spd::makeRef<Rat>();
};
spd::Ref<Scorpio> (*volatile const kLinkScorpio)() = []() {
	return spd::makeRef<Scorpio>();
};
spd::Ref<Senior> (*volatile const kLinkSenior)() = []() {
	return spd::makeRef<Senior>();
};
spd::Ref<Skeleton> (*volatile const kLinkSkeleton)() = []() {
	return spd::makeRef<Skeleton>();
};
spd::Ref<Slime> (*volatile const kLinkSlime)() = []() {
	return spd::makeRef<Slime>();
};
spd::Ref<Snake> (*volatile const kLinkSnake)() = []() {
	return spd::makeRef<Snake>();
};
spd::Ref<SpectralNecromancer> (*volatile const kLinkSpectralNecromancer)() =
	[]() { return spd::makeRef<SpectralNecromancer>(); };
spd::Ref<Spinner> (*volatile const kLinkSpinner)() = []() {
	return spd::makeRef<Spinner>();
};
spd::Ref<Succubus> (*volatile const kLinkSuccubus)() = []() {
	return spd::makeRef<Succubus>();
};
spd::Ref<Swarm> (*volatile const kLinkSwarm)() = []() {
	return spd::makeRef<Swarm>();
};
spd::Ref<Thief> (*volatile const kLinkThief)() = []() {
	return spd::makeRef<Thief>();
};
spd::Ref<Warlock> (*volatile const kLinkWarlock)() = []() {
	return spd::makeRef<Warlock>();
};

// Java dereferences Dungeon.level directly (NPE when null); the port refuses
// loudly instead of touching a null Ref.
levels::Level& currentLevel(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java: Dungeon.hero.buff(Challenge.DuelParticipant.class) != null. With no
// hero the query takes Java's "hero has nothing" value (not in a duel).
bool isDuelParticipant(Char* hero) {
	if (hero == nullptr) {
		return false;
	}
	return !hero->buffs(kDuelParticipantName).isEmpty();
}

// SEAM defaults: Level::respawnCooldown() is wired; Level::spawnMob() is still
// a loud stub because its placement calls GameScene.add() (UI). act() and
// resetCooldown() route through these so a test (or the UI wave) can install
// the scene-backed pair.
bool defaultSpawnMob(int disLimit) {
	return currentLevel("MobSpawner::act").spawnMob(disLimit);
}
float defaultRespawnCooldown() {
	return currentLevel("MobSpawner::respawnCooldown").respawnCooldown();
}

MobSpawner::SpawnMobFn g_spawnMobFn = &defaultSpawnMob;
MobSpawner::RespawnCooldownFn g_respawnCooldownFn = &defaultRespawnCooldown;

}  // namespace

// Java's instance initializer: actPriority = BUFF_PRIO; (:35-37)
MobSpawner::MobSpawner() {
	actPriority_ = BUFF_PRIO;
}

const char* MobSpawner::javaClassName() const {
	return kName;
}

// Java: @Override protected boolean act() (:39-57)
//   if (Dungeon.level.mobCount() < Dungeon.level.mobLimit()) {
//       if (Dungeon.hero.buff(Challenge.DuelParticipant.class) == null
//               && Dungeon.level.spawnMob(12)) {
//           spend(Dungeon.level.respawnCooldown());
//       } else {
//           spend(TICK);
//       }
//   } else {
//       spend(Dungeon.level.respawnCooldown());
//   }
//   return true;
bool MobSpawner::act() {
	levels::Level& level = currentLevel("MobSpawner::act");

	if (level.mobCount() < level.mobLimit()) {
		Char* const hero = Dungeon::heroChar();
		// Java short-circuits: spawnMob is not called in a duel.
		if (!isDuelParticipant(hero) && g_spawnMobFn(12)) {
			spend(g_respawnCooldownFn());
		} else {
			// try again in 1 turn
			spend(TICK);
		}
	} else {
		spend(g_respawnCooldownFn());
	}

	return true;
}

// Java: public void resetCooldown() (:59-62)
//   spend(-cooldown());
//   spend(Dungeon.level.respawnCooldown());
void MobSpawner::resetCooldown() {
	spend(-cooldown());
	spend(g_respawnCooldownFn());
}

// Java: public static ArrayList<Class<? extends Mob>> getMobRotation(int depth)
// (:64-70)
spd::ArrayList<const spd::Class*> MobSpawner::getMobRotation(int depth) {
	// Keep every hand-registered mob TU linked (see the thunks above).
	(void)kLinkAcidic;
	(void)kLinkAlbino;
	(void)kLinkArmoredBrute;
	(void)kLinkBandit;
	(void)kLinkBat;
	(void)kLinkBrute;
	(void)kLinkCausticSlime;
	(void)kLinkCrab;
	(void)kLinkDM100;
	(void)kLinkDM200;
	(void)kLinkDM201;
	(void)kLinkEye;
	(void)kLinkGhoul;
	(void)kLinkGnoll;
	(void)kLinkGnollExile;
	(void)kLinkGolem;
	(void)kLinkGuard;
	(void)kLinkHermitCrab;
	(void)kLinkMonk;
	(void)kLinkNecromancer;
	(void)kLinkRat;
	(void)kLinkScorpio;
	(void)kLinkSenior;
	(void)kLinkSkeleton;
	(void)kLinkSlime;
	(void)kLinkSnake;
	(void)kLinkSpectralNecromancer;
	(void)kLinkSpinner;
	(void)kLinkSuccubus;
	(void)kLinkSwarm;
	(void)kLinkThief;
	(void)kLinkWarlock;

	spd::ArrayList<const spd::Class*> mobs = standardMobRotation(depth);
	addRareMobs(depth, mobs);
	swapMobAlts(mobs);
	Random::shuffle(mobs.vec());
	return mobs;
}

// Java: private static ArrayList<Class<? extends Mob>>
// standardMobRotation(int depth) (:72-214)
spd::ArrayList<const spd::Class*> MobSpawner::standardMobRotation(int depth) {
	// The elements of each braced list are evaluated left to right, exactly
	// like Java's Arrays.asList arguments -- important because Shaman.random()
	// and Elemental.random() draw from Random.
	switch (depth) {
		// Sewers. Java's `case 1: default:` shares one body; depth 1 is the
		// default branch here, which is behaviourally identical.
		case 2:
			// 2x rat, 1x snake, 2x gnoll
			return {classNamed("Rat"), classNamed("Rat"), classNamed("Snake"),
			        classNamed("Gnoll"), classNamed("Gnoll")};
		case 3:
			// 1x rat, 1x snake, 3x gnoll, 1x swarm, 1x crab
			return {classNamed("Rat"), classNamed("Snake"),
			        classNamed("Gnoll"), classNamed("Gnoll"),
			        classNamed("Gnoll"), classNamed("Swarm"),
			        classNamed("Crab")};
		case 4:
		case 5:
			// 1x gnoll, 1x swarm, 2x crab, 2x slime
			return {classNamed("Gnoll"), classNamed("Swarm"),
			        classNamed("Crab"), classNamed("Crab"),
			        classNamed("Slime"), classNamed("Slime")};

		// Prison
		case 6:
			// 3x skeleton, 1x thief, 1x swarm
			return {classNamed("Skeleton"), classNamed("Skeleton"),
			        classNamed("Skeleton"), classNamed("Thief"),
			        classNamed("Swarm")};
		case 7:
			// 3x skeleton, 1x thief, 1x DM-100, 1x guard
			return {classNamed("Skeleton"), classNamed("Skeleton"),
			        classNamed("Skeleton"), classNamed("Thief"),
			        classNamed("DM100"), classNamed("Guard")};
		case 8:
			// 2x skeleton, 1x thief, 2x DM-100, 2x guard, 1x necromancer
			return {classNamed("Skeleton"), classNamed("Skeleton"),
			        classNamed("Thief"), classNamed("DM100"),
			        classNamed("DM100"), classNamed("Guard"),
			        classNamed("Guard"), classNamed("Necromancer")};
		case 9:
		case 10:
			// 1x skeleton, 1x thief, 2x DM-100, 2x guard, 2x necromancer
			return {classNamed("Skeleton"), classNamed("Thief"),
			        classNamed("DM100"), classNamed("DM100"),
			        classNamed("Guard"), classNamed("Guard"),
			        classNamed("Necromancer"), classNamed("Necromancer")};

		// Caves
		case 11:
			// 3x bat, 1x brute, 1x shaman
			return {classNamed("Bat"), classNamed("Bat"),
			        classNamed("Bat"), classNamed("Brute"), Shaman::random()};
		case 12:
			// 2x bat, 2x brute, 1x shaman, 1x spinner
			return {classNamed("Bat"), classNamed("Bat"),
			        classNamed("Brute"), classNamed("Brute"),
			        Shaman::random(), classNamed("Spinner")};
		case 13:
			// 1x bat, 2x brute, 2x shaman, 2x spinner, 1x DM-200
			return {classNamed("Bat"), classNamed("Brute"),
			        classNamed("Brute"), Shaman::random(),
			        Shaman::random(), classNamed("Spinner"),
			        classNamed("Spinner"), classNamed("DM200")};
		case 14:
		case 15:
			// 1x bat, 1x brute, 2x shaman, 2x spinner, 2x DM-200
			return {classNamed("Bat"), classNamed("Brute"),
			        Shaman::random(), Shaman::random(),
			        classNamed("Spinner"), classNamed("Spinner"),
			        classNamed("DM200"), classNamed("DM200")};

		// City
		case 16:
			// 3x ghoul, 1x elemental, 1x warlock
			return {classNamed("Ghoul"), classNamed("Ghoul"),
			        classNamed("Ghoul"), Elemental::random(),
			        classNamed("Warlock")};
		case 17:
			// 1x ghoul, 2x elemental, 1x warlock, 1x monk
			return {classNamed("Ghoul"), Elemental::random(),
			        Elemental::random(), classNamed("Warlock"),
			        classNamed("Monk")};
		case 18:
			// 1x ghoul, 1x elemental, 2x warlock, 2x monk, 1x golem
			return {classNamed("Ghoul"), Elemental::random(),
			        classNamed("Warlock"), classNamed("Warlock"),
			        classNamed("Monk"), classNamed("Monk"),
			        classNamed("Golem")};
		case 19:
		case 20:
			// 1x elemental, 2x warlock, 2x monk, 3x golem
			return {Elemental::random(), classNamed("Warlock"),
			        classNamed("Warlock"), classNamed("Monk"),
			        classNamed("Monk"), classNamed("Golem"),
			        classNamed("Golem"), classNamed("Golem")};

		// Halls
		case 21:
			// 2x succubus, 1x evil eye
			return {classNamed("Succubus"), classNamed("Succubus"),
			        classNamed("Eye")};
		case 22:
			// 1x succubus, 1x evil eye
			return {classNamed("Succubus"), classNamed("Eye")};
		case 23:
			// 1x succubus, 2x evil eye, 1x scorpio
			return {classNamed("Succubus"), classNamed("Eye"),
			        classNamed("Eye"), classNamed("Scorpio")};
		case 24:
		case 25:
		case 26:
			// 1x succubus, 2x evil eye, 3x scorpio
			return {classNamed("Succubus"), classNamed("Eye"),
			        classNamed("Eye"), classNamed("Scorpio"),
			        classNamed("Scorpio"), classNamed("Scorpio")};

		default:
			// 3x rat, 1x snake (Java's `case 1: default:`)
			return {classNamed("Rat"), classNamed("Rat"),
			        classNamed("Rat"), classNamed("Snake")};
	}

	// Unreachable: every case, including default, returns.
	return {};
}

// Java: public static void addRareMobs(int depth,
//         ArrayList<Class<? extends Mob>> rotation) (:216-243)
void MobSpawner::addRareMobs(int depth,
                            spd::ArrayList<const spd::Class*>& rotation) {
	switch (depth) {
		// Sewers
		case 4:
			if (Random::Float() < 0.025f) rotation.add(classNamed("Thief"));
			return;

		// Prison
		case 9:
			if (Random::Float() < 0.025f) rotation.add(classNamed("Bat"));
			return;

		// Caves
		case 14:
			if (Random::Float() < 0.025f) rotation.add(classNamed("Ghoul"));
			return;

		// City
		case 19:
			if (Random::Float() < 0.025f) rotation.add(classNamed("Succubus"));
			return;

		default:
			return;
	}
}

// Java: private static void swapMobAlts(ArrayList<Class<? extends Mob>>
//         rotation) (:245-257)
void MobSpawner::swapMobAlts(spd::ArrayList<const spd::Class*>& rotation) {
	// Java: float altChance = 1/50f * RatSkull.exoticChanceMultiplier();
	// With no RatSkull equipped the multiplier is exactly 1f.
	const float altChance =
		(1 / 50.0f) * items::trinkets::RatSkull::exoticChanceMultiplier();
	for (int i = 0; i < rotation.size(); i++) {
		if (Random::Float() < altChance) {
			const spd::Class* const cl = rotation.get(i);
			const spd::Class* const alt = rareAlts().get(cl);
			if (alt != nullptr) {
				rotation.set(i, alt);
			}
		}
	}
}

// Java: public static final HashMap<Class<? extends Mob>, Class<? extends Mob>>
// RARE_ALTS = new HashMap<>(); and the static block (:259-277).
//
// The Elemental entry is deliberately absent: abstract Mob bases are not
// registry entries in this port (Elemental.h notes the base is not
// restorable), so there is no Class object for it. It is also unreachable
// from swapMobAlts -- standardMobRotation only yields concrete subclasses,
// and the real Chaos swap happens inside Elemental::random() -- so omitting
// it changes no behaviour.
const spd::HashMap<const spd::Class*, const spd::Class*>&
MobSpawner::rareAlts() {
	static const spd::HashMap<const spd::Class*, const spd::Class*> alts = []() {
		spd::HashMap<const spd::Class*, const spd::Class*> m;
		m.put(classNamed("Rat"), classNamed("Albino"));
		m.put(classNamed("Gnoll"), classNamed("GnollExile"));
		m.put(classNamed("Crab"), classNamed("HermitCrab"));
		m.put(classNamed("Slime"), classNamed("CausticSlime"));

		m.put(classNamed("Thief"), classNamed("Bandit"));
		m.put(classNamed("Necromancer"), classNamed("SpectralNecromancer"));

		m.put(classNamed("Brute"), classNamed("ArmoredBrute"));
		m.put(classNamed("DM200"), classNamed("DM201"));

		m.put(classNamed("Monk"), classNamed("Senior"));
		m.put(classNamed("Scorpio"), classNamed("Acidic"));
		return m;
	}();
	return alts;
}

void MobSpawner::setSpawnMobFn(SpawnMobFn fn) {
	g_spawnMobFn = fn != nullptr ? fn : &defaultSpawnMob;
}

void MobSpawner::setRespawnCooldownFn(RespawnCooldownFn fn) {
	g_respawnCooldownFn = fn != nullptr ? fn : &defaultRespawnCooldown;
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
