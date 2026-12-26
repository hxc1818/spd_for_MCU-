// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. WallOfLight (SPN v4.0.3), implementation. WallOfLight.h owns the
// port's scope, its representation decisions and its TODOs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/WallOfLight.h"

#include <cstring>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Paralysis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfBlastWave.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace spells {

namespace {

namespace wu = spd::game::com::watabou::utils;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.WallOfLight";
const char* const kLightWallName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"WallOfLight$LightWall";
const char* const kParalysis =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";

// Java: HeroIcon.WALL_OF_LIGHT (:52). HeroIcon is UI-only.
constexpr int32_t HERO_ICON_WALL_OF_LIGHT = 57;

WallOfLight& wallOfLightInstance() {
	static WallOfLight instance;
	return instance;
}

Hero& requireHero(const char* where) {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.hero is null", where);
	}
	return *Dungeon::hero;
}

levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

spd::Ref<Char> charRef(Char& ch, const char* where) {
	spd::Ref<Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner, so Buff cannot take a Ref<Char>",
			where, ch.javaClassName());
	}
	return ref;
}

bool boolAt(const spd::game::com::watabou::utils::BoolArray& a, int32_t i,
            const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)] != 0;
}

int32_t javaGet(const std::vector<int32_t>& a, int32_t i, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)];
}

void javaSet(std::vector<int32_t>& a, int32_t i, int32_t value,
             const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	a[static_cast<size_t>(i)] = value;
}

int32_t circle8At(int32_t i, const char* where) {
	const std::vector<int32_t>& circle = wu::PathFinder::CIRCLE8;
	if (i < 0 || static_cast<size_t>(i) >= circle.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: CIRCLE8[%d], length %d", where, i,
		                        static_cast<int>(circle.size()));
	}
	return circle[static_cast<size_t>(i)];
}

const spd::Class* lightWallClass() {
	const spd::Class* const cls = spd::findClass(kLightWallName);
	if (cls == nullptr) {
		spd::throwJavaException("ClassNotFoundException",
		                        "WallOfLight: no class is registered as "
		                        "\"%s\"",
		                        kLightWallName);
	}
	return cls;
}

}  // namespace

WallOfLight& WallOfLight::INSTANCE = wallOfLightInstance();

// ---------------------------------------------------------------------------
// WallOfLight$LightWall (:243-318).
// ---------------------------------------------------------------------------

// Java's instance initializer (:245-247).
WallOfLight::LightWall::LightWall() {
	alwaysVisible = true;
}

// Java (:249-267).
void WallOfLight::LightWall::evolve() {
	levels::Level& level = requireLevel("WallOfLight$LightWall::evolve");

	for (int32_t i = area.left; i < area.right; i++) {
		for (int32_t j = area.top; j < area.bottom; j++) {
			const int32_t cell = i + j * level.width();
			javaSet(off, cell,
			        javaGet(cur, cell, "LightWall::evolve") > 0
			            ? javaGet(cur, cell, "LightWall::evolve") - 1
			            : 0,
			        "LightWall::evolve");

			volume += javaGet(off, cell, "LightWall::evolve");

			if (javaGet(off, cell, "LightWall::evolve") == 0 &&
			    javaGet(cur, cell, "LightWall::evolve") > 0) {
				cellsToFlagUpdate.add(cell);
			}
		}
	}
}

// Java (:269-273).
void WallOfLight::LightWall::seed(levels::Level& level, int32_t cell,
                                 int32_t amount) {
	blobs::Blob::seed(level, cell, amount);
	level.updateCellFlags(cell);
}

// Java (:275-280).
void WallOfLight::LightWall::clear(int32_t cell) {
	blobs::Blob::clear(cell);
	if (cur.empty()) {
		return;
	}
	requireLevel("WallOfLight$LightWall::clear").updateCellFlags(cell);
}

// Java (:282-286).
void WallOfLight::LightWall::fullyClear() {
	blobs::Blob::fullyClear();
	requireLevel("WallOfLight$LightWall::fullyClear").buildFlagMaps();
}

// Java (:288-295).
void WallOfLight::LightWall::onBuildFlagMaps(levels::Level& l) {
	if (volume > 0) {
		for (int32_t i = 0; i < l.length(); i++) {
			onUpdateCellFlags(l, i);
		}
	}
}

// Java (:297-305).
void WallOfLight::LightWall::onUpdateCellFlags(levels::Level& l,
                                               int32_t cell) {
	if (volume > 0 && javaGet(cur, cell, "LightWall::onUpdateCellFlags") > 0) {
		if (cell < 0 || static_cast<size_t>(cell) >= l.solid.size()) {
			spd::throwJavaException("ArrayIndexOutOfBoundsException",
			                        "LightWall::onUpdateCellFlags: index %d, "
			                        "length %d",
			                        cell, static_cast<int>(l.solid.size()));
		}
		l.solid[static_cast<size_t>(cell)] = 1;
		l.passable[static_cast<size_t>(cell)] = 0;
		l.avoid[static_cast<size_t>(cell)] = 0;
		// openSpace is updated as part of updating flags in Level.
	}
}

