// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.traps.
// GuardianTrap (SPN v4.0.3), implementation. GuardianTrap.h owns the scope
// and the guard notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/GuardianTrap.h"

#include <cmath>
#include <cstddef>
#include <cstring>
#include <memory>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace traps {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.GuardianTrap";
const char* const kGuardianName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps."
	"GuardianTrap$Guardian";

// Loud refusal for a dependency that has no port yet (Trap.cpp's policy).
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Java dereferences Dungeon.level directly (mobs, heroFOV, randomRespawnCell):
// a null level is its NullPointerException.
Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes the boolean[] heroFOV unchecked; out of range is
// ArrayIndexOutOfBoundsException, never undefined behaviour.
bool heroFovAt(Level& level, int cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: heroFOV[%d], length %d", where, cell,
			static_cast<int>(level.heroFOV.size()));
	}
	return level.heroFOV[static_cast<size_t>(cell)] != 0;
}

}  // namespace

// Java's instance initializer (:40-43).
GuardianTrap::GuardianTrap() {
	color = RED;
	shape = STARS;
}

// Java: @Override public void activate() (:45-70)
void GuardianTrap::activate() {
	Level& level = requireLevel("GuardianTrap::activate");

	// Java: for (Mob mob : Dungeon.level.mobs) mob.beckon( pos ); (:48-50)
	for (const spd::Ref<actors::mobs::Mob>& mob : level.mobs) {
		mob->beckon(pos);
	}

	// Java: if (Dungeon.level.heroFOV[pos]) {
	//           GLog.w( Messages.get(this, "alarm") );
	//           CellEmitter.center(pos).start( Speck.factory(Speck.SCREAM),
	//                                          0.3f, 3);
	//       } (:52-55)
	if (heroFovAt(level, pos, "GuardianTrap::activate")) {
		unportedMethod("GuardianTrap::activate(hero in FOV)",
		               "GLog and CellEmitter/Speck");
	}

	// Java: Sample.INSTANCE.play( Assets.Sounds.ALERT ); (:57) -- audio only:
	// the sound layer is unported and carries no headless game state.

	// Java: for (int i = 0; i < (scalingDepth() - 5)/5; i++) { ... }
	// (:59-68)
	const int guardianCount = (scalingDepth() - 5) / 5;
	for (int i = 0; i < guardianCount; ++i) {
		const spd::Ref<Guardian> guardian = spd::makeRef<Guardian>();
		guardian->createWeapon(false);
		guardian->state = guardian->WANDERING;
		guardian->pos = level.randomRespawnCell(guardian.get());
		if (guardian->pos != -1) {
			// Java: GameScene.add(guardian); (:65). The M1 GameScene has no
			// add(Mob); its body is reproduced here (GameScene.java:1168-1185)
			// exactly as FlockTrap.cpp does:
			//   Dungeon.level.mobs.add(mob);
			//   delay = (float)Math.ceil(Actor.now()) - Actor.now();
			//   if (scene != null) { scene.addMobSprite(mob);
			//                       Actor.addDelayed(mob, delay);
			//                       mob.spendToWhole(); }
			level.mobs.add(guardian);
			const float delay =
				static_cast<float>(std::ceil(
					static_cast<double>(actors::Actor::now()))) -
				actors::Actor::now();
			if (scenes::GameScene::scene != nullptr) {
				// scene.addMobSprite(guardian) -- rendering only; the
				// scheduler half below is what game logic needs.
				actors::Actor::addDelayed(guardian, delay);
				guardian->spendToWhole();
			}

			// Java: guardian.beckon(Dungeon.hero.pos); (:66)
			if (Dungeon::hero == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"GuardianTrap::activate: Dungeon.hero is null "
					"(GuardianTrap.java:66)");
			}
			guardian->beckon(Dungeon::hero->pos);
		}
	}
}

const char* GuardianTrap::javaClassName() const {
	return kName;
}

bool GuardianTrap::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trap::isInstanceOf(javaClassName);
}

const messages::MessageClass* GuardianTrap::messageClass() const {
	static const messages::MessageClass kChain{kName, Trap::messageClass()};
	return &kChain;
}

// Java's instance initializer (:74-81):
//   spriteClass = GuardianSprite.class;
//   EXP = 0;
//   state = WANDERING;
//   levelGenStatue = false;
GuardianTrap::Guardian::Guardian() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.GuardianSprite";
	EXP = 0;
	state = WANDERING;
	levelGenStatue = false;
}

const char* GuardianTrap::Guardian::javaClassName() const {
	return kGuardianName;
}

// Java: @Override public void createWeapon( boolean useDecks ) (:83-89)
//   weapon = (MeleeWeapon) Generator.randomUsingDefaults(
//       Generator.Category.WEAPON);
//   weapon.cursed = false;
//   weapon.enchant(null);
//   weapon.level(0);
void GuardianTrap::Guardian::createWeapon(bool useDecks) {
	(void)useDecks;  // Java ignores the argument in this override.
	weapon_ = std::static_pointer_cast<items::weapon::melee::MeleeWeapon>(
		items::Generator::randomUsingDefaults(
			items::Generator::Category::WEAPON));
	requireWeapon().cursed = false;
	// Java passes null: an empty Ref is that null.
	requireWeapon().enchant(
		spd::Ref<items::weapon::Weapon::Enchantment>());
	requireWeapon().level(0);
}

// Java: @Override public void beckon(int cell) (:91-100)
//   // Beckon works on these ones, unlike their superclass.
//   notice();
//   if (state != HUNTING) state = WANDERING;
//   target = cell;
//
// C++ SHADOW of the non-virtual Statue::beckon -- see GuardianTrap.h.
void GuardianTrap::Guardian::beckon(int cell) {
	notice();
	if (state != HUNTING) {
		state = WANDERING;
	}
	target = cell;
}

const messages::MessageClass* GuardianTrap::Guardian::messageClass() const {
	static const messages::MessageClass kChain{
		kGuardianName, actors::mobs::Statue::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py). The literals must be
// spelled here (not through kName): the generator parses literal strings.
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.GuardianTrap",
	GuardianTrap);

const bool kGuardianRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.GuardianTrap$Guardian",
	GuardianTrap::Guardian);

}  // namespace

}  // namespace traps
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
