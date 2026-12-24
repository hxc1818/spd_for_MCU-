// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// SkeletonKey (SPN v4.0.3), implementation. SkeletonKey.h owns the port's
// scope, its refusals and its reductions.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/SkeletonKey.h"

#include <cstddef>
#include <cstring>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Regeneration.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/GuidingLight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BlobEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/SpectralWallParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/CrystalKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/GoldenKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/IronKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfBlastWave.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace artifacts {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.SkeletonKey";
const char* const kKeyRechargeName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"SkeletonKey$keyRecharge";
const char* const kKeyWallName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"SkeletonKey$KeyWall";
const char* const kKeyReplacementTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"SkeletonKey$KeyReplacementTracker";

const char* const kMagicImmune =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
// GuidingLight and Talent's SearingLightCooldown are ported.
const char* const kSearingLightCooldown =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"SearingLightCooldown";
const char* const kIlluminated =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"GuidingLight$Illuminated";
const char* const kBlindness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";

// Java's array index throws ArrayIndexOutOfBoundsException (and a null array
// throws NullPointerException); the port's vectors would be UB unchecked.
int32_t& blobAt(std::vector<int32_t>& a, int32_t i, const char* where) {
	if (a.empty()) {
		spd::throwJavaException("NullPointerException",
		                        "%s: blob array is null", where);
	}
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)];
}

int& intAt(std::vector<int>& a, int32_t i, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)];
}

int32_t mapAt(const std::vector<int32_t>& a, int32_t i, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)];
}

bool flagAt(const spd::game::com::watabou::utils::BoolArray& flags, int32_t i,
            const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= flags.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(flags.size()));
	}
	return flags[static_cast<size_t>(i)] != 0;
}

// Artifact.artifactProc(Char, int, int) (Artifact.java:158-180). The ported
// Artifact base does not carry it (Artifact.h documents that), so this is an
// exact file-local copy, the same one MasterThievesArmband.cpp keeps:
// GuidingLight$Illuminated and Talent$SearingLightCooldown are ported, so
// every branch runs for real.
void artifactProc(actors::Char& target, int32_t artifLevel,
                  int32_t chargesUsed) {
	(void)artifLevel;
	(void)chargesUsed;

	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"artifactProc: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.subClass, Artifact.java:159)");
	}

	if (Dungeon::hero->subClass == actors::hero::HeroSubClass::PRIEST &&
	    target.buff(kIlluminated) != nullptr) {
		target.buff(kIlluminated)->detach();
		target.damage(
			5 + Dungeon::hero->lvl,
			actors::Char::DamageSource(
				actors::hero::spells::GuidingLight::INSTANCE.messageClass()
					->name));
	}

	if (target.alignment != actors::Char::Alignment::ALLY &&
	    Dungeon::hero->heroClass != actors::hero::HeroClass::CLERIC &&
	    Dungeon::hero->hasTalent(actors::hero::Talent::SEARING_LIGHT) &&
	    Dungeon::hero->buff(kSearingLightCooldown) == nullptr) {
		actors::buffs::Buff::affect<
			actors::hero::spells::GuidingLight::Illuminated>(
			target.shared_from_this(), kIlluminated);
		actors::buffs::Buff::affect<
			actors::hero::talent::SearingLightCooldown>(
			Dungeon::hero->shared_from_this(), kSearingLightCooldown, 20.0f);
	}

	if (target.alignment != actors::Char::Alignment::ALLY &&
	    Dungeon::hero->heroClass != actors::hero::HeroClass::CLERIC &&
	    Dungeon::hero->hasTalent(actors::hero::Talent::SUNRAY)) {
		// 15/25% chance
		if (com::watabou::utils::Random::Int(20) <
		    1 + 2 * Dungeon::hero->pointsInTalent(
		            actors::hero::Talent::SUNRAY)) {
			actors::buffs::Buff::prolong<actors::buffs::Blindness>(
				target.shared_from_this(), kBlindness, 4.0f);
		}
	}
}

// Java's anonymous CellSelector.Listener targeter (:129-393). Kept as a named
// local class because C++ has no anonymous subclasses.
class TargeterListener : public scenes::CellSelector::Listener {
public:
	explicit TargeterListener(spd::Ref<SkeletonKey> key)
	    : key_(std::move(key)) {}

	void onSelect(std::optional<int32_t> cell) override {
		key_->onSelectTarget(cell);
	}

	std::string prompt() override { return key_->prompt().c_str(); }

private:
	spd::Ref<SkeletonKey> key_;
};

}  // namespace

// Java (:65-75).
SkeletonKey::SkeletonKey() {
	image_ = sprites::ItemSpriteSheet::ARTIFACT_KEY;
	// image = ItemSpriteSheet.ARTIFACT_KEY -- an asset id, omitted.

	exp = 0;
	levelCap = 10;

	charge_ = 3 + level() / 2;
	partialCharge = 0;
	chargeCap = 3 + level() / 2;

	defaultAction_ = spd::String(AC_INSERT);
}

// ---------------------------------------------------------------------------
// Actions (:79-127).
// ---------------------------------------------------------------------------

