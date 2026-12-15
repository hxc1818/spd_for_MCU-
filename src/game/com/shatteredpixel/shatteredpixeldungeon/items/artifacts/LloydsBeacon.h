// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// LloydsBeacon (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   artifacts/LloydsBeacon.java (337 lines)
// on the minimal Artifact base (Artifact.h).
//
// PORTED:
//   * the instance initializer (:64-74): levelCap 3, charge 0,
//     chargeCap 3 + level(), ZAP default action, usesTargeting;
//   * the Bundle pair (:76-93) with Java's exact depth/pos keys;
//   * actions() (:95-104) and execute() (:106-188): the boss-level /
//     interfloor guard, the neighbouring-enemy guard, the ZAP charge gate,
//     SET (records depth+pos, spends a turn) and RETURN (same-depth appear()
//     plus mob displacement, or the inter-level transition);
//   * the zapper's logic (:190-268) as onSelectZap()/teleportTargetTo(): the
//     charge spend, self-teleport, Ballistica collision, the bounded
//     randomRespawnCell retry, the IMMOVABLE / boss-level guards, the hunting
//     reset and the turn spend;
//   * charge() (:275-290), upgrade() (:292-298), desc() (:300-307);
//   * beaconRecharge::act() (:316-336) with the Regeneration.regenOn() gate
//     reproduced exactly (its whole body is a LockedFloor consult).
//
// REFUSALS AND REPRESENTABLE REDUCTIONS (each guarded, never silently dropped):
//   * isEquipped(hero) is KindofMisc's, which refuses when the ARTIFACT slot is
//     non-null; tests place the beacon in the misc slot.
//   * CellSelector/GameScene.selectCell, QuickSlotButton.cancel(), the sprite
//     zap/place/visible calls and MagicMissile are unported: execute() refuses
//     when a GameScene exists, and onSelectZap() refuses if the hero has a
//     sprite; headless the bolt is instantaneous, so the callback body runs.
//   * InterlevelScene is unported: the cross-depth RETURN calls the real
//     Level::beforeTransition() first, then refuses.
//   * GameScene.updateFog() is tilemap rendering, GLog lines are the message
//     log, Sample is audio; each is skipped with a comment.
//   * ItemSprite.Glowing (glowing()) belongs to the sprite layer and is not in
//     the ported Item base, so it has no declaration here.
#pragma once

#include <cstdint>
#include <optional>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/Artifact.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace artifacts {

class LloydsBeacon : public Artifact {
public:
	// Java (:55-59).
	static constexpr float TIME_TO_USE = 1.0f;
	static constexpr const char* AC_ZAP = "ZAP";
	static constexpr const char* AC_SET = "SET";
	static constexpr const char* AC_RETURN = "RETURN";

	LloydsBeacon();
	~LloydsBeacon() override = default;

	// Java (:316-336). Declared first so the Ref below names the nested type.
	class beaconRecharge;

	// Java (:61-62): public int returnDepth = -1; public int returnPos;
	int32_t returnDepth = -1;
	int32_t returnPos = 0;

	// Java (:79-93).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java (:95-104).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:106-188).
	void execute(actors::hero::Hero* hero, const spd::String& action) override;

	// Java (:190-268): the CellSelector.Listener body. Java's nullable Integer
	// target is std::optional; a null selection returns immediately.
	void onSelectZap(std::optional<int32_t> target);

	// Java (:220-255): the MagicMissile callback body, for a collision char
	// (possibly null) already resolved.
	void teleportTargetTo(actors::Char* ch);

	// Java (:270-273).
	spd::Ref<ArtifactBuff> passiveBuff() override;

	// Java (:275-290).
	void charge(actors::hero::Hero* target, float amount) override;

	// Java (:292-298).
	Item& upgrade() override;

	// Java (:300-307).
	spd::String desc() override;

	// Java (:264-267): the selector prompt.
	spd::String prompt();

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

// Java (:316-336), out of line. The Java inner class has an implicit outer
// reference; the port keeps it explicitly (`beacon_`), set by
// LloydsBeacon::passiveBuff().
class LloydsBeacon::beaconRecharge : public Artifact::ArtifactBuff {
public:
	LloydsBeacon* beacon_ = nullptr;

	// Java (:317-335).
	bool act() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace artifacts
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
