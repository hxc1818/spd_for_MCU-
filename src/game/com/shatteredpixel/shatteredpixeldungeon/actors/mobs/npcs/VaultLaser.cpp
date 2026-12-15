// SPD-MCU -- port of ...actors.mobs.npcs.VaultLaser (SPN v4.0.3),
// implementation. VaultLaser.h owns the scope and the seam notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/VaultLaser.h"

#include <cstddef>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {
namespace npcs {

using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.VaultLaser";

// -fno-rtti: Java's `new Eye.DeathGaze()` is a marker class with no C++
// counterpart, so the damage source is its dotted JVM name.
const char* const kDeathGaze =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Eye$DeathGaze";

// Java: private static final String LASER_DIRS = "laser_dirs";
//       private static final String LASER_DIR_IDX = "laser_dir_idx";
//       private static final String AFTER_SHOT_COOLDOWN = "after_shot_cooldown";
//       private static final String CUR_COOLDOWN = "cur_cooldown";
//       private static final String SHOTS = "shots";
//       private static final String SHOTS_FIRED = "shots_fired";
//       private static final String WARNING = "warning"; (:193-202)
// The spellings are the save format.
const char* const LASER_DIRS = "laser_dirs";
const char* const LASER_DIR_IDX = "laser_dir_idx";
const char* const AFTER_SHOT_COOLDOWN = "after_shot_cooldown";
const char* const CUR_COOLDOWN = "cur_cooldown";
const char* const SHOTS = "shots";
const char* const SHOTS_FIRED = "shots_fired";
const char* const WARNING = "warning";

// Loud refusal for a dependency that has no port yet (the Mob.cpp policy).
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Dungeon.level for Java's direct dereference. Named levelOrThrow, never
// requireLevel: Mob's private requireLevel() would hide a same-named helper.
levels::Level& levelOrThrow(const char* method) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", method);
	}
	return *Dungeon::level;
}

// Java indexes the boolean[] heroFOV/flamable unchecked; out of range is
// ArrayIndexOutOfBoundsException, never undefined behaviour. An empty array is
// Java's null or a zero-length array, reported as AIOOBE (the NPC policy).
bool heroFovAt(const levels::Level& level, int32_t cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: heroFOV[%d], length %d",
			where, cell, static_cast<int>(level.heroFOV.size()));
	}
	return level.heroFOV[static_cast<size_t>(cell)] != 0;
}

bool flamableAt(const levels::Level& level, int32_t cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.flamable.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: flamable[%d], length %d",
			where, cell, static_cast<int>(level.flamable.size()));
	}
	return level.flamable[static_cast<size_t>(cell)] != 0;
}

}  // namespace

// Java: private static long SFXLastPlayed = 0; (:68) -- see the header.
int64_t VaultLaser::SFXLastPlayed = 0;

// Java's instance initialiser (:48-52). NPC's initializer ran first.
VaultLaser::VaultLaser() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.SentrySprite$VaultLaser";
	properties_.add(Char::Property::IMMOVABLE);
}

// Java's laserDirs[laserDirIdx]: a null array NPEs, a bad index AIOOBEs.
int32_t VaultLaser::laserDirAt(int32_t index) const {
	if (laserDirs.empty()) {
		spd::throwJavaException(
			"NullPointerException",
			"VaultLaser: laserDirs is null (or empty) before the level "
			"initialises it");
	}
	if (index < 0 || static_cast<size_t>(index) >= laserDirs.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"VaultLaser: laserDirs[%d], length %d", index,
			static_cast<int>(laserDirs.size()));
	}
	return laserDirs[static_cast<size_t>(index)];
}