// Java (:79-88).
spd::ArrayList<spd::String> SkeletonKey::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = EquipableItem::actions(hero);

	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SkeletonKey::actions: hero is null (Java NPE'd at "
			"isEquipped(hero), SkeletonKey.java:82)");
	}

	if (isEquipped(hero) && hero->buff(kMagicImmune) == nullptr && !cursed) {
		actions.add(spd::String(AC_INSERT));
	}
	return actions;
}

// Java (:90-111). super.execute is EquipableItem's.
void SkeletonKey::execute(actors::hero::Hero* hero,
                          const spd::String& action) {
	EquipableItem::execute(hero, action);

	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SkeletonKey::execute: hero is null (Java NPE'd at hero.buff, "
			"SkeletonKey.java:94)");
	}
	if (hero->buff(kMagicImmune) != nullptr) return;

	if (action.equals(AC_INSERT)) {
		curUser = hero;

		if (!isEquipped(hero)) {
			// Java (:95): GLog.i(Messages.get(Artifact.class,
			// "need_to_equip")).
			utils::GLog::i(messages::Messages::get(
				Artifact::staticMessageClass(), "need_to_equip"));
		} else if (cursed) {
			// Java (:97): GLog.w(Messages.get(this, "cursed")).
			utils::GLog::w(messages::Messages::get(messageClass(), "cursed"));
		} else {
			// Java (:99): GameScene.selectCell(targeter).
			scenes::GameScene::selectCell(spd::makeRef<TargeterListener>(
				std::static_pointer_cast<SkeletonKey>(selfRef())));
		}
	}
}

// Java (:113-127).
void SkeletonKey::gainExp(int32_t xpGain) {
	if (level() == levelCap) {
		return;
	}

	exp += xpGain;
	if (exp > 4 + level()) {
		exp -= 4 + level();
		upgrade();
		// Java (:123): GLog.p(Messages.get(this, "levelup")).
		utils::GLog::p(messages::Messages::get(messageClass(), "levelup"));
		// Java (:124): Catalog.countUse(SkeletonKey.class).
		const spd::Class* const cls = spd::findClass(javaClassName());
		if (cls != nullptr) {
			journal::Catalog::countUse(cls);
		}
	}
}

// ---------------------------------------------------------------------------
// The targeter (:129-393).
// ---------------------------------------------------------------------------

