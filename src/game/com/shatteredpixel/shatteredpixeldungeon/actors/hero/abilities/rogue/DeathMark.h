// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.rogue.DeathMark (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   abilities/rogue/DeathMark.java (242 lines)
//
// WHAT THIS IS: the Rogue's Death Mark armor ability with its nested
// DeathMark$DoubleMarkTracker and DeathMark$DeathMarkTracker buffs.
//
// STRUCTURE (Talent.h's precedent): both nested helpers become top-level C++
// classes named by their Java simple names; their save names stay Java's
// binary names.
//
// PORTED IN FULL:
//   * the constructor (baseChargeUse = 25), targetingPrompt(), chargeUse()
//     (the Double Mark discount), talents() and the Messages seams;
//   * activate()'s target/FOV/alignment guards, the DeathMarkTracker attach
//     with the initial-HP bookkeeping, hero.next() and the Double Mark
//     tracker swap (the armor refusal is deferred past them);
//   * processFearTheReaper(): the Terror/Cripple prolongs with their object
//     ids, the 3-tile PathFinder flood and the nearby-enemy scan (the hero
//     talents are real; the sprite/status text is skipped);
//   * DeathMarkTracker: DURATION, NEGATIVE+announced, INVERT_MARK icon, the
//     red tint, the fade, attach/detach toggling Char.deathMarked, the
//     on-death Barrier shield math, and the "initial_hp" save key.
//
// LOUD STUBS / SKIPPED:
//   * armor.charge/updateQuickslot -- ClassArmor is unported; the refusal is
//     deferred to the end of activate().
//   * hero.sprite.zap / flash / bloodBurstA / showStatusWithIcon, Sample
//     audio -- sprite/audio work, skipped (CharSprite is unported).
//   * targetedPos() is a SHADOW, not an override: ArmorAbility.h declares it
//     non-virtual (frozen base).
#pragma once

#include <cstdint>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace abilities {
namespace rogue {

// Java: public static class DoubleMarkTracker extends FlavourBuff{}
// (DeathMark.java:137).
class DoubleMarkTracker : public buffs::FlavourBuff {
public:
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java: public static class DeathMarkTracker extends FlavourBuff
// (DeathMark.java:149-240).
class DeathMarkTracker : public buffs::FlavourBuff {
public:
	// Java: public static float DURATION = 5f; (:151)
	static constexpr float DURATION = 5.0f;

	// Java's instance initializer (:155-158).
	DeathMarkTracker();

	bool attachTo(Char& target) override;
	void detach() override;
	// Java (:210-225): detach without triggering die() again.
	void detachOnDeath();

	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;

	// Java: private void setInitialHP(int hp) (:175-179). Public because the
	// enclosing ability is a sibling class in C++ (Java's outer class could
	// reach the nested class's private member).
	void setInitialHP(int32_t hp);

	// Java (:227-239): INITIAL_HP = "initial_hp".
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java: int initialHP = 0; (:153)
	int32_t initialHP = 0;
};

// Java: public class DeathMark extends ArmorAbility (DeathMark.java:49).
class DeathMark : public ArmorAbility {
public:
	// Java's instance initializer: { baseChargeUse = 25f; } (:51-53).
	DeathMark();

	// Java (:55-58).
	spd::String targetingPrompt() override;

	// Java (:60-63). A SHADOW (see the header note).
	int32_t targetedPos(Char& user, int32_t dst);

	// Java (:65-73).
	float chargeUse(Hero& hero) override;

	// Java (:109-135). Java passes the object reference; Char is abstract.
	static void processFearTheReaper(Char& ch);

	// Java (:144-147).
	std::vector<Talent> talents() override;

	const char* javaClassName() const override;
	const messages::MessageClass* messageClass() const override;

protected:
	// Java (:75-107). See the header note.
	void activate(items::armor::ClassArmor& armor, Hero& hero,
	              int32_t target) override;
};

}  // namespace rogue
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
