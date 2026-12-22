// SPD-MCU -- port of ...actors.mobs.npcs.VaultLaser (SPN v4.0.3),
// implementation. VaultLaser.h owns the scope and the seam notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/VaultLaser.h"

#include <cstddef>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Beam.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/PurpleParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Bestiary.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/audio/Sample.h"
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

// The Messages class chain VaultLaser.java walks: VaultLaser -> NPC -> Mob ->
// Char -> Actor -> java.lang.Object.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kActorClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObjectClass};
const messages::MessageClass kCharClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Char", &kActorClass};
const messages::MessageClass kMobClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob", &kCharClass};
const messages::MessageClass kNpcClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.NPC",
	&kMobClass};
const messages::MessageClass kVaultLaserClass{kName, &kNpcClass};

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
		journal::Bestiary::setSeen(spd::findClass(javaClassName()));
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
				// A null sprite is the headless world; CharSprite and the
				// particle layer are ported, so a linked sprite gets the real
				// flash and burst.
				if (ch->sprite != nullptr && ch->sprite->visible) {
					ch->sprite->flash();
					if (watabou::noosa::particles::Emitter* const emitter =
					        effects::CellEmitter::center(pos)) {
						emitter->burst(
							effects::particles::PurpleParticle::BURST,
							Random::IntRange(1, 2));
					}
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
						Badges::validateDeathFromEnemyMagic();
						Dungeon::fail(spd::findClass(javaClassName()));
						utils::GLog::n(messages::Messages::get(
							&kVaultLaserClass, "ondeath"));
					}
				}
			}
		}

		if (visible) {
			// Java: sprite.parent.add(new Beam.DeathRay(sprite.center(),
			//     DungeonTilemap.raisedTileCenterToWorld(beam.collisionPos)));
			//       if (SFXLastPlayed+80 < ShatteredPixelDungeon.realTime)
			//           Sample.INSTANCE.play(Assets.Sounds.RAY, 0.5f);
			//       SFXLastPlayed = ShatteredPixelDungeon.realTime; (:118-124)
			sprites::CharSprite* const self = static_cast<Char&>(*this).sprite;
			if (self != nullptr && self->parent != nullptr) {
				if (!beam.collisionPos) {
					spd::throwJavaException(
						"NullPointerException",
						"VaultLaser::act(): beam.collisionPos is null "
						"(unboxed at VaultLaser.java:119)");
				}
				self->parent->add(spd::makeRef<effects::Beam::DeathRay>(
					self->center(),
					tiles::DungeonTilemap::raisedTileCenterToWorld(
						*beam.collisionPos)));
			}
			// The collective SFX throttle; Game::realTime is the port of
			// ShatteredPixelDungeon.realTime.
			if (SFXLastPlayed + 80 < watabou::noosa::Game::realTime) {
				watabou::noosa::Sample::instance().play(Assets::Sounds::RAY,
				                                       0.5f);
				SFXLastPlayed = watabou::noosa::Game::realTime;
			}
		}

		if (observe) {
			// Java: Dungeon.observe(); (:126-128). It refreshes the hero's
			// view of the changed map: with no hero there is no view to
			// refresh (Java would NPE); observe() itself is ported.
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
				scenes::GameScene::targetedCell(cell, 1.0f);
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