// Java (:131-387).
void SkeletonKey::onSelectTarget(std::optional<int32_t> target) {
	if (!target.has_value()) return;
	const int32_t targetCell = *target;

	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SkeletonKey::onSelectTarget: curUser is null (Java NPE'd at "
			"curUser.pos, SkeletonKey.java:136)");
	}
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SkeletonKey::onSelectTarget: Dungeon.level is null (Java NPE'd "
			"at Dungeon.level.visited, SkeletonKey.java:134)");
	}
	levels::Level& level = *Dungeon::level;

	if (!(flagAt(level.visited, targetCell,
	             "SkeletonKey::onSelectTarget(visited)") ||
	      flagAt(level.mapped, targetCell,
	             "SkeletonKey::onSelectTarget(mapped)"))) {
		return;
	}

	if (targetCell == curUser->pos) {
		// Java (:137): GLog.w(Messages.get(SkeletonKey.class,
		// "invalid_target")).
		utils::GLog::w(
			messages::Messages::get(staticMessageClass(), "invalid_target"));
		return;
	}

	if (level.adjacent(targetCell, curUser->pos)) {
		const int32_t terrain =
			mapAt(level.map, targetCell, "SkeletonKey::onSelectTarget(map)");

		if (terrain == levels::Terrain::LOCKED_EXIT) {
			// Java (:143): GLog.w(Messages.get(SkeletonKey.class,
			// "wont_open")).
			utils::GLog::w(
				messages::Messages::get(staticMessageClass(), "wont_open"));
			return;
		}
		if (terrain == levels::Terrain::LOCKED_DOOR) {
			if (level.locked || Dungeon::branch != 0) {
				// Java (:148): GLog.w(Messages.get(SkeletonKey.class,
				// "wont_open")).
				utils::GLog::w(messages::Messages::get(
					staticMessageClass(), "wont_open"));
				return;
			}
			if (charge_ < 1) {
				// Java (:152): GLog.i(Messages.get(SkeletonKey.class,
				// "iron_charges")).
				utils::GLog::i(messages::Messages::get(
					staticMessageClass(), "iron_charges"));
				return;
			}
			// Java (:155-168): Sample.UNLOCK; curUser.sprite.operate(
			// target, callback). The callback body runs inline here.
			watabou::noosa::Sample::instance().play(
				Assets::Sounds::UNLOCK);
			if (curUser->sprite != nullptr) {
				curUser->sprite->operate(targetCell);
			}
			curUser->busy();

			// Callback body.
			actors::buffs::Buff::affect<KeyReplacementTracker>(
				curUser->shared_from_this(), kKeyReplacementTrackerName)
				->processIronLockOpened();
			levels::Level::set(targetCell, levels::Terrain::DOOR);
			// GameScene.updateMap(target) -- rendering only.
			charge_ -= 1;
			gainExp(2 + 1);
			actors::hero::talent::onArtifactUsed();
			curUser->spendAndNext(actors::Actor::TICK);
			if (curUser->sprite != nullptr) {
				curUser->sprite->idle();
			}
			return;
		}
		if (terrain == levels::Terrain::HERO_LKD_DR) {
			// Java (:174-184): Sample.UNLOCK; curUser.sprite.operate(
			// target, callback). The callback body runs inline here.
			watabou::noosa::Sample::instance().play(
				Assets::Sounds::UNLOCK);
			if (curUser->sprite != nullptr) {
				curUser->sprite->operate(targetCell);
			}
			curUser->busy();

			// Callback body: no charge cost, no artifact on-use.
			levels::Level::set(targetCell, levels::Terrain::DOOR);
			// GameScene.updateMap(target) -- rendering only.
			curUser->spendAndNext(actors::Actor::TICK);
			if (curUser->sprite != nullptr) {
				curUser->sprite->idle();
			}
			return;
		}
		if (terrain == levels::Terrain::CRYSTAL_DOOR) {
			if (charge_ < 5) {
				// Java (:190): GLog.i(Messages.get(SkeletonKey.class,
				// "crystal_charges")).
				utils::GLog::i(messages::Messages::get(
					staticMessageClass(), "crystal_charges"));
				return;
			}
			// Java (:193-211): Sample.UNLOCK; curUser.sprite.operate(
			// target, callback). The callback body runs inline here.
			watabou::noosa::Sample::instance().play(
				Assets::Sounds::UNLOCK);
			if (curUser->sprite != nullptr) {
				curUser->sprite->operate(targetCell);
			}
			curUser->busy();

			// Callback body.
			actors::buffs::Buff::affect<KeyReplacementTracker>(
				curUser->shared_from_this(), kKeyReplacementTrackerName)
				->processCrystalLockOpened();
			levels::Level::set(targetCell, levels::Terrain::EMPTY);
			// GameScene.updateMap(target) -- rendering only.
			charge_ -= 5;
			gainExp(2 + 5);
			actors::hero::talent::onArtifactUsed();
			// Java (:203): Sample.INSTANCE.play(Assets.Sounds.TELEPORT).
			watabou::noosa::Sample::instance().play(
				Assets::Sounds::TELEPORT);
			// CellEmitter.get(target).start(Speck...) -- VFX only.
			curUser->spendAndNext(actors::Actor::TICK);
			if (curUser->sprite != nullptr) {
				curUser->sprite->idle();
			}

			// if there is a distant well landmark above, remove it.
			// Java (:209): Notes.remove(Notes.Landmark.DISTANT_WELL,
			//                          Dungeon.depth - 1).
			journal::Notes::remove(journal::Notes::Landmark::DISTANT_WELL,
			                       Dungeon::depth - 1);
			return;
		}
		if (terrain == levels::Terrain::DOOR ||
		    terrain == levels::Terrain::OPEN_DOOR) {
			if (charge_ < 2) {
				// Java (:217): GLog.i(Messages.get(SkeletonKey.class,
				// "lock_charges")).
				utils::GLog::i(messages::Messages::get(
					staticMessageClass(), "lock_charges"));
				return;
			}

			// attempt to knock back char
			actors::Char* const toMove = actors::Actor::findChar(targetCell);
			if (toMove != nullptr) {
				int32_t pushCell = -1;

				// try to push to the cell opposite the hero...
				const int32_t oppositeCell =
					targetCell + (targetCell - curUser->pos);
				if (!flagAt(level.solid, oppositeCell,
				            "SkeletonKey::onSelectTarget(solid)") &&
				    actors::Actor::findChar(oppositeCell) == nullptr &&
				    (flagAt(level.openSpace, oppositeCell,
				            "SkeletonKey::onSelectTarget(openSpace)") ||
				     !actors::Char::hasProp(toMove,
				                            actors::Char::Property::LARGE))) {
					pushCell = oppositeCell;
				} else {
					// otherwise push to the furthest open cell
					for (const int32_t i :
					     com::watabou::utils::PathFinder::NEIGHBOURS8) {
						const int32_t candidate = targetCell + i;
						if (!flagAt(level.solid, candidate,
						            "SkeletonKey::onSelectTarget(solid)") &&
						    actors::Actor::findChar(candidate) == nullptr &&
						    (flagAt(level.openSpace, candidate,
						            "SkeletonKey::onSelectTarget(openSpace)") ||
						     !actors::Char::hasProp(
						         toMove, actors::Char::Property::LARGE)) &&
						    (pushCell == -1 ||
						     level.trueDistance(curUser->pos, pushCell) <
						         level.trueDistance(curUser->pos,
						                            candidate))) {
							pushCell = candidate;
						}
					}
				}

				if (pushCell != -1 &&
				    !actors::Char::hasProp(
				        toMove, actors::Char::Property::IMMOVABLE)) {
					const mechanics::Ballistica push(
						targetCell, pushCell,
						mechanics::Ballistica::PROJECTILE);
					wands::WandOfBlastWave::throwChar(
						*toMove, push, 1, false, false, this);
					artifactProc(*toMove, visiblyUpgraded(), 2);
				} else {
					// Java (:251): GLog.w(Messages.get(SkeletonKey.class,
					// "lock_no_space")).
					utils::GLog::w(messages::Messages::get(
						staticMessageClass(), "lock_no_space"));
					return;
				}
			}

			// Java (:256-284): Sample.UNLOCK; curUser.sprite.operate(
			// target, callback). The callback body runs inline here.
			watabou::noosa::Sample::instance().play(Assets::Sounds::UNLOCK);
			if (curUser->sprite != nullptr) {
				curUser->sprite->operate(targetCell);
			}
			curUser->busy();

			// Callback body.
			levels::Level::set(targetCell, levels::Terrain::HERO_LKD_DR);
			// GameScene.updateMap(target) -- rendering only.
			charge_ -= 2;
			gainExp(2);
			actors::hero::talent::onArtifactUsed();
			curUser->spendAndNext(actors::Actor::TICK);
			if (curUser->sprite != nullptr) {
				curUser->sprite->idle();
			}

			// throw items inside the door in random directions
			const spd::Ref<Heap> heap = level.heaps.get(targetCell);
			if (heap != nullptr) {
				spd::ArrayList<int32_t> candidates;
				for (const int32_t n : com::watabou::utils::PathFinder::NEIGHBOURS8) {
					if (flagAt(level.passable, targetCell + n,
					           "SkeletonKey::onSelectTarget(passable)")) {
						candidates.add(targetCell + n);
					}
				}
				if (!candidates.isEmpty()) {
					while (!heap->isEmpty()) {
						const spd::Ref<Item> picked = heap->pickUp();
						const int32_t destination =
							*com::watabou::utils::Random::element(candidates.vec());
						const spd::Ref<Heap> dropped =
							level.drop(picked, destination);
						if (dropped != nullptr &&
						    dropped->sprite != nullptr) {
							// Java (:279): ...sprite.drop(target).
							dropped->sprite->drop(targetCell);
						}
					}
				}
			}
			return;
		}
		const spd::Ref<Heap> heap = level.heaps.get(targetCell);
		if (heap != nullptr && heap->type == Heap::Type::LOCKED_CHEST) {
			if (charge_ < 2) {
				// Java (:290): GLog.i(Messages.get(SkeletonKey.class,
				// "gold_charges")).
				utils::GLog::i(messages::Messages::get(
					staticMessageClass(), "gold_charges"));
				return;
			}
			// Java (:293-305): Sample.UNLOCK; curUser.sprite.operate(
			// target, callback). The callback body runs inline here.
			watabou::noosa::Sample::instance().play(Assets::Sounds::UNLOCK);
			if (curUser->sprite != nullptr) {
				curUser->sprite->operate(targetCell);
			}
			curUser->busy();

			// Callback body.
			actors::buffs::Buff::affect<KeyReplacementTracker>(
				curUser->shared_from_this(), kKeyReplacementTrackerName)
				->processGoldLockOpened();
			// Heap::open is a loud stub in this build.
			level.heaps.get(targetCell)->open(curUser);
			charge_ -= 2;
			gainExp(2 + 2);
			actors::hero::talent::onArtifactUsed();
			curUser->spendAndNext(actors::Actor::TICK);
			if (curUser->sprite != nullptr) {
				curUser->sprite->idle();
			}
			return;
		}
		if (heap != nullptr && heap->type == Heap::Type::CRYSTAL_CHEST) {
			if (charge_ < 5) {
				// Java (:311): GLog.i(Messages.get(SkeletonKey.class,
				// "crystal_charges")).
				utils::GLog::i(messages::Messages::get(
					staticMessageClass(), "crystal_charges"));
				return;
			}
			// Java (:314-326): Sample.UNLOCK; curUser.sprite.operate(
			// target, callback). The callback body runs inline here.
			watabou::noosa::Sample::instance().play(Assets::Sounds::UNLOCK);
			if (curUser->sprite != nullptr) {
				curUser->sprite->operate(targetCell);
			}
			curUser->busy();

			// Callback body.
			actors::buffs::Buff::affect<KeyReplacementTracker>(
				curUser->shared_from_this(), kKeyReplacementTrackerName)
				->processCrystalLockOpened();
			// Heap::open is a loud stub in this build.
			level.heaps.get(targetCell)->open(curUser);
			charge_ -= 5;
			gainExp(2 + 5);
			actors::hero::talent::onArtifactUsed();
			curUser->spendAndNext(actors::Actor::TICK);
			if (curUser->sprite != nullptr) {
				curUser->sprite->idle();
			}
			return;
		}
	}

	if (charge_ < 2) {
		// Java (:334): GLog.i(Messages.get(SkeletonKey.class,
		// "wall_charges")).
		utils::GLog::i(
			messages::Messages::get(staticMessageClass(), "wall_charges"));
		return;
	}

	int32_t closest = curUser->pos;
	int32_t closestIdx = -1;

	for (int i = 0;
	     i < static_cast<int>(com::watabou::utils::PathFinder::CIRCLE8.size()); i++) {
		const int32_t ofs = com::watabou::utils::PathFinder::CIRCLE8[static_cast<size_t>(i)];
		if (level.trueDistance(targetCell, curUser->pos + ofs) <
		    level.trueDistance(targetCell, closest)) {
			closest = curUser->pos + ofs;
			closestIdx = i;
		}
	}

	if (closestIdx == -1) {
		// Java indexes CIRCLE8[-1] here (ArrayIndexOutOfBoundsException);
		// this is the same failure, made explicit.
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"SkeletonKey::onSelectTarget: no CIRCLE8 cell is closer to the "
			"target than the hero (Java read CIRCLE8[-1])");
	}

	const int32_t knockBackDir =
		com::watabou::utils::PathFinder::CIRCLE8[static_cast<size_t>(closestIdx)];

	if (flagAt(level.solid, closest,
	           "SkeletonKey::onSelectTarget(solid)")) {
		// Java (:352): GLog.w(Messages.get(SkeletonKey.class,
		// "invalid_target")).
		utils::GLog::w(
			messages::Messages::get(staticMessageClass(), "invalid_target"));
		return;
	}

	// Java (:357-382): Sample.UNLOCK; curUser.sprite.operate(target,
	// callback). The callback body runs inline here.
	watabou::noosa::Sample::instance().play(Assets::Sounds::UNLOCK);
	if (curUser->sprite != nullptr) {
		curUser->sprite->operate(targetCell);
	}
	curUser->busy();

	// Callback body.
	placeWall(curUser->pos +
	              com::watabou::utils::PathFinder::CIRCLE8[static_cast<size_t>(closestIdx)],
	          knockBackDir);
	placeWall(
		curUser->pos +
			com::watabou::utils::PathFinder::CIRCLE8[static_cast<size_t>((closestIdx + 7) % 8)],
		knockBackDir);
	placeWall(
		curUser->pos +
			com::watabou::utils::PathFinder::CIRCLE8[static_cast<size_t>((closestIdx + 1) % 8)],
		knockBackDir);

	// if we're in a diagonal direction
	if (closestIdx % 2 == 0) {
		placeWall(curUser->pos +
		              2 * com::watabou::utils::PathFinder::CIRCLE8[static_cast<size_t>(
		                      (closestIdx + 7) % 8)],
		          knockBackDir);
		placeWall(curUser->pos +
		              2 * com::watabou::utils::PathFinder::CIRCLE8[static_cast<size_t>(
		                      (closestIdx + 1) % 8)],
		          knockBackDir);
	}

	charge_ -= 2;
	gainExp(2);

	Dungeon::observe();
	// GameScene.updateFog() -- rendering only.
	// Java (:376): Sample.INSTANCE.play(Assets.Sounds.TELEPORT).
	watabou::noosa::Sample::instance().play(Assets::Sounds::TELEPORT);

	actors::hero::talent::onArtifactUsed();
	curUser->spendAndNext(actors::Actor::TICK);
	if (curUser->sprite != nullptr) {
		curUser->sprite->idle();
	}
}

