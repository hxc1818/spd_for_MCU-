// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. HolyWard (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   spells/HolyWard.java (112 lines)
//
// PORTED:
//   * INSTANCE, icon() (:42-45), onCast() (:47-59): HolyArmBuff for 50
//     turns, the quickslot refresh and onSpellCast();
//   * desc() (:61-68) with the Paladin paragraph;
//   * the nested HolyArmBuff (:70-110): DURATION = 50f, POSITIVE, the
//     remaining-time fade, the Paladin-aware description, detach()'s
//     quickslot refresh and extend()'s 2*DURATION cap.
//
// REPRESENTATION DECISIONS:
//   * HeroIcon is UI-only; icon() returns the Java id 42 with a comment.
//   * HolyArmBuff is declared inside the spell and defined after it in this
//     same header (ReclaimTrap's nested-class pattern).
//
// UNPORTED DEPENDENCIES / TODOs (named at the call site):
//   * Sample/Assets audio, hero.sprite.operate() and Enchanting.show().
#pragma once

#include <cstdint>

#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/ClericSpell.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace spells {

// Java: public class HolyWard extends ClericSpell (:38).
class HolyWard : public ClericSpell {
public:
	// Java (:70-110): public static class HolyArmBuff extends FlavourBuff.
	class HolyArmBuff;

	// Java: public static final HolyWard INSTANCE (:40).
	static HolyWard& INSTANCE;

	HolyWard() = default;
	~HolyWard() override = default;

	// Java (:42-45).
	int32_t icon() override;

	// Java (:47-59).
	void onCast(items::artifacts::HolyTome& tome, Hero& hero) override;

	// Java (:61-68).
	spd::String desc() override;

	const messages::MessageClass* messageClass() const override;
};

// Java (:70-110). Out of line, see the header note.
class HolyWard::HolyArmBuff : public buffs::FlavourBuff {
public:
	// Java: public static final float DURATION = 50f; (:72).
	static constexpr float DURATION = 50.0f;

	// Java's instance initializer (:74-77): POSITIVE.
	HolyArmBuff();

	// Java (:78-81): BuffIndicator.HOLY_ARMOR.
	int32_t icon() override;

	// Java (:83-86).
	float iconFadePercent() override;

	// Java (:88-95).
	spd::String desc() override;

	// Java (:97-101).
	void detach() override;

	// Java (:103-109).
	void extend(float extension);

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
