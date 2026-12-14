// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.wands.
// WandOfMagicMissile (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/wands/
//   WandOfMagicMissile.java (166 lines):
//
//   * the class identity on DamageWand (:41);
//   * min(int) (:47-49) = 2+lvl and max(int) (:51-53) = 8+2*lvl;
//   * initialCharges() (:91-93) = 3, plus the constructor's re-application of
//     Java's field initializers (see the VIRTUAL-IN-INITIALIZER NOTE below);
//   * the nested MagicCharge buff (:95-164) IN FULL, because FlavourBuff and
//     Wand::Charger are both ported: the POSITIVE/announced initializer
//     (:97-100), DURATION (:102), the level/wandJustApplied state (:104-105),
//     setup(Wand) (:107-112), detach() with its quickslot refresh (:114-118),
//     level()/wandJustApplied() (:120-129), icon()/tintIcon()/
//     iconFadePercent() (:131-144), desc() (:146-149) and the save format
//     (:151-163, LEVEL = "level"). It is registered as a Bundlable, like the
//     Java static member class Bundle can restore.
//
// LOUD STUBS (abort naming the missing dependency, never a silent no-op):
//   * onZap() (:55-78) -- Java takes a Ballistica and reads bolt.collisionPos.
//     The Ballistica trajectory class is unported (mechanics/Ballistica.h is
//     constants only) and the base seam dropped the parameter (Wand.h), so no
//     part of the body is reachable: Actor.findChar, wandProc, damageRoll(),
//     the hit sound, the sprite burst, the MagicCharge application (:67-73)
//     and Level.pressCell all hang off the missing bolt.
//   * onHit() (:80-89) -- SpellSprite.show() is unported, and the
//     charge-sharing loop cannot be written faithfully yet: Wand::Charger does
//     not override javaClassName()/isInstanceOf(), so Char::buffs(
//     "...Wand$Charger") can never match one (a base-class gap, reported, not
//     fixed here). MagesStaff is unported too, so nothing can call onHit.
//
// ASSETS: `image = ItemSpriteSheet.WAND_MAGIC_MISSILE` (:43-45) is an unported
// asset constant; image_ keeps Item's default of 0, the Rapier/Dagger policy.
//
// FIELD NAME MAP (Item.h's rule -- a Java field sharing its name with a C++
// method gets the underscore):
//   Java field                    C++ field             Java method
//   int level (MagicCharge)       level_                int level()
//   Wand wandJustApplied          wandJustApplied_      Wand wandJustApplied()
//
// VIRTUAL-IN-INITIALIZER NOTE (Wand.h): Java's `maxCharges =
// initialCharges(); curCharges = maxCharges;` dispatches to this class's
// override (3) during construction. C++ cannot dispatch virtually from Wand's
// constructor, so Wand starts at 2/2 and this constructor re-applies Java's
// initializer once the base is built.
//
// BASE-CLASS GAP: Wand::buffedLvl() still loudly refuses when the charger
// target carries MagicCharge (Wand.cpp). MagicCharge itself is complete; the
// refusal is in Wand's file, which this port does not own.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/DamageWand.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace wands {

// Java: public class WandOfMagicMissile extends DamageWand (:41).
class WandOfMagicMissile : public DamageWand {
public:
	const char* javaClassName() const override;

	// Java (:43-45): the instance initializer (image: an unported asset id).
	WandOfMagicMissile();
	~WandOfMagicMissile() override = default;

	// Java (:47-53). The using-declarations restore DamageWand's no-arg
	// overloads next to these (C++ hides base overloads by name).
	using DamageWand::min;
	int min(int32_t lvl) override;
	using DamageWand::max;
	int max(int32_t lvl) override;

	// Java (:55-78). LOUD STUB: Ballistica.
	void onZap() override;

	// Java (:80-89). LOUD STUB: SpellSprite and Wand::Charger's identity.
	void onHit(actors::Char* attacker, actors::Char* defender,
	           int32_t damage) override;

	// Java (:91-93).
	int initialCharges() override;

	// Java (:95-164): public static class MagicCharge extends FlavourBuff.
	class MagicCharge;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

// Java (:95-164). Out of line because its base FlavourBuff must be complete.
// It is a STATIC member class in Java: no reference to the enclosing wand, so
// C++ needs none either.
class WandOfMagicMissile::MagicCharge : public actors::buffs::FlavourBuff {
public:
	// Java: public static float DURATION = 4f; (:102). Not final in Java; no
	// ported code assigns it, so the port keeps it constant.
	static constexpr float DURATION = 4.0f;

	// Java's instance initializer (:97-100): POSITIVE + announced.
	MagicCharge();
	~MagicCharge() override = default;

	// Java (:107-112): raise level_ to the wand's buffed level.
	void setup(Wand& wand);

	// Java (:114-118).
	void detach() override;

	// Java (:120-129). Java's null Wand becomes nullptr.
	int level();
	Wand* wandJustApplied();

	// Java (:131-144).
	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;

	// Java (:146-149).
	spd::String desc() override;

	// Java (:151-163).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java: private int level = 0; (:104) -> level_ (level() is a method).
	int level_ = 0;
	// Java: private Wand wandJustApplied; (:105) -> wandJustApplied_. NOT
	// bundled (Java's comment: only used right as the buff is applied).
	Wand* wandJustApplied_ = nullptr;
};

}  // namespace wands
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