// Java (:466-477).
void SkeletonKey::placeWall(int32_t pos, int32_t knockbackDIR) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SkeletonKey::placeWall: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.blobs, SkeletonKey.java:467)");
	}
	levels::Level& level = *Dungeon::level;

	const spd::Class* const keyWallClass = spd::findClass(kKeyWallName);
	const spd::Ref<actors::blobs::Blob> wall =
		level.blobs.get(keyWallClass);

	bool wallHasCharge = false;
	if (wall != nullptr) {
		wallHasCharge =
			blobAt(wall->cur, pos, "SkeletonKey::placeWall(KeyWall.cur)") > 0;
	}

	if (!flagAt(level.solid, pos, "SkeletonKey::placeWall(solid)") ||
	    wallHasCharge) {
		// Java (:570): GameScene.add(Blob.seed(pos, 10, KeyWall.class)).
		const spd::Ref<actors::blobs::Blob> seeded =
			actors::blobs::Blob::seed(pos, 10, keyWallClass);
		if (seeded != nullptr) {
			scenes::GameScene::add(seeded);
		}

		actors::Char* const ch = actors::Actor::findChar(pos);
		if (ch != nullptr &&
		    ch->alignment == actors::Char::Alignment::ENEMY) {
			const mechanics::Ballistica trajectory(
				pos, pos + knockbackDIR,
				mechanics::Ballistica::PROJECTILE);
			wands::WandOfBlastWave::throwChar(*ch, trajectory, 1, false,
			                                 false, this);
			artifactProc(*ch, visiblyUpgraded(), 2);
		}
	}
}

