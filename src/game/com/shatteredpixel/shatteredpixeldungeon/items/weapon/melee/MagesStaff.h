// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.MagesStaff (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   melee/MagesStaff.java (561 lines)
// on the ported MeleeWeapon -> Weapon -> KindOfWeapon -> EquipableItem -> Item
// chain and the ported Wand base (WandOfMagicMissile is the only concrete wand
// registered in this build).
//
// PORTED:
//   * the instance initializer (:71-83): tier 1, hitSoundPitch 1.1f, ZAP as
//     the default action, targeting, unique, not a bones item;
//   * both constructors (:85-102), including the wand/staff level sync
//     (updateWand) and the final curCharges = maxCharges;
//   * max(int) (:89-93): round(3*(tier+1)) + lvl*(tier+1);
//   * actions()/defaultAction() (:104-117), activate() (:119-123) and
//     targetingPos() (:125-132);
//   * execute() (:134-155): the IMBUE and ZAP branches, the curse hand-off to
//     the wand and the real Wand::execute(ZAP) call. The two UI calls are
//     guarded (below);
//   * buffedVisiblyUpgraded() (:157-164) -- see the non-virtual note;
//   * proc() (:166-192): the EmpoweredStrike damage multiplier, the
//     Battlemage wand charging and Wand::onHit call, and the tracker detach.
//     The Mystical Charge / ArtifactRecharge and ScrollOfRecharging effects
//     are loud guards; super.proc() is Weapon's ported proc;
//   * reachFactor() (:194-203): the Battlemage/WandOfDisintegration bonus
//     over Wand::procChanceMultiplier;
//   * collect() (:205-215) and onDetach() (:217-220);
//   * imbueWand() (:222-280): the wand-level sync, the old staff charges
//     carried into the new wand, the wand charge buff, the cursed-wand
//     hand-off and the quickslot re-registration. GLog/Badges are skipped and
//     the Wand Preservation drop is guarded (below);
//   * gainCharge() (:282-290), applyWandChargeBuff() (:292-296) and
//     wandClass() (:298-300, see the return-type note);
//   * upgrade(boolean)/degrade() (:302-318) and updateWand() (:320-329);
//   * status() (:331-335), name() (:337-345) and info() (:347-362);
//   * storeInBundle()/restoreFromBundle() (:374-389) with Java's "wand" key;
//   * value() (:391-394) = 0 and enchant() (:396-403);
//   * emitter() (:365-372) and its particle machinery: StaffParticleFactory
//     and StaffParticle (:488-560), pouring at 0.1f. The particles hand
//     themselves to Wand::staffFx(MagesStaff::StaffParticle).
//
// WHAT IS A LOUD STUB / GUARD (never a silent no-op):
//   * execute(IMBUE) opens the real named ItemSelector through
//     GameScene::selectItem (a no-op with no active scene, the headless rule);
//     execute(ZAP) with no wand needs WndUseItem and aborts. IMBUE sets
//     curUser first, exactly like Java.
//   * proc()'s ArtifactRecharge.chargeArtifacts() and
//     ScrollOfRecharging.charge() are unported gameplay effects: they abort
//     when their branch is reached. Sample/Assets audio is skipped with a
//     comment (audio only).
//   * GLog lines and Badges.validateItemLevelAquired() are skipped with
//     comments: a message log and an achievement, neither changes game state
//     (the ScrollOfUpgrade policy).
//   * info()'s Battlemage suffix and imbueWand()'s belongings branch are
//     guarded on Dungeon.hero: the headless core usually has no hero, and both
//     are description/ownership checks (Java dereferences Dungeon.hero
//     unconditionally at MagesStaff.java:356 and :257).
//   * super.reachFactor() and super.proc() are the ported Weapon bodies;
//     super.collect() reaches Weapon::collect, which refuses only in its
//     hero-plus-enchantment branch (Hero, Catalog, Statistics, Enchantment).
//
// BASE-CLASS GAPS (documented, not worked around):
//   * Item::buffedVisiblyUpgraded() is non-virtual in this port, so the
//     override HIDES the base method instead of overriding it: a call through
//     Item& sees Item's body. Weapon::enchant(Enchantment) is non-virtual too,
//     so MagesStaff::enchant hides it (the using-declaration keeps the no-arg
//     overload visible).
//
// FIELD/RETURN MAP:
//   * Java's private Wand wand stays `wand` (there is no same-named method).
//   * wandClass() returns Class<? extends Wand> in Java. There is no
//     reflection here, so the port returns the wand's MessageClass -- the
//     {binary name, superclass} identity Messages and the registry both use --
//     or nullptr when no wand is imbued.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/noosa/particles/PixelParticle.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

namespace wands {
class Wand;
}  // namespace wands

namespace weapon {
namespace melee {

class MagesStaff : public MeleeWeapon {
public:
	// Java (:66-67).
	static constexpr const char* AC_IMBUE = "IMBUE";
	static constexpr const char* AC_ZAP = "ZAP";

	// Java (:69): private static final float STAFF_SCALE_FACTOR = 0.75f;
	static constexpr float STAFF_SCALE_FACTOR = 0.75f;

	// Java's instance initializer (:71-83), then the no-arg constructor
	// (:85-87).
	MagesStaff();
	// Java (:95-102): the Wand parameter is a Ref because a wand is an owned
	// item (compat.h's item-identity rule).
	explicit MagesStaff(spd::Ref<wands::Wand> newWand);
	~MagesStaff() override = default;

