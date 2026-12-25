// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// SuperNovaTracker (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/SuperNovaTracker.java (193 lines): the Super Nova trinket's delayed
//   blast. For ten turns it casts the field of view around `pos` (growing one
//   cell per turn) and then detonates a ConjuredBomb on every visible,
//   non-solid cell. A POSITIVE-only variant makes allies immune to the blast
//   through the nested NovaBombImmune FlavourBuff.
//
// PORTED:
//   * depth/branch bookkeeping (the tracker only acts on the floor it was
//     created on), the ShadowCaster field of view, the bomb-per-cell
//     detonation (Bomb::ConjuredBomb is ported) plus Level::destroy and
//     GameScene::updateMap;
//   * the ally-immunity pass (NovaBombImmune's Bomb.ConjuredBomb immunity);
//   * the "pos"/"depth"/"branch"/"left"/"harms_allies" save pair.
//
// SEAMS (documented at each site in the .cpp):
//   * NovaVFX (a non-static inner class extending noosa Halo) is a purely
//     visual halo: the class is omitted and every halo interaction
//     (creation, radius/alpha/point, killAndErase) is skipped. fx(on)'s
//     halo branch refuses when it would run.
//   * FloatingText.show, Sample playback and PixelScene.shake are visual/audio
//     only and are skipped; GameScene.targetedCell is wired (a no-op without
//     a scene).
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/watabou/utils/BArray.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {
class Halo;
}  // namespace noosa
}  // namespace watabou
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class SuperNovaTracker : public Buff {
public:
	// Java's public save keys (:152-156).
	static constexpr const char* POS = "pos";
	static constexpr const char* DEPTH = "depth";
	static constexpr const char* BRANCH = "branch";
	static constexpr const char* LEFT = "left";
	static constexpr const char* HARMS_ALLIES = "harms_allies";

	SuperNovaTracker();

	// Java: public int pos; (:43)
	int32_t pos = 0;
	// Java: public boolean harmsAllies = true; (:50)
	bool harmsAllies = true;

	// Java (:58-140).
	bool act() override;
	// Java (:158-169).
	void fx(bool on) override;

	// Java (:171-193).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java (:142-147): public static class NovaBombImmune extends
	// FlavourBuff, immune to Bomb.ConjuredBomb.
	class NovaBombImmune : public FlavourBuff {
	public:
		NovaBombImmune();
		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;
		const messages::MessageClass* messageClass() const override;
	};

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java: private int depth = Dungeon.depth; (:44) and
	// private int branch = Dungeon.branch; (:45) -- read at construction.
	int32_t depth = 0;
	int32_t branch = 0;
	// Java: private int turnsLeft = 10; (:48)
	int32_t turnsLeft = 10;
	// Java: private boolean[] fieldOfView; (:52) -- empty is Java's null.
	spd::game::com::watabou::utils::BoolArray fieldOfView;
	// Java: private NovaVFX halo; (:53)
	spd::Ref<watabou::noosa::Halo> halo_;

	// Java: private static final int DIST = 8; (:54)
	static constexpr int32_t DIST = 8;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