// ---------------------------------------------------------------------------
// Charge, description and level (:395-464).
// ---------------------------------------------------------------------------

// Java (:395-398). The Java inner class captures the outer instance; the port
// sets it explicitly.
spd::Ref<Artifact::ArtifactBuff> SkeletonKey::passiveBuff() {
	const spd::Ref<keyRecharge> buff = spd::makeRef<keyRecharge>();
	buff->key_ = this;
	return buff;
}

// Java (:400-413). The conditions are evaluated in Java's order: a null target
// only NPEs once the charge/cap and curse tests have passed.
void SkeletonKey::charge(actors::hero::Hero* target, float amount) {
	if (charge_ < chargeCap && !cursed) {
		if (target == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"SkeletonKey::charge: target is null (Java NPE'd at "
				"target.buff, SkeletonKey.java:402)");
		}
		if (target->buff(kMagicImmune) == nullptr) {
			partialCharge += 0.133f * amount;
			while (partialCharge >= 1.0f) {
				partialCharge--;
				charge_++;
			}
			if (charge_ >= chargeCap) {
				partialCharge = 0;
			}
			Item::updateQuickslot();
		}
	}
}

// Java (:415-428).
spd::String SkeletonKey::desc() {
	spd::String result = Item::desc();

	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SkeletonKey::desc: Dungeon.hero is null (Java NPE'd at "
			"isEquipped(Dungeon.hero), SkeletonKey.java:419)");
	}

	if (isEquipped(Dungeon::hero.get())) {
		if (cursed) {
			result = result + "\n\n" +
			         messages::Messages::get(messageClass(), "desc_cursed");
		} else {
			result = result + "\n\n" +
			         messages::Messages::get(messageClass(), "desc_worn");
		}
	}
	return result;
}