// Java: @Override protected boolean act() (:73-171). Does NOT call super.act():
// the whole turn is this body, which ends with spend(TICK).
bool VaultLaser::act() {
	levels::Level& level = levelOrThrow("VaultLaser::act()");

	if (!seen && heroFovAt(level, pos, "VaultLaser::act()")) {
		// Java: Bestiary.setSeen(getClass()); seen = true; (:76-77)
		// Bestiary is the hero's journal and is unported: skipped with no
		// hero, refused with one (NPC::act's policy). `seen` is still set,
		// exactly where Java sets it.
		if (Dungeon::hero != nullptr) {
			unportedMethod("VaultLaser::act()", "Bestiary");
		}
		seen = true;
	}

	curCooldown--;
	if (curCooldown <= 0) {
		// Java: Ballistica beam = new Ballistica(pos, laserDirs[laserDirIdx],
		//                                       Ballistica.STOP_SOLID); (:83)
		const mechanics::Ballistica beam(pos, laserDirAt(laserDirIdx),
		                                 mechanics::Ballistica::STOP_SOLID);

		bool visible = false;
		bool observe = false;
		for (const int32_t cell : beam.subPath(1, beam.dist)) {
			if (heroFovAt(level, cell, "VaultLaser::act()")) {
				visible = true;
			}
			// Java: if (Dungeon.level.flamable[cell]) {
			//           Dungeon.level.destroy( cell );
			//           observe = true;
			//           GameScene.updateMap( cell );
			//       } (:90-94)
			if (flamableAt(level, cell, "VaultLaser::act()")) {
				level.destroy(cell);
				observe = true;
				scenes::GameScene::updateMap(cell);
			}
			Char* const ch = Actor::findChar(cell);
			if (ch != nullptr && ch->alignment == Alignment::ALLY) {
				// Java: ch.damage(Random.NormalIntRange(10, 20),
				//                 new Eye.DeathGaze()); (:97)
				ch->damage(Random::NormalIntRange(10, 20),
				           Char::DamageSource(kDeathGaze));

				// Java: if (ch.sprite.visible) {
				//           ch.sprite.flash();
				//           CellEmitter.center( pos ).burst(
				//               PurpleParticle.BURST, Random.IntRange( 1, 2 ) );
				//       } (:98-101)
				// The headless sprite is null: the visual is skipped. A real
				// sprite would need CharSprite/CellEmitter/PurpleParticle.
				if (ch->sprite != nullptr) {
					unportedMethod(
						"VaultLaser::act()",
						"CharSprite::flash and CellEmitter/PurpleParticle "
						"(VaultLaser.java:98-101)");
				}

				if (ch == Dungeon::hero.get()) {
					// Java: Sample.INSTANCE.play( Assets.Sounds.RAY );
					//       SFXLastPlayed = ShatteredPixelDungeon.realTime;
					// (:103-104) Audio only; ShatteredPixelDungeon.realTime
					// has no C++ counterpart and there is no headless sound
					// state, so the two lines are not represented.
					//
					// Java: if (Imp.Quest.hazardFreebies > 0)
					//           Imp.Quest.hazardFreebies--;
					//       else Statistics.questScores[3] -= 100; (:105-109)
					// Imp and its Quest are unported, so hazardFreebies can
					// never be non-zero in this build and Java's else branch
					// is exact (the DwarfToken.h policy). The int[5] index is
					// Java-unchecked; refuse instead of reading out of range.
					if (Statistics::questScores.size() <= 3) {
						spd::throwJavaException(
							"ArrayIndexOutOfBoundsException",
							"VaultLaser::act(): Statistics.questScores[3] "
							"with length %d",
							static_cast<int>(Statistics::questScores.size()));
					}
					Statistics::questScores[3] -= 100;

					if (!ch->isAlive()) {
						// Java: Badges.validateDeathFromEnemyMagic();
						//       Dungeon.fail( this );
						//       GLog.n( Messages.get(this, "ondeath") );
						// (:110-114)
						unportedMethod(
							"VaultLaser::act()",
							"Badges::validateDeathFromEnemyMagic, "
							"Dungeon::fail and GLog (VaultLaser.java:110-114)");
					}
				}
			}
		}

		if (visible) {
			// Java: sprite.parent.add(new Beam.DeathRay(sprite.center(),
			//     DungeonTilemap.raisedTileCenterToWorld(beam.collisionPos)));
			//       if (SFXLastPlayed+80 < ShatteredPixelDungeon.realTime)
			//           Sample.INSTANCE.play(Assets.Sounds.RAY, 0.5f); ...
			// (:118-124)
			// Beam/DungeonTilemap/Sample are unported. The headless sprite is
			// null, so the visual is skipped; a real sprite refuses.
			if (static_cast<Char&>(*this).sprite != nullptr) {
				unportedMethod("VaultLaser::act()",
				               "Beam::DeathRay, DungeonTilemap and Sample "
				               "(VaultLaser.java:118-124)");
			}
		}

		if (observe) {
			// Java: Dungeon.observe(); (:126-128). It refreshes the hero's
			// view of the changed map: with no hero there is no view to
			// refresh (Java would NPE), and with a hero the ported observe()
			// is a loud stub.
			if (Dungeon::hero != nullptr) {
				Dungeon::observe();
			}
		}

		laserDirIdx++;
		if (laserDirIdx >= static_cast<int32_t>(laserDirs.size())) {
			laserDirIdx = 0;
		}

		shotsFired++;
		if (shotsFired < shotsAfterCooldown) {
			curCooldown = 1;
		} else {
			shotsFired = 0;
			curCooldown = afterShotCooldown;
		}
	}

	if (curCooldown == 1 && giveWarning) {
		// Java: Ballistica nextBeam = new Ballistica(pos,
		//         laserDirs[laserDirIdx], Ballistica.STOP_SOLID); (:147)
		const mechanics::Ballistica nextBeam(
			pos, laserDirAt(laserDirIdx), mechanics::Ballistica::STOP_SOLID);

		bool warningVisible = false;
		for (const int32_t cell : nextBeam.subPath(1, nextBeam.dist)) {
			if (heroFovAt(level, cell, "VaultLaser::act()")) {
				warningVisible = true;
				break;
			}
		}
		if (warningVisible) {
			for (const int32_t cell : nextBeam.subPath(1, nextBeam.dist)) {
				// Java: GameScene.targetedCell(cell, 1); (:157)
				// targetedCell is not ported. With no scene there is nothing
				// to draw (skipped); a real scene refuses.
				if (scenes::GameScene::scene != nullptr) {
					unportedMethod("VaultLaser::act()",
					               "GameScene::targetedCell (VaultLaser.java:157)");
				}
				// Java: if (Actor.findChar(cell) == Dungeon.hero)
				//           Dungeon.hero.interrupt(); (:158-161)
				// interrupt() is ported; a null hero is Java's NPE.
				if (Actor::findChar(cell) == Dungeon::hero.get()) {
					if (!Dungeon::hero) {
						spd::throwJavaException(
							"NullPointerException",
							"VaultLaser::act(): Dungeon.hero is null "
							"(VaultLaser.java:160)");
					}
					Dungeon::hero->interrupt();
				}
			}
		}
	}

	throwItems();

	spend(TICK);
	return true;
}

