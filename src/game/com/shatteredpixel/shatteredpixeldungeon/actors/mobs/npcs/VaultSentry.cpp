// SPD-MCU -- port of ...actors.mobs.npcs.VaultSentry (SPN v4.0.3),
// implementation. VaultSentry.h owns the scope and the seam notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/VaultSentry.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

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
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/ConeAOE.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.VaultSentry";

// -fno-rtti: Java's `new DM100.LightningBolt()` is a marker class with no C++
// counterpart, so the damage source is its dotted JVM name.
const char* const kLightningBolt =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM100$LightningBolt";

// Java: private static final String SCAN_WIDTH = "scan_width";
//       private static final String SCAN_LENGTH = "scan_length";
//       private static final String SCAN_DIR_IDX = "scan_dir_idx";
//       private static final String SCAN_DIRS = "scan_dirs_";
//       private static final String SCAN_DIRS_LEN = "scan_dirs_len";
//       private static final String AFTER_SCAN_COOLDOWN = "after_shot_cooldown";
//       private static final String CUR_COOLDOWN = "cur_cooldown";
//       private static final String SCANS = "shots";
//       private static final String SCANS_MADE = "shots_fired";
//       private static final String WARNING = "warning";
//       private static final String RECENT_ZAPS = "recent_zaps"; (:243-257)
// The spellings (including the copy-pasted "shot" ones) are the save format.
const char* const SCAN_WIDTH = "scan_width";
const char* const SCAN_LENGTH = "scan_length";
const char* const SCAN_DIR_IDX = "scan_dir_idx";
const char* const SCAN_DIRS = "scan_dirs_";
const char* const SCAN_DIRS_LEN = "scan_dirs_len";
const char* const AFTER_SCAN_COOLDOWN = "after_shot_cooldown";
const char* const CUR_COOLDOWN = "cur_cooldown";
const char* const SCANS = "shots";
const char* const SCANS_MADE = "shots_fired";
const char* const WARNING = "warning";
const char* const RECENT_ZAPS = "recent_zaps";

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

// Java indexes the boolean[] heroFOV unchecked; out of range is
// ArrayIndexOutOfBoundsException, never undefined behaviour.
bool heroFovAt(const levels::Level& level, int32_t cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: heroFOV[%d], length %d",
			where, cell, static_cast<int>(level.heroFOV.size()));
	}
	return level.heroFOV[static_cast<size_t>(cell)] != 0;
}

// Java's fieldOfView[cell] (a mob's own FOV array). Java NPEs/AIOOBEs on a
// null or stale array; the port refuses loudly (same policy as Mob::fovAt).
// Deliberately not named fovAt: Mob's private fovAt(int) would hide it.
bool fieldOfViewAt(const Char& ch, const levels::Level& level, int32_t cell) {
	if (ch.fieldOfView.size() != static_cast<size_t>(level.length())) {
		spd::throwJavaException(
			"NullPointerException",
			"VaultSentry: fieldOfView is null or stale for %s (Java "
			"NPE'd/AIOOBE'd)",
			ch.javaClassName());
	}
	if (cell < 0 || static_cast<size_t>(cell) >= ch.fieldOfView.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"VaultSentry: fieldOfView[%d] outside the %d-cell level", cell,
			static_cast<int>(ch.fieldOfView.size()));
	}
	return ch.fieldOfView[static_cast<size_t>(cell)] != 0;
}

}  // namespace

// Java: private static long SFXLastPlayed = 0; (:72) -- see the header.
int64_t VaultSentry::SFXLastPlayed = 0;

// Java's instance initialiser (:50-54). NPC's initializer ran first.
VaultSentry::VaultSentry() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.SentrySprite$VaultScan";
	properties_.add(Char::Property::IMMOVABLE);
}

// Java's scanDirs[scanDirIdx]: a null array NPEs, a bad index AIOOBEs.
const std::vector<int32_t>& VaultSentry::scanDirsAt(int32_t index) const {
	if (scanDirs.empty()) {
		spd::throwJavaException(
			"NullPointerException",
			"VaultSentry: scanDirs is null (or empty) before the level "
			"initialises it");
	}
	if (index < 0 || static_cast<size_t>(index) >= scanDirs.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"VaultSentry: scanDirs[%d], length %d", index,
			static_cast<int>(scanDirs.size()));
	}
	return scanDirs[static_cast<size_t>(index)];
}

