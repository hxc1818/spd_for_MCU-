// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. WallOfLight (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   spells/WallOfLight.java (320 lines)
//
// PORTED:
//   * INSTANCE, icon() (:50-53), desc() (:55-58), targetingFlags() = -1
//     (:60-63), chargeUse() (:66-72), canCast() (:74-77);
//   * onCast() (:79-88): the early-end branch that clears an existing wall;
//   * onTargetSelected() (:90-229): the closest-circle-cell pick, the eight
//     direction pairs, the blob clear, the three-blocked-tiles cancel, the
//     wall placement both ways along the wall, and the hero turn;
//   * placeWall() (:231-241): the blob seed, the enemy knockback and Paralysis;
//   * the nested LightWall (:243-318): alwaysVisible, its own evolve() decay,
//     the flag-map hooks, the cell-flag writes, use() and tileDesc().
//
// REPRESENTATION DECISIONS:
//   * HeroIcon is UI-only; icon() returns the Java id 57 with a comment.
//   * Java indexes PathFinder.CIRCLE8 unchecked; the port refuses out of
//     range instead of reading out of bounds.
//   * GameScene.add(Blob) is split: Blob.seed() already registers the blob in
//     Dungeon.level.blobs, so Actor::add() is the only remaining headless
//     half (the sprite half is scene-only).
//   * BlobEmitter is unported; LightWall::use() keeps the base call and omits
//     the particle pour.
//
// UNPORTED DEPENDENCIES / TODOs (named at the call site):
//   GLog text, Sample/Assets audio, hero.sprite.zap(), the BlobEmitter
//   particles and the scene half of GameScene.add.
#pragma once

#include <cstdint>
#include <optional>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/TargetedClericSpell.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace spells {

// Java: public class WallOfLight extends TargetedClericSpell (:46).
class WallOfLight : public TargetedClericSpell {
public:
	// Java (:243-318): public static class LightWall extends Blob.
	class LightWall;

	// Java: public static WallOfLight INSTANCE = new WallOfLight(); (:48).
	static WallOfLight& INSTANCE;

	WallOfLight() = default;
	~WallOfLight() override = default;

	// Java (:50-53).
	int32_t icon() override;

	// Java (:55-58).
	spd::String desc() override;

	// Java (:60-63).
	int32_t targetingFlags() override;

	// Java (:65-72).
	float chargeUse(Hero& hero) override;

	// Java (:74-77).
	bool canCast(Hero& hero) override;

	// Java (:79-88).
	void onCast(items::artifacts::HolyTome& tome, Hero& hero) override;

	const messages::MessageClass* messageClass() const override;

protected:
	// Java (:90-229).
	void onTargetSelected(items::artifacts::HolyTome& tome, Hero& hero,
	                      std::optional<int32_t> target) override;

private:
	// Java (:231-241).
	void placeWall(int32_t pos, int32_t knockbackDIR);
};

// Java (:243-318).
class WallOfLight::LightWall : public blobs::Blob {
public:
	// Java's instance initializer (:245-247): alwaysVisible = true.
	LightWall();

	// Java (:269-273).
	void seed(levels::Level& level, int32_t cell, int32_t amount) override;

	// Java (:275-280).
	void clear(int32_t cell) override;

	// Java (:282-286).
	void fullyClear() override;

	// Java (:288-295).
	void onBuildFlagMaps(levels::Level& l) override;

	// Java (:297-305).
	void onUpdateCellFlags(levels::Level& l, int32_t cell) override;

	// Java (:307-311).
	void use(effects::BlobEmitter* emitter) override;

	// Java (:313-316).
	spd::String tileDesc() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const;

protected:
	// Java (:249-267).
	void evolve() override;
};

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
