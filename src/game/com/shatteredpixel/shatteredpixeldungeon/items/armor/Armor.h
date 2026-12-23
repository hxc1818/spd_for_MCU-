// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.armor.
// Armor (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/armor/
//   Armor.java (919 lines)
// for the armour core:
//
//   * Augment (evasion/defence factors), tier, the ID-progress fields, the
//     glyph/hardening/curse/mastery flags and the full Bundlable format with
//     Java's exact keys (:133-167);
//   * DRMax()/DRMin() (:375-407) -- fully ported over the ported Challenges;
//   * evasionFactor() (:413-431) fully -- the Stone glyph's guaranteed-hit
//     override (bypassed while Stone measures evasion), the Hero branch's STR
//     encumbrance division and Momentum bonus included -- and speedFactor()
//     (:433-442) fully;
//   * level()/upgrade() (:444-496), STRReq() (:686-703), value()
//     (:705-723) and hasGoodGlyph()/hasCurseGlyph() (:771-778);
//   * the Glyph base class's proc-chance multiplier (:817-831), Messages
//     surface (:833-850) and empty save hooks (:852-858);
//   * emitter() (:643-651): the sealed armor's red seal glow, adopted by
//     ItemSprite::view(Item) exactly like every other per-item emitter.
//
// WHAT IS A LOUD STUB:
//   * none of Armor itself: random(), inscribe(), hasGlyph() for a real owner,
//     name()'s Hero/glyph half and Glyph::random*() are ported. collect() and
//     identify() are fully ported, including the glyph Catalog/Statistics
//     bookkeeping.
//   * doEquip()/doUnequip() are ported: the armor slot, cursed handling,
//     talent hooks, time spend, the Warrior seal-transfer window and the
//     WarriorShield buff clear. Only the HeroSprite tail is a headless seam.
//   * the nested Glyph content family is ported and registered (glyphs/ and
//     curses/); Glyph::random*() resolves each class through the registry,
//     exactly like Java's Reflection.newInstance.
//
// SEAL: `seal` is a Ref<BrokenSeal> (BrokenSeal is ported; see
// items/BrokenSeal.h). affixSeal/detachSeal/checkSeal and the seal branches of
// upgrade/inscribe/info/store/restore/activate/execute(DETACH) are Java's; the
// WarriorShield buff is attached through the target's shared owner.
//
// AUGMENT REPRESENTATION: see Weapon.h -- static instances of a small struct,
// because a C++ scoped enum cannot carry Java's per-constant float fields.
//
// REGISTRY: the generated table keeps an unportedClass() stub for this name.
// Java's Armor declares only Armor(int tier), so Bundle.newInstance() has no
// no-arg constructor to call there either, and EquipableItem::doEquip() is
// pure here. The stub is a generator artifact, not a porting gap.
#pragma once

#include <cstdint>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/EquipableItem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

// BrokenSeal lives in items (its Java package), not armor; declared here so
// Armor::seal below names the real class.
class BrokenSeal;

namespace armor {

class Armor : public EquipableItem {
public:
	const char* javaClassName() const override;
public:
	// Java (:90): protected static final String AC_DETACH = "DETACH";
	static constexpr const char* AC_DETACH = "DETACH";

	// Java (:92-112): the Augment enum. See the header note.
	class Augment {
	public:
		const char* name = "";
		float evasionFactor_ = 0.0f;
		float defenceFactor_ = 0.0f;

		int evasionFactor(int level) const;
		int defenseFactor(int level) const;

		static const Augment EVASION;
		static const Augment DEFENSE;
		static const Augment NONE;

		bool operator==(const Augment& o) const;
		bool operator!=(const Augment& o) const { return !(*this == o); }
	};

	// -------------------------------------------------------------------
	// Java (:792-918): public static abstract class Glyph implements
	// Bundlable. Defined before the members that name it.
	// -------------------------------------------------------------------
	class Glyph : public spd::Bundlable,
	              public std::enable_shared_from_this<Glyph> {
	public:
		// Java (:815): abstract int proc(Armor, Char, Char, int).
		virtual int proc(Armor& armor, actors::Char& attacker,
		                 actors::Char& defender, int damage) = 0;

		// Java (:817-831).
		virtual float procChanceMultiplier(actors::Char& defender);
		static float genericProcChanceMultiplier(actors::Char& defender);

		// Java (:833-850).
		virtual spd::String name();
		virtual spd::String name(const spd::String& armorName);
		virtual spd::String desc();
		virtual bool curse();

		// Java (:860): public abstract ItemSprite.Glowing glowing();
		// PORT DEVIATION: the concrete overrides live in each glyph's own
		// translation unit (outside this lane's file set), so the base
		// resolves them by class name -- the Item.cpp glowing-registry
		// pattern -- instead of being pure virtual (which would make every
		// ported glyph abstract).
		virtual const sprites::ItemSprite::Glowing* glowing() const;

		// Java's Class<?>[] glyph lists, as JVM binary names -- the
		// -fno-rtti form of Java's Class[] (see the header note).
		static const std::vector<const char*>& common();
		static const std::vector<const char*>& uncommon();
		static const std::vector<const char*>& rare();
		static const std::vector<const char*>& curses();

		// Java (:852-858): both empty.
		void restoreFromBundle(spd::Bundle& bundle) override;
		void storeInBundle(spd::Bundle& bundle) const override;

		// Java (:862-916): the type roll plus the four content tables. Each
		// entry is instantiated through the class registry by its JVM name.
		static spd::Ref<Glyph> random(
			const std::vector<const char*>& toIgnore = {});
		static spd::Ref<Glyph> randomCommon(
			const std::vector<const char*>& toIgnore = {});
		static spd::Ref<Glyph> randomUncommon(
			const std::vector<const char*>& toIgnore = {});
		static spd::Ref<Glyph> randomRare(
			const std::vector<const char*>& toIgnore = {});
		static spd::Ref<Glyph> randomCurse(
			const std::vector<const char*>& toIgnore = {});

		// -fno-rtti seams. staticMessageClass() is the -fno-rtti form of
		// Java's Glyph.class literal for callers with no instance
		// (Armor::info's Messages.get(Glyph.class, ...)).
		static const messages::MessageClass* staticMessageClass();
		virtual const messages::MessageClass* messageClass() const;
		virtual bool isInstanceOf(const char* javaClassName) const;
	};