// Java: @Override protected boolean act() (:79-221). Does NOT call super.act():
// the whole turn is this body, which ends with spend(TICK).
bool VaultSentry::act() {
	levels::Level& level = levelOrThrow("VaultSentry::act()");

	if (!seen && heroFovAt(level, pos, "VaultSentry::act()")) {
		// Java: Bestiary.setSeen(getClass()); seen = true; (:81-84)
		// Bestiary is the hero's journal and is unported: skipped with no
		// hero, refused with one (NPC::act's policy). `seen` is still set,
		// exactly where Java sets it.
		if (Dungeon::hero != nullptr) {
			unportedMethod("VaultSentry::act()", "Bestiary");
		}
		seen = true;
	}

	// Java: if (fieldOfView == null || fieldOfView.length !=
	//             Dungeon.level.length())
	//           fieldOfView = new boolean[Dungeon.level.length()];
	//       Dungeon.level.updateFieldOfView( this, fieldOfView ); (:86-89)
	if (fieldOfView.size() != static_cast<size_t>(level.length())) {
		fieldOfView.assign(static_cast<size_t>(level.length()), 0);
	}
	level.updateFieldOfView(*this, fieldOfView);

	curCooldown--;

	// Java: ArrayList<Integer> curZaps = new ArrayList<>(); (:93)
	std::vector<int32_t> curZaps;

	if (curCooldown <= 0) {
		// Java: int[] scanDirsThisTurn = scanDirs[scanDirIdx]; (:96)
		const std::vector<int32_t>& scanDirsThisTurn = scanDirsAt(scanDirIdx);

		// Java declares `visible` BEFORE the scanDir loop, so once one cone is
		// visible every following cone of the turn also processes damage.
		bool visible = false;
		for (const int32_t scanDir : scanDirsThisTurn) {
			// Java: Ballistica aim = new Ballistica(pos, scanDir,
			//                                     Ballistica.WONT_STOP);
			//       ConeAOE scan = new ConeAOE(aim, scanLength, scanWidth,
			//           Ballistica.STOP_SOLID | Ballistica.STOP_TARGET);
			// (:100-105)
			const mechanics::Ballistica aim(pos, scanDir,
			                                mechanics::Ballistica::WONT_STOP);
			mechanics::ConeAOE scan(
				aim, scanLength, scanWidth,
				mechanics::Ballistica::STOP_SOLID |
					mechanics::Ballistica::STOP_TARGET);

			// Java: if (scan.cells.isEmpty() && aim.path.size() >= 2)
			//           scan.cells.add(aim.path.get(1)); (:107-109)
			if (scan.cells.isEmpty() && aim.path.size() >= 2) {
				scan.cells.add(aim.path.get(1));
			}

			// Java iterates a HashSet<Integer>; the compat HashSet is in
			// insertion order (java_map.h's pinned decision), so the damage
			// order and RNG draw order are deterministic here where Java's
			// were not.
			for (const int32_t cell : scan.cells) {
				if (fieldOfViewAt(*this, level, cell) &&
				    heroFovAt(level, cell, "VaultSentry::act()")) {
					visible = true;
					break;
				}
			}
			if (visible) {
				for (const int32_t cell : scan.cells) {
					if (fieldOfViewAt(*this, level, cell)) {
						Char* const ch = Actor::findChar(cell);
						if (ch != nullptr &&
						    ch->alignment == Alignment::ALLY &&
						    ch->invisible == 0) {
							// Java: if (recentZaps.contains(ch.id()))
							//           ch.damage(Random.NormalIntRange(3, 6),
							//                     new DM100.LightningBolt());
							//       else
							//           ch.damage(Random.NormalIntRange(6, 12),
							//                     new DM100.LightningBolt());
							//       curZaps.add(ch.id()); (:124-129)
							if (std::find(recentZaps.begin(),
							              recentZaps.end(),
							              ch->id()) != recentZaps.end()) {
								ch->damage(
									Random::NormalIntRange(3, 6),
									Char::DamageSource(kLightningBolt));
							} else {
								ch->damage(
									Random::NormalIntRange(6, 12),
									Char::DamageSource(kLightningBolt));
							}
							curZaps.push_back(ch->id());

							// Java: if (ch.sprite.visible || sprite.visible) {
							//           Sample...; sprite.parent.add(new
							//               Lightning(...)); ... } (:130-141)
							// The headless sprites are null: the visual is
							// skipped. A real sprite would need
							// CharSprite/Sample/Lightning/SparkParticle.
							if (ch->sprite != nullptr ||
							    static_cast<Char&>(*this).sprite != nullptr) {
								unportedMethod(
									"VaultSentry::act()",
									"CharSprite, Sample, Lightning and "
									"SparkParticle (VaultSentry.java:130-141)");
							}

							if (ch == Dungeon::hero.get()) {
								// Java: if (Imp.Quest.hazardFreebies > 0)
								//           Imp.Quest.hazardFreebies--;
								//       else
								//           Statistics.questScores[3] -= 100;
								// (:143-147)
								// Imp and its Quest are unported, so
								// hazardFreebies can never be non-zero in this
								// build and Java's else branch is exact (the
								// DwarfToken.h policy). The int[5] index is
								// Java-unchecked; refuse instead of reading
								// out of range.
								if (Statistics::questScores.size() <= 3) {
									spd::throwJavaException(
										"ArrayIndexOutOfBoundsException",
										"VaultSentry::act(): "
										"Statistics.questScores[3] with "
										"length %d",
										static_cast<int>(
											Statistics::questScores.size()));
								}
								Statistics::questScores[3] -= 100;

								if (!ch->isAlive()) {
									// Java:
									// Badges.validateDeathFromEnemyMagic();
									// Dungeon.fail(this);
									// GLog.n(Messages.get(this, "ondeath"));
									// (:148-152)
									unportedMethod(
										"VaultSentry::act()",
										"Badges::validateDeathFromEnemyMagic, "
										"Dungeon::fail and GLog "
										"(VaultSentry.java:148-152)");
								}
							}
						}
						// Java: GameScene.checkedCell(cell, pos); (:155)
						// checkedCell is not ported. With no scene there is
						// nothing to mark (skipped); a real scene refuses.
						if (scenes::GameScene::scene != nullptr) {
							unportedMethod(
								"VaultSentry::act()",
								"GameScene::checkedCell (VaultSentry.java:155)");
						}
					}
				}
			}
		}

		// Java: if (visible && SFXLastPlayed+80 <
		//             ShatteredPixelDungeon.realTime) {
		//           Sample.INSTANCE.play(Assets.Sounds.ZAP, 0.5f);
		//           SFXLastPlayed = ShatteredPixelDungeon.realTime; } (:161-164)
		// Audio only; ShatteredPixelDungeon.realTime has no C++ counterpart
		// and there is no headless sound state, so the block is not
		// represented.

		scanDirIdx++;
		if (scanDirIdx >= static_cast<int32_t>(scanDirs.size())) {
			scanDirIdx = 0;
		}

		scansMade++;
		if (scansMade < scansAfterCooldown) {
			curCooldown = 1;
		} else {
			scansMade = 0;
			curCooldown = afterScanCooldown;
		}
	}

	// Java: recentZaps.clear(); recentZaps.addAll(curZaps); (:181-182)
	recentZaps.clear();
	recentZaps.insert(recentZaps.end(), curZaps.begin(), curZaps.end());

	if (curCooldown == 1 && giveWarning) {
		// Java: int[] scanDirsNextTurn = scanDirs[scanDirIdx]; (:185)
		const std::vector<int32_t>& scanDirsNextTurn = scanDirsAt(scanDirIdx);
		for (const int32_t scanDir : scanDirsNextTurn) {
			const mechanics::Ballistica aim(pos, scanDir,
			                                mechanics::Ballistica::WONT_STOP);
			mechanics::ConeAOE scan(
				aim, scanLength, scanWidth,
				mechanics::Ballistica::STOP_SOLID |
					mechanics::Ballistica::STOP_TARGET);

			if (scan.cells.isEmpty() && aim.path.size() >= 2) {
				scan.cells.add(aim.path.get(1));
			}

			bool warningVisible = false;
			for (const int32_t cell : scan.cells) {
				if (heroFovAt(level, cell, "VaultSentry::act()") &&
				    fieldOfViewAt(*this, level, cell)) {
					warningVisible = true;
				}
			}
			if (warningVisible) {
				for (const int32_t cell : scan.cells) {
					if (fieldOfViewAt(*this, level, cell)) {
						// Java: Dungeon.hero.interrupt();
						//       GameScene.targetedCell(cell, 0xFF0000, TICK);
						// (:208-209)
						// interrupt() is ported; a null hero is Java's NPE.
						if (!Dungeon::hero) {
							spd::throwJavaException(
								"NullPointerException",
								"VaultSentry::act(): Dungeon.hero is null "
								"(VaultSentry.java:208)");
						}
						Dungeon::hero->interrupt();
						// targetedCell is not ported. With no scene there is
						// nothing to draw (skipped); a real scene refuses.
						if (scenes::GameScene::scene != nullptr) {
							unportedMethod(
								"VaultSentry::act()",
								"GameScene::targetedCell (VaultSentry.java:209)");
						}
					}
				}
			}
		}
	}

	throwItems();

	spend(TICK);
	return true;
}

