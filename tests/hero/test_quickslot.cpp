// Unit tests for com.shatteredpixel.shatteredpixeldungeon.QuickSlot, the
// Dungeon::quickslot static and the SPDSettings::quickslotWaterskin seam.
//
// WHAT THIS PINS
//  1. SIZE = 6 and the all-null initial state, including Java's identity
//     quirk: getSlot(null)/contains(null) see the first empty slot.
//  2. setSlot/clearSlot/getItem/getSlot: reference identity, and setSlot's
//     clearItem() first step (one item never occupies two slots).
//  3. clearItem, placeholder predicates (quantity 0 vs > 0 vs empty slot).
//  4. replacePlaceholder only touches similar placeholders.
//  5. convertToPlaceholder swaps the slotted item for its zero-quantity
//     virtual() placeholder, preserving the level; absent/null-virtual no-ops.
//  6. reset() empties every slot and randomNonePlaceholder() picks only real
//     items (null when there are none).
//  7. storePlaceholders/restorePlaceholders: the two Java save keys, the
//     placements bitmap, and a round-trip that rebuilds fresh Item objects in
//     the saved slots.
//  8. Dungeon::quickslot is that same six-slot object, and
//     SPDSettings::quickslotWaterskin() defaults to true and remembers a set.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/QuickSlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace items = game::items;

using game::Dungeon;
using game::QuickSlot;
using game::SPDSettings;

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkEq(long long got, long long want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what, got,
		             want);
		++g_failures;
	}
}

spd::Ref<items::Item> makeItem(int32_t quantity) {
	const spd::Ref<items::Item> item = spd::makeRef<items::Item>();
	item->quantity(quantity);
	return item;
}

void testDefaults() {
	QuickSlot qs;
	checkEq(QuickSlot::SIZE, 6, "SIZE is 6");
	for (int32_t i = 0; i < QuickSlot::SIZE; ++i) {
		check(qs.getItem(i) == nullptr, "fresh slot is null");
		check(!qs.isPlaceholder(i), "fresh slot is not a placeholder");
		check(!qs.isNonePlaceholder(i), "fresh slot is not a real item");
	}
	// Java: getItem(i) == item with item == null matches the first empty slot.
	checkEq(qs.getSlot(nullptr), 0, "getSlot(null) finds first empty slot");
	check(qs.contains(nullptr), "contains(null) is true while a slot is empty");
	checkEq(qs.getSlot(makeItem(1)), -1, "getSlot(absent item) is -1");
}

void testSetAndClear() {
	QuickSlot qs;
	const spd::Ref<items::Item> a = makeItem(1);
	const spd::Ref<items::Item> b = makeItem(2);

	qs.setSlot(0, a);
	check(qs.getItem(0) == a, "setSlot stores the reference");
	checkEq(qs.getSlot(a), 0, "getSlot finds the reference");
	check(qs.contains(a), "contains the reference");
	check(!qs.contains(b), "does not contain an unrelated item");

	// setSlot clears the item from any other slot first.
	qs.setSlot(3, a);
	check(qs.getItem(0) == nullptr, "setSlot cleared the old slot");
	check(qs.getItem(3) == a, "setSlot stored in the new slot");
	checkEq(qs.getSlot(a), 3, "only one slot holds the item");

	qs.setSlot(2, b);
	qs.clearItem(a);
	check(qs.getItem(3) == nullptr, "clearItem cleared a's slot");
	check(qs.getItem(2) == b, "clearItem left b alone");
	check(!qs.contains(a), "a is gone");

	qs.clearSlot(2);
	check(qs.getItem(2) == nullptr, "clearSlot empties the slot");
}

void testPlaceholders() {
	QuickSlot qs;
	const spd::Ref<items::Item> placeholder = makeItem(0);
	const spd::Ref<items::Item> real = makeItem(4);

	check(!qs.isPlaceholder(0), "empty slot is not a placeholder");
	check(!qs.isNonePlaceholder(0), "empty slot is not a real item");

	qs.setSlot(1, placeholder);
	check(qs.isPlaceholder(1), "quantity 0 is a placeholder");
	check(!qs.isNonePlaceholder(1), "quantity 0 is not a real item");

	qs.setSlot(2, real);
	check(!qs.isPlaceholder(2), "quantity > 0 is not a placeholder");
	check(qs.isNonePlaceholder(2), "quantity > 0 is a real item");
}

void testReplacePlaceholder() {
	QuickSlot qs;
	const spd::Ref<items::Item> placeholder = makeItem(0);
	const spd::Ref<items::Item> real = makeItem(3);
	const spd::Ref<items::weapon::melee::Dagger> dagger =
		spd::makeRef<items::weapon::melee::Dagger>();
	dagger->quantity(0);

	qs.setSlot(1, placeholder);
	qs.setSlot(4, dagger);
	qs.replacePlaceholder(real);

	check(qs.getItem(1) == real, "similar placeholder was replaced");
	check(qs.getItem(4) == dagger, "different class placeholder untouched");
}

