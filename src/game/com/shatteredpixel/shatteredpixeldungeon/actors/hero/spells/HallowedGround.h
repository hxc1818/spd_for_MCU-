// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. HallowedGround (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   spells/HallowedGround.java (270 lines)
//
// PORTED:
//   * INSTANCE, icon() (:64-67), chargeUse() = 2 (:69-72), targetingFlags()
//     = STOP_TARGET (:74-77), canCast()'s talent gate (:79-82);
//   * onTargetSelected() (:84-136): the target/FOV validation, the
//     PathFinder distance flood, terrain conversion, HallowedTerrain seeding,
//     the affected-char collection (with the Life-Link duplication), the
//     per-char effects, the hero's turn and onSpellCast();
//   * desc() (:161-164);
//   * HallowedTerrain (:166-266): evolve()'s fire destruction, grass/furrow
//     conversion with its RNG draw, the volume decay, the furrow counter, the
//     Life-Link duplication and affectChar(); tileDesc();
//   * HallowedFurrowTracker (:268): a CounterBuff with revivePersists.
//
// REPRESENTATION AND RNG:
//   * Random.Int(chance) is drawn exactly where Java draws it, before the
//     grass/furrow choice.
//   * PowerOfMany is unported, so its getPoweredAlly() is the Java body
//     itself: a scan for PowerOfMany$PowerBuff by name. LifeLinkSpell's buff
//     is likewise a name.
//   * The hero's HallowedFurrowTracker is reached by name and downcast to
//     this nested class after the exact-class query, like Java's buff(Class).
//
// UNPORTED DEPENDENCIES / TODOs (named at the call site):
//   * GLog text, Sample audio, hero.sprite calls;
//   * CellEmitter/LeafParticle/ShaftParticle VFX;
//   * BlobEmitter::pour() in HallowedTerrain::use().
#pragma once

#include <cstdint>

#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/CounterBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/TargetedClericSpell.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace spells {

// Java: public class HallowedGround extends TargetedClericSpell (:60).
class HallowedGround : public TargetedClericSpell {
public:
	// Java (:166-266): public static class HallowedTerrain extends Blob.
	class HallowedTerrain;
	// Java (:268): public static class HallowedFurrowTracker extends
	// CounterBuff.
	class HallowedFurrowTracker;

	// Java: public static final HallowedGround INSTANCE (:62).
	static HallowedGround& INSTANCE;

	HallowedGround() = default;
	~HallowedGround() override = default;

	// Java (:64-67).
	int32_t icon() override;

	// Java (:69-72).
	float chargeUse(Hero& hero) override;

	// Java (:74-77).
	int32_t targetingFlags() override;

	// Java (:79-82).
	bool canCast(Hero& hero) override;

	// Java (:161-164).
	spd::String desc() override;

	const messages::MessageClass* messageClass() const override;

protected:
	// Java (:84-136).
	void onTargetSelected(items::artifacts::HolyTome& tome, Hero& hero,
	                      std::optional<int32_t> target) override;

private:
	// Java (:138-159).
	void affectChar(Char& ch);
};

// Java (:166-266).
class HallowedGround::HallowedTerrain : public blobs::Blob {
public:
	// Java (:256-260).
	void use(effects::BlobEmitter* emitter) override;

	// Java (:262-265).
	spd::String tileDesc() override;

	// -fno-rtti seams (see Blob.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;

	// Messages.get(this, "desc") has to walk HallowedTerrain -> Blob ->
	// Actor -> Object; Blob carries no messageClass() seam, so this builds the
	// same chain itself.
	const messages::MessageClass* messageClass() const;

protected:
	// Java (:168-240).
	void evolve() override;

private:
	// Java (:242-254).
	void affectChar(Char& ch);
};

// Java (:268): public static class HallowedFurrowTracker extends CounterBuff
// with the instance initializer { revivePersists = true; }.
class HallowedGround::HallowedFurrowTracker : public buffs::CounterBuff {
public:
	HallowedFurrowTracker();

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