// Java: @Override public boolean isImmune(Class effect) (:223-226) -- true,
// whatever the effect is.
bool VaultSentry::isImmune(const buffs::Buff& effect) const {
	(void)effect;
	return true;
}

bool VaultSentry::isImmune(const Char::DamageSource& effect) const {
	(void)effect;
	return true;
}

// Java: @Override public boolean isInvulnerable(Class effect) (:228-231)
bool VaultSentry::isInvulnerable(const char* effect) {
	(void)effect;
	return true;
}

// Java: @Override public boolean reset() (:233-236)
bool VaultSentry::reset() {
	return true;
}

// Java: @Override public boolean interact(Char c) (:238-241) -- always true.
bool VaultSentry::interact(Char* c) {
	(void)c;
	return true;
}

// Java: Char.throwItems() (:211-226), reached from act() every turn because
// this mob is IMMOVABLE. See VaultLaser::throwItems() for the full Java body
// and the exactness note; the same representable state is passed through and
// a HEAP-typed heap refuses at Level::drop.
void VaultSentry::throwItems() {
	levels::Level& level = levelOrThrow("VaultSentry::throwItems()");
	const spd::Ref<items::Heap>* const found = level.heaps.find(pos);
	if (found == nullptr || *found == nullptr) {
		return;  // Java: heap == null
	}
	if ((*found)->type != items::Heap::Type::HEAP) {
		return;  // Java: heap.type == Heap.Type.HEAP is false
	}
	unportedMethod("VaultSentry::throwItems()",
	               "Dungeon.level.drop and Heap.sprite.drop (Char.java:219-224); "
	               "Tengu's BombItem/ShockerItem exclusions are unported too");
}

