// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfElements
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/rings/
//   RingOfElements.java (121 lines):
//
//   * the instance initializer (:43-46): buffClass = Resistance.class;
//   * RESIST_FACTOR and both elementalPowerMultiplier() overloads (:49-57);
//   * buff() (:59-62) and the nested Resistance RingBuff (:64);
//   * statsInfo() (:66-81) and upgradeStat1() (:83-87), on the real Messages
//     text layer and its DecimalFormat subset;
//   * RESISTS (:89-103): the Java HashSet<Class> becomes an ArrayList of JVM
//     binary names in Java's insertion order (the representation Buff's
//     resistances and AntiMagic::RESISTS already use -- there is no
//     std::hash<spd::String> in this tree), ending with AntiMagic's entries.
//     It is a function returning a function-local static, not a data member:
//     the list merges AntiMagic::RESISTS from another translation unit, and
//     C++ gives no cross-TU initialisation order (the same reason
//     ExoticPotion::regToExo is a function).
//   * resist() (:105-118);
//   * the class identity seams and SPD_REGISTER_CLASS for both classes.
//
// -fno-rtti REDUCTION for resist()'s `Class effect`: a Java Class is a JVM
// binary name here (Hero::glyphLevel's convention). `c.isAssignableFrom(effect)`
// needs class metadata the port does not have, so the name overload matches
// exactly, the documented reduction Char::resist(DamageSource) already applies
// to a bare class name. When the caller HAS the effect instance, the overload
// taking a Buff answers Java's question through isInstanceOf() instead (the
// same mirror question MagicImmune documents; identical for the concrete leaf
// classes RESISTS holds).
//
// NOT WIRED YET: Char::resist() (Char.cpp) still documents that it multiplies
// RingOfElements::resist back in "the day RingOfElements is ported". Char.cpp
// is another family's file, so that call site is left to its owner.
//
// ASSETS: icon = ItemSpriteSheet.Icons.RING_ELEMENTS (:44) is an unported asset
// id; icon keeps Item's default (the Dagger policy, Item.h).
#pragma once

#include <cstdint>

#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace rings {

class RingOfElements : public Ring {
public:
	const char* javaClassName() const override;

	// Java (:49).
	static constexpr float RESIST_FACTOR = 0.825f;

	// Java (:43-46): the instance initializer.
	RingOfElements();
	~RingOfElements() override = default;

	// Java (:51-53) / (:55-57): 'elemental' effects are 17.5% weaker per
	// level; the second overload is Java's Char form.
	static float elementalPowerMultiplier(int32_t bonus);
	static float elementalPowerMultiplier(actors::Char& target);

	// Java (:59-62).
	spd::Ref<Ring::RingBuff> buff() override;

	// Java (:66-81).
	spd::String statsInfo() override;

	// Java (:83-87).
	spd::String upgradeStat1(int32_t level) override;

	// Java (:89-103). Binary names, see the header note (a function, not a
	// field, for cross-TU initialisation safety).
	static const spd::ArrayList<spd::String>& RESISTS();

	// Java (:105-118). See the header note for the -fno-rtti reduction.
	static float resist(actors::Char& target, const char* effectClassName);
	static float resist(actors::Char& target,
	                    const actors::buffs::Buff& effect);

	// Java (:64): an empty RingBuff subclass.
	class Resistance : public Ring::RingBuff {
	public:
		const char* javaClassName() const override;
		static const messages::MessageClass* staticMessageClass();
		const messages::MessageClass* messageClass() const override;
		bool isInstanceOf(const char* javaClassName) const override;
	};

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace rings
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
