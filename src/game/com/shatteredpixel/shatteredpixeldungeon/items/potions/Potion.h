// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// Potion (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   Potion.java (567 lines)
// for the family base the generated potions build on:
//
//   * identity, stackable/default-action (:145-148), the colour field and the
//     talent factors (:138-143), actions() (:221-226), execute()'s structure
//     (:228-260), doThrow()'s structure (:262-286), onThrow()'s structure
//     (:308-330), apply() (:332-334), name()/info()/desc() (:377-391),
//     isIdentified()/isUpgradable() (:393-401) and value()/energyVal()
//     (:440-448);
//   * the nested PlaceHolder (:450-466) -- defined out of line because C++
//     cannot derive a nested class from its still-incomplete enclosing class.
//
// WHAT IS A LOUD STUB:
//   * drink() (:288-306) -- detach(backpack), Sample, HeroSprite, Catalog and
//     Talent. Nothing of it can run headless: the first statement needs the
//     unported Bag.
//   * shatter() (:336-342) -- Splash, GLog and Sample.
//   * splashColor()/splash() (:415-438) -- ItemSprite colour picking, Fire,
//     Char, Buff and Splash.
//   * execute(CHOOSE/DRINK of a harmful potion): the WndUseItem/WndOptions
//     branches are windows, kept as documented refusals.
//   * PlaceHolder::isSimilar() -- the exotic-potion mapping.
//
// doThrow() (:262-286) is wired: a known potion that is neither must-throw
// nor can-throw shows Java's WndOptions confirmation (whose "yes" runs
// Item::doThrow); everything else goes straight to Item::doThrow.
//
// IDENTIFICATION: Java keeps a global ItemStatusHandler (the known classes,
// their random colour and sprite id) behind initColors()/clearColors()/save()/
// saveSelectively()/restore() (:150-182). The port wires the real
// ItemStatusHandler (items/ItemStatusHandler.h) through those statics. Before
// the handler is initialised -- the tests and any caller that has not run
// Dungeon.init() -- isKnown()/setKnown() keep the pre-handler behaviour on a
// file-local set of known JVM binary names, so identification still works
// without the global table. The colour image asset id is unported either way
// (image_ keeps its base default, the Dagger policy).
//
// BUNDLE: Potion adds no save keys of its own (Item's format is the whole
// item). The handler's <SimpleName>_label / <SimpleName>_known block is the
// global state above, written into the Dungeon/Rankings handler bundle.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/java_list.h"
#include "compat/java_map.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/ItemStatusHandler.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {

class Potion : public Item {
public:
	const char* javaClassName() const override;

public:
	// Java (:84, :87).
	static constexpr const char* AC_DRINK = "DRINK";
	static constexpr const char* AC_CHOOSE = "CHOOSE";

	Potion();
	~Potion() override = default;

	// Java (:193-196). The image assignment is an unported asset id.
	void anonymize();

	// Java (:198-208). The handler branch is the identification seam (see the
	// header note); the handler==null branch is real.
	void reset() override;

	// Java (:210-219). Fully ported: the must/can-throw sets are binary-name
	// sets here (the Java Class sets), so no class object is needed.
	spd::String defaultAction() override;

	// Java (:221-226).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:228-260). LOUD STUB in the AC_CHOOSE and harmful-drink branches.
	void execute(actors::hero::Hero* hero,
	             const spd::String& action) override;

	// Java (:262-286).
	void doThrow(actors::hero::Hero* hero) override;

	// Java (:308-330). The well/pit branch is real; the shatter branch is
	// bounded by shatter()'s stub.
	void onThrow(int32_t cell) override;

	// Java (:332-334): shatter(hero.pos). The virtual seam generated potions
	// inherit.
	virtual void apply(actors::hero::Hero* hero);

	// Java (:336-342). LOUD STUB.
	virtual void shatter(int32_t cell);

	// Java (:344-347).
	void cast(actors::hero::Hero* user, int32_t dst) override;

	// Java (:349-365). See the identification note.
	bool isKnown() const;
	void setKnown();

	// Java (:150-182): the global handler's lifecycle and save block.
	static void initColors();
	static void clearColors();
	static void save(spd::Bundle& bundle);
	static void saveSelectively(spd::Bundle& bundle,
	                            const spd::ArrayList<spd::Ref<Item>>& items);
	static void restore(spd::Bundle& bundle);

	// Java (:404-412): the handler queries.
	static spd::HashSet<ItemStatusKey> getKnown();
	static spd::HashSet<ItemStatusKey> getUnknown();
	static bool allKnown();

	// Java (:367-375).
	Item& identify(bool byHero) override;

	// Java (:377-391).
	spd::String name() override;
	spd::String info() override;
	spd::String desc() override;

	// Java (:393-401).
	bool isIdentified() override;
	bool isUpgradable() override;

	// Java (:440-448).
	int value() override;
	int energyVal() override;

	// Java (:450-466): public static class PlaceHolder extends Potion.
	class PlaceHolder;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:288-306). LOUD STUB.
	void drink(actors::hero::Hero* hero);

	// Java (:415-417). LOUD STUB (ItemSprite colour picking).
	int splashColor();

	// Java (:419-438). LOUD STUB.
	void splash(int32_t cell);

	// Java (:138): protected String color;
	spd::String color;
	// Java (:141-143).
	float talentFactor = 1.0f;
	float talentChance = 1.0f;
	// Java (:192): protected boolean anonymous = false;
	bool anonymous = false;
};

// Java (:450-466). Out of line: a nested class cannot derive from its own
// enclosing class while that class is still being defined.
class Potion::PlaceHolder : public Potion {
public:
	PlaceHolder();

	// Java (:457-460). LOUD STUB: the exotic-potion mapping is unported.
	bool isSimilar(const Item& item) const override;

	// Java (:462-465).
	spd::String info() override;

	const char* javaClassName() const override;

	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