// Java (:460-464): the cap is computed from the level BEFORE super.upgrade()
// raises it.
Item& SkeletonKey::upgrade() {
	chargeCap = 3 + (level() + 1) / 2;
	return Item::upgrade();
}

// Java (:390-392).
spd::String SkeletonKey::prompt() {
	return messages::Messages::get(staticMessageClass(), "prompt");
}

// ---------------------------------------------------------------------------
// keyRecharge (:430-458).
// ---------------------------------------------------------------------------

// Java (:432-457).
bool SkeletonKey::keyRecharge::act() {
	if (key_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"keyRecharge::act on a buff with no SkeletonKey owner");
	}

	if (key_->charge_ < key_->chargeCap && !key_->cursed) {
		if (target == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"keyRecharge::act: target is null (Java NPE'd at "
				"target.buff, SkeletonKey.java:435)");
		}
		if (target->buff(kMagicImmune) == nullptr &&
		    actors::buffs::Regeneration::regenOn()) {
			// 120 turns to charge at full, 60 turns to charge at 0/8
			float chargeGain =
				1.0f / (120.0f -
				        static_cast<float>(key_->chargeCap - key_->charge_) *
				            7.5f);
			chargeGain *= Artifact::rechargeSpeedMultiplier(*target);
			key_->partialCharge += chargeGain;

			while (key_->partialCharge >= 1.0f) {
				key_->partialCharge--;
				key_->charge_++;

				if (key_->charge_ == key_->chargeCap) {
					key_->partialCharge = 0;
				}
			}
		}
	}

	Item::updateQuickslot();

	spend(TICK);

	return true;
}

const char* SkeletonKey::keyRecharge::javaClassName() const {
	return kKeyRechargeName;
}

bool SkeletonKey::keyRecharge::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kKeyRechargeName) == 0 ||
	       Artifact::ArtifactBuff::isInstanceOf(javaClassName);
}

// No staticMessageClass helper here: ArtifactBuff::messageClass() is a
// non-static virtual, so the chain's parent link can only be read from an
// instance (the same shape HornOfPlenty's nested buffs use).
const messages::MessageClass* SkeletonKey::keyRecharge::messageClass() const {
	static const messages::MessageClass kChain{
		kKeyRechargeName, Artifact::ArtifactBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// KeyWall (:479-567).
// ---------------------------------------------------------------------------

// Java's instance initializer (:481-483).
SkeletonKey::KeyWall::KeyWall() {
	alwaysVisible = true;
}

// Java (:486-515).
void SkeletonKey::KeyWall::evolve() {
	int32_t cell;
	bool cellEnded = false;

	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"KeyWall::evolve: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level, SkeletonKey.java:491)");
	}
	levels::Level& l = *Dungeon::level;
	for (int32_t i = area.left; i < area.right; i++) {
		for (int32_t j = area.top; j < area.bottom; j++) {
			cell = i + j * l.width();
			blobAt(off, cell, "KeyWall::evolve(off)") =
				blobAt(cur, cell, "KeyWall::evolve(cur)") > 0
					? blobAt(cur, cell, "KeyWall::evolve(cur)") - 1
					: 0;

			if (blobAt(cur, cell, "KeyWall::evolve(cur)") > 0 &&
			    blobAt(off, cell, "KeyWall::evolve(off)") == 0) {
				cellEnded = true;
			}

			// caps at 10 turns
			blobAt(off, cell, "KeyWall::evolve(off)") =
				spd::Math::min(blobAt(off, cell, "KeyWall::evolve(off)"), 9);

			volume += blobAt(off, cell, "KeyWall::evolve(off)");

			if (blobAt(off, cell, "KeyWall::evolve(off)") == 0 &&
			    blobAt(cur, cell, "KeyWall::evolve(cur)") > 0) {
				cellsToFlagUpdate.add(cell);
			}
		}
	}

	if (cellEnded) {
		Dungeon::observe();
	}
}

// Java (:518-521).
void SkeletonKey::KeyWall::seed(levels::Level& level, int32_t cell,
                               int32_t amount) {
	Blob::seed(level, cell, amount);
	level.updateCellFlags(cell);
}

// Java (:524-528).
void SkeletonKey::KeyWall::clear(int32_t cell) {
	Blob::clear(cell);
	if (cur.empty()) return;
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"KeyWall::clear: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level, SkeletonKey.java:527)");
	}
	Dungeon::level->updateCellFlags(cell);
}

// Java (:531-534).
void SkeletonKey::KeyWall::fullyClear() {
	Blob::fullyClear();
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"KeyWall::fullyClear: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level, SkeletonKey.java:533)");
	}
	Dungeon::level->buildFlagMaps();
}

