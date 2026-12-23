// SPD-MCU -- port of ...actors.mobs.Wraith. See Wraith.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Wraith.h"

#include <cmath>
#include <cstddef>
#include <cstring>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/TormentedSpirit.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ChallengeParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ShadowParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/CorpseDust.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/RatSkull.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/tweeners/AlphaTweener.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Wraith";
// The two Wraith subclasses, by JVM binary name: TormentedSpirit and
// CorpseDust's nested DustWraith (both ported).
const char* const kTormentedSpiritName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.TormentedSpirit";
const char* const kDustWraithName =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.CorpseDust$"
	"DustWraith";

// Java: private static final float SPAWN_DELAY = 2f; (:42)
constexpr float SPAWN_DELAY = 2.0f;

// Java: private static final String LEVEL = "level"; (:60)
const char* const LEVEL = "level";

// Loud refusal for a dependency that has no port yet. Same policy as the
// registry's unportedClass(): a silent skip would drop gameplay state.
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Java indexes boolean[] unchecked and throws when the cell is outside the
// level; the port's BoolArray is a std::vector, so reproduce Java's throw.
void requireCell(const levels::Level& level, int32_t cell, const char* where) {
	if (cell < 0 ||
	    static_cast<std::size_t>(cell) >=
	        static_cast<std::size_t>(level.length())) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: cell %d outside the %d-cell level", where, cell,
			level.length());
	}
}

// Java: GameScene.add(Mob mob, float delay) (GameScene.java:1176-1185). The
// M1 GameScene port has no add(Mob), so its level and scheduler halves are
// reproduced here -- the same seam Ghoul.cpp and Swarm.cpp document.
void gameSceneAdd(const spd::Ref<Mob>& mob, float delay) {
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"Wraith::spawnAt(): Dungeon.level is null (Java NPEs at "
			"Dungeon.level.mobs, GameScene.java:1177)");
	}
	Dungeon::level->mobs.add(mob);

	// Java: delay = (float)Math.ceil(Actor.now() + delay) - Actor.now();
	delay = static_cast<float>(
	            std::ceil(static_cast<double>(Actor::now() + delay))) -
	        Actor::now();

	if (scenes::GameScene::scene != nullptr) {
		// Java: scene.addMobSprite(mob); -- rendering only (the sprite
		// package is unported); the scheduler half below is what the game
		// logic needs.
		Actor::addDelayed(mob, delay);
		mob->spendToWhole();
	}
}

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Wraith", Wraith);

}  // namespace

// Java's instance initializer (:46-58).
Wraith::Wraith() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.WraithSprite";

	HP = HT = 1;
	EXP = 0;

	maxLvl = -2;

	flying = true;

	properties_.add(Char::Property::UNDEAD);
	properties_.add(Char::Property::INORGANIC);
}

const char* Wraith::javaClassName() const {
	return kName;
}

// Java: @Override public void storeInBundle(Bundle bundle) (:62-66)
void Wraith::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putInt(LEVEL, level);
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:68-73)
// Java's JSONObject.getInt throws when the key is missing; the port's
// Bundle::getInt follows org.json's opt-style fallback and returns 0
// (compat/Bundle.cpp). Since storeInBundle always writes the key, a save
// written by the game round-trips exactly; only a hand-built bundle differs.
void Wraith::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	level = bundle.getInt(LEVEL);
	adjustStats(level);
}

// Java: @Override public int damageRoll() (:75-78)
//   return Random.NormalIntRange( 1 + level/2, 2 + level );
int32_t Wraith::damageRoll() {
	return Random::NormalIntRange(1 + level / 2, 2 + level);
}

// Java: @Override public int attackSkill( Char target ) (:80-83)
int32_t Wraith::attackSkill(Char* target) {
	(void)target;
	return 10 + level;
}

// Java: public void adjustStats( int level ) (:85-89)
void Wraith::adjustStats(int32_t lvl) {
	level = lvl;
	defenseSkill_ = attackSkill(nullptr) * 5;
	enemySeen = true;
}

// Java: @Override public float spawningWeight() (:91-94)
float Wraith::spawningWeight() {
	return 0.0f;
}

// Java: @Override public boolean reset() (:96-100)
bool Wraith::reset() {
	state = WANDERING;
	return true;
}

// Java: public static void spawnAround( int pos ) (:102-104)
void Wraith::spawnAround(int pos) {
	spawnAround(pos, nullptr);
}

// Java: public static void spawnAround( int pos,
//         Class<? extends Wraith> wraithClass ) (:106-110)
void Wraith::spawnAround(int pos, const char* wraithClass) {
	for (const int32_t n : PathFinder::NEIGHBOURS4) {
		spawnAt(pos + n, wraithClass, false);
	}
}

