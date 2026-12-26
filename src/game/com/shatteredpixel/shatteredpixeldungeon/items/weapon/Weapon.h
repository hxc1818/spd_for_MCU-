// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// Weapon (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   Weapon.java (667 lines)
// for the weapon core:
//
//   * ACC/DLY/RCH, Augment (with its damage/delay factors), the ID-progress
//     fields, the enchantment fields, and the full Bundlable format with
//     Java's exact keys (:218-249);
//   * level()/upgrade()/STRReq() (:352-408, :484-495), name() (:410-419),
//     hasGoodEnchant()/hasCurseEnchant() (:496-502), the base
//     accuracyFactor()/delayFactor()/reachFactor()/baseDelay() math
//     (:288-350), and the Enchantment base class's Messages surface
//     (:581-598) plus its empty save hooks (:600-608).
//
// PORTED TAILS: random() (ParchmentScrap is ported), onHeroGainExp()
// (Talent.itemIDSpeedFactor is ported), enchant() and the
// Enchantment::random*() content tables (the registry constructs each concrete
// enchantment/curses class), and upgrade(boolean)'s enchant-maintenance block
// (harden loss, curse removal, enchant loss, Crystal repair).
//
// AUGMENT REPRESENTATION: Java's Augment is an enum with two private float
// fields. A C++ scoped enum cannot carry per-constant state, so (the
// Dungeon::LimitedDrops precedent) the constants are static instances of a
// small struct: `augment.damageFactor(x)` keeps the Java spelling and
// `Augment::NONE` keeps the Java name.
//
// ENCHANTMENT: Java's nested abstract class is modelled as a nested C++
// abstract class deriving spd::Bundlable. No concrete enchantment is ported;
// a save that carries one restores through the class registry and aborts
// there with the enchantment's own Java name. `enchantment` is a Ref because
// a weapon owns its enchantment (Java's field pins it).
//
// STRUCTURAL NOTE: the nested Enchantment class is defined before the methods
// that name it in their signatures. C++ needs the complete nested type there;
// Java's later declaration is legal only because Java compiles the whole
// compilation unit at once. The member set is unchanged.
//
// REGISTRY: the generated table keeps an unportedClass() stub for this name.
// It is abstract in Java; the generator only reads the modifier run directly
// before `class`, so it misses `abstract` in `abstract public class`, and
// Java's Bundle.newInstance() could not construct an abstract class either.
// The stub is a generator artifact, not a porting gap.
#pragma once

#include <cstdint>
#include <type_traits>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindOfWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {

class Weapon : public KindOfWeapon {
public:
	// Java (:93-95): public float ACC = 1f; public float DLY = 1f;
	// public int RCH = 1;
	float ACC = 1.0f;
	float DLY = 1.0f;
	int32_t RCH = 1;

	// Java (:97-121): the Augment enum. See the header note.
	class Augment {
	public:
		const char* name = "";
		float damageFactor_ = 1.0f;
		float delayFactor_ = 1.0f;

		int damageFactor(int dmg) const;
		template <typename T,
		          typename std::enable_if<std::is_same<T, int32_t>::value &&
		                                      !std::is_same<int32_t, int>::value,
		                                  int>::type = 0>
		int damageFactor(T dmg) const {
			return damageFactor(static_cast<int>(dmg));
		}
		float damageFactor(float dmg) const;
		float delayFactor(float dly) const;

		static const Augment SPEED;
		static const Augment DAMAGE;
		static const Augment NONE;

		bool operator==(const Augment& o) const;
		bool operator!=(const Augment& o) const { return !(*this == o); }
	};

	// -------------------------------------------------------------------
	// Java (:516-666): public static abstract class Enchantment implements
	// Bundlable. Defined here because later members name it.
	// -------------------------------------------------------------------
	class Enchantment : public spd::Bundlable,
	                    public std::enable_shared_from_this<Enchantment> {
	public:
		// Java (:542): abstract int proc(Weapon, Char, Char, int).
		virtual int proc(Weapon& weapon, actors::Char& attacker,
		                 actors::Char& defender, int damage) = 0;

		// Java (:544-546).
		virtual float procChanceMultiplier(actors::Char& attacker);

		// Java (:548-579). Every source is read by class name;
		// RunicBlade$RunicSlashTracker's boost is exposed through
		// RunicBlade.h.
		static float genericProcChanceMultiplier(actors::Char& attacker);

		// Java (:581-598).
		virtual spd::String name();
		virtual spd::String name(const spd::String& weaponName);
		virtual spd::String desc();
		virtual bool curse();

		// Java (:608): public abstract ItemSprite.Glowing glowing();
		// PORT DEVIATION: the concrete overrides live in each enchantment's
		// own translation unit (outside this lane's file set), so the base
		// resolves them by class name -- the Item.cpp glowing-registry
		// pattern -- instead of being pure virtual (which would make every
		// ported enchantment abstract).
		virtual const sprites::ItemSprite::Glowing* glowing() const;

		// Java (:527-529): public static final Class<?>[] rare. Each entry
		// is the JVM binary name -- the -fno-rtti form of Class[] (the
		// Armor::Glyph::rare precedent). Only rare is ported: Trinity's
		// text/charge helpers are its only reader.
		static const std::vector<const char*>& rare();

		// Java (:600-608): both empty.
		void restoreFromBundle(spd::Bundle& bundle) override;
		void storeInBundle(spd::Bundle& bundle) const override;

		// Java (:610-664). The 50/40/10 type roll over the content tables;
		// a toIgnore entry removes that exact class, and an exhausted table
		// recurses into random() with no ignore list, exactly like Java.
		static spd::Ref<Enchantment> random(
			const std::vector<const char*>& toIgnore = {});
		static spd::Ref<Enchantment> randomCommon(
			const std::vector<const char*>& toIgnore = {});
		static spd::Ref<Enchantment> randomUncommon(
			const std::vector<const char*>& toIgnore = {});
		static spd::Ref<Enchantment> randomRare(
			const std::vector<const char*>& toIgnore = {});
		static spd::Ref<Enchantment> randomCurse(
			const std::vector<const char*>& toIgnore = {});

		// -fno-rtti seams. staticMessageClass() is the -fno-rtti form of
		// Java's Enchantment.class literal for callers with no instance
		// (MeleeWeapon::info's Messages.get(Enchantment.class, ...)).
		static const messages::MessageClass* staticMessageClass();
		virtual const messages::MessageClass* messageClass() const;
		virtual bool isInstanceOf(const char* javaClassName) const;
	};

