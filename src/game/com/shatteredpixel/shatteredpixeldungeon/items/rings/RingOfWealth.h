// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfWealth
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/rings/
//   RingOfWealth.java (339 lines):
//
//   * the instance initializer (:58-61): buffClass = Wealth.class;
//   * LOOT_FACTOR and both dropChanceMultiplier() overloads (:64-72);
//   * buff() (:74-77) and the nested Wealth RingBuff (:79);
//   * statsInfo() (:81-96) and upgradeStat1() (:98-102), on the real Messages
//     text layer and its DecimalFormat subset;
//   * the custom-drop bookkeeping (:104-124): the two private counters with
//     their Java defaults (Float.MIN_VALUE is the smallest POSITIVE SUBNORMAL
//     float, NOT FLT_MIN -- std::numeric_limits<float>::denorm_min()) and the
//     "tries_to_drop"/"drops_to_rare" save keys;
//   * tryForBonusDrop() (:128-182): the two CounterBuff trackers and the drop
//     loop;
//   * the drop tables (:210-326): consumables through Generator's real
//     categories and equipment through Generator's weapon/armor/ring/artifact
//     selection;
//   * the two tracker CounterBuffs (:328-338);
//   * the class identity seams and SPD_REGISTER_CLASS for all five classes.
//
// LOUD STUBS (the Java branch names the dependency in RingOfWealth.cpp):
//   * genMidValueConsumable()'s UnstableBrew/UnstableSpell branch (:260-262);
//   * genHighValueConsumable()'s ExoticCrystals chance and the
//     PotionOfDivineInspiration/ScrollOfMetamorphosis options (:280-284);
//   * showFlareForBonusDrop()'s Flare VFX (:191-207).
//   Each aborts naming what is missing; none of them silently returns a
//   different item.
//
// tryForBonusDrop() returns an EMPTY list where Java returns null: both Java
// callers (Mob.dropLoot, Heap) test `bonus != null && !bonus.isEmpty()`, so the
// observable behaviour is identical. `Challenges.isItemBlocked(item)` is
// called with false: the port's reduced API takes only `item instanceof
// Dewdrop`, and no generator below can produce a Dewdrop.
//
// ASSETS: icon = ItemSpriteSheet.Icons.RING_WEALTH (:59) is an unported asset
// id; icon keeps Item's default (the Dagger policy, Item.h).
#pragma once

#include <cstdint>
#include <limits>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/CounterBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"

namespace spd {
namespace game {
namespace com {

// com.watabou.noosa.Visual -- only a pointer parameter of
// showFlareForBonusDrop, forward-declared exactly like Buff.h does for Image.
namespace watabou {
namespace noosa {
class Visual;
}  // namespace noosa
}  // namespace watabou

namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace rings {

class RingOfWealth : public Ring {
public:
	const char* javaClassName() const override;

	// Java (:64).
	static constexpr float LOOT_FACTOR = 1.2f;

	// Java (:58-61): the instance initializer.
	RingOfWealth();
	~RingOfWealth() override = default;

	// Java (:66-68) / (:70-72): 20% more common loot per level.
	static float dropChanceMultiplier(int32_t bonus);
	static float dropChanceMultiplier(actors::Char& target);

	// Java (:74-77).
	spd::Ref<Ring::RingBuff> buff() override;

	// Java (:81-96).
	spd::String statsInfo() override;

	// Java (:98-102).
	spd::String upgradeStat1(int32_t level) override;

	// Java (:128-182). See the header note for the null -> empty reduction.
	static spd::ArrayList<spd::Ref<Item>> tryForBonusDrop(
		actors::Char& target, int32_t tries);

	// Java (:210-225): the consumable roll, also used by Lucky.genLoot().
	static spd::Ref<Item> genConsumableDrop(int32_t level);

	// Java (:189-208). The Flare VFX layer is unported; the tier bookkeeping
	// (latestDropTier is consumed and reset) is real.
	static void showFlareForBonusDrop(watabou::noosa::Visual* vis);

	// Java (:112-124). Keys "tries_to_drop" (float) and "drops_to_rare" (int).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java (:79): an empty RingBuff subclass.
	class Wealth : public Ring::RingBuff {
	public:
		const char* javaClassName() const override;
		static const messages::MessageClass* staticMessageClass();
		const messages::MessageClass* messageClass() const override;
		bool isInstanceOf(const char* javaClassName) const override;
	};

	// Java (:328-332) / (:334-338): CounterBuffs whose instance initializer
	// only sets revivePersists = true.
	class TriesToDropTracker : public actors::buffs::CounterBuff {
	public:
		TriesToDropTracker();
		const char* javaClassName() const override;
		const messages::MessageClass* messageClass() const override;
		bool isInstanceOf(const char* javaClassName) const override;
	};

	class DropsToEquipTracker : public actors::buffs::CounterBuff {
	public:
		DropsToEquipTracker();
		const char* javaClassName() const override;
		const messages::MessageClass* messageClass() const override;
		bool isInstanceOf(const char* javaClassName) const override;
	};

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

private:
	// Java (:106): private float triesToDrop = Float.MIN_VALUE;
	// Float.MIN_VALUE is 1.4E-45 (the smallest positive SUBNORMAL), which is
	// denorm_min() -- spd::Float::MIN_VALUE is FLT_MIN, a different number.
	float triesToDrop = std::numeric_limits<float>::denorm_min();
	// Java (:107): private int dropsToRare = Integer.MIN_VALUE;
	int32_t dropsToRare = std::numeric_limits<int32_t>::min();
};

}  // namespace rings
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
