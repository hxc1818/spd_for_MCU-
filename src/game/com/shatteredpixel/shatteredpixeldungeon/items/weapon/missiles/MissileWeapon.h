// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.MissileWeapon (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   missiles/MissileWeapon.java (904 lines)
// for the thrown-weapon core:
//
//   * the instance state: setID, spawnedForEffect, sticky, MAX_DURABILITY,
//     durability, baseUses, holster, parent and tier (:77-94);
//   * min()/min(int), max()/max(int), STRReq(int), buffedLvl() (:100-145);
//   * durabilityLeft()/repair()/damage()/durabilityPerUse()/durabilityPerUse(int)
//     (:433-487) including the augment, holster and Talent factors;
//   * damageRoll() (:534-549), reset() (:551-555), isIdentified() (:650-653),
//     statsInfo() (:724-726), value() (:728-744) and the full deposit format
//     storeInBundle()/restoreFromBundle() (:746-790) with Java's exact keys;
//   * the nested PlaceHolder (:792-813), registered with the save registry;
//   * the nested UpgradedSetTracker Buff (:816-903), registered with the save
//     registry: per-set level thresholds and applied-enchantment tracking
//     (HashMap<Long,Integer>/HashMap<Long,Class> over the port's
//     spd::HashMap), pickupValid()/filterEnchantOnPickup() and the full
//     storeInBundle()/restoreFromBundle() (Bundle::getClassArray).
//
// WHAT IS A LOUD STUB (aborts naming the missing classes, never a silent
// no-op): the throw/targeting path (throwPos, onThrow, proc,
// rangedHit/rangedMiss, castDelay's actor branch is real), random(),
// decrementDurability's message-only branches are skipped (GLog is unported,
// the durability arithmetic is real), merge()/split()'s Explosive tail,
// doPickUp() (Item's own doPickUp is the unported tail), and info()'s
// enchantment text is real but its Hero branch aborts through min().
//
// RING OF SHARPSHOOTING: RingOfSharpshooting is a generated identity-only stub
// (no levelDamageBonus/durabilityMultiplier), so min()/max()/durabilityPerUse()
// refuse loudly whenever Dungeon.hero exists, exactly like MeleeWeapon's
// buffedLvl(). With no hero (this build's state) Java's own no-hero branch runs.
//
// TALENT: Hero and Talent ARE ported, so durabilityPerUse's Durable
// Projectiles factor and adjacentAccFactor's Point Blank factor are the real
// Java arithmetic. Crystal/Explosive/Momentum/PinCushion/SpiritBow/Projecting
// are unported and are guarded by name.
//
// PARENT: spd::Ref<MissileWeapon>. Java's back-pointer does not own the source
// stack (the hero's inventory does), but shared_ptr keeps it alive for as long
// as a thrown copy exists; there is no cycle because the stack never points
// back at the copy.
//
// REGISTRY: the generated table keeps an unportedClass() stub for this name.
// It is abstract in Java; the generator only reads the modifier run directly
// before `class`, so it misses `abstract` in `abstract public class`, and
// Java's Bundle.newInstance() could not construct an abstract class either.
// The stub is a generator artifact, not a porting gap. PlaceHolder and
// UpgradedSetTracker are registered by hand in the .cpp.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_map.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace missiles {

class MissileWeapon : public Weapon {
public:
	// Java (:85): public static final float MAX_DURABILITY = 100;
	static constexpr float MAX_DURABILITY = 100.0f;

	// Java (:78): public long setID = new SecureRandom().nextLong();
	int64_t setID = 0;

	// Java (:81): whether this instance exists purely to trigger its effect.
	bool spawnedForEffect = false;

	// Java (:89): public boolean holster;
	bool holster = false;

	// Java (:92): the source stack of a thrown copy. See the header note.
	spd::Ref<MissileWeapon> parent;

	// Java (:94): public int tier;
	int32_t tier = 0;

	// Java's instance initialiser (:67-75): stackable, default quantity,
	// bones, throw as the default action, targeting. Also re-applies
	// Weapon's usesToID()-derived fields -- see the .cpp.
	MissileWeapon();
	~MissileWeapon() override = default;

	// Java (:96-98): protected int usesToID() { return 10; }
	int usesToID() const override;

	// Java (:100-128). The no-argument forms hide KindOfWeapon's non-virtual
	// Java-overridable ones; both overloads are declared here.
	int min();
	int min(int32_t lvl) override;
	int max();
	int max(int32_t lvl) override;

	// Java (:130-136).
	using Weapon::STRReq;
	int STRReq(int32_t lvl) override;

	// Java (:138-145).
	int buffedLvl() override;

	// Java (:147-172).
	Item& upgrade(bool enchant) override;
	Item& upgrade() override;

	// Java (:174-179).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:181-185).
	bool collect(bags::Bag* container) override;

	// Java (:187-189).
	bool isSimilar(const Item& item) const override;

	// Java (:191-212). LOUD STUB: Projecting, SpiritBow and Talent.
	int32_t throwPos(actors::hero::Hero* user, int32_t dst) override;

	// Java (:214-233). The Talent factor is real; Weapon's hero branch may
	// refuse first.
	float accuracyFactor(actors::Char* owner, actors::Char* target) override;

