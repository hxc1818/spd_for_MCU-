// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// ChaoticCenser (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   trinkets/ChaoticCenser.java (343 lines) on Trinket.h.
//
// PORTED:
//   * the sprite-image initializer is an unported asset id (image_ stays at
//     Item's default);
//   * upgradeEnergyCost() (:62-66) = 6 + 2*level;
//   * statsDesc() (:68-75), averageTurnsUntilGas(int) (:81-87) and the no-arg
//     form (:77-79);
//   * the nested CenserGasTracker (:89-149): the randomized countdown, the
//     per-tick spend and clamp, and the Bundle pair with Java's "left" key.
//     The Java field `safeAreaDelay` is never read in the Java class itself,
//     so it is omitted (the unused-constant policy).
//   * the nested GasSpewer (:234-298): the deferred gas drop at the saved
//     depth/branch, the CorrosiveGas strength special case, and the Bundle
//     pair with Java's cell/depth/branch/gas_type/gas_quantity keys.
//   * produceGas(Char) (:151-232), minus the target-sprite/audio tail.
//
// SEAMS:
//   * CenserGasTracker::act()'s target block (:106-124) needs
//     TargetHealthIndicator (UI), which is not ported. With no indicator it
//     is Java's own not-entered branch, so the RNG stream is unchanged; the
//     block is left as a comment where it belongs.
//   * GasSpewer::act()'s MagicMissile/Sample calls (:265-266) are visuals and
//     audio; the MISSILE_VFX table (:330-341) is omitted with them.
//   * produceGas()'s GLog line is message-only and skipped; the
//     GameScene.targetedCell call (:224) is wired behind Java's sprite check
//     (a no-op without a scene), and the Buff::affect + GasSpewer::set state
//     change is real.
//   * Java's HashMap iteration order for the gas tables is the port's
//     documented insertion-order convention (compat/java_map.h); the tables
//     are filled in Java's own static-initialiser order.
//
// -fno-rtti: the Messages chain is ChaoticCenser -> Trinket -> Item ->
// java.lang.Object; CenserGasTracker -> Buff and GasSpewer -> FlavourBuff ->
// Buff.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/Trinket.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace trinkets {

class ChaoticCenser : public Trinket {
public:
	// Java (:89) / (:234). Declared first so the definitions below name the
	// nested types; defined after the class.
	class CenserGasTracker;
	class GasSpewer;

	ChaoticCenser();
	~ChaoticCenser() override = default;

	// Java (:68-75).
	spd::String statsDesc() override;

	// Java (:77-79).
	static int32_t averageTurnsUntilGas();
	// Java (:81-87).
	static int32_t averageTurnsUntilGas(int32_t level);

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:62-66).
	int32_t upgradeEnergyCost() override;

private:
	// Java (:151-232).
	static bool produceGas(actors::Char& target);
};

// Java (:89-149), out of line.
class ChaoticCenser::CenserGasTracker : public actors::buffs::Buff {
public:
	CenserGasTracker();

	// Java (:94-132).
	bool act() override;

	// Java (:136-148).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java (:91-92). `safeAreaDelay` (:92) is never read in Java and is
	// omitted.
	int32_t left = INT32_MAX;
};

// Java (:234-298), out of line.
class ChaoticCenser::GasSpewer : public actors::buffs::FlavourBuff {
public:
	GasSpewer();

	// Java (:244-252). Parameter names are shortened: Java's parameters
	// shadow the fields they assign.
	void set(int32_t cell, const spd::Class* gas, int32_t quantity);

	// Java (:254-271).
	bool act() override;

	// Java (:279-297).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java (:236-242).
	int32_t targetCell = 0;
	int32_t depth = 0;
	int32_t branch = 0;
	const spd::Class* gasType = nullptr;
	int32_t gasQuantity = 0;
};

}  // namespace trinkets
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
