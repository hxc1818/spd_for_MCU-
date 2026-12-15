// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfForce
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/rings/
//   RingOfForce.java (388 lines):
//
//   * the instance initializer (:47-50): buffClass = Force.class;
//   * buff() (:52-55) and the nested Force RingBuff (:57);
//   * armedDamageBonus() (:59-76): the tier-scaled bonus damage;
//   * doUnequip() (:78-89): clears the brawler's stance when no Force buff
//     remains;
//   * the weapon-like stat math (:93-147): tier(), min() and max();
//   * damageRoll() (:102-127): the unarmed damage roll;
//   * statsInfo() (:149-174) and upgradeStat1/2/3() (:176-199), on the real
//     Messages text layer and its DecimalFormat subset;
//   * AC_ABILITY and the Duelist action surface (:203-263): defaultAction(),
//     actions(), actionName(), execute();
//   * info() (:265-283), fightingUnarmed() (:285-305),
//     unarmedGetsWeaponEnchantment() (:307-319) and
//     unarmedGetsWeaponAugment() (:321-331);
//   * the nested BrawlersStance Buff (:333-386), reset()/icon()/act() and its
//     "active"/"min_turns_left" save keys;
//   * the class identity seams and SPD_REGISTER_CLASS for all three classes.
//
// LOUD STUBS (each aborts naming the missing dependency in RingOfForce.cpp):
//   * activate()'s MeleeWeapon.Charger affect (:209) -- Charger is not ported;
//   * execute()'s GLog message (:244) and the BuffIndicator/AttackIndicator/
//     hero-sprite refresh (:252-254, :257-258);
//   * BrawlersStance::reset()'s showStatus (:347) when the stance was off, and
//     icon()'s BuffIndicator.DUEL_BRAWL (:355) while active;
//   * damageRoll() when the unported SpiritForm buff is attached (:105-107).
//
// HERO DAMAGE ROLL: Hero.heroDamageIntRange() (Hero.java:711-717) is not
// ported; its only extra branch is the unported ThirteenLeafClover trinket, so
// the local helper is Random.NormalIntRange, exactly the reduction
// WandOfWarding.cpp documents.
//
// ASSETS: icon = ItemSpriteSheet.Icons.RING_FORCE (:48) is an unported asset
// id; icon keeps Item's default (the Dagger policy, Item.h).
#pragma once

#include <cstdint>

#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindOfWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace rings {

class RingOfForce : public Ring {
public:
	const char* javaClassName() const override;

	// Java (:47-50): the instance initializer.
	RingOfForce();
	~RingOfForce() override = default;

	// Java (:52-55).
	spd::Ref<Ring::RingBuff> buff() override;

	// Java (:59-76). `wep` is a nullable Java reference: the instanceof tests
	// are false for null, so the pointer keeps that behaviour.
	static int32_t armedDamageBonus(actors::Char& ch, KindOfWeapon* wep);

	// Java (:78-89).
	bool doUnequip(actors::hero::Hero* hero, bool collect,
	               bool single) override;

	// Java (:102-127).
	static int32_t damageRoll(actors::hero::Hero& hero);

	// Java (:149-174).
	spd::String statsInfo() override;

	// Java (:176-199).
	spd::String upgradeStat1(int32_t level) override;
	spd::String upgradeStat2(int32_t level) override;
	spd::String upgradeStat3(int32_t level) override;

	// Java (:203): public static String AC_ABILITY = "ABILITY"; (never
	// reassigned, so the port keeps it as a constant like Item::AC_DROP).
	static constexpr const char* AC_ABILITY = "ABILITY";

	// Java (:205-211).
	void activate(actors::Char* ch) override;

	// Java (:213-220).
	spd::String defaultAction() override;

	// Java (:222-229).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:231-238).
	spd::String actionName(const spd::String& action,
	                       actors::hero::Hero* hero) override;

	// Java (:240-263).
	void execute(actors::hero::Hero* hero,
	             const spd::String& action) override;

	// Java (:265-283).
	spd::String info() override;

	// Java (:285-305) / (:307-319) / (:321-331).
	static bool fightingUnarmed(actors::hero::Hero& hero);
	static bool unarmedGetsWeaponEnchantment(actors::hero::Hero& hero);
	static bool unarmedGetsWeaponAugment(actors::hero::Hero& hero);

	// Java (:57): an empty RingBuff subclass.
	class Force : public Ring::RingBuff {
	public:
		const char* javaClassName() const override;
		static const messages::MessageClass* staticMessageClass();
		const messages::MessageClass* messageClass() const override;
		bool isInstanceOf(const char* javaClassName) const override;
	};

	// Java (:333-386): public static class BrawlersStance extends Buff.
	class BrawlersStance : public actors::buffs::Buff {
	public:
		BrawlersStance();

		// Java (:341): public boolean active = true;
		bool active = true;

		// Java (:344-351).
		void reset();

		// Java (:353-356).
		int32_t icon() override;

		// Java (:358-368).
		bool act() override;

		// Java (:373-385). Keys "active" and "min_turns_left".
		void storeInBundle(spd::Bundle& bundle) const override;
		void restoreFromBundle(spd::Bundle& bundle) override;

		// -fno-rtti seams (see Item.h).
		const char* javaClassName() const override;
		const messages::MessageClass* messageClass() const override;
		bool isInstanceOf(const char* javaClassName) const override;

	private:
		// Java (:342): private int minTurnsLeft;
		int32_t minTurnsLeft = 0;
	};

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace rings
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