	// Java (:235-265): resets parent, then the "break an upgraded missile?"
	// WndOptions confirmation (real window; its callbacks cancel targeting or
	// run Item::doThrow), or Item::doThrow directly.
	void doThrow(actors::hero::Hero* hero) override;

	// Java (:267-295). LOUD STUB: Actor, RevealedArea and other Talent hooks.
	void onThrow(int32_t cell) override;

	// Java (:297-346). LOUD STUB: the enchant-sharing proc, ShardOfOblivion
	// and the ID-progress handoff.
	int proc(actors::Char* attacker, actors::Char* defender,
	         int damage) override;

	// Java (:348-355).
	spd::Ref<Item> virtualItem() override;

	// Java (:357-359).
	virtual int32_t defaultQuantity();

	// Java (:361-362).
	bool extraThrownLeft = false;

	// Java (:364-395): the level roll is ported, the enchant/curse roll is a
	// loud stub (Enchantment and ParchmentScrap).
	Item& random() override;

	// Java (:397-400): always shows the quantity, even for 1.
	spd::String status() override;

	// Java (:402-409).
	float castDelay(actors::Char* user, int32_t cell) override;

	// Java (:433-445).
	float durabilityLeft();
	void repair(float amount);
	void damage(float amount);

	// Java (:447-449): final in Java.
	float durabilityPerUse();

	// Java (:454-487).
	virtual float durabilityPerUse(int32_t level);

	// Java (:489-504). Not virtual in the C++ base (Weapon.h), so this hides
	// Weapon::enchant; the using-declaration keeps enchant() visible.
	using Weapon::enchant;
	Weapon& enchant(spd::Ref<Enchantment> ench);

	// Java (:506-532). The arithmetic is real; the GLog lines are skipped
	// because GLog is unported (the Waterskin precedent).
	void decrementDurability();

	// Java (:534-549).
	int damageRoll(actors::Char* owner) override;

	// Java (:551-555).
	void reset() override;

	// Java (:557-609).
	Item& merge(Item& other) override;

	// Java (:611-632).
	spd::Ref<Item> split(int32_t amount) override;

	// Java (:634-648). The tracker dust branch is real; the accepted path
	// ends in Item's own doPickUp stub.
	bool doPickUp(actors::hero::Hero* hero, int32_t pos) override;

	// Java (:650-653).
	bool isIdentified() override;

	// Java (:655-722).
	spd::String info() override;

	// Java (:724-726).
	virtual spd::String statsInfo();

	// Java (:728-744).
	int value() override;

	// Java (:746-790). Java's exact keys, in order.
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java (:792-813): the stackable placeholder item. Registered with the
	// save registry because it is concrete (MissileWeapon itself is abstract
	// in Java and is deliberately not registered).
	class PlaceHolder;

	// Java (:816-903): the nested UpgradedSetTracker Buff -- also used by
	// liquid metal crafting and the shop/reforge windows to retire a set.
	// Registered with the save registry; defined after this class.
	class UpgradedSetTracker;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:83): protected boolean sticky = true;
	bool sticky = true;

	// Java (:86-87): protected float durability = MAX_DURABILITY;
	// protected float baseUses = 8;
	float durability = MAX_DURABILITY;
	float baseUses = 8.0f;

	// Java (:223-233).
	virtual float adjacentAccFactor(actors::Char* owner,
	                                actors::Char* target);

	// Java (:411-431).
	virtual void rangedHit(actors::Char* enemy, int32_t cell);
	virtual void rangedMiss(int32_t cell);

	// Java (:452): subclasses that add steps can turn rounding off.
	bool useRoundingInDurabilityCalc = true;
};

// Java (:792-813). Out of line: a nested class cannot derive from its own
// enclosing class while that class is still being defined.
class MissileWeapon::PlaceHolder : public MissileWeapon {
public:
	PlaceHolder();
	bool isSimilar(const Item& item) const override;
	spd::String status() override;
	spd::String info() override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

// Java (:816-903): public static class UpgradedSetTracker extends Buff.
// A STATIC member class (no outer reference), like MeleeWeapon::Charger.
class MissileWeapon::UpgradedSetTracker : public actors::buffs::Buff {
public:
	UpgradedSetTracker();

	// Java: public HashMap<Long, Integer> levelThresholds = new HashMap<>();
	// (:822)
	spd::HashMap<int64_t, int32_t> levelThresholds;
	// Java: public HashMap<Long, Class<? extends Enchantment>>
	//         appliedEnchants = new HashMap<>(); (:823). Java's Class object is
	// the registry entry of the same name; a null entry means the class has
	// no registry entry (Java's map could hold null too).
	spd::HashMap<int64_t, const spd::Class*> appliedEnchants;

	// Java (:825-834).
	static bool pickupValid(actors::hero::Hero& h, MissileWeapon& w);
	// Java (:838-846).
	static void filterEnchantOnPickup(actors::hero::Hero& h, MissileWeapon& w);

	// Java (:848-852).
	static constexpr const char* SET_IDS = "set_ids";
	static constexpr const char* SET_LEVELS = "set_levels";
	static constexpr const char* SET_IDS_ENCHANTS = "set_ids_enchants";
	static constexpr const char* SET_ENCHANTS = "set_enchants";

	// Java (:854-902).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// -fno-rtti / Messages seams (see Item.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