	// Java (:89-93). The using-declaration keeps max() visible next to the
	// override (C++ hides base overloads by name).
	using MeleeWeapon::max;
	int max(int32_t lvl) override;

	// Java (:104-155). The using-declaration restores the one-argument
	// execute() the two-argument override would hide (C++ hides base
	// overloads by name).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;
	spd::String defaultAction() override;
	void activate(actors::Char* ch) override;
	int32_t targetingPos(actors::hero::Hero* user, int32_t dst) override;
	using Item::execute;
	void execute(actors::hero::Hero* hero, const spd::String& action) override;

	// Java (:157-164). NOT an override: Item's method is non-virtual in this
	// port, so this hides it (see the header note).
	int buffedVisiblyUpgraded();

	// Java (:166-203).
	int proc(actors::Char* attacker, actors::Char* defender,
	         int damage) override;
	int reachFactor(actors::Char* owner) override;

	// Java (:205-220). The using-declaration restores Item's no-arg
	// collect() next to the Bag overload.
	using Item::collect;
	bool collect(bags::Bag* container) override;
	void onDetach() override;

	// Java (:222-296).
	Item& imbueWand(spd::Ref<wands::Wand> newWand, actors::Char* owner);
	void gainCharge(float amt);
	void gainCharge(float amt, bool overcharge);
	void applyWandChargeBuff(actors::Char* owner);
	const messages::MessageClass* wandClass() const;

	// Java (:302-329). The using-declarations keep the inherited overloads
	// visible next to the overrides.
	using Weapon::upgrade;
	Item& upgrade(bool enchant) override;
	using Item::degrade;
	Item& degrade() override;
	void updateWand(bool levelled);

	// Java (:331-362).
	spd::String status() override;
	spd::String name() override;
	spd::String info() override;

	// Java (:365-372): the staff-in-hand particle emitter.
	watabou::noosa::particles::Emitter* emitter() override;

	// Java (:488-509): private final Emitter.Factory StaffParticleFactory.
	// A named nested class in the port (Java's is an anonymous class stored
	// in a private field); it is public so a headless test can ask
	// lightMode() directly.
	class StaffParticleFactory : public watabou::noosa::particles::Emitter::Factory {
	public:
		explicit StaffParticleFactory(MagesStaff& staff) : staff_(&staff) {}

		void emit(watabou::noosa::particles::Emitter& emitter, int index,
		          float x, float y) override;
		bool lightMode() const override;

	private:
		MagesStaff* staff_ = nullptr;
	};

	// Java (:512-560): public class StaffParticle extends PixelParticle.
	// Non-static inner class: Java's implicit MagesStaff reference is the
	// explicit staff_ pointer. Defined after the class body.
	class StaffParticle;

	// Java (:405-486): private final WndBag.ItemSelector itemSelector = new
	// WndBag.ItemSelector() { ... }. The anonymous class is named here; it is
	// public so a headless test can drive textPrompt()/itemSelectable()
	// without opening the bag window.
	class ItemSelector : public windows::WndBag::ItemSelector {
	public:
		explicit ItemSelector(MagesStaff& staff) : staff_(&staff) {}

		// Java (:408-410).
		std::string textPrompt() override;
		// Java (:412-415).
		const spd::Class* preferredBag() override;
		// Java (:417-420): item instanceof Wand.
		bool itemSelectable(spd::Ref<items::Item> item) override;
		// Java (:422-470): the WndOptions confirmation.
		void onSelect(spd::Ref<items::Item> item) override;
		// Java (:472-485): the private applyWand(Wand).
		void applyWand(spd::Ref<wands::Wand> wand);

	private:
		MagesStaff* staff_ = nullptr;
	};

	// Java (:396-403). Hides Weapon's non-virtual overload set.
	using Weapon::enchant;
	Weapon& enchant(spd::Ref<Enchantment> ench);

	// Java (:374-394).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;
	int value() override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

private:
	// Java (:64): private Wand wand;
	spd::Ref<wands::Wand> wand;

	// Java (:488): private final Emitter.Factory StaffParticleFactory = ...
	// FIELD NAME MAP: Java capitalises the field; C++ lower-cases the first
	// letter so it does not read like a type.
	StaffParticleFactory staffParticleFactory;

	// Java (:405): private final WndBag.ItemSelector itemSelector = ...
	spd::Ref<ItemSelector> itemSelector;
};

// Java (:512-560): determines particle effects to use based on the wand the
// staff owns. A nested class defined out of line, like Wand::PlaceHolder: it
// reads MagesStaff's private wand through staff_ (nested classes are members
// and keep that access in C++, unlike Java's inner-class rule which grants it
// too).
class MagesStaff::StaffParticle
    : public watabou::noosa::particles::PixelParticle {
public:
	explicit StaffParticle(MagesStaff& staff);

	// Java (:522-533): reset(float x, float y) -- an overload of
	// PixelParticle.reset(x, y, color, size, lifespan), not an override.
	using watabou::noosa::particles::PixelParticle::reset;
	void reset(float x, float y);

	// Java (:535-547).
	void setSize(float minSize, float maxSize);
	void setLifespan(float life);
	void shuffleXY(float amt);
	void radiateXY(float amt);

	// Java (:555-559).
	void update() override;

	// Java (:516): public float sizeJitter = 0;
	float sizeJitter = 0.0f;

private:
	// Java's implicit MagesStaff.this.
	MagesStaff* staff_ = nullptr;
	// Java (:514-515): private float minSize, maxSize;
	float minSize = 0.0f;
	float maxSize = 0.0f;
};

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
