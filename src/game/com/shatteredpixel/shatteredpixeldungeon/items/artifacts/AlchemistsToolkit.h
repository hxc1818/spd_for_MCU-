// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// AlchemistsToolkit (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   artifacts/AlchemistsToolkit.java (261 lines)
// on the minimal Artifact base (Artifact.h).
//
// PORTED:
//   * the instance initializer (:46-54): levelCap 10, charge/partialCharge 0,
//     the BREW default action and the `warmUpDelay` field;
//   * actions() (:61-71) -- BREW always while equipped/uncursed/not
//     Magic-Immune, ENERGIZE below the level cap;
//   * execute() (:73-144): the BREW and ENERGIZE gates and the maxLevels
//     computation the energy window would show;
//   * status() (:146-153): the warming-up percentage;
//   * passiveBuff() (:155-158), charge() (:160-169), availableEnergy()/
//     consumeEnergy() (:171-180), desc() (:182-193), doEquip() (:195-203) and
//     the warm_up save pair (:205-217);
//   * AlchemistsToolkit$kitEnergy (:219-259): act()'s warm-up countdown and
//     gainCharge()'s per-hero-level energy generation.
//
// GUARDED STUBS (named, never silently dropped):
//   * AlchemyScene.assignToolkit/Game.switchScene and the ENERGIZE WndOptions
//     (:84-140) are UI-only and unported. Headless there is no scene, so the
//     action branches stop after their gates; a real GameScene refuses.
//   * GLog lines (need_to_equip/cursed/not_ready/need_energy) are UI and are
//     skipped with a comment at the call site.
//   * Catalog.countUse()/countUses() are statistics and are skipped with a
//     comment; Sample audio and hero.sprite.operate() are guarded on the null
//     headless sprite.
//   * doEquip() calls Artifact::doEquip() (Java's super.doEquip), so the
//     cannot-wear-two/VaultLevel gates, the KindofMisc slot bookkeeping and
//     identify() all run before the warm-up reset.
//
// kitEnergy is a non-static inner class in Java, so the port keeps an
// explicit `toolkit_` borrow, set by AlchemistsToolkit::passiveBuff().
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
namespace items {
namespace artifacts {

// Java: public class AlchemistsToolkit extends Artifact (:44).
class AlchemistsToolkit : public Artifact {
public:
	// Java (:56-57).
	static constexpr const char* AC_BREW = "BREW";
	static constexpr const char* AC_ENERGIZE = "ENERGIZE";

	AlchemistsToolkit();
	~AlchemistsToolkit() override = default;

	// Java (:219-259). Declared first so the Ref below names the nested type;
	// defined after the class.
	class kitEnergy;

	// Java (:61-71).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:73-144).
	void execute(actors::hero::Hero* hero, const spd::String& action) override;

	// Java (:146-153).
	spd::String status() override;

	// Java (:155-158).
	spd::Ref<ArtifactBuff> passiveBuff() override;

	// Java (:160-169).
	void charge(actors::hero::Hero* target, float amount) override;

	// Java (:171-173) / (:175-180).
	int32_t availableEnergy();
	int32_t consumeEnergy(int32_t amount);

	// Java (:182-193).
	spd::String desc() override;

	// Java (:195-203).
	bool doEquip(actors::hero::Hero* hero) override;

	// Java (:205-217).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:59): private float warmUpDelay;
	// VISIBILITY NOTE: protected here (not private) so the unit test can pin
	// the warm-up curve without the unported windows; nothing else changed.
	float warmUpDelay = 0.0f;
};

// Java (:219-259), out of line; `toolkit_` is the implicit outer reference.
class AlchemistsToolkit::kitEnergy : public Artifact::ArtifactBuff {
public:
	AlchemistsToolkit* toolkit_ = nullptr;

	// Java (:221-238).
	bool act() override;

	// Java (:240-257).
	void gainCharge(float levelPortion);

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
