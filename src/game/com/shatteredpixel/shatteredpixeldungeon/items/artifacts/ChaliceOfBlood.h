// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// ChaliceOfBlood (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   artifacts/ChaliceOfBlood.java (238 lines)
// on the minimal Artifact base (Artifact.h).
//
// PORTED:
//   * the instance initializer (:53-57): levelCap 10;
//   * actions() (:61-71) -- PRICK only while equipped, below the cap,
//     uncursed, not invulnerable to it and not Magic-Immune;
//   * execute() (:73-117): the PRICK dispatch and the whole death-chance math
//     that feeds the confirmation window;
//   * minPrickDmg()/maxPrickDmg() (:119-125) and prick() (:127-168): the
//     random damage, the Holy Ward reduction, the DR roll, the hero spend and
//     damage, and the upgrade on survival;
//   * passiveBuff() (:186-189), charge() (:191-213) and desc() (:215-232);
//   * ChaliceOfBlood$chaliceRegen (:234-236) -- an empty ArtifactBuff marker
//     (Regeneration reads it), so only its identity is ported.
//
// GUARDED STUBS (named, never silently dropped):
//   * the WndOptions confirmation (:101-114) is UI-only and unported. Headless
//     there is no scene to show it on, so execute(PRICK) stops after the
//     damage computation; a real GameScene refuses. prick() itself is fully
//     ported and the unit test drives it directly.
//   * Earthroot$Armor, HolyWard$HolyArmBuff and WandOfLivingEarth$RockArmor
//     absorb hooks refuse when present (those classes are unported).
//   * Hero.sprite.operate()/emitter(), Sample audio and FloatingText are
//     sprite/audio work; with the headless null sprite they are skipped, a
//     non-null sprite refuses.
//   * Badges.validateDeathFromFriendlyMagic(), Dungeon.fail() and GLog on the
//     death branch refuse (all unported); Catalog.countUse() is statistics and
//     is skipped with a comment.
//
// VISIBILITY NOTE: Java's minPrickDmg/maxPrickDmg/prick are private. They are
// protected here so the unit test can pin the exact damage and level scaling
// without the unported window; nothing else changed.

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

// Java: public class ChaliceOfBlood extends Artifact (:51).
class ChaliceOfBlood : public Artifact {
public:
	// Java (:59): public static final String AC_PRICK = "PRICK";
	static constexpr const char* AC_PRICK = "PRICK";

	ChaliceOfBlood();
	~ChaliceOfBlood() override = default;

	// Java (:234-236). Declared first so the Ref below names the nested type;
	// defined after the class.
	class chaliceRegen;

	// Java (:61-71).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:73-117).
	void execute(actors::hero::Hero* hero, const spd::String& action) override;

	// Java (:186-189).
	spd::Ref<ArtifactBuff> passiveBuff() override;

	// Java (:191-213).
	void charge(actors::hero::Hero* target, float amount) override;

	// Java (:215-232).
	spd::String desc() override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:119-125) -- private in Java, see the header note.
	int32_t minPrickDmg();
	int32_t maxPrickDmg();

	// Java (:127-168) -- private in Java, see the header note.
	void prick(actors::hero::Hero* hero);
};

// Java (:234-236), out of line: `public class chaliceRegen extends
// ArtifactBuff {}` -- a marker whose only Java body is a comment pointing at
// Regeneration. Regeneration is unported, so the marker carries no behaviour.
class ChaliceOfBlood::chaliceRegen : public Artifact::ArtifactBuff {
public:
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
