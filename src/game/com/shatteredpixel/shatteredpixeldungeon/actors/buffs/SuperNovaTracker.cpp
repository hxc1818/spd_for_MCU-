// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// SuperNovaTracker (SPN v4.0.3), implementation. The header owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/SuperNovaTracker.h"

#include <cmath>
#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Bomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/ShadowCaster.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Halo.h"
#include "game/com/watabou/noosa/audio/Sample.h"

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

// Java (:180-191): pulsing yellow halo tracking `pos`.
class NovaVFX final : public watabou::noosa::Halo {
public:
	explicit NovaVFX(int32_t cellPos) : cellPos_(cellPos) {}

	void update() override {
		const float wave = static_cast<float>(
			std::cos(20.0 * static_cast<double>(watabou::noosa::Game::timeTotal)));
		am = brightness_ + 0.1f * wave;
		scale.set((radius_ + wave) / static_cast<float>(RADIUS));
		const watabou::utils::PointF p =
			tiles::DungeonTilemap::raisedTileCenterToWorld(cellPos_);
		point(p.x, p.y);
		Halo::update();
	}

private:
	int32_t cellPos_;
};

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

	const watabou::utils::PointF worldPos =
		tiles::DungeonTilemap::raisedTileCenterToWorld(pos);
	if (fieldOfView.empty()) {
		fieldOfView = BoolArray(static_cast<size_t>(level.length()), 0);
	}
	if (scenes::GameScene::scene != nullptr && halo_ == nullptr) {
		auto vfx = spd::makeRef<NovaVFX>(pos);
		vfx->point(worldPos.x, worldPos.y);
		vfx->hardlight(1.0f, 1.0f, 0.0f);
		halo_ = vfx;
		scenes::GameScene::effect(vfx);
	}

	if (turnsLeft > 0) {
		if (scenes::GameScene::scene != nullptr) {
			effects::FloatingText::show(
				worldPos.x, worldPos.y, pos,
				std::to_string(turnsLeft) + "...",
				actors::sprites::CharSprite::WARNING);
			if (halo_ != nullptr) {
				halo_->radius(5.0f + 2.0f * static_cast<float>(10 - turnsLeft));
				halo_->alpha(1.25f - 0.075f * static_cast<float>(turnsLeft));
				halo_->point(worldPos.x, worldPos.y);
			}
		}
	}

	const spd::game::com::watabou::utils::Point c =
		level.cellToPoint(pos);
	mechanics::ShadowCaster::castShadow(
		c.x, c.y, level.width(), fieldOfView, level.solid,
		spd::Math::min(static_cast<int>(DIST), 11 - turnsLeft));

	if (turnsLeft <= 0) {
		detach();
		if (halo_ != nullptr) {
			halo_->killAndErase();
			halo_ = nullptr;
		}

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

		if (scenes::GameScene::scene != nullptr) {
			const int blastId =
				watabou::noosa::Sample::idFor(Assets::Sounds::BLAST);
			if (blastId >= 0) {
				auto& sfx = watabou::noosa::Sample::instance();
				sfx.play(blastId);
				sfx.playDelayed(blastId, 0.25f);
				sfx.playDelayed(blastId, 0.5f);
			}
			scenes::PixelScene::shake(5.0f, 2.0f);
		}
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
				// Java: GameScene.targetedCell(i, Actor.TICK); (:121)
				scenes::GameScene::targetedCell(i, TICK);
			}
		}
	}

	turnsLeft--;
	spend(TICK);
	return true;
}

// Java (:158-169).
void SuperNovaTracker::fx(bool on) {
	if (on && depth == Dungeon::depth && branch == Dungeon::branch &&
	    scenes::GameScene::scene != nullptr &&
	    (halo_ == nullptr || halo_->parent == nullptr)) {
		auto vfx = spd::makeRef<NovaVFX>(pos);
		const watabou::utils::PointF worldPos =
			tiles::DungeonTilemap::raisedTileCenterToWorld(pos);
		vfx->hardlight(1.0f, 1.0f, 0.0f);
		vfx->radius(5.0f + 2.0f * static_cast<float>(10 - turnsLeft));
		vfx->alpha(1.25f - 0.075f * static_cast<float>(turnsLeft));
		vfx->point(worldPos.x, worldPos.y);
		halo_ = vfx;
		scenes::GameScene::effect(vfx);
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
