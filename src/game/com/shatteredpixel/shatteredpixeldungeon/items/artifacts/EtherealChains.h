// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// EtherealChains (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   artifacts/EtherealChains.java (363 lines)
// on the minimal Artifact base (Artifact.h).
//
// PORTED:
//   * the instance initializer (:60-70): levelCap 5, exp 0, charge 5, CAST
//     default action, usesTargeting;
//   * actions() (:72-79), targetingPos() (:81-83) and execute()'s gate chain
//     (:85-114);
//   * resetForTrinity() (:116-120) -- the base Artifact body is reproduced
//     locally because this build's Artifact.h does not declare it (see the
//     method note);
//   * the CellSelector.Listener body (:122-151) as castAt()/prompt(): the
//     visited/mapped gate, the reachability map, the Ballistica and the
//     enemy-vs-location dispatch;
//   * chainEnemy() (:153-213) and chainLocation() (:215-279): immovable and
//     rooted checks, the best-position scan, the charge cost, and the Pushing
//     callback bodies (Pushing is a visual-only actor; WandOfBlastWave.cpp's
//     convention runs the callback inline headless);
//   * passiveBuff() (:281-284), charge() (:286-298) and desc() (:300-312);
//   * EtherealChains$chainsRecharge (:314-362): act()'s charge gain, cursed
//     Cripple, partial rollover, and gainExp()'s exp/level math.
//
// GUARDED STUBS (named, never silently dropped):
//   * GameScene.selectCell(caster) is ported through a CellSelector.Listener
//     adapter; Chains/Effects sprites are added for real. Sample audio and
//     GLog lines run for real. PixelScene.shake and GameScene.updateFog() stay
//     visual-only comments.
//   * The Chains animation's callback body runs inline (Pushing is a
//     visual-only actor), so the chain is added with an empty completion hook.
//   * Dungeon.observe() is a loud stub today; tests install its documented
//     setObserveHookForTest() seam, a real caller refuses.
//   * Artifact.artifactProc(...) is not declared by this build's Artifact.h;
//     a file-local exact copy runs every branch (GuidingLight$Illuminated and
//     Talent$SearingLightCooldown are ported).
//   * MiningLevel is unported, so `Dungeon.level instanceof MiningLevel` can
//     only be false; the reachability check keeps Java's exact remainder.
//
// VISIBILITY NOTE: Java's chainEnemy/chainLocation are private and the
// CellSelector.Listener is an anonymous field. castAt/prompt and the two pull
// methods are public/protected here so the unit test can exercise the pull
// mechanics without the cell selector adapter; nothing else changed.
//
// chainsRecharge is a non-static inner class in Java, so the port keeps an
// explicit `chains_` borrow, set by EtherealChains::passiveBuff().
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/Artifact.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace mechanics {
class Ballistica;
}  // namespace mechanics

namespace items {
namespace artifacts {

// Java: public class EtherealChains extends Artifact (:56).
class EtherealChains : public Artifact {
public:
	// Java (:58): public static final String AC_CAST = "CAST";
	static constexpr const char* AC_CAST = "CAST";

	EtherealChains();
	~EtherealChains() override = default;

	// Java (:314-362). Declared first so the Ref below names the nested type;
	// defined after the class.
	class chainsRecharge;

	// Java (:72-79).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:81-83): returns dst unchanged.
	int32_t targetingPos(actors::hero::Hero* user, int32_t dst) override;

	// Java (:85-114).
	void execute(actors::hero::Hero* hero, const spd::String& action) override;

	// Java (:116-120). The base body is Artifact.resetForTrinity, which this
	// build's Artifact.h does not declare, so it is reproduced here exactly.
	void resetForTrinity(int32_t visibleLevel);

	// Java (:281-284).
	spd::Ref<ArtifactBuff> passiveBuff() override;

	// Java (:286-298).
	void charge(actors::hero::Hero* target, float amount) override;

	// Java (:300-312).
	spd::String desc() override;

	// Java (:122-151): the CellSelector.Listener. The selector itself is UI;
	// these two methods are its body.
	spd::String prompt();
	void castAt(int32_t target);

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:153-213) / (:215-279) -- private in Java, see the header note.
	void chainEnemy(mechanics::Ballistica& chain, actors::hero::Hero* hero,
	                actors::Char* enemy);
	void chainLocation(mechanics::Ballistica& chain,
	                   actors::hero::Hero* hero);
};

// Java (:314-362), out of line; `chains_` is the implicit outer reference.
class EtherealChains::chainsRecharge : public Artifact::ArtifactBuff {
public:
	EtherealChains* chains_ = nullptr;

	// Java (:316-341).
	bool act() override;

	// Java (:343-361).
	void gainExp(float levelPortion);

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