void testConvertToPlaceholder() {
	QuickSlot qs;
	const spd::Ref<items::Item> item = makeItem(2);
	item->level(3);
	const spd::Ref<items::Item> absent = makeItem(1);

	qs.setSlot(4, item);
	qs.convertToPlaceholder(absent);
	check(qs.getItem(4) == item, "absent item is a no-op");

	qs.convertToPlaceholder(item);
	check(qs.getItem(4) != item, "slotted item became a placeholder");
	check(qs.isPlaceholder(4), "converted slot is a placeholder");
	checkEq(qs.getItem(4)->quantity(), 0, "placeholder quantity is 0");
	checkEq(qs.getItem(4)->level(), 3, "placeholder kept the item level");
	check(qs.getItem(4)->isSimilar(*item), "placeholder is the same class");
}

void testResetAndRandom() {
	QuickSlot qs;
	qs.setSlot(0, makeItem(1));
	qs.setSlot(5, makeItem(0));
	check(qs.randomNonePlaceholder() != nullptr,
	      "randomNonePlaceholder picks a real item");
	checkEq(qs.randomNonePlaceholder()->quantity(), 1,
	        "randomNonePlaceholder never returns a placeholder");

	qs.reset();
	for (int32_t i = 0; i < QuickSlot::SIZE; ++i) {
		check(qs.getItem(i) == nullptr, "reset empties every slot");
	}
	check(qs.randomNonePlaceholder() == nullptr,
	      "randomNonePlaceholder is null when empty");

	qs.setSlot(2, makeItem(0));
	check(qs.randomNonePlaceholder() == nullptr,
	      "randomNonePlaceholder ignores placeholders");
}

void testStoreRestore() {
	QuickSlot qs;
	const spd::Ref<items::Item> p1 = makeItem(0);
	const spd::Ref<items::Item> p2 = makeItem(0);
	qs.setSlot(1, p1);
	qs.setSlot(3, makeItem(2));
	qs.setSlot(4, p2);

	spd::Bundle bundle;
	qs.storePlaceholders(bundle);
	check(bundle.contains("placeholders"), "save has placeholders key");
	check(bundle.contains("placements"), "save has placements key");
	const std::vector<bool> placements = bundle.getBooleanArray("placements");
	checkEq(static_cast<long long>(placements.size()), 6,
	        "placements covers all slots");
	check(placements[1] && placements[4], "placements marks the placeholders");
	check(!placements[0] && !placements[3], "placements leaves the rest false");

	// Round-trip through the JSON codec too: the collection entries are real
	// Bundlables, not pointers into the old objects.
	std::string bytes;
	check(bundle.write(bytes), "bundle writes");
	spd::Bundle readBack;
	check(spd::Bundle::read(bytes, readBack), "bundle reads back");

	QuickSlot restored;
	restored.restorePlaceholders(readBack);
	check(restored.getItem(1) != nullptr, "restored slot 1");
	check(restored.getItem(4) != nullptr, "restored slot 4");
	check(restored.getItem(0) == nullptr, "restored slot 0 stays empty");
	check(restored.getItem(3) == nullptr, "restored slot 3 stays empty");
	check(restored.isPlaceholder(1) && restored.isPlaceholder(4),
	      "restored entries are placeholders");
	check(restored.getItem(1) != p1, "restore rebuilds the Item object");

	// An empty save restores nothing and does not touch the slots.
	QuickSlot empty;
	const spd::Ref<items::Item> kept = makeItem(1);
	empty.setSlot(0, kept);
	spd::Bundle emptyBundle;
	empty.storePlaceholders(emptyBundle);
	empty.restorePlaceholders(emptyBundle);
	check(empty.getItem(0) == kept, "empty save leaves slots alone");
}

void testDungeonAndSettings() {
	Dungeon::quickslot.reset();
	const spd::Ref<items::Item> item = makeItem(1);
	Dungeon::quickslot.setSlot(5, item);
	check(Dungeon::quickslot.getItem(5) == item,
	      "Dungeon::quickslot is the shared six-slot bar");
	checkEq(Dungeon::quickslot.getSlot(item), 5, "Dungeon quickslot index");
	Dungeon::quickslot.reset();

	check(SPDSettings::quickslotWaterskin(),
	      "quickslotWaterskin defaults to true (Java's fallback)");
	SPDSettings::quickslotWaterskin(false);
	check(!SPDSettings::quickslotWaterskin(),
	      "quickslotWaterskin remembers false");
	SPDSettings::quickslotWaterskin(true);
	check(SPDSettings::quickslotWaterskin(), "quickslotWaterskin remembers true");
}

}  // namespace

int main() {
	testDefaults();
	testSetAndClear();
	testPlaceholders();
	testReplacePlaceholder();
	testConvertToPlaceholder();
	testResetAndRandom();
	testStoreRestore();
	testDungeonAndSettings();

	if (g_failures == 0) {
		std::printf("test_quickslot: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_quickslot: %d of %d checks FAILED\n", g_failures,
	             g_checks);
	return 1;
}