// Java (:537-543).
void SkeletonKey::KeyWall::onBuildFlagMaps(levels::Level& l) {
	if (volume > 0) {
		for (int32_t i = 0; i < l.length(); i++) {
			onUpdateCellFlags(l, i);
		}
	}
}

// Java (:546-554).
void SkeletonKey::KeyWall::onUpdateCellFlags(levels::Level& l, int32_t cell) {
	if (volume > 0 &&
	    blobAt(cur, cell, "KeyWall::onUpdateCellFlags(cur)") > 0) {
		l.losBlocking[static_cast<size_t>(cell)] = 1;
		l.solid[static_cast<size_t>(cell)] = 1;
		l.passable[static_cast<size_t>(cell)] = 0;
		l.avoid[static_cast<size_t>(cell)] = 0;
		// openSpace will be updated as part of updating flags in Level
	}
}

// Java (:557-560).
void SkeletonKey::KeyWall::use(effects::BlobEmitter* emitter) {
	Blob::use(emitter);
	if (emitter != nullptr) {
		// Java: emitter.pour( SpectralWallParticle.FACTORY, 0.4f ).
		emitter->pour(effects::particles::SpectralWallParticle::FACTORY, 0.4f);
	}
}

// Java (:563-565).
spd::String SkeletonKey::KeyWall::tileDesc() {
	return messages::Messages::get(messageClass(), "desc");
}

const char* SkeletonKey::KeyWall::javaClassName() const {
	return kKeyWallName;
}

bool SkeletonKey::KeyWall::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kKeyWallName) == 0 ||
	       actors::blobs::Blob::isInstanceOf(javaClassName);
}

const messages::MessageClass* SkeletonKey::KeyWall::staticMessageClass() {
	// Java's chain is KeyWall -> Blob -> Actor -> Object. Blob has no message
	// class in the port, so the chain ends at Object, like Actor's would.
	static const messages::MessageClass kObject{"java.lang.Object", nullptr};
	static const messages::MessageClass kChain{kKeyWallName, &kObject};
	return &kChain;
}

const messages::MessageClass* SkeletonKey::KeyWall::messageClass() const {
	return staticMessageClass();
}

// ---------------------------------------------------------------------------
// KeyReplacementTracker (:569-685).
// ---------------------------------------------------------------------------

// Java's instance initializer (:573-581).
SkeletonKey::KeyReplacementTracker::KeyReplacementTracker() {
	revivePersists = true;
	ironKeysNeeded.assign(26, -1);
	goldenKeysNeeded.assign(26, -1);
	crystalKeysNeeded.assign(26, -1);
}

// Java (:583-603).
void SkeletonKey::KeyReplacementTracker::setupKeysForDepth() {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"KeyReplacementTracker::setupKeysForDepth: Dungeon.level is null "
			"(Java NPE'd at Dungeon.level.heaps, SkeletonKey.java:588)");
	}
	intAt(ironKeysNeeded, Dungeon::depth,
	      "KeyReplacementTracker::setupKeysForDepth(iron)") = 0;
	intAt(goldenKeysNeeded, Dungeon::depth,
	      "KeyReplacementTracker::setupKeysForDepth(golden)") = 0;
	intAt(crystalKeysNeeded, Dungeon::depth,
	      "KeyReplacementTracker::setupKeysForDepth(crystal)") = 0;

	for (const spd::Ref<Heap>& h : Dungeon::level->heaps.valueList()) {
		if (h->type == Heap::Type::LOCKED_CHEST) {
			intAt(goldenKeysNeeded, Dungeon::depth,
			      "KeyReplacementTracker::setupKeysForDepth(golden)")++;
		} else if (h->type == Heap::Type::CRYSTAL_CHEST) {
			intAt(crystalKeysNeeded, Dungeon::depth,
			      "KeyReplacementTracker::setupKeysForDepth(crystal)")++;
		}
	}

	for (int32_t i = 0; i < Dungeon::level->length(); i++) {
		const int32_t terrain =
			mapAt(Dungeon::level->map, i,
			      "KeyReplacementTracker::setupKeysForDepth(map)");
		if (terrain == levels::Terrain::LOCKED_DOOR) {
			intAt(ironKeysNeeded, Dungeon::depth,
			      "KeyReplacementTracker::setupKeysForDepth(iron)")++;
		} else if (terrain == levels::Terrain::CRYSTAL_DOOR) {
			intAt(crystalKeysNeeded, Dungeon::depth,
			      "KeyReplacementTracker::setupKeysForDepth(crystal)")++;
		}
	}
}

// Java (:606-610).
void SkeletonKey::KeyReplacementTracker::clearDepth() {
	intAt(ironKeysNeeded, Dungeon::depth,
	      "KeyReplacementTracker::clearDepth(iron)") = -1;
	intAt(goldenKeysNeeded, Dungeon::depth,
	      "KeyReplacementTracker::clearDepth(golden)") = -1;
	intAt(crystalKeysNeeded, Dungeon::depth,
	      "KeyReplacementTracker::clearDepth(crystal)") = -1;
}

