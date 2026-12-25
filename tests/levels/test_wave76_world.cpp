// Headless test for Wave 76's closed VaultLevel loot refusals.
//
// WHAT THIS PINS
//   * createConsumabe(tier) builds the four consumable tiers on first use and
//     pops one item per call; the first T0 item is the always-inserted
//     PotionOfHealing;
//   * createEquipment(tier) builds a six-item batch per tier (two melee
//     weapons, a missile, armor, a wand, a ring), returns them in that order
//     and marks each one identified/uncursed;
//   * all four tiers work, so every armor branch and weapon category runs.
//
// No gtest: plain checks, nonzero exit.

#include <cstdint>
#include <cstdio>
#include <set>
#include <string>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/VaultLevel.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace items = spdn::items;
namespace levels = spdn::levels;

int failures = 0;
int checks = 0;

void check(bool ok, const char* what) {
	++checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++failures;
	}
}

const char* const WEAPON =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";
const char* const ARMOR =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor";
const char* const WAND =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const RING =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring";
const char* const HEALING =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHealing";

void testConsumables() {
	levels::VaultLevel vault;

	const spd::Ref<items::Item> first = vault.createConsumabe(0);
	check(first != nullptr, "createConsumabe(0) returns an item");
	check(first != nullptr && first->isInstanceOf(HEALING),
	      "the first T0 consumable is the healing potion");

	for (int tier = 0; tier < 4; tier++) {
		for (int i = 0; i < 3; i++) {
			const spd::Ref<items::Item> item = vault.createConsumabe(tier);
			check(item != nullptr, "createConsumabe returns an item");
		}
	}
}

void testEquipment() {
	levels::VaultLevel vault;

	for (int tier = 0; tier < 4; tier++) {
		std::set<std::string> names;
		const spd::Ref<items::Item> weapon1 = vault.createEquipment(tier);
		const spd::Ref<items::Item> weapon2 = vault.createEquipment(tier);
		const spd::Ref<items::Item> missile = vault.createEquipment(tier);
		const spd::Ref<items::Item> armor = vault.createEquipment(tier);
		const spd::Ref<items::Item> wand = vault.createEquipment(tier);
		const spd::Ref<items::Item> ring = vault.createEquipment(tier);

		const spd::Ref<items::Item> batch[] = {weapon1, weapon2, missile,
		                                       armor,   wand,    ring};
		for (const spd::Ref<items::Item>& item : batch) {
			check(item != nullptr, "createEquipment returns an item");
			if (item == nullptr) continue;
			check(item->levelKnown && item->cursedKnown,
			      "createEquipment identifies the item");
			check(!item->cursed, "createEquipment clears the curse flag");
			names.insert(item->javaClassName());
		}
		// The two melee weapons may share a class at low tiers (Java allows
		// it); everything else in a batch is de-duplicated.
		check(names.size() >= 5, "a full batch is mostly distinct classes");

		check(weapon1 != nullptr && weapon1->isInstanceOf(WEAPON),
		      "the first batch item is a melee weapon");
		check(weapon2 != nullptr && weapon2->isInstanceOf(WEAPON),
		      "the second batch item is a melee weapon");
		check(missile != nullptr && missile->isInstanceOf(WEAPON),
		      "the third batch item is a missile weapon");
		check(armor != nullptr && armor->isInstanceOf(ARMOR),
		      "the fourth batch item is armor");
		check(wand != nullptr && wand->isInstanceOf(WAND),
		      "the fifth batch item is a wand");
		check(ring != nullptr && ring->isInstanceOf(RING),
		      "the sixth batch item is a ring");
	}
}

}  // namespace

int main() {
	(void)spd::registeredClassCount();
	items::Generator::fullReset();

	testConsumables();
	testEquipment();

	if (failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", failures, checks);
		return 1;
	}
	std::printf("wave76 world: all %d checks passed\n", checks);
	return 0;
}
