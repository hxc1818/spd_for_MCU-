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
// SEAM -- IDENTIFICATION: Java keeps a global ItemStatusHandler (the known
// classes, their random rune and sprite id). ItemStatusHandler is not ported,
// so the port keeps the part isKnown()/setKnown() need: a file-local set of
// known JVM binary names (Java's handler.known, class-keyed so identifying one
// instance identifies the class, exactly like Java). The random rune
// assignment is unported, so reset() takes Java's handler==null branch:
// rune = "KAUNAN" and the KAUNAN image asset id stays omitted (image_ keeps
// its base default, the Dagger policy). initLabels()/clearLabels()/save()/
// restore() belong to that handler and are not ported: the label/known keys
// Java writes into the save bundle have no reader yet.
//
// BUNDLE: Scroll adds no save keys (Item's format is the whole item). The
// handler's own key block is the unported global state above.
#pragma once

#include <cstdint>

#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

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

	// Java (:211-227). See the identification seam.
	bool isKnown() const;
	void setKnown();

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