// Java (:612-618).
void SkeletonKey::KeyReplacementTracker::processIronLockOpened() {
	if (intAt(ironKeysNeeded, Dungeon::depth,
	          "KeyReplacementTracker::processIronLockOpened") == -1) {
		setupKeysForDepth();
	}
	intAt(ironKeysNeeded, Dungeon::depth,
	      "KeyReplacementTracker::processIronLockOpened") -= 1;
	processExcessKeys();
}

// Java (:620-626).
void SkeletonKey::KeyReplacementTracker::processGoldLockOpened() {
	if (intAt(goldenKeysNeeded, Dungeon::depth,
	          "KeyReplacementTracker::processGoldLockOpened") == -1) {
		setupKeysForDepth();
	}
	intAt(goldenKeysNeeded, Dungeon::depth,
	      "KeyReplacementTracker::processGoldLockOpened") -= 1;
	processExcessKeys();
}

// Java (:628-634).
void SkeletonKey::KeyReplacementTracker::processCrystalLockOpened() {
	if (intAt(crystalKeysNeeded, Dungeon::depth,
	          "KeyReplacementTracker::processCrystalLockOpened") == -1) {
		setupKeysForDepth();
	}
	intAt(crystalKeysNeeded, Dungeon::depth,
	      "KeyReplacementTracker::processCrystalLockOpened") -= 1;
	processExcessKeys();
}

// Java (:636-663).
void SkeletonKey::KeyReplacementTracker::processExcessKeys() {
	int32_t keysNeeded = intAt(ironKeysNeeded, Dungeon::depth,
	                           "KeyReplacementTracker::processExcessKeys");
	bool removed = false;
	if (keysNeeded >= 0) {
		// Java: while (Notes.keyCount(new IronKey(Dungeon.depth)) >
		//                keysNeeded) { Notes.remove(...); removed = true; }
		while (journal::Notes::keyCount(items::keys::IronKey(Dungeon::depth)) >
		       keysNeeded) {
			journal::Notes::remove(
				spd::makeRef<items::keys::IronKey>(Dungeon::depth));
			removed = true;
		}
	}
	keysNeeded = intAt(goldenKeysNeeded, Dungeon::depth,
	                   "KeyReplacementTracker::processExcessKeys");
	if (keysNeeded >= 0) {
		while (journal::Notes::keyCount(
		           items::keys::GoldenKey(Dungeon::depth)) > keysNeeded) {
			journal::Notes::remove(
				spd::makeRef<items::keys::GoldenKey>(Dungeon::depth));
			removed = true;
		}
	}
	keysNeeded = intAt(crystalKeysNeeded, Dungeon::depth,
	                   "KeyReplacementTracker::processExcessKeys");
	if (keysNeeded >= 0) {
		while (journal::Notes::keyCount(
		           items::keys::CrystalKey(Dungeon::depth)) > keysNeeded) {
			journal::Notes::remove(
				spd::makeRef<items::keys::CrystalKey>(Dungeon::depth));
			removed = true;
		}
	}
	if (removed) {
		// Java (:660-661): GameScene.updateKeyDisplay();
		//                  GLog.i(Messages.get(SkeletonKey.class, "discard")).
		scenes::GameScene::updateKeyDisplay();
		utils::GLog::i(
			messages::Messages::get(SkeletonKey::staticMessageClass(),
			                        "discard"));
	}
}

// Java (:669-683).
void SkeletonKey::KeyReplacementTracker::storeInBundle(
	spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putIntArray(IRON_NEEDED, ironKeysNeeded);
	bundle.putIntArray(GOLDEN_NEEDED, goldenKeysNeeded);
	bundle.putIntArray(CRYSTAL_NEEDED, crystalKeysNeeded);
}

void SkeletonKey::KeyReplacementTracker::restoreFromBundle(
	spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	ironKeysNeeded = bundle.getIntArray(IRON_NEEDED);
	goldenKeysNeeded = bundle.getIntArray(GOLDEN_NEEDED);
	crystalKeysNeeded = bundle.getIntArray(CRYSTAL_NEEDED);
}

const char* SkeletonKey::KeyReplacementTracker::javaClassName() const {
	return kKeyReplacementTrackerName;
}

bool SkeletonKey::KeyReplacementTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kKeyReplacementTrackerName) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass*
SkeletonKey::KeyReplacementTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kKeyReplacementTrackerName, actors::buffs::Buff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* SkeletonKey::javaClassName() const {
	return kName;
}

const messages::MessageClass* SkeletonKey::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Artifact::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* SkeletonKey::messageClass() const {
	return staticMessageClass();
}

bool SkeletonKey::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Artifact::isInstanceOf(javaClassName);
}

// Every concrete Bundlable is registered (wave-29 policy): the artifact, the
// two non-static member classes (registry-built instances have no owner and
// refuse loudly) and the static nested KeyWall.
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.SkeletonKey",
	SkeletonKey);
const bool kRegisteredKeyRecharge = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"SkeletonKey$keyRecharge",
	SkeletonKey::keyRecharge);
const bool kRegisteredKeyWall = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"SkeletonKey$KeyWall",
	SkeletonKey::KeyWall);
const bool kRegisteredTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"SkeletonKey$KeyReplacementTracker",
	SkeletonKey::KeyReplacementTracker);

}  // namespace

}  // namespace artifacts
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
