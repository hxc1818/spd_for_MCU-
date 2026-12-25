// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.ExoticPotion
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   exotic/ExoticPotion.java (155 lines)
// for the family base every exotic potion builds on:
//
//   * the class identity chain ExoticPotion -> Potion -> Item and its
//     registration (SPD_REGISTER_CLASS), so a save restores it by binary name;
//   * the two class maps regToExo/exoToReg (:50-51, filled at :52-89);
//   * isKnown()/setKnown() (:91-102), which read and write the REGULAR potion's
//     known state;
//   * reset() (:104-111), value() (:113-117) and energyVal() (:119-123).
//
// CLASS KEYS: Java keys the maps by Class objects. With -fno-rtti the port's
// class identity is the JVM binary name (the same identity Item::isInstanceOf
// and Potion's identification seam use), so the maps are
// LinkedHashMap<std::string, std::string>: regular binary name -> exotic
// binary name, and the reverse. The MAPPING itself is fully representable even
// when the potion classes are not ported. An operation that needs an INSTANCE
// of the regular potion goes through the class registry, which aborts loudly
// for an unported class -- never a silent wrong mapping.
//
// SHADOWING, NOT OVERRIDING (docs/HANDOVER.md, known risk 3): Java overrides
// Potion.isKnown()/setKnown(). The ported Potion declares both non-virtual, so
// these are shadowing members: called on an ExoticPotion (or a reference to
// one) they behave exactly like Java; called through a Potion& they would not.
// The frozen Potion API is not changed. The same C++/Java difference applies to
// Potion's own identify()/name()/info()/desc()/isIdentified()/defaultAction(),
// whose bodies call Potion::isKnown() non-virtually.
//
// WHAT IS NOT PORTED -- guarded, never faked:
//   * the instance initializer (:46-48): the sprite is an unported asset id.
//   * reset()'s handler branch (:107-110): ItemStatusHandler (the random
//     colour, label and image) is unported; Potion::reset() already takes
//     Java's handler==null branch (see Potion.h's identification seam).
//   * the nested PotionToExotic recipe (:125-154): items.Recipe is unported,
//     so there is no C++ base to derive from.
//
// BUNDLE: ExoticPotion adds no save keys (Item's format is the whole item).
#pragma once

#include <string>

#include "compat/java_map.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {
namespace exotic {

class ExoticPotion : public Potion {
public:
	const char* javaClassName() const override;

	// Java's instance initializer (:46-48) only assigns the unported sprite;
	// Potion's constructor does the rest.
	ExoticPotion();
	~ExoticPotion() override = default;

	// Java (:91-94). SHADOW of Potion::isKnown (non-virtual base; see the
	// header note). Reads the mapped regular potion's known state.
	bool isKnown() const;

	// Java (:96-102). SHADOW of Potion::setKnown. Marks the mapped regular
	// potion known.
	void setKnown();

	// Java (:104-111).
	void reset() override;

	// Java (:507-509): equivalent regular potion sprite + 16 (next row down).
	int32_t image() const override;

	spd::String name() override;

	// Java (:113-117): (regular.value() + 20) * quantity.
	int value() override;

	// Java (:119-123): (regular.energyVal() + 4) * quantity.
	int energyVal() override;

	// Java (:50-51). The port's Class identity is the JVM binary name.
	// Insertion order is Java's static-block order (:52-89).
	static const spd::LinkedHashMap<std::string, std::string>& regToExo();
	static const spd::LinkedHashMap<std::string, std::string>& exoToReg();

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace exotic
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
