// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// SpiritBow (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   SpiritBow.java (505 lines)
// for the spirit-bow core:
//
//   * the item initialiser (:62-70): SHOOT as the default action, targeting,
//     unique, no bones (the image id is an unported asset constant);
//   * sniperSpecial/sniperSpecialBonusDamage (:72-73) and targetPos (:209);
//   * actions() (:75-81), and execute()'s SHOOT dispatch up to the unported
//     cell selector (:83-95);
//   * level()/buffedLvl()/isUpgradable() (:271-287): level() is fully real --
//     hero level / 5 plus the curse-infusion bonus -- and buffedLvl() ignores
//     buffs exactly like Java;
//   * STRReq(int) (:183-186): tier 1, so only Weapon's static formula is used;
//   * baseDelay()'s sniper-special table (:245-259) is fully real;
//   * damageRoll()'s structure (:211-243): the augment factor, the excess-STR
//     hero branch and the sniper-special multipliers (including the capped
//     distance bonus for the DAMAGE augment) are written out;
//   * info() (:137-181): the real Messages text and the full augment/
//     enchantment/curse/hero branches;
//   * the nested SpiritArrow (:293-491): identity, the field initialiser
//     (setID = 0, the defaultQuantity dispatch fix), empty actions(), the null
//     default action, defaultQuantity() 1, split() null, STRReq delegation,
//     the DAMAGE-augment accuracy infinity, and the outer delegates for
//     damageRoll/hasEnchant/proc/delayFactor.
//
// WHAT IS A LOUD STUB (aborts naming the missing classes, never a silent
// no-op):
//   * min(int)/max(int) (:188-202): Java dereferences Dungeon.hero, and with a
//     hero the formula needs RingOfSharpshooting::levelDamageBonus, which the
//     generated ring stub does not have. No hero -> Java's NPE; hero ->
//     RingOfSharpshooting. The same rule MissileWeapon::min()/max() follows.
//   * proc()'s NaturesPower branch (:101-135): NaturesPower and its tracker are
//     unported, and the branch schedules an Actor that spawns plants
//     (Blindweed/Firebloom/Icecap/Sorrowmoss/Stormvine) and extends the
//     tracker. super.proc is Weapon::proc, itself a loud stub.
//   * speedMultiplier()'s NaturesPower branch (:261-269): Weapon's ring factor
//     already aborts.
//   * execute()'s GameScene.selectCell(shooter) (:83-95): CellSelector is
//     unported. The shooter listener itself is NOT PORTED (the same policy as
//     Item's thrower); its prompt text is still reachable through Messages.
//   * targetingPos() (:204-207): the arrow's targetingPos is Item's
//     Ballistica stub.
//   * SpiritArrow::cast()'s flurry and seer-shot branches, onThrow()'s Splash
//     calls and throwSound() (:331-490): Actor, QuickSlotButton, MissileSprite,
//     Callback, RevealedArea and Splash are unported. emitter() (:318-329) IS
//     ported: the NaturesPower-tracker branch returns a fresh leaf Emitter,
//     otherwise MissileWeapon's (Item's null) emitter.
//
// DISPATCH: Weapon::baseDelay()/speedMultiplier() were non-virtual although
// Java overrides them here; they are virtual in Weapon.h now so delayFactor()
// reaches these overrides (the Char::add/remove precedent: restoring Java's
// dispatch changes no other behaviour). SpiritArrow::hasEnchant() hides the
// non-virtual Weapon::hasEnchant(); no Enchantment exists in this build, so
// the dispatch difference is unobservable (documented in the .cpp).
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {
class Actor;
}  // namespace actors

namespace items {
namespace weapon {

class SpiritBow : public Weapon {
public:
	// Java (:60): public static final String AC_SHOOT = "SHOOT";
	static constexpr const char* AC_SHOOT = "SHOOT";

	// Java (:72-73).
	bool sniperSpecial = false;
	float sniperSpecialBonusDamage = 0.0f;

