// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Combo (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/Combo.java (554 lines): the Duelist's Combo counter. A POSITIVE Buff
//   that counts consecutive hits into five ComboMoves (Clobber, Slam, Parry,
//   Crush, Fury), times out, and executes the chosen move's attack.
//
// REPRESENTATION: Java's ComboMove enum keeps its constants and per-constant
// comboReq/tintColor tables; C++ spells them enum class plus static functions
// (comboReq(move), tintColor(move)). Java's enum title()/desc(count) helpers
// only feed the unported WndCombo and have no baked message keys, so they are
// not ported (documented UI omission).
//
// PORTED: the counter and timer (hit/addTime/act/desc), the move tables,
// getHighestMove()/canUseMove(), useMove()'s Parry branch, the nested
// ParryTracker and RiposteTracker, doAttack()'s damage/movement/AOE logic,
// the save pair and the icon tint/fade/text.
//
// SEAMS (documented at each site in the .cpp):
//   * ActionIndicator (setAction/clearAction/refresh) and BuffIndicator
//     refresh calls are unported UI; actionIcon and secondaryVisual are
//     omitted with it. indicatorColor()/actionName() keep their logic.
//   * Badges.validateMasteryCombo and GLog.p in hit(), and the CellSelector
//     listener in useMove()/the WndCombo action, are unported.
//   * sprite attack/blood/flash callbacks in doAttack()/RiposteTracker run
//     inline (the port's documented sprite-callback reduction) instead of
//     waiting for an animation.
#pragma once

#include <cstdint>
#include <optional>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

class Combo : public Buff {
public:
	// Java: public enum ComboMove (:303-553 body order: declared after the
	// class, but part of its API).
	enum class ComboMove { CLOBBER, SLAM, PARRY, CRUSH, FURY };
	static constexpr int32_t COMBO_MOVE_COUNT = 5;
	// Java's enum name() spellings, declaration order.
	static const char* const COMBO_MOVE_NAMES[COMBO_MOVE_COUNT];

	// Java: ComboMove's per-constant fields (:305-312).
	static int32_t comboReq(ComboMove move);
	static int32_t tintColor(ComboMove move);

	// Java's instance initializer (:57-60).
	Combo();

	// Java (:62-65) / (:67-74) / (:76-88).
	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;
	spd::String iconTextDisplay() override;

	// Java: public void hit(Char enemy) (:90-117)
	void hit(Char& enemy);
	// Java: public void addTime(float time) (:119-121)
	void addTime(float time);

	// Java (:123-127).
	void detach() override;
	// Java (:129-138).
	bool act() override;
	// Java (:140-143).
	spd::String desc() override;

	// Java (:145-187).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java (:189-192) / (:269-278).
	spd::String actionName();
	int32_t indicatorColor();

	// Java: public ComboMove getHighestMove() (:280-288). Java's null is an
	// empty optional.
	std::optional<ComboMove> getHighestMove();
	// Java: public int getComboCount() (:290-292)
	int32_t getComboCount();
	// Java: public boolean canUseMove(ComboMove move) (:294-299)
	bool canUseMove(ComboMove move);
	// Java: public void useMove(ComboMove move) (:301-313). The Parry branch
	// is real; the others open the unported cell selector.
	void useMove(ComboMove move);

	// Java (:315-331): public static class ParryTracker extends FlavourBuff.
	class ParryTracker;
	// Java (:333-363): public static class RiposteTracker extends Buff.
	class RiposteTracker;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

	// Java: private void doAttack(final Char enemy) (:368-523). Public so
	// ComboListener in Combo.cpp can dispatch it without exposing CellSelector.
	void doAttack(Char& enemy);

private:
	// Java (:40-42).
	int32_t count = 0;
	float comboTime = 0.0f;
	float initialComboTime = 5.0f;

	// Java (:250-251).
	bool clobberUsed = false;
	bool parryUsed = false;

	// Java: private static ComboMove moveBeingUsed; (:365)
	static std::optional<ComboMove> moveBeingUsed;
	// Java: private static int furyHitsLeft = 0; (:366)
	static int32_t furyHitsLeft;
};

// Java (:315-331).
class Combo::ParryTracker : public FlavourBuff {
public:
	ParryTracker();
	// Java: public boolean parried; (:319)
	bool parried = false;
	void detach() override;
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java (:333-363).
class Combo::RiposteTracker : public Buff {
public:
	RiposteTracker();
	// Java: public Char enemy; (:338)
	Char* enemy = nullptr;
	bool act() override;
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
