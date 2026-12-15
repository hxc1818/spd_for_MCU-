// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// elixirs.ElixirOfFeatherFall (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   elixirs/ElixirOfFeatherFall.java (98 lines)
//
// PORTED:
//   * apply() (:43-49): Buff.append of the FeatherBuff for FeatherBuff.DURATION;
//   * FeatherBuff (:51-80): the POSITIVE initializer, processFall() (spend -10,
//     detach at or below zero cooldown), DURATION = 50f, icon() (LEVITATION),
//     tintIcon() and iconFadePercent().
//
// REFUSALS AND REPRESENTABLE REDUCTIONS:
//   * the image initializer (:38) -- an unported asset id; the
//     `talentChance = 1/(float)Recipe.OUT_QUANTITY` line is represented
//     literally (OUT_QUANTITY is 1) because the Recipe subtree is skipped;
//   * the Speck particle burst (:47) -- particles;
//   * GLog.p(Messages.get(this, "light")) (:48) -- GLog is unported (the
//     message is still pinned by the test);
//   * the nested Recipe (:82-96) -- items.Recipe is unported (alchemy UI);
//   * Chasm::heroLand still takes its "FeatherBuff is unported" branch: Chasm
//     is outside this batch, so the buff is ported but not yet reached from a
//     fall.
//
// BUNDLE: FeatherBuff is a FlavourBuff with no extra keys (Actor's
// "time"/"id" and Buff's optional "mnemonic_extended" only).
#pragma once

#include "compat/Bundle.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/elixirs/Elixir.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {
namespace elixirs {

class ElixirOfFeatherFall : public Elixir {
public:
	// Java's instance initializer (:37-41).
	ElixirOfFeatherFall();
	~ElixirOfFeatherFall() override = default;

	// Java (:43-49).
	void apply(actors::hero::Hero* hero) override;

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

	// Java (:51-80): public static class FeatherBuff extends FlavourBuff.
	class FeatherBuff;
};

// Out of line after the enclosing class (the C++ nested-class rule).
class ElixirOfFeatherFall::FeatherBuff : public actors::buffs::FlavourBuff {
public:
	// Java's instance initializer (:53-55): POSITIVE only.
	FeatherBuff();
	~FeatherBuff() override = default;

	// Java (:57-62): does nothing but wait to be triggered by a chasm fall.
	void processFall();

	// Java: public static final float DURATION = 50f; (:64)
	static constexpr float DURATION = 50.0f;

	// Java (:66-69).
	int32_t icon() override;
	// Java (:71-74): icon.hardlight(1f, 2f, 1.25f).
	void tintIcon(watabou::noosa::Image& icon) override;
	// Java (:76-79).
	float iconFadePercent() override;

	const char* javaClassName() const override;
	// FlavourBuff has only the instance Messages seam (no static form), so the
	// nested class declares messageClass() alone.
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace elixirs
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