	// Java (:62-70): the instance initialiser.
	SpiritBow();
	~SpiritBow() override = default;

	// Java (:75-81).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:83-95). LOUD STUB at GameScene.selectCell (see the header note).
	void execute(actors::hero::Hero* hero,
	             const spd::String& action) override;

	// Java (:101-135). LOUD STUB for the NaturesPower branch; the tail is
	// Weapon::proc, itself a loud stub.
	int proc(actors::Char* attacker, actors::Char* defender,
	         int damage) override;

	// Java (:137-181).
	spd::String info() override;

	// Java (:183-186).
	using Weapon::STRReq;
	int STRReq(int32_t lvl) override;

	// Java (:188-202). LOUD STUB -- see the header note.
	using KindOfWeapon::min;
	using KindOfWeapon::max;
	int min(int32_t lvl) override;
	int max(int32_t lvl) override;

	// Java (:204-207).
	int32_t targetingPos(actors::hero::Hero* user, int32_t dst) override;

	// Java (:211-243).
	int damageRoll(actors::Char* owner) override;

	// Java (:245-259).
	float baseDelay(actors::Char* owner) override;

	// Java (:261-269).
	float speedMultiplier(actors::Char* owner) override;

	// Java (:271-276). Keeps Item::level(int) visible next to the override.
	using Item::level;
	int level() const override;

	// Java (:278-282).
	int buffedLvl() override;

	// Java (:284-287).
	bool isUpgradable() override;

	// Java (:293-491): a non-static inner class, modelled with an explicit
	// non-owning outer pointer (`bow_`). Java's implicit reference kept the bow
	// alive; the port documents the borrow instead (Wand::Charger's rule).
	class SpiritArrow : public missiles::MissileWeapon {
	public:
		explicit SpiritArrow(SpiritBow* bow);

		// Java (:303-316).
		spd::ArrayList<spd::String> actions(
			actors::hero::Hero* hero) override;
		spd::String defaultAction() override;
		int32_t defaultQuantity() override;

		// Java (:318-329): a fresh leaf Emitter while the hero carries the
		// NaturesPower tracker and this is not a sniper shot; otherwise the
		// inherited (null) emitter.
		watabou::noosa::particles::Emitter* emitter() override;

		// Java (:331-334).
		int damageRoll(actors::Char* owner) override;

		// Java (:336-339). Hides the non-virtual Weapon::hasEnchant (see the
		// header note).
		bool hasEnchant(const char* type, actors::Char* owner);

		// Java (:341-344).
		int proc(actors::Char* attacker, actors::Char* defender,
		         int damage) override;

		// Java (:346-349).
		float delayFactor(actors::Char* user) override;

		// Java (:351-358).
		float accuracyFactor(actors::Char* owner,
		                     actors::Char* target) override;

		// Java (:360-363).
		using MissileWeapon::STRReq;
		int STRReq(int32_t lvl) override;

		// Java (:365-377).
		void onThrow(int32_t cell) override;

		// Java (:379-382).
		spd::Ref<Item> split(int32_t amount) override;

		// Java (:384-387).
		void throwSound() override;

		// Java (:392-490). LOUD STUB -- see the header note.
		void cast(actors::hero::Hero* user, int32_t dst) override;

		// Java (:389-390), used only by the unported flurry path.
		int32_t flurryCount = -1;
		spd::Ref<actors::Actor> flurryActor;

		// -fno-rtti seams (see Item.h).
		const char* javaClassName() const override;
		static const messages::MessageClass* staticMessageClass();
		const messages::MessageClass* messageClass() const override;
		bool isInstanceOf(const char* javaClassName) const override;

	private:
		SpiritBow* bow_ = nullptr;
	};

	// Java (:289-291).
	SpiritArrow knockArrow();

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

private:
	// Java (:209): private int targetPos;
	int32_t targetPos = 0;
};

}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
