// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// CloakOfShadows (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   artifacts/CloakOfShadows.java (400 lines)
// on the minimal Artifact base (Artifact.h).
//
// PORTED:
//   * the instance initializer (:51-65): exp 0, levelCap 10,
//     charge = chargeCap = min(level+3, 10), default action STEALTH,
//     unique, not a bones item;
//   * actions() (:69-79) -- STEALTH is offered only when equipped (or the
//     Light Cloak talent), uncursed, not Magic-Immune and charged (or the
//     stealth buff is active);
//   * execute(STEALTH) (:81-113): toggle the stealth buff on and off, with
//     the real charge gate, hero spend/busy, Talent::onArtifactUsed, and the
//     Preparation detach when the toggle ends;
//   * activate() (:115-121), doUnequip() (:123-138), collect() (:140-152),
//     onDetach() (:154-164);
//   * passiveBuff()/activeBuff() (:166-174), charge()/directCharge()
//     (:176-198), upgrade() (:200-204) and value() (:224-227);
//   * the Bundle pair (:206-222) with Java's exact keys;
//   * cloakRecharge::act() (:229-267) and cloakStealth (:269-399), including
//     its attach/increment, per-turn charge cost, exp and level-up math,
//     detach, dispel and save keys.
//
// REFUSALS AND REPRESENTABLE REDUCTIONS (each is guarded, never silently
// dropped):
//   * doUnequip()/collect() reach EquipableItem::doUnequip() and
//     Item::collect(), both ported, so their success branches run (the
//     artifact-slot tail of KindofMisc::doUnequip still refuses).
//   * isEquipped(hero) is KindofMisc's, which still refuses when the ARTIFACT
//     slot is non-null (that batch predates Artifact). The cloak's in-game
//     artifact-slot path therefore stays a loud stub; the unit test places it
//     in the misc slot to exercise the real charge/activation logic.
//   * cloakRecharge::act() calls Regeneration.regenOn(), an unported class.
//     Its whole body is the ported LockedFloor consult (Regeneration.java:
//     115-121), reproduced here; nothing else of Regeneration is invented.
//   * MagicImmune is unported, so the name check can only ever be null; it
//     stays exact (a present buff suppresses the effect) and a non-null one
//     is handled just like Java.
//   * cloakStealth::attachTo's Assassin->Preparation branch refuses loudly
//     (Preparation is unported); the Protective Shadows tracker is ported
//     and attached for real. cloakStealth::fx()/tintIcon() refuse when a
//     sprite/image exists (CharSprite/Image are unported; headless they are
//     null and the fx is Java's guarded no-op).
//   * GLog lines (need_to_equip/cursed/no_charge/levelup) and
//     Catalog.countUse() are skipped with a comment: GLog is a UI log and
//     Catalog only records statistics, neither changes game state.
//   * Sample/Assets audio and hero.sprite.operate() are skipped headless
//     (sprite is null; a non-null sprite refuses, as elsewhere).
//
// The two unused Java constants (STEALTHED, cloakStealth's BARRIER_INC) are
// omitted: nothing in the Java class reads them.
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

class CloakOfShadows : public Artifact {
public:
	// Java (:67): public static final String AC_STEALTH = "STEALTH";
	static constexpr const char* AC_STEALTH = "STEALTH";

	CloakOfShadows();
	~CloakOfShadows() override = default;

	// Java (:229-267) / (:269-399). Declared first so the Refs below name the
	// nested types; defined after the class.
	class cloakRecharge;
	class cloakStealth;

	// Java (:69-79).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:81-113).
	void execute(actors::hero::Hero* hero, const spd::String& action) override;

	// Java (:115-121).
	void activate(actors::Char* ch) override;

	// Java (:123-138).
	bool doUnequip(actors::hero::Hero* hero, bool collect,
	               bool single) override;

	// Java (:140-152).
	bool collect(bags::Bag* container) override;

	// Java (:154-164).
	void onDetach() override;

	// Java (:166-174).
	spd::Ref<ArtifactBuff> passiveBuff() override;
	spd::Ref<ArtifactBuff> activeBuff() override;

	// Java (:176-193).
	void charge(actors::hero::Hero* target, float amount) override;

	// Java (:195-198).
	void directCharge(int32_t amount);

	// Java (:200-204).
	Item& upgrade() override;

	// Java (:206-222).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java (:224-227).
	int value() override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

// Java (:229-267), out of line. The Java inner class has an implicit outer
// reference; the port keeps it explicitly (`cloak_`), set by
// CloakOfShadows::passiveBuff().
class CloakOfShadows::cloakRecharge : public Artifact::ArtifactBuff {
public:
	CloakOfShadows* cloak_ = nullptr;

	bool act() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java (:269-399), out of line; `cloak_` is the implicit outer reference.
class CloakOfShadows::cloakStealth : public Artifact::ArtifactBuff {
public:
	cloakStealth();

	CloakOfShadows* cloak_ = nullptr;

	// Java (:275): int turnsToCost = 0; -- package-private in Java.
	int32_t turnsToCost = 0;

	// Java (:278-280).
	int32_t icon() override;
	// Java (:282-285).
	void tintIcon(watabou::noosa::Image& icon) override;
	// Java (:287-290).
	float iconFadePercent() override;
	// Java (:292-295).
	spd::String iconTextDisplay() override;
	// Java (:297-300).
	spd::String desc() override;

	// Java (:302-316): counts the target invisible, then the hero hooks.
	bool attachTo(actors::Char& target) override;

	// Java (:318-357): the per-turn charge cost and the artifact exp math.
	bool act() override;

	// Java (:359-365).
	void dispel();

	// Java (:367-371).
	void fx(bool on) override;

	// Java (:373-381): clears the outer activeBuff and the invisibility count.
	void detach() override;

	// Java (:383-398).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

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