	// Java (:114): public Augment augment = Augment.NONE;
	Augment augment = Augment::NONE;

	// Java (:116-119).
	spd::Ref<Glyph> glyph;
	bool glyphHardened = false;
	bool curseInfusionBonus = false;
	bool masteryPotionBonus = false;

	// Java (:121): protected BrokenSeal seal;
	spd::Ref<BrokenSeal> seal;

	// Java (:123): public int tier;
	int32_t tier = 0;

	// Java (:129-131): public Armor(int tier).
	explicit Armor(int32_t tier);

	// Java (:142-167).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java (:169-176).
	void reset() override;

	// Java (:178-199).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;
	void execute(actors::hero::Hero* hero, const spd::String& action) override;

	// Java (:201-221).
	bool collect(bags::Bag* container) override;
	Item& identify(bool byHero) override;

	// Java (:223-229).
	void setIDReady();
	bool readyToIdentify();

	// Java (:231-299). Ported: the Holy Intuition gate, slot handling through
	// the shared doUnequip, cursed equip, talent hook, time spend and the
	// Warrior seal-transfer window (shown through GameScene; a headless
	// world simply has no scene to show it in).
	bool doEquip(actors::hero::Hero* hero) override;

	// Java (:301-304).
	void activate(actors::Char* ch) override;

	// Java (:306-349). Ported: the seal moves, the armor level it carries and
	// the glyph transfer. The WarriorShield buff update is ported too; only a
	// non-hero Char's buff update has no Ref<Char> seam.
	void affixSeal(spd::Ref<BrokenSeal> seal);
	spd::Ref<BrokenSeal> detachSeal();
	spd::Ref<BrokenSeal> checkSeal();

	// Java (:351-368). After the shared core: clears the armor slot, refreshes
	// the hero sprite (headless seam) and clears the WarriorShield buff's
	// armor back-reference.
	bool doUnequip(actors::hero::Hero* hero, bool collect,
	               bool single) override;
	// Java's final doUnequip(Hero, boolean) overload is inherited; the
	// override above would hide it in C++, so the overload set is
	// re-exposed exactly like Java's inheritance does.
	using EquipableItem::doUnequip;

	// Java (:370-373).
	bool isEquipped(actors::hero::Hero* hero) override;

	// Java (:375-407). Fully ported.
	int DRMax();
	int DRMax(int32_t lvl);
	int DRMin();
	int DRMin(int32_t lvl);

	// Java (:409-442).
	static bool testingNoArmDefSkill;
	virtual float evasionFactor(actors::Char& owner, float evasion);
	virtual float speedFactor(actors::Char& owner, float speed);

	// Java (:444-496). The using-declaration keeps Item::level(int) visible
	// next to this override (C++ hides base overloads by name).
	using Item::level;
	int level() const override;
	Item& upgrade() override;
	virtual Item& upgrade(bool inscribe);

	// Java (:497-561). Ported (see Armor.cpp).
	virtual int proc(actors::Char* attacker, actors::Char* defender,
	                 int damage);

	// Java (:563-570). LOUD STUB: Talent.
	void onHeroGainExp(float levelPercent, actors::hero::Hero* hero) override;

	// Java (:572-581).
	spd::String name() override;

	// Java (:583-641).
	spd::String info() override;

	// Java (:643-651): the seal particle glow. With a seal attached a fresh
	// Emitter pours Speck.RED_LIGHT at the film's centre; without one this is
	// Item's null emitter.
	watabou::noosa::particles::Emitter* emitter() override;

	// Java (:653-684). ParchmentScrap and the glyph family.
	Item& random() override;

	// Java (:686-703).
	int STRReq();
	int STRReq(int32_t lvl);
	static int STRReq(int32_t tier, int32_t lvl);

	// Java (:705-723).
	int value() override;

	// Java (:725-748).
	Armor& inscribe(spd::Ref<Glyph> glyph);
	Armor& inscribe();

	// Java (:750-778).
	bool hasGlyph(const char* type, actors::Char* owner);
	bool hasGoodGlyph();
	bool hasCurseGlyph();

	// Java (:780-790): the holy-ward glow, else the glyph's.
	const sprites::ItemSprite::Glowing* glowing() const override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

private:
	// Java (:125): private static final int USES_TO_ID = 10;
	static constexpr int32_t USES_TO_ID = 10;
	// Java (:126-127): private float usesLeftToID / availableUsesToID.
	float usesLeftToID = static_cast<float>(USES_TO_ID);
	float availableUsesToID = USES_TO_ID / 2.0f;
};

}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
