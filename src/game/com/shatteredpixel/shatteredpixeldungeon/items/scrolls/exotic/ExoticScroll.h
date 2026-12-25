// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.
// ExoticScroll (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   exotic/ExoticScroll.java (151 lines)
// for the exotic-scroll family base:
//
//   * the two LinkedHashMaps regToExo/exoToReg (:47-85): Java's 12
//     regular<->exotic pairs in Java's insertion order;
//   * isKnown()/setKnown() (:87-98) over the regular counterpart;
//   * reset() (:100-107) -- only the super.reset() part is representable, the
//     handler branch is the identification seam Scroll.h documents;
//   * value()/energyVal() (:109-119): the regular counterpart's value plus
//     30/6, times quantity.
//
// CLASS IDENTITY: C++ has no Class objects and the port builds with -fno-rtti,
// so a class is its JVM binary name (see Item.h). Java's Class-keyed maps are
// therefore name -> name maps here; the names and their insertion order are
// Java's exactly. A lookup that has no entry returns nullptr, Java's null.
//
// WHAT IS A LOUD REFUSAL (never a silent wrong mapping):
//   * isKnown()/setKnown()/value()/energyVal() must instantiate the regular
//     counterpart through the class registry. A regular scroll with no C++
//     port yet (ScrollOfRecharging and ScrollOfTransmutation today) aborts
//     inside the registry's unportedClass() stub, which names the Java class.
//     An exotic scroll that is not a key of exoToReg aborts here.
//   * reset()'s handler branch: ItemStatusHandler's random rune labels are
//     unported (see Scroll.h), so rune keeps Scroll's "KAUNAN".
//   * the nested ScrollToExotic (:121-150): it extends Recipe, and Recipe/the
//     alchemy system is unported, so it is not ported here. Its two maps are
//     the ones above; testIngredients()/cost()/brew()/sampleOutput() arrive
//     with Recipe.
//
// NON-VIRTUAL BASE METHODS: Java overrides isKnown()/setKnown(), but the frozen
// C++ Scroll API declares both non-virtual. ExoticScroll declares them again
// (shadows, like Char::spend / Mob::fixTime, see docs/HANDOVER.md). A call
// through a Scroll* -- including Scroll's own name()/info()/desc()/
// isIdentified()/identify() internally -- binds to Scroll::isKnown() and so
// sees the EXOTIC class's own known flag, not the regular counterpart's. Call
// ExoticScroll::isKnown()/setKnown() directly on an ExoticScroll to get Java's
// dynamic dispatch.
//
// BUNDLE: ExoticScroll adds no save keys (Item's format is the whole item).
#pragma once

#include <string>

#include "compat/java_map.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/Scroll.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {
namespace exotic {

class ExoticScroll : public Scroll {
public:
	const char* javaClassName() const override;

	// Java (:47-48). LinkedHashMap<Class, Class>; the port's key is the JVM
	// binary name (see the header note). std::string because the port's
	// LinkedHashMap is std::hash-based, not spd::String.
	using ClassMap = spd::LinkedHashMap<std::string, std::string>;
	static const ClassMap& regToExo();
	static const ClassMap& exoToReg();

	ExoticScroll();
	~ExoticScroll() override = default;

	// Java (:87-90). SHADOW of Scroll::isKnown() (non-virtual in the frozen
	// base API, see the header note).
	bool isKnown() const;

	// Java (:92-98). SHADOW of Scroll::setKnown().
	void setKnown();

	// Java (:100-107).
	void reset() override;

	// Java (:507-509): equivalent regular scroll sprite + 16 (next row down).
	int32_t image() const override;

	spd::String name() override;

	// Java (:109-113): (regular.value() + 30) * quantity.
	int value() override;

	// Java (:115-119): (regular.energyVal() + 6) * quantity.
	int energyVal() override;

	// Java: regToExo.get(cls) / exoToReg.get(cls). nullptr is Java's null
	// (also for a null key, as HashMap.get(null) is null). The returned name
	// points into the static map and outlives every caller.
	static const char* exoticFor(const char* regularName);
	static const char* regularFor(const char* exoticName);

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace exotic
}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