// Java (:307-311).
void WallOfLight::LightWall::use(effects::BlobEmitter* emitter) {
	blobs::Blob::use(emitter);
	// emitter.pour(MagicMissile.WhiteParticle.WALL, 0.02f) -- BlobEmitter and
	// the particle layer are unported.
}

// Java (:313-316).
spd::String WallOfLight::LightWall::tileDesc() {
	return messages::Messages::get(messageClass(), "desc");
}

const char* WallOfLight::LightWall::javaClassName() const {
	return kLightWallName;
}

bool WallOfLight::LightWall::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kLightWallName) == 0 ||
	       blobs::Blob::isInstanceOf(javaClassName);
}

const messages::MessageClass* WallOfLight::LightWall::messageClass() const {
	// Java chain: LightWall -> Blob -> Actor -> java.lang.Object. Blob has no
	// messageClass() of its own, so the chain is spelled out here exactly like
	// HallowedGround$HallowedTerrain's.
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kActorClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Actor",
		&kObjectClass};
	static const messages::MessageClass kBlobClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob",
		&kActorClass};
	static const messages::MessageClass kChain{kLightWallName, &kBlobClass};
	return &kChain;
}

// ---------------------------------------------------------------------------
// The spell (:46-320).
// ---------------------------------------------------------------------------

// Java (:50-53).
int32_t WallOfLight::icon() {
	return HERO_ICON_WALL_OF_LIGHT;
}

// Java (:55-58).
spd::String WallOfLight::desc() {
	Hero& hero = requireHero("WallOfLight::desc");
	return messages::Messages::get(
		       messageClass(), "desc",
		       1 + 2 * hero.pointsInTalent(Talent::WALL_OF_LIGHT)) +
	       "\n\n" +
	       messages::Messages::get(
		       messageClass(), "charge_cost",
		       static_cast<int32_t>(chargeUse(hero)));
}

// Java (:60-63): auto-targeting behaviour is often wrong, so it is off.
int32_t WallOfLight::targetingFlags() {
	return -1;
}

// Java (:65-72).
float WallOfLight::chargeUse(Hero& hero) {
	(void)hero;
	const spd::Ref<blobs::Blob> wall =
		requireLevel("WallOfLight::chargeUse").blobs.get(lightWallClass());
	if (wall != nullptr && wall->volume > 0) {
		return 0.0f;
	}
	return 3.0f;
}

// Java (:74-77).
bool WallOfLight::canCast(Hero& hero) {
	return ClericSpell::canCast(hero) &&
	       hero.hasTalent(Talent::WALL_OF_LIGHT);
}

// Java (:79-88).
void WallOfLight::onCast(items::artifacts::HolyTome& tome, Hero& hero) {
	const spd::Ref<blobs::Blob> wall =
		requireLevel("WallOfLight::onCast").blobs.get(lightWallClass());
	if (wall != nullptr && wall->volume > 0) {
		wall->fullyClear();
		utils::GLog::i(messages::Messages::get(messageClass(), "early_end"));
		return;
	}
	TargetedClericSpell::onCast(tome, hero);
}

