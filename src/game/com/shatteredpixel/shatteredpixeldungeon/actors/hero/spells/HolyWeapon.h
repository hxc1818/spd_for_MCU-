// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. HolyWeapon (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   spells/HolyWeapon.java (117 lines)
//
// PORTED:
//   * INSTANCE, icon() (:42-45), chargeUse() = 2 (:47-50), onCast()
//     (:52-64): HolyWepBuff for 50 turns, the quickslot refresh and
//     onSpellCast();
//   * desc() (:66-73) with the Paladin paragraph;
//   * the nested HolyWepBuff (:75-115): DURATION = 50f, POSITIVE, the
//     remaining-time fade, the Paladin-aware description, detach()'s
//     quickslot refresh and extend()'s 2*DURATION cap.
//
// REPRESENTATION DECISIONS:
//   * HeroIcon is UI-only; icon() returns the Java id 41 with a comment.
//   * HolyWepBuff is declared inside the spell and defined after it in this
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

// Java: public class HolyWeapon extends ClericSpell (:38).
class HolyWeapon : public ClericSpell {
public:
	// Java (:75-115): public static class HolyWepBuff extends FlavourBuff.
	class HolyWepBuff;

	// Java: public static final HolyWeapon INSTANCE (:40).
	static HolyWeapon& INSTANCE;

	HolyWeapon() = default;
	~HolyWeapon() override = default;

	// Java (:42-45).
	int32_t icon() override;

	// Java (:47-50).
	float chargeUse(Hero& hero) override;

	// Java (:52-64).
	void onCast(items::artifacts::HolyTome& tome, Hero& hero) override;

	// Java (:66-73).
	spd::String desc() override;

	const messages::MessageClass* messageClass() const override;
};

// Java (:75-115). Out of line: C++ nested classes are not implicitly
// accessible to their enclosing class and ClericSpell.cpp needs the complete
// type to extend it.
class HolyWeapon::HolyWepBuff : public buffs::FlavourBuff {
public:
	// Java: public static final float DURATION = 50f; (:77).
	static constexpr float DURATION = 50.0f;

	// Java's instance initializer (:79-82): POSITIVE.
	HolyWepBuff();

	// Java (:83-86): BuffIndicator.HOLY_WEAPON.
	int32_t icon() override;

	// Java (:88-91).
	float iconFadePercent() override;

	// Java (:93-100).
	spd::String desc() override;

	// Java (:102-106).
	void detach() override;

	// Java (:108-114).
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