	// Java (:123): public Augment augment = Augment.NONE;
	Augment augment = Augment::NONE;

	// Java (:131-134): public Enchantment enchantment;
	// public boolean enchantHardened/curseInfusionBonus/masteryPotionBonus;
	spd::Ref<Enchantment> enchantment;
	bool enchantHardened = false;
	bool curseInfusionBonus = false;
	bool masteryPotionBonus = false;

	// Java's field initialisers (:128-129) call usesToID(); C++ runs this in
	// the constructor. A virtual call there resolves to Weapon's own
	// implementation (no ported subclass overrides usesToID()), which is
	// observationally identical to Java for this tree.
	Weapon();

	// Java (:136-207). Fully ported: the MagicImmune gate, the BodyForm
	// trinity enchantment, the HolyWeapon branch, the Smite bonus, the
	// missile-weapon ID handoff and the ID-progress tail.
	int proc(actors::Char* attacker, actors::Char* defender,
	         int damage) override;

	// Java (:209-216). LOUD STUB: Talent.
	void onHeroGainExp(float levelPercent, actors::hero::Hero* hero) override;

	// Java (:226-249). Fully ported; a saved enchantment restores through the
	// registry (and aborts there while no enchantment is ported).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java (:251-256).
	void reset() override;

	// Java (:258-269).
	bool collect(bags::Bag* container) override;

	// Java (:271-278).
	Item& identify(bool byHero) override;

	// Java (:280-286).
	void setIDReady();
	bool readyToIdentify();

	// Java (:288-304).
	float accuracyFactor(actors::Char* owner, actors::Char* target) override;
	float delayFactor(actors::Char* owner) override;
	// Virtual because Java overrides them in SpiritBow and delayFactor() must
	// dispatch there (the Char::add/remove rule: restoring Java's dispatch
	// changes no other behaviour).
	virtual float baseDelay(actors::Char* owner);

	// Java (:323-331).
	virtual float speedMultiplier(actors::Char* owner);

	// Java (:333-350). Fully ported: the Hero branch reads RingOfForce's
	// unarmed state and AscendedForm's buff by name; the enchant check goes
	// through hasEnchant().
	int reachFactor(actors::Char* owner) override;

	// Java (:352-363).
	int STRReq();
	virtual int STRReq(int32_t lvl) = 0;
	static int STRReq(int32_t tier, int32_t lvl);

	// Java (:365-370). The using-declaration keeps Item::level(int) visible
	// next to this override (C++ hides base overloads by name).
	using Item::level;
	int level() const override;

	// Java (:372-408).
	Item& upgrade() override;
	virtual Item& upgrade(bool enchant);

	// Java (:410-419).
	spd::String name() override;

	// Java (:421-452). The level roll, the separate RNG for the enchant roll,
	// and ParchmentScrap's curse/enchant chance multipliers.
	Item& random() override;

	// Java (:454-472). enchant(Enchantment) records the Catalog/Statistics
	// entries; the no-arg enchant() rolls through Enchantment::random,
	// excluding the current enchantment's class.
	Weapon& enchant(spd::Ref<Enchantment> ench);
	Weapon& enchant();

	// Java (:474-502).
	bool hasEnchant(const char* type, actors::Char* owner);
	bool hasGoodEnchant();
	bool hasCurseEnchant();

	// Java (:504-515): the holy-weapon glow, else the enchantment's.
	const sprites::ItemSprite::Glowing* glowing() const override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:125-127): protected int usesToID() { return 20; }
	virtual int usesToID() const;
	// Java (:128-129): protected float usesLeftToID = usesToID();
	// protected float availableUsesToID = usesToID()/2f;
	float usesLeftToID = 0.0f;
	float availableUsesToID = 0.0f;
};

}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
