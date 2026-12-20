// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// SuperNovaTracker (SPN v4.0.3), implementation. The header owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/SuperNovaTracker.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Bomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/ShadowCaster.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

using BoolArray = spd::game::com::watabou::utils::BoolArray;

const char* const kName = "com.shatteredpixel.shatteredpixeldungeon.actors."
                          "buffs.SuperNovaTracker";
const char* const kImmuneName = "com.shatteredpixel.shatteredpixeldungeon."
                                "actors.buffs.SuperNovaTracker$NovaBombImmune";
const char* const kConjuredBomb = "com.shatteredpixel.shatteredpixeldungeon."
                                  "items.bombs.Bomb$ConjuredBomb";

// Java dereferences Dungeon.level unconditionally; the port refuses loudly
// instead of reading an empty Ref.
levels::Level& requireLevel() {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SuperNovaTracker: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level, SuperNovaTracker.java:70)");
	}
	return *Dungeon::level;
}

}  // namespace

SuperNovaTracker::SuperNovaTracker() {
	depth = Dungeon::depth;
	branch = Dungeon::branch;
}

// Java (:58-140).
bool SuperNovaTracker::act() {
	if (branch != Dungeon::branch || depth != Dungeon::depth) {
		spend(TICK);
		return true;
	}

	levels::Level& level = requireLevel();

	// Java: PointF p = DungeonTilemap.raisedTileCenterToWorld(pos); -- only
	// the halo/FloatingText visuals use it, so it is not computed here.
	if (fieldOfView.empty()) {
		fieldOfView = BoolArray(static_cast<size_t>(level.length()), 0);
	}

	// Java (:78-85): create the halo on the first turn.
	// SEAM: NovaVFX (a Halo subclass) is visual-only and not implemented.

	if (turnsLeft > 0) {
		// Java (:87-93): FloatingText.show(...); halo.radius(...);
		// halo.alpha(...); halo.point(...) -- visual only.
	}

	const spd::game::com::watabou::utils::Point c =
		level.cellToPoint(pos);
	mechanics::ShadowCaster::castShadow(
		c.x, c.y, level.width(), fieldOfView, level.solid,
		spd::Math::min(static_cast<int>(DIST), 11 - turnsLeft));

	if (turnsLeft <= 0) {
		detach();
		// Java: halo.killAndErase(); -- SEAM, the halo is unported.

		// Java (:100-107): if positive only, bombs do not harm allies.
		if (!harmsAllies) {
			for (const spd::Ref<Actor>& actorRef : Actor::chars()) {
				Char* const ch = actorRef->asChar();
				if (ch == nullptr) {
					continue;
				}
				if (ch->alignment == Char::Alignment::ALLY) {
					// Actor::chars holds chars as Refs (the scheduler owns
					// them); this is the Char view of the same object.
					Buff::affect<NovaBombImmune>(
						std::static_pointer_cast<Char>(actorRef), kImmuneName,
						0.0f);
				}
			}
		}

		// Java: three Sample plays and PixelScene.shake(5, 2f); -- audio and
		// visual only.
		for (int32_t i = 0; i < level.length(); i++) {
			if (fieldOfView[static_cast<size_t>(i)] &&
			    !level.solid[static_cast<size_t>(i)]) {
				// Java: new Bomb.ConjuredBomb().explode(i); -- yes, a bomb at
				// every cell. ConjuredBomb and Bomb::explode are ported.
				spd::makeRef<items::bombs::Bomb::ConjuredBomb>()->explode(i);
				level.destroy(i);
				// Java: if (Actor.findChar(i) == Dungeon.hero)
				//     GameScene.flash(0x80FFFFFF);
				if (Actor::findChar(i) == Dungeon::heroChar()) {
					scenes::GameScene::flash(0x80FFFFFF);
				}
			}
		}
		scenes::GameScene::updateMap();

	} else {
		for (int32_t i = 0; i < level.length(); i++) {
			if (fieldOfView[static_cast<size_t>(i)] &&
			    !level.solid[static_cast<size_t>(i)]) {
				// Java: GameScene.targetedCell(i, Actor.TICK); -- the
				// targeted-cell effect layer is unported (visual only).
			}
		}
	}

	turnsLeft--;
	spend(TICK);
	return true;
}

// Java (:158-169).
void SuperNovaTracker::fx(bool on) {
	// Java: if (on && depth == Dungeon.depth && branch == Dungeon.branch &&
	// (halo == null || halo.parent == null)) { ... halo setup ... }
	// SEAM: with the halo field unrepresented the condition is always true on
	// the matching floor, so a direct fx(true) call there is the unported
	// visual branch. Buff::attachTo only calls fx(true) for a non-null sprite,
	// which the headless port never has.
	if (on && depth == Dungeon::depth && branch == Dungeon::branch) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"SuperNovaTracker::fx: the NovaVFX halo (com.watabou.noosa.Halo) "
			"is not ported (SuperNovaTracker.java:159-167)");
	}
	Buff::fx(on);
}

// Java (:171-193).
void SuperNovaTracker::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putInt(POS, pos);
	bundle.putInt(DEPTH, depth);
	bundle.putInt(BRANCH, branch);
	bundle.putInt(LEFT, turnsLeft);
	bundle.putBool(HARMS_ALLIES, harmsAllies);
}

void SuperNovaTracker::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	pos = bundle.getInt(POS);
	depth = bundle.getInt(DEPTH);
	branch = bundle.getInt(BRANCH);
	turnsLeft = bundle.getInt(LEFT);
	harmsAllies = bundle.getBoolean(HARMS_ALLIES);
}

// ---------------------------------------------------------------------------
// SuperNovaTracker$NovaBombImmune (:142-147).
// ---------------------------------------------------------------------------

// Java's instance initializer: immunities.add(Bomb.ConjuredBomb.class).
SuperNovaTracker::NovaBombImmune::NovaBombImmune() {
	immunities_.add(spd::String(kConjuredBomb));
}

const char* SuperNovaTracker::NovaBombImmune::javaClassName() const {
	return kImmuneName;
}

bool SuperNovaTracker::NovaBombImmune::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kImmuneName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* SuperNovaTracker::NovaBombImmune::messageClass()
	const {
	static const messages::MessageClass kChain{kImmuneName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

const char* SuperNovaTracker::javaClassName() const {
	return kName;
}

bool SuperNovaTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* SuperNovaTracker::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.SuperNovaTracker",
	SuperNovaTracker);
const bool kImmuneRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"SuperNovaTracker$NovaBombImmune",
	SuperNovaTracker::NovaBombImmune);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