// Java: public static Wraith spawnAt( int pos ) (:112-114)
spd::Ref<Wraith> Wraith::spawnAt(int pos) {
	return spawnAt(pos, nullptr);
}

// Java: public static Wraith spawnAt( int pos,
//         Class<? extends Wraith> wraithClass ) (:116-118)
spd::Ref<Wraith> Wraith::spawnAt(int pos, const char* wraithClass) {
	return spawnAt(pos, wraithClass, true);
}

// Java: private static Wraith spawnAt( int pos,
//         Class<? extends Wraith> wraithClass, boolean allowAdjacent )
// (:120-173)
spd::Ref<Wraith> Wraith::spawnAt(int pos, const char* wraithClass,
                                bool allowAdjacent) {
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"Wraith::spawnAt(): Dungeon.level is null (Java NPEs at "
			"Dungeon.level.solid, Wraith.java:123)");
	}
	levels::Level& mapLevel = *Dungeon::level;
	requireCell(mapLevel, pos, "Wraith::spawnAt()");

	// if the position itself is blocked, try to place in an adjacent cell if
	// allowed
	if (mapLevel.solid[static_cast<std::size_t>(pos)] ||
	    Actor::findChar(pos) != nullptr) {
		std::vector<int32_t> candidates;

		for (const int32_t i : PathFinder::NEIGHBOURS8) {
			const int32_t cell = pos + i;
			requireCell(mapLevel, cell, "Wraith::spawnAt()");
			if (!mapLevel.solid[static_cast<std::size_t>(cell)] &&
			    Actor::findChar(cell) == nullptr) {
				candidates.push_back(cell);
			}
		}

		if (allowAdjacent && !candidates.empty()) {
			pos = *Random::element(candidates);
		} else {
			pos = -1;
		}
	}

	if (pos == -1) {
		return nullptr;
	}

	spd::Ref<Wraith> w;
	// if no wraith type is specified, 1/100 chance for exotic, otherwise
	// normal
	if (wraithClass == nullptr) {
		// Java (:144-150): float altChance =
		//     1/100f * RatSkull.exoticChanceMultiplier();
		//     if (Random.Float() < altChance) w = new TormentedSpirit();
		// The multiplier is evaluated before the draw, exactly like Java.
		const float altChance =
			1 / 100.0f *
			items::trinkets::RatSkull::exoticChanceMultiplier();
		if (Random::Float() < altChance) {
			w = spd::makeRef<TormentedSpirit>();
		} else {
			w = spd::makeRef<Wraith>();
		}
	} else if (std::strcmp(wraithClass, kTormentedSpiritName) == 0) {
		// Java: w = Reflection.newInstance(wraithClass); (:151-152).
		w = spd::makeRef<TormentedSpirit>();
	} else if (std::strcmp(wraithClass, kDustWraithName) == 0) {
		w = spd::makeRef<items::quest::CorpseDust::DustWraith>();
	} else if (std::strcmp(wraithClass, kName) != 0) {
		// Java: w = Reflection.newInstance(wraithClass); (:151-152).
		// An unknown Wraith subclass cannot be constructed.
		unportedMethod(
			"Wraith::spawnAt()",
			"Reflection.newInstance of an unknown Wraith subclass "
			"(Wraith.java:151-152)");
	} else {
		w = spd::makeRef<Wraith>();
	}

	w->adjustStats(Dungeon::scalingDepth());
	w->pos = pos;
	w->state = w->HUNTING;

	// Java: GameScene.add( w, SPAWN_DELAY ); (:157)
	gameSceneAdd(w, SPAWN_DELAY);
	// Java: Dungeon.level.occupyCell(w); (:158)
	mapLevel.occupyCell(*w);

	// Java (:160-167):
	//   w.sprite.alpha( 0 );
	//   w.sprite.parent.add( new AlphaTweener( w.sprite, 1, 0.5f ) );
	//   if (w instanceof TormentedSpirit) w.sprite.emitter().burst(
	//       ChallengeParticle.FACTORY, 10 );
	//   else w.sprite.emitter().burst( ShadowParticle.CURSE, 5 );
	// The headless sprite is null (Java would NPE); a real one animates.
	actors::sprites::CharSprite* const sprite = static_cast<Char&>(*w).sprite;
	if (sprite != nullptr) {
		sprite->alpha(0);
		if (sprite->parent != nullptr) {
			sprite->parent->add(
				spd::makeRef<watabou::noosa::tweeners::AlphaTweener>(
					sprite, 1, 0.5f));
		}
		if (std::strcmp(w->javaClassName(), kTormentedSpiritName) == 0) {
			sprite->emitter()->burst(
				effects::particles::ChallengeParticle::FACTORY, 10);
		} else {
			sprite->emitter()->burst(effects::particles::ShadowParticle::CURSE,
			                         5);
		}
	}

	return w;
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
