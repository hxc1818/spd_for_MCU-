// Wave 51 lane C: quickslot placeholder and item-display wiring.
//
// WHAT THIS PINS
//  1. Item::setImage is the write half of Java's public `image` field:
//     image() reads the value back.
//  2. detach() on a stackable item at quantity 1 converts its quickslot entry
//     to the zero-quantity placeholder (Java:
//     Dungeon.quickslot.convertToPlaceholder(this)) before detachAll() removes
//     the item from its bag: the placeholder survives in the same slot, keeps
//     the item's class and level, and the item itself is gone from the bag.
//  3. Item::updateQuickslot() sets GameScene::updateItemDisplays, and
//     GameScene::update() consumes it -- before the hero guard, exactly like
//     Java (GameScene.updateItemDisplays is checked at the top of update()).
//  4. The use/upgrade paths (upgrade(), identify()) set the same flag.
//  5. A placeholder round-trips through storePlaceholders()/Bundle/
//     restorePlaceholders() into the same slot as a fresh object, and setSlot
//     keeps one item in one slot (Java's clearItem-first contract).
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <string>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/QuickSlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/VelvetPouch.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHealing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace items = game::items;
namespace scenes = game::scenes;

using game::Dungeon;
using game::QuickSlot;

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

// Java's public image field, read through image().
void testImageSetter() {
	const spd::Ref<items::Item> item = spd::makeRef<items::Item>();
	checkEq(item->image(), 0, "a fresh item has image 0");
	item->setImage(42);
	checkEq(item->image(), 42, "setImage is read back by image()");
	item->setImage(7);
	checkEq(item->image(), 7, "setImage overwrites the previous id");
}

// Java Item.detach: a stackable quantity-1 item leaves a placeholder behind.
void testDetachConvertsToPlaceholder() {
	Dungeon::quickslot.reset();

	const spd::Ref<items::potions::PotionOfHealing> potion =
		spd::makeRef<items::potions::PotionOfHealing>();
	potion->quantity(1);
	potion->level(3);
	const spd::Ref<items::bags::VelvetPouch> pouch =
		spd::makeRef<items::bags::VelvetPouch>();
	pouch->items.add(potion);

	Dungeon::quickslot.setSlot(2, potion);
	check(Dungeon::quickslot.getItem(2) == potion,
	      "the potion starts in its quickslot slot");

	// level() above already refreshed the displays; clear the flag so the
	// check below pins detach() itself.
	scenes::GameScene::updateItemDisplays = false;

	const spd::Ref<items::Item> detached = potion->detach(pouch.get());
	check(detached == potion, "detach returns the item");
	check(!pouch->items.contains(potion),
	      "detach removed the item from its bag");

	const spd::Ref<items::Item> placeholder = Dungeon::quickslot.getItem(2);
	check(placeholder != nullptr && placeholder != potion,
	      "the slotted item was replaced by a placeholder");
	check(Dungeon::quickslot.isPlaceholder(2),
	      "the slot now holds a placeholder");
	checkEq(placeholder != nullptr ? placeholder->quantity() : -1, 0,
	        "the placeholder has quantity 0");
	checkEq(placeholder != nullptr ? placeholder->level() : -1, 3,
	        "the placeholder kept the item's level");
	check(placeholder != nullptr && placeholder->isSimilar(*potion),
	      "the placeholder is the same class as the item");

	check(scenes::GameScene::updateItemDisplays,
	      "detach() flags the item displays");
}

// Java Item.updateQuickslot + GameScene.update's consumption, and the
// use/upgrade paths that call it.
void testUpdateItemDisplays() {
	scenes::GameScene::updateItemDisplays = false;
	check(!scenes::GameScene::updateItemDisplays, "the flag starts clear");

	items::Item::updateQuickslot();
	check(scenes::GameScene::updateItemDisplays,
	      "Item::updateQuickslot sets GameScene::updateItemDisplays");

	const spd::Ref<scenes::GameScene> scene =
		spd::makeRef<scenes::GameScene>();
	// Deliberately no active scene/hero/level: Java consumes the flag before
	// the hero guard, so the port must too.
	check(scenes::GameScene::scene == nullptr,
	      "no active GameScene is installed for this check");
	scene->update();
	check(!scenes::GameScene::updateItemDisplays,
	      "GameScene::update consumes the flag before its null guard");

	const spd::Ref<items::Item> item = spd::makeRef<items::Item>();
	item->upgrade();
	check(scenes::GameScene::updateItemDisplays,
	      "upgrade() (the use/equip tail) flags the item displays");
	scene->update();

	item->identify();
	check(scenes::GameScene::updateItemDisplays,
	      "identify() flags the item displays");
	scene->update();
	check(!scenes::GameScene::updateItemDisplays, "the flag is consumed again");
}

// setSlot's Java clear-first contract and the placeholder save round trip.
void testSetSlotAndRoundTrip() {
	// Java setSlot: clearItem(item) first, then slots[slot] = item.
	QuickSlot qs;
	const spd::Ref<items::Item> a = spd::makeRef<items::Item>();
	const spd::Ref<items::Item> b = spd::makeRef<items::Item>();
	qs.setSlot(1, a);
	qs.setSlot(4, a);
	check(qs.getItem(1) == nullptr,
	      "setSlot cleared the item's previous slot");
	check(qs.getItem(4) == a, "setSlot stored the item in the new slot");
	qs.setSlot(4, b);
	check(qs.getItem(4) == b, "setSlot overwrites the target slot");
	checkEq(qs.getSlot(a), -1, "the replaced item is no longer slotted");

	// The placeholder produced by convertToPlaceholder round-trips through
	// the save bundle and lands back in the same slot.
	Dungeon::quickslot.reset();
	const spd::Ref<items::potions::PotionOfHealing> potion =
		spd::makeRef<items::potions::PotionOfHealing>();
	potion->quantity(2);
	Dungeon::quickslot.setSlot(5, potion);
	Dungeon::quickslot.convertToPlaceholder(potion);
	check(Dungeon::quickslot.isPlaceholder(5),
	      "convertToPlaceholder left a placeholder");

	spd::Bundle bundle;
	Dungeon::quickslot.storePlaceholders(bundle);
	std::string bytes;
	check(bundle.write(bytes), "the placeholder bundle writes");
	spd::Bundle readBack;
	check(spd::Bundle::read(bytes, readBack), "the placeholder bundle reads");

	QuickSlot restored;
	restored.restorePlaceholders(readBack);
	check(restored.getItem(5) != nullptr,
	      "the placeholder is restored into its slot");
	check(restored.isPlaceholder(5),
	      "the restored entry is a placeholder");
	check(restored.getItem(5) != Dungeon::quickslot.getItem(5),
	      "the restore rebuilds the placeholder object");
	check(restored.getItem(5) != nullptr &&
	          restored.getItem(5)->isSimilar(*potion),
	      "the restored placeholder keeps the item's class");
	for (int32_t i = 0; i < QuickSlot::SIZE; ++i) {
		if (i != 5) {
			check(restored.getItem(i) == nullptr,
			      "an unsaved slot stays empty");
		}
	}

	Dungeon::quickslot.reset();
}

}  // namespace

int main() {
	testImageSetter();
	testDetachConvertsToPlaceholder();
	testUpdateItemDisplays();
	testSetSlotAndRoundTrip();

	if (g_failures == 0) {
		std::printf("test_wave51_quickslot: all %d checks passed\n",
		            g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave51_quickslot: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