// Java: @Override public boolean isImmune(Class effect) (:173-176) -- true,
// whatever the effect is.
bool VaultLaser::isImmune(const buffs::Buff& effect) const {
	(void)effect;
	return true;
}

bool VaultLaser::isImmune(const Char::DamageSource& effect) const {
	(void)effect;
	return true;
}

// Java: @Override public boolean isInvulnerable(Class effect) (:178-181)
bool VaultLaser::isInvulnerable(const char* effect) {
	(void)effect;
	return true;
}

// Java: @Override public boolean reset() (:183-186)
bool VaultLaser::reset() {
	return true;
}

// Java: @Override public boolean interact(Char c) (:188-191) -- always true;
// the sentry has nothing to say.
bool VaultLaser::interact(Char* c) {
	(void)c;
	return true;
}

// Java: Char.throwItems() (:211-226), reached from act() every turn because
// this mob is IMMOVABLE. Java:
//   Heap heap = Dungeon.level.heaps.get(pos);
//   if (heap != null && heap.type == Heap.Type.HEAP
//           && !(heap.peek() instanceof Tengu.BombAbility.BombItem)
//           && !(heap.peek() instanceof Tengu.ShockerAbility.ShockerItem)) {
//       ... Dungeon.level.drop(heap.pickUp(), Random.element(candidates))
//               .sprite.drop(pos);
//   }
// The representable state is "no heap on the cell" (Java does nothing) and it
// is passed through. A HEAP-typed heap would end in Level::drop, a loud stub,
// so it refuses; Tengu's two item exclusions are unported and cannot exist
// here, so the refusal is exact for this build (the Pylon/RotHeart pattern).
void VaultLaser::throwItems() {
	levels::Level& level = levelOrThrow("VaultLaser::throwItems()");
	const spd::Ref<items::Heap>* const found = level.heaps.find(pos);
	if (found == nullptr || *found == nullptr) {
		return;  // Java: heap == null
	}
	if ((*found)->type != items::Heap::Type::HEAP) {
		return;  // Java: heap.type == Heap.Type.HEAP is false
	}
	unportedMethod("VaultLaser::throwItems()",
	               "Dungeon.level.drop and Heap.sprite.drop (Char.java:219-224); "
	               "Tengu's BombItem/ShockerItem exclusions are unported too");
}

// Java: @Override public void storeInBundle(Bundle bundle) (:204-214)
void VaultLaser::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	// Java stores the int[] itself; Bundle's adapter is std::vector<int>.
	bundle.putIntArray(LASER_DIRS,
	                   std::vector<int>(laserDirs.begin(), laserDirs.end()));
	bundle.putInt(LASER_DIR_IDX, laserDirIdx);
	bundle.putInt(AFTER_SHOT_COOLDOWN, afterShotCooldown);
	bundle.putInt(CUR_COOLDOWN, curCooldown);
	bundle.putInt(SHOTS, shotsAfterCooldown);
	bundle.putInt(SHOTS_FIRED, shotsFired);
	bundle.putBool(WARNING, giveWarning);
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:216-232)
void VaultLaser::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	const std::vector<int> dirs = bundle.getIntArray(LASER_DIRS);
	laserDirs.assign(dirs.begin(), dirs.end());
	laserDirIdx = bundle.getInt(LASER_DIR_IDX);
	if (bundle.contains(AFTER_SHOT_COOLDOWN)) {
		afterShotCooldown = bundle.getInt(AFTER_SHOT_COOLDOWN);
		curCooldown = bundle.getInt(CUR_COOLDOWN);
		shotsAfterCooldown = bundle.getInt(SHOTS);
		shotsFired = bundle.getInt(SHOTS_FIRED);
		giveWarning = bundle.getBoolean(WARNING);
	} else {
		// 3.3.X saves: no shot pattern stored, roll a fresh one.
		afterShotCooldown = Random::IntRange(3, 7);
		curCooldown = Random::IntRange(1, afterShotCooldown);
	}
}

const char* VaultLaser::javaClassName() const {
	return kName;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.VaultLaser",
	VaultLaser);

}  // namespace

}  // namespace npcs
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