// Java (:90-229).
void WallOfLight::onTargetSelected(items::artifacts::HolyTome& tome,
                                  Hero& hero,
                                  std::optional<int32_t> target) {
	if (!target.has_value()) {
		return;
	}
	const int32_t cell = *target;

	levels::Level& level = requireLevel("WallOfLight::onTargetSelected");

	if (cell == hero.pos) {
		utils::GLog::w(
			messages::Messages::get(messageClass(), "invalid_target"));
		return;
	}

	int32_t closest = hero.pos;
	int32_t closestIdx = -1;

	for (size_t i = 0; i < wu::PathFinder::CIRCLE8.size(); i++) {
		const int32_t ofs = wu::PathFinder::CIRCLE8[i];
		if (level.trueDistance(cell, hero.pos + ofs) <
		    level.trueDistance(cell, closest)) {
			closest = hero.pos + ofs;
			closestIdx = static_cast<int32_t>(i);
		}
	}

	int32_t leftDirX = 0;
	int32_t leftDirY = 0;
	int32_t rightDirX = 0;
	int32_t rightDirY = 0;

	const int32_t steps =
		requireHero("WallOfLight::onTargetSelected")
			.pointsInTalent(Talent::WALL_OF_LIGHT);

	switch (closestIdx) {
	case 0:  // top left
		leftDirX = -1;
		leftDirY = 1;
		rightDirX = 1;
		rightDirY = -1;
		break;
	case 1:  // top
		leftDirX = -1;
		rightDirX = 1;
		leftDirY = rightDirY = 0;
		break;
	case 2:  // top right (left and right DIR are purposefully inverted)
		leftDirX = 1;
		leftDirY = 1;
		rightDirX = -1;
		rightDirY = -1;
		break;
	case 3:  // right
		leftDirY = -1;
		rightDirY = 1;
		leftDirX = rightDirX = 0;
		break;
	case 4:  // bottom right (left and right DIR are purposefully inverted)
		leftDirX = 1;
		leftDirY = -1;
		rightDirX = -1;
		rightDirY = 1;
		break;
	case 5:  // bottom
		leftDirX = 1;
		rightDirX = -1;
		leftDirY = rightDirY = 0;
		break;
	case 6:  // bottom left
		leftDirX = -1;
		leftDirY = -1;
		rightDirX = 1;
		rightDirY = 1;
		break;
	case 7:  // left
		leftDirY = -1;
		rightDirY = 1;
		leftDirX = rightDirX = 0;
		break;
	default:
		// Java has no default: CIRCLE8[closestIdx] below throws with -1.
		break;
	}

	const spd::Ref<blobs::Blob> existingWall =
		level.blobs.get(lightWallClass());
	if (existingWall != nullptr) {
		existingWall->fullyClear();
	}

	// Java's dead local, kept so the structure matches.
	bool placedWall = false;
	(void)placedWall;

	const int32_t knockBackDir =
		circle8At(closestIdx, "WallOfLight::onTargetSelected");

	// If all 3 tiles in front of the Paladin are blocked, assume the cast was
	// in error and cancel.
	if (boolAt(level.solid, closest, "WallOfLight::onTargetSelected") &&
	    boolAt(level.solid, hero.pos + circle8At((closestIdx + 1) % 8,
	                                            "WallOfLight::onTargetSelected"),
	           "WallOfLight::onTargetSelected") &&
	    boolAt(level.solid, hero.pos + circle8At((closestIdx + 7) % 8,
	                                            "WallOfLight::onTargetSelected"),
	           "WallOfLight::onTargetSelected")) {
		utils::GLog::w(
			messages::Messages::get(messageClass(), "invalid_target"));
		return;
	}

	// Processed early so the cost is calculated before walls are added.
	onSpellCast(tome, hero);

	placeWall(closest, knockBackDir);

	int32_t leftPos = closest;
	int32_t rightPos = closest;

	// Iterate to the left and right, placing walls as we go.
	for (int32_t i = 0; i < steps; i++) {
		if (leftDirY != 0) {
			leftPos += leftDirY * level.width();
			if (!level.insideMap(leftPos)) {
				break;
			}
			placeWall(leftPos, knockBackDir);
		}
		if (leftDirX != 0) {
			leftPos += leftDirX;
			if (!level.insideMap(leftPos)) {
				break;
			}
			placeWall(leftPos, knockBackDir);
		}
	}
	for (int32_t i = 0; i < steps; i++) {
		if (rightDirX != 0) {
			rightPos += rightDirX;
			if (!level.insideMap(rightPos)) {
				break;
			}
			placeWall(rightPos, knockBackDir);
		}
		if (rightDirY != 0) {
			rightPos += rightDirY * level.width();
			if (!level.insideMap(rightPos)) {
				break;
			}
			placeWall(rightPos, knockBackDir);
		}
	}

	// Sample.INSTANCE.play(Assets.Sounds.CHARGEUP) -- audio only.

	// hero.sprite.zap(closest) -- the sprite layer.
	requireHero("WallOfLight::onTargetSelected").spendAndNext(1.0f);
}

// Java (:231-241).
void WallOfLight::placeWall(int32_t pos, int32_t knockbackDIR) {
	levels::Level& level = requireLevel("WallOfLight::placeWall");
	if (!boolAt(level.solid, pos, "WallOfLight::placeWall")) {
		// Java: GameScene.add(Blob.seed(pos, 20, LightWall.class)). The seed
		// registers the blob in Dungeon.level.blobs; Actor::add is the
		// scheduler half, the sprite half is scene-only.
		scenes::GameScene::add(blobs::Blob::seed(pos, 20, lightWallClass()));

		Char* const ch = Actor::findChar(pos);
		if (ch != nullptr && ch->alignment == Char::Alignment::ENEMY) {
			const mechanics::Ballistica trajectory(
				pos, pos + knockbackDIR, mechanics::Ballistica::PROJECTILE);
			items::wands::WandOfBlastWave::throwChar(*ch, trajectory, 1, false,
			                                        false, &INSTANCE);
			buffs::Buff::affect<buffs::Paralysis>(
				charRef(*ch, "WallOfLight::placeWall"), kParalysis,
				ch->cooldown());
		}
	}
}

const messages::MessageClass* WallOfLight::messageClass() const {
	static const messages::MessageClass kChain{
		kName, TargetedClericSpell::messageClass()};
	return &kChain;
}

namespace {

const bool kRegisteredLightWall = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"WallOfLight$LightWall",
	WallOfLight::LightWall);

}  // namespace

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
