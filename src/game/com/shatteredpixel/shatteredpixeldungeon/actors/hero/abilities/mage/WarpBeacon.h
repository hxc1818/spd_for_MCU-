// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.mage.WarpBeacon (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   abilities/mage/WarpBeacon.java (282 lines)
//
// WHAT THIS IS: the Mage's Warp Beacon armor ability and its nested
// WarpBeacon$WarpBeaconTracker buff.
//
// STRUCTURE (Talent.h's precedent): WarpBeaconTracker is a top-level C++
// class named by its Java simple name; its save name stays
// "...mage.WarpBeacon$WarpBeaconTracker".
//
// PORTED IN FULL:
//   * the constructor (baseChargeUse = 35), targetingPrompt()'s conditional
//     (tracker absent + Remote Beacon talent), talents() and the Messages
//     seams;
//   * activate()'s no-beacon branch: the mapped/visited guard, the Remote
//     Beacon range check, the PathFinder distance flood over
//     passable-or-avoid, the pit/solid/occupancy/unreachable checks, the
//     tracker creation with pos/depth/branch, attachTo, Invisibility.dispel
//     and spendAndNext.
//   * activate()'s beacon-exists branch: the WndOptions dialog (teleport /
//     clear / cancel) with its onSelect warp -- depth gate, ClassArmor
//     charge, ScrollOfTeleportation.appear, the TELEFRAG damage and Pushing,
//     Dungeon.observe, checkVisibleMobs, AttackIndicator, or the
//     InterlevelScene return.
//   * WarpBeaconTracker: revivePersists, pos/depth/branch, the
//     "pos"/"depth"/"branch" save keys and fx()'s CellEmitter pour.
//
// SEAMS / SKIPPED:
//   * GameScene.updateFog() is tilemap rendering (skipped); the WndOptions
//     icon falls back to the title-only constructor when the hero sprite is
//     null headless: Java's `new Image(hero.sprite)` NPEs there.
//   * hero.sprite.operate(target) and Sample audio are skipped.
//   * targetedPos() is a SHADOW, not an override: ArmorAbility.h declares it
//     non-virtual (frozen base).
#pragma once

#include <cstdint>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace abilities {
namespace mage {

// Java: public static class WarpBeaconTracker extends Buff
// (WarpBeacon.java:231-271).
class WarpBeaconTracker : public buffs::Buff {
public:
	// Java's instance initializer: { revivePersists = true; } (:233-235).
	WarpBeaconTracker();

	// Java: int pos; int depth; int branch; (:237-239). Package-private in
	// Java; public here so tests and save code can read them.
	int32_t pos = 0;
	int32_t depth = 0;
	int32_t branch = 0;

	// Java: Emitter e; (:241). Non-owning, like Java's reference; the
	// particle layer owns the emitter.
	watabou::noosa::particles::Emitter* e = nullptr;

	// Java (:243-250). The emitter is a scene borrow, see the header.
	void fx(bool on) override;

	// Java (:252-270): POS/DEPTH/BRANCH.
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java: public class WarpBeacon extends ArmorAbility (WarpBeacon.java:57).
class WarpBeacon : public ArmorAbility {
public:
	// Java's instance initializer: { baseChargeUse = 35f; } (:59-61).
	WarpBeacon();

	// Java (:63-70).
	spd::String targetingPrompt() override;

	// Java (:72-75). A SHADOW (see the header note).
	int32_t targetedPos(Char& user, int32_t dst);

	// Java (:278-281).
	// Java (:274): HeroIcon::WARP_BEACON.
	int32_t icon() override;

	std::vector<Talent> talents() override;

	const char* javaClassName() const override;
	const messages::MessageClass* messageClass() const override;

protected:
	// Java (:77-229). See the header note.
	void activate(items::armor::ClassArmor& armor, Hero& hero,
	              int32_t target) override;
};

}  // namespace mage
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
