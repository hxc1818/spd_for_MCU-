// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// SandalsOfNature (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   artifacts/SandalsOfNature.java (374 lines)
// on the minimal Artifact base (Artifact.h).
//
// PORTED:
//   * the instance initializer (:71-80): levelCap 3, charge 0, chargeCap 100,
//     ROOT default action;
//   * the two seed tables (:88-118) as one lookup table: the 12 charge
//     requirements are real state (actions/execute/desc/the root selector read
//     them); the 12 colour constants are documented as unported because their
//     only consumers are ItemSprite.Glowing and Splash (see below);
//   * actions() (:120-136): FEED while equipped and uncursed, ROOT only while
//     the current seed effect is charged enough, both gated on MagicImmune;
//   * execute() (:138-157): the FEED/ROOT dispatch and its gates;
//   * passiveBuff() (:159-162) and charge() (:164-179);
//   * name()/desc() (:189-221) with the level-indexed message keys;
//   * upgrade() (:223-230) (the four image ids are asset ids);
//   * canUseSeed() (:232-236) and resetForTrinity() (:238-242);
//   * the Bundle pair (:244-268) with Java's exact "seeds"/"cur_seed_effect"
//     keys and Class-array encoding;
//   * Naturalism::charge() (:270-286): the per-grass charge curve, the
//     recharge-speed multiplier, the rollover and the clamp.
//
// FIELD NAME MAP (no Java field is renamed; the table pins the type changes):
//
//   Java field                    C++ field
//   Class curSeedEffect           const spd::Class* curSeedEffect
//       spd::Class is the port's Class object (a dotted JVM binary name plus a
//       factory, compat/Bundle.h) -- no RTTI is involved. nullptr is Java null.
//   ArrayList<Class> seeds        spd::ArrayList<const spd::Class*>
//       Same registry entries; Bundle::putClassArray/getClassArray encode and
//       decode them exactly like Java's Class[].
//   HashMap<Class,Integer> seedChargeReqs
//       file-local 12-entry table in the .cpp (lookup by binary name)
//   HashMap<Class,Integer> seedColors
//       NOT PORTED (see below)
//
// The WndBag.ItemSelector is a UI object; its decisions are kept as plain
// members (textPrompt/itemSelectable/onSelectSeed), exactly like HornOfPlenty.
// The CellSelector.Listener is likewise reduced to onSelectCell(optional).
//
// REFUSALS AND REPRESENTABLE REDUCTIONS (each guarded, never silently dropped):
//   * isEquipped(hero) is KindofMisc's, which refuses when the ARTIFACT slot is
//     non-null; tests place the sandals in the misc slot.
//   * GameScene.selectItem/selectCell are UI: execute() refuses when a
//     GameScene exists and does nothing headless; the selector bodies below
//     are the logic those windows would run.
//   * glowing() returns ItemSprite.Glowing (sprite layer) and the seedColors
//     map only feeds it and Splash.at -- both UI, so neither is declared here.
//   * onSelectCell()'s visual tail is skipped: CellEmitter bursts, Splash.at,
//     Sample audio and GLog. Plant::activate() is a loud stub for every plant
//     in this build, so reaching it aborts with the plant's Java name.
//   * Reflection.newInstance(curSeedEffect) is the class registry; classes
//     whose checked-in registry entry is still an unportedClass() stub abort
//     with their Java name (integration regenerates the registry).
//   * item.detach(backpack) reaches Item::detachAll() for a single seed
//     (loud stub); a stacked seed splits for real.
//   * Catalog.countUses(), the sprite operate call and the four artifact
//     image ids are statistics/UI/asset work; each is skipped with a comment.
//   * resetForTrinity() is not an override here: Artifact::resetForTrinity is
//     deliberately not in the ported Artifact base (Artifact.h says so).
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

class SandalsOfNature : public Artifact {
public:
	// Java (:82-83).
	static constexpr const char* AC_FEED = "FEED";
	static constexpr const char* AC_ROOT = "ROOT";

	SandalsOfNature();
	~SandalsOfNature() override = default;

	// Java (:270-286). Declared first so the Ref below names the nested type.
	class Naturalism;

	// Java (:85-86). See the FIELD NAME MAP.
	spd::ArrayList<const spd::Class*> seeds;
	const spd::Class* curSeedEffect = nullptr;

	// Java (:120-136).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:138-157).
	void execute(actors::hero::Hero* hero, const spd::String& action) override;

	// Java (:159-162).
	spd::Ref<ArtifactBuff> passiveBuff() override;

	// Java (:164-179).
	void charge(actors::hero::Hero* target, float amount) override;

	// Java (:189-193).
	spd::String name() override;

	// Java (:195-221).
	spd::String desc() override;

	// Java (:223-230).
	Item& upgrade() override;

	// Java (:232-236).
	bool canUseSeed(const Item& item);

	// Java (:238-242). Not an override: the base method is not ported.
	void resetForTrinity(int32_t visibleLevel);

	// Java (:244-268).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java (:288-331), the WndBag.ItemSelector decisions, without the window.
	spd::String textPrompt();
	bool itemSelectable(const Item& item);
	void onSelectSeed(Item* item);

	// Java (:333-372), the CellSelector.Listener decision. Java's nullable
	// Integer is std::optional; a null selection returns immediately.
	void onSelectCell(std::optional<int32_t> cell);

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

// Java (:270-286), out of line. The Java inner class has an implicit outer
// reference; the port keeps it explicitly (`sandals_`), set by
// SandalsOfNature::passiveBuff().
class SandalsOfNature::Naturalism : public Artifact::ArtifactBuff {
public:
	SandalsOfNature* sandals_ = nullptr;

	// Java (:271-285). Called when the hero tramples grass (HighGrass in Java;
	// driven directly by the unit test until that integration lands).
	void charge();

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