// Java: @Override public void storeInBundle(Bundle bundle) (:259-281)
void VaultSentry::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putFloat(SCAN_WIDTH, scanWidth);
	bundle.putFloat(SCAN_LENGTH, scanLength);
	bundle.putInt(SCAN_DIR_IDX, scanDirIdx);
	bundle.putInt(SCAN_DIRS_LEN, static_cast<int>(scanDirs.size()));
	for (size_t i = 0; i < scanDirs.size(); i++) {
		// Java: bundle.put(SCAN_DIRS+i, scanDirs[i]);
		spd::String key = spd::String(SCAN_DIRS);
		key = key + spd::String(std::to_string(i));
		bundle.putIntArray(
			key.c_str(),
			std::vector<int>(scanDirs[i].begin(), scanDirs[i].end()));
	}

	bundle.putInt(AFTER_SCAN_COOLDOWN, afterScanCooldown);
	bundle.putInt(CUR_COOLDOWN, curCooldown);
	bundle.putInt(SCANS, scansAfterCooldown);
	bundle.putInt(SCANS_MADE, scansMade);
	bundle.putBool(WARNING, giveWarning);

	// Java builds an int[] out of the ArrayList<Integer>; the port converts
	// the vector element-wise (int32_t may differ from int on some targets).
	bundle.putIntArray(RECENT_ZAPS,
	                   std::vector<int>(recentZaps.begin(), recentZaps.end()));
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:283-308)
void VaultSentry::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	scanWidth = bundle.getFloat(SCAN_WIDTH);
	scanLength = bundle.getFloat(SCAN_LENGTH);
	scanDirIdx = bundle.getInt(SCAN_DIR_IDX);

	// Java: scanDirs = new int[bundle.getInt(SCAN_DIRS_LEN)][];
	//       for (...) scanDirs[i] = bundle.getIntArray(SCAN_DIRS+i); (:289-292)
	const int dirsLen = bundle.getInt(SCAN_DIRS_LEN);
	if (dirsLen < 0) {
		spd::throwJavaException(
			"NegativeArraySizeException",
			"VaultSentry: scan_dirs_len is %d", dirsLen);
	}
	scanDirs.assign(static_cast<size_t>(dirsLen), std::vector<int32_t>());
	for (int i = 0; i < dirsLen; i++) {
		spd::String key = spd::String(SCAN_DIRS);
		key = key + spd::String(std::to_string(i));
		const std::vector<int> dir = bundle.getIntArray(key.c_str());
		scanDirs[static_cast<size_t>(i)].assign(dir.begin(), dir.end());
	}

	if (bundle.contains(AFTER_SCAN_COOLDOWN)) {
		// 3.3.X saves lack these keys; the field defaults stay.
		afterScanCooldown = bundle.getInt(AFTER_SCAN_COOLDOWN);
		curCooldown = bundle.getInt(CUR_COOLDOWN);
		scansAfterCooldown = bundle.getInt(SCANS);
		scansMade = bundle.getInt(SCANS_MADE);
		giveWarning = bundle.getBoolean(WARNING);
	}
	if (bundle.contains(RECENT_ZAPS)) {
		recentZaps.clear();
		for (const int zap : bundle.getIntArray(RECENT_ZAPS)) {
			recentZaps.push_back(zap);
		}
	}
}

const char* VaultSentry::javaClassName() const {
	return kName;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.VaultSentry",
	VaultSentry);

}  // namespace

}  // namespace npcs
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
