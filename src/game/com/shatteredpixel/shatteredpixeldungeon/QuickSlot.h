// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.QuickSlot
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/QuickSlot.java
//   (159 lines)
//
// WHAT THIS IS: the six-slot shortcut bar. A slot holds an Item that also lives
// in the hero's inventory, with one exception: a stackable item that has been
// used up keeps a zero-quantity "placeholder" in the slot so the bar can put
// the item back when another one is collected (storePlaceholders()/
// restorePlaceholders() save exactly those).
//
// REPRESENTATION DECISIONS:
//  * Java `Item[] slots = new Item[SIZE]` -> std::array<spd::Ref<Item>, SIZE>.
//    Java Items are reference objects shared with the inventory, and the port
//    already models an item reference as spd::Ref<Item> (compat.h), so the array
//    stores the same references Java does. SIZE is a compile-time constant here
//    because the array is fixed-size; Java's `public static int SIZE` is never
//    assigned outside its declaration, so this is not observable.
//  * Java `Item == item` comparisons are reference identity. shared_ptr's
//    operator== is pointer identity, so getSlot()/contains() keep Java's exact
//    behaviour -- including Java's quirk that getSlot(null) finds the first
//    empty slot.
//  * Java `Boolean` returns -> bool (never null in this class).
//
// INDEX CHECKS: Java's array access throws ArrayIndexOutOfBoundsException, so
// the port calls spd::throwJavaException for an index outside [0, SIZE). Same
// for restorePlaceholders() when the placements array cannot cover every saved
// placeholder (Java would run off its end).
//
// No exceptions, no RTTI: the class is a plain value type with no Java
// superclass, and is not Bundlable (Java never stores a QuickSlot object; it
// stores only the placeholders).
#pragma once

#include <array>
#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace items {
class Item;
}  // namespace items

class QuickSlot {
public:
	// Java: public static int SIZE = 6; (:40) -- the UI caps the bar at six.
	static constexpr int32_t SIZE = 6;

	// direct array interaction methods, everything should build from these
	// methods (Java comment :44).

	// Java (:45-48): clearItem(item) first, so the same item is never in two
	// slots.
	void setSlot(int32_t slot, spd::Ref<items::Item> item);
	// Java (:50-52).
	void clearSlot(int32_t slot);
	// Java (:54-56): slots = new Item[SIZE].
	void reset();
	// Java (:58-60).
	spd::Ref<items::Item> getItem(int32_t slot) const;

	// utility methods, for easier use of the internal array (Java :62).

	// Java (:63-70): the first slot holding this exact reference, or -1.
	int32_t getSlot(const spd::Ref<items::Item>& item) const;
	// Java (:72-74): non-null and quantity == 0.
	bool isPlaceholder(int32_t slot) const;
	// Java (:76-78): non-null and quantity > 0.
	bool isNonePlaceholder(int32_t slot) const;
	// Java (:80-84).
	void clearItem(const spd::Ref<items::Item>& item);
	// Java (:86-88).
	bool contains(const spd::Ref<items::Item>& item) const;
	// Java (:90-96): every placeholder similar to `item` is replaced by it;
	// setSlot() first clears `item` from any other slot it occupies.
	void replacePlaceholder(const spd::Ref<items::Item>& item);
	// Java (:98-108): every slot holding `item` gets its zero-quantity
	// virtual() placeholder. No-op when the item is not slotted or when
	// virtualItem() returns null. A null item matches Java: it finds an empty
	// slot and then NPEs, unless all slots are full.
	void convertToPlaceholder(const spd::Ref<items::Item>& item);
	// Java (:110-119). Not in the brief's list, but part of the Java class:
	// returns an arbitrary non-placeholder slot, or null when there is none
	// (the port's Random::element documents null for an empty vector where
	// Java would throw).
	spd::Ref<items::Item> randomNonePlaceholder() const;

	// Java (:121-157). The save keys are private finals in Java and are kept
	// file-local in the .cpp, exactly like Item's.

	// Java (:130-142). Bundles every placeholder in slot order plus a boolean
	// array marking where each one was, because a Bundlable collection
	// preserves order but not index.
	void storePlaceholders(spd::Bundle& bundle) const;
	// Java (:144-157).
	void restorePlaceholders(spd::Bundle& bundle);

private:
	std::array<spd::Ref<items::Item>, SIZE> slots_{};
};

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
