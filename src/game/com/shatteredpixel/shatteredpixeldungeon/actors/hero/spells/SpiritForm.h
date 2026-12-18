// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. SpiritForm (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   spells/SpiritForm.java (258 lines)
//
// PORTED:
//   * INSTANCE, icon() (:74-77), desc() (:79-82), chargeUse() = 4 (:84-87),
//     canCast()'s talent gate (:89-92), onCast()'s window hook (:94-99),
//     ringLevel() (:101-103) and artifactLevel() (:105-107);
//   * the nested SpiritFormBuff (:109-192): POSITIVE, DURATION = 20f, its
//     TRINITY_FORM icon and green tint, fade, setEffect()'s Ring-of-Might
//     HT refresh, detach()'s refresh, ring()/artifact() accessors, desc()
//     and the "effect" save key;
//   * applyActiveArtifactEffect() (:194-256) with every branch wired:
//     AlchemistsToolkit (assignToolkit + switchScene), DriedRose (the wraith
//     spawn), EtherealChains, HornOfPlenty, MasterThievesArmband,
//     SandalsOfNature (the seed roll), TalismanOfForesight,
//     TimekeepersHourglass, UnstableSpellbook and SkeletonKey.
//
// REPRESENTATION DECISIONS:
//   * HeroIcon is UI-only; icon() returns the Java id 63 with a comment.
//   * Java's `Bundlable effect` is a Ref<Item> here: every caller passes a
//     Ring or an Artifact, both Items, and the item identity seams
//     (isInstanceOf) are what the Java instanceof tests need. The save key
//     "effect" is Java's.
//   * Trinity$WndItemtypeSelect is now windows::WndItemtypeSelect: onCast()
//     shows it (a no-op without a scene, GameScene::show's rule).
//   * The per-artifact CellSelector.Listener fields are UI; their decision
//     bodies are the artifacts' onSelect*/castAt methods, so the selector is
//     an adapter (ArtifactSelector in the .cpp) that forwards onSelect.
//     GameScene::selectCell installs it exactly like Java; headless (no
//     GameScene) it is a no-op, and a test can drive the adapter directly.
//   * Artifact::transferUpgrade() is ported (Artifact.h); artifact() calls it
//     when the artifact is below the target level, exactly like Java.
//
// UNPORTED DEPENDENCIES / TODOs (named at the call site):
//   * the visual tails inside the artifact selector bodies (sprites, audio,
//     GLog) are the artifacts' own documented seams.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/ClericSpell.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace items {
class Item;
namespace armor {
class ClassArmor;
}  // namespace armor
namespace artifacts {
class Artifact;
}  // namespace artifacts
namespace rings {
class Ring;
}  // namespace rings
}  // namespace items

namespace actors {
namespace hero {
namespace spells {

// Java: public class SpiritForm extends ClericSpell (:70).
class SpiritForm : public ClericSpell {
public:
	// Java (:109-192): public static class SpiritFormBuff extends FlavourBuff.
	class SpiritFormBuff;

	// Java: public static SpiritForm INSTANCE = new SpiritForm(); (:72).
	static SpiritForm& INSTANCE;

	SpiritForm() = default;
	~SpiritForm() override = default;

	// Java (:74-77).
	int32_t icon() override;

	// Java (:79-82).
	spd::String desc() override;

	// Java (:84-87).
	float chargeUse(Hero& hero) override;

	// Java (:89-92).
	bool canCast(Hero& hero) override;

	// Java (:94-99).
	void onCast(items::artifacts::HolyTome& tome, Hero& hero) override;

	// Java (:101-103).
	static int32_t ringLevel();

	// Java (:105-107).
	static int32_t artifactLevel();

	// Java (:194-256).
	static void applyActiveArtifactEffect(items::armor::ClassArmor& armor,
	                                      items::artifacts::Artifact& effect);

	const messages::MessageClass* messageClass() const override;
};

// Java (:109-192).
class SpiritForm::SpiritFormBuff : public buffs::FlavourBuff {
public:
	// Java: public static final float DURATION = 20f; (:115).
	static constexpr float DURATION = 20.0f;

	// Java: private Bundlable effect; (:117).
	spd::Ref<items::Item> effect;

	// Java's instance initializer (:111-113): POSITIVE.
	SpiritFormBuff();

	// Java (:119-122): BuffIndicator.TRINITY_FORM.
	int32_t icon() override;

	// Java (:124-127): icon.hardlight(0, 1, 0).
	void tintIcon(watabou::noosa::Image& icon) override;

	// Java (:129-132).
	float iconFadePercent() override;

	// Java (:134-140).
	void setEffect(spd::Ref<items::Item> newEffect);

	// Java (:142-148).
	void detach() override;

	// Java (:150-156).
	items::rings::Ring* ring();

	// Java (:158-166).
	items::artifacts::Artifact* artifact();

	// Java (:168-176).
	spd::String desc() override;

	// Java (:178-190).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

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
