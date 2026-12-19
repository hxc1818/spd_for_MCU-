// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// HolyTome (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   artifacts/HolyTome.java (373 lines)
// on the minimal Artifact base (Artifact.h).
//
// PORTED:
//   * the instance initializer (:50-64): exp 0, levelCap 10,
//     charge = chargeCap = min(level+3, 10), default action CAST, unique,
//     not a bones item;
//   * actions() (:68-77) -- CAST only while equipped (or the Light Reading
//     talent), uncursed and not Magic-Immune;
//   * execute() (:79-97): the AC_CAST dispatch with the equip/talent and
//     cursed checks (the spell-selection window is a guarded UI hook);
//   * doUnequip() (:111-121), collect() (:123-135), onDetach() (:137-143);
//   * spendCharge() (:152-181): the partial-charge rollover, the level-
//     difference exp curve and the level-up bookkeeping;
//   * directCharge() (:183-197), upgrade() (:199-203), passiveBuff()
//     (:205-208), charge() (:210-227);
//   * the Bundle pair (:247-266) with Java's exact keys (the quick-spell
//     class cannot be written or restored without ClericSpell -- see below);
//   * TomeRecharge::act() (:286-318) in full: the recharge curve, the
//     level>7 penalty, the Light Reading factor when not equipped, the cap
//     clamp, the TICK and updateQuickslot();
//   * TomeRecharge's identity seams and the two buff hooks it overrides
//     (attachTo/detach), with the ActionIndicator calls guarded.
//
// REFUSALS AND REPRESENTABLE REDUCTIONS:
//   * isEquipped(hero) is KindofMisc's, which still refuses when the ARTIFACT
//     slot is non-null (that batch predates Artifact). The unit test places the
//     tome in the misc slot to exercise the real charge/activation logic.
//   * doUnequip() reaches EquipableItem::doUnequip() and collect() reaches
//     Item::collect(), both ported, so their success branches run (the
//     artifact-slot tail of KindofMisc::doUnequip still refuses).
//
// GUARDED STUBS (an unported dependency is named, never silently dropped):
//   * ClericSpell is unported and is only FORWARD-DECLARED here -- no
//     unported header is included. Its methods cannot be called, so these
//     hooks refuse loudly: targetingPos() (:102-109), the spell half of
//     canCast() (:145-150), setQuickSpell()'s ActionIndicator calls
//     (:231-243), TomeRecharge::actionName()/actionIcon()/indicatorColor()
//     (:320-337) and the spell half of TomeRecharge::doAction() (:339-370).
//     canCast() still evaluates Java's short-circuit conditions in order --
//     access, then MagicImmune -- and returns false exactly where Java does
//     before it would touch the spell. A null spell at the point Java would
//     dereference it is a reproduced NullPointerException.
//   * WndClericSpells (:92): headless (no GameScene) the window branch is a
//     no-op; with a real GameScene it refuses loudly.
//   * ActionIndicator (:235, :240, :273, :283) is UI-only: skipped with a
//     comment, the same rule Item::updateQuickslot follows.
//   * GuidingLight.INSTANCE (:332): the indicator colour for a non-null quick
//     spell needs it and ClericSpell::chargeUse, so it refuses; with no quick
//     spell the Java condition is false and the else colour is exact.
//   * QuickSlotButton/GameScene.handleCell and ClericSpell::onCast
//     (:351-368): refuse when reached.
//   * MagicImmune is unported, so the buff() name check can only ever be
//     null in this build; it is kept exact (a present buff suppresses the
//     effect exactly as in Java), the CloakOfShadows rule.
//   * Regeneration.regenOn() (:289) is unported, but its whole static body is
//     the LockedFloor consult, reproduced here exactly (as in
//     CloakOfShadows.cpp); nothing else of Regeneration is invented.
//   * Catalog.countUse() and the GLog lines are statistics/UI and skipped
//     with a comment at the call site.
//
// NOT PORTED (UI/asset-only, no headless state): the item sprite asset
// (image = ItemSpriteSheet.ARTIFACT_TOME), the ActionIndicator.Action
// interface and its widget updates, WndClericSpells, QuickSlotButton's
// targeting flow, GuidingLight's highlighted indicator colour and HeroIcon.
// Every call site is guarded in the sections above.
//
// FIELD NOTES: TomeRecharge is a non-static inner class in Java, so the port
// keeps an explicit `tome_` borrow (set by passiveBuff()); Java's
// ActionIndicator.Action interface is omitted because ActionIndicator is
// unported. `quickSpell`/`targetingSpell` borrow the statically held spell
// singletons, so they stay raw pointers (Buff::target's rule).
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

namespace actors {
namespace hero {
class Hero;
namespace spells {
class ClericSpell;
}  // namespace spells
}  // namespace hero
}  // namespace actors

namespace items {
namespace artifacts {

// Java: public class HolyTome extends Artifact (:48).
class HolyTome : public Artifact {
public:
	// Java (:66): public static final String AC_CAST = "CAST";
	static constexpr const char* AC_CAST = "CAST";

	HolyTome();
	~HolyTome() override = default;

	// Java (:268-371). Declared first so the Ref below names the nested type;
	// defined after the class.
	class TomeRecharge;

	// Java (:68-77).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:79-97).
	void execute(actors::hero::Hero* hero, const spd::String& action) override;

	// Java (:100): public ClericSpell targetingSpell = null; -- a borrow.
	actors::hero::spells::ClericSpell* targetingSpell = nullptr;

	// Java (:102-109). The no-spell branch is super.targetingPos (Item's
	// Ballistica stub); a targeting spell refuses (Ballistica + ClericSpell).
	int32_t targetingPos(actors::hero::Hero* user, int32_t dst) override;

	// Java (:111-121).
	bool doUnequip(actors::hero::Hero* hero, bool collect,
	               bool single) override;

	// Java (:123-135).
	bool collect(bags::Bag* container) override;

	// Java (:137-143).
	void onDetach() override;

	// Java (:145-150). The spell half refuses; see the header note.
	bool canCast(actors::hero::Hero* hero,
	             actors::hero::spells::ClericSpell* spell);

	// Java (:152-181).
	void spendCharge(float chargesSpent);

	// Java (:183-197).
	void directCharge(float amount);

	// Java (:199-203).
	Item& upgrade() override;

	// Java (:205-208).
	spd::Ref<ArtifactBuff> passiveBuff() override;

	// Java (:210-227).
	void charge(actors::hero::Hero* target, float amount) override;

	// Java (:229-243).
	void setQuickSpell(actors::hero::spells::ClericSpell* spell);

	// Java (:245-266).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

private:
	// Java (:229): private ClericSpell quickSpell = null; -- a borrow.
	actors::hero::spells::ClericSpell* quickSpell = nullptr;
};

// Java (:268-371), out of line. The Java inner class has an implicit outer
// reference; the port keeps it explicitly (`tome_`), set by
// HolyTome::passiveBuff(). Java implements ActionIndicator.Action here; the
// interface is unported, so the four action methods are plain members.
class HolyTome::TomeRecharge : public Artifact::ArtifactBuff {
public:
	HolyTome* tome_ = nullptr;

	// Java (:271-278).
	bool attachTo(actors::Char& target) override;

	// Java (:280-284).
	void detach() override;

	// Java (:286-318).
	bool act() override;

	// Java (:320-323).
	spd::String actionName();

	// Java (:325-328).
	int32_t actionIcon();

	// Java (:330-337).
	int32_t indicatorColor();

	// Java (:339-370).
	void doAction();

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
