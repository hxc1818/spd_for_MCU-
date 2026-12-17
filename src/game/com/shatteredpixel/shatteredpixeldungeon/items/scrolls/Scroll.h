// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// Scroll (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   Scroll.java (373 lines)
// for the family base the generated scrolls build on:
//
//   * identity, stackable/default-action (:99-102), the rune field and the
//     talent factors (:90-97), actions() (:165-170), execute()'s structure
//     (:172-192), name()/info()/desc() (:239-253), isUpgradable()/
//     isIdentified() (:255-263) and value()/energyVal() (:277-285);
//   * the nested PlaceHolder (:287-306) -- defined out of line because C++
//     cannot derive a nested class from its still-incomplete enclosing class.
//
// WHAT IS A LOUD STUB:
//   * execute(READ) when MagicImmune/Blindness/UnstableSpellbook.bookRecharge
//     would matter: those classes are unported, so Char::buff() returns null
//     for their names and the normal path reaches doRead(); a non-null one
//     aborts. GLog is part of the same stub.
//   * doRead() (:194) -- abstract in Java; a loud stub here so generated
//     scrolls inherit it and document the omission instead of doing nothing.
//   * readAnimation() (:196-209) -- Invisibility.dispel, HeroSprite, Catalog
//     and Talent.
//   * PlaceHolder::isSimilar() -- the exotic-scroll mapping.
//
// IDENTIFICATION: Java keeps a global ItemStatusHandler (the known classes,
// their random rune and sprite id) behind initLabels()/clearLabels()/save()/
// saveSelectively()/restore() (:104-136). The port wires the real
// ItemStatusHandler (items/ItemStatusHandler.h) through those statics. Before
// the handler is initialised -- the tests and any caller that has not run
// Dungeon.init() -- isKnown()/setKnown() keep the pre-handler behaviour on a
// file-local set of known JVM binary names, so identification still works
// without the global table. The rune image asset id is unported either way
// (image_ keeps its base default, the Dagger policy).
//
// BUNDLE: Scroll adds no save keys of its own (Item's format is the whole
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
namespace scrolls {

class Scroll : public Item {
public:
	const char* javaClassName() const override;

public:
	// Java (:69).
	static constexpr const char* AC_READ = "READ";

	Scroll();
	~Scroll() override = default;

	// Java (:147-150). The image assignment is an unported asset id.
	void anonymize();

	// Java (:153-163). The handler branch is the identification seam (see the
	// header note); the handler==null branch is real.
	void reset() override;

	// Java (:165-170).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:172-192). LOUD STUB when an unported buff would matter.
	void execute(actors::hero::Hero* hero,
	             const spd::String& action) override;

	// Java (:194). Abstract in Java; a loud stub so the generated tail can
	// inherit it.
	virtual void doRead();

	// Java (:196-209). LOUD STUB.
	void readAnimation();

	// Java (:211-227). See the identification note.
	bool isKnown() const;
	void setKnown();

	// Java (:104-136): the global handler's lifecycle and save block.
	static void initLabels();
	static void clearLabels();
	static void save(spd::Bundle& bundle);
	static void saveSelectively(spd::Bundle& bundle,
	                            const spd::ArrayList<spd::Ref<Item>>& items);
	static void restore(spd::Bundle& bundle);

	// Java (:266-274): the handler queries.
	static spd::HashSet<ItemStatusKey> getKnown();
	static spd::HashSet<ItemStatusKey> getUnknown();
	static bool allKnown();

	// Java (:229-237).
	Item& identify(bool byHero) override;

	// Java (:239-253).
	spd::String name() override;
	spd::String info() override;
	spd::String desc() override;

	// Java (:255-263).
	bool isUpgradable() override;
	bool isIdentified() override;

	// Java (:277-285).
	int value() override;
	int energyVal() override;

	// Java (:287-306): public static class PlaceHolder extends Scroll.
	class PlaceHolder;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:71): protected static final float TIME_TO_READ = 1f;
	static constexpr float TIME_TO_READ = 1.0f;

	// Java (:92): protected String rune;
	spd::String rune;
	// Java (:146): protected boolean anonymous = false;
	bool anonymous = false;

public:
	// Java (:94-97): public float talentFactor/talentChance;
	float talentFactor = 1.0f;
	float talentChance = 1.0f;
};

// Java (:287-306). Out of line: a nested class cannot derive from its own
// enclosing class while that class is still being defined.
class Scroll::PlaceHolder : public Scroll {
public:
	PlaceHolder();

	// Java (:293-297). LOUD STUB: the exotic-scroll mapping is unported.
	bool isSimilar(const Item& item) const override;

	// Java (:299-301).
	void doRead() override;

	// Java (:302-305).
	spd::String info() override;

	const char* javaClassName() const override;

	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
