// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.Bones
// (SPN v4.0.3). See Bones.h for the scope and the documented stubs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/Bones.h"

#include <algorithm>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ShatteredPixelDungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindofMisc.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/remains/RemainsItem.h"
#include "game/com/watabou/utils/FileUtils.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace {

const char* const kArtifact =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.Artifact";
const char* const kMissileWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"MissileWeapon";

}  // namespace

int Bones::depth = -1;
int Bones::branch = -1;
spd::Ref<items::Item> Bones::item;
std::optional<actors::hero::HeroClass> Bones::heroClass;

void Bones::leave() {
	// Remains usually drop on the floor the hero died on, but are capped at
	// five floors above the lowest depth reached (even when ascending).
	depth = std::max(Dungeon::depth, Statistics::deepestFloor - 5);
	branch = Dungeon::branch;

	// Daily runs do not interact with remains.
	if (Dungeon::daily) {
		depth = branch = -1;
		return;
	}

	if (Dungeon::hero == nullptr) {
		spd::throwJavaException("NullPointerException", "Bones::leave: hero");
	}
	item = pickItem(*Dungeon::hero);
	heroClass = Dungeon::hero->heroClass;

	spd::Bundle bundle;
	bundle.putInt(LEVEL, depth);
	bundle.putInt(BRANCH, branch);
	bundle.putBundlable(ITEM, item.get());
	if (heroClass.has_value()) {
		bundle.putEnum(HERO_CLASS, actors::hero::heroClassName(*heroClass));
	}

	// Java: try { FileUtils.bundleToFile(BONES_FILE, bundle); } catch
	// (IOException e) { ShatteredPixelDungeon.reportException(e); }
	if (!watabou::utils::FileUtils::bundleToFile(BONES_FILE, bundle)) {
		ShatteredPixelDungeon::reportException(
			"Bones::leave: could not write bones.dat");
	}
}

spd::Ref<items::Item> Bones::pickItem(actors::hero::Hero& hero) {
	spd::Ref<items::Item> picked;

	// Seeded runs don't leave items.
	if (!Dungeon::customSeedText.isEmpty()) {
		return nullptr;
	}

	if (spd::game::com::watabou::utils::Random::Int(3) != 0) {
		switch (spd::game::com::watabou::utils::Random::Int(7)) {
		case 0:
			picked = hero.belongings.weapon_;
			// If the hero has two weapons (champion), pick the stronger one.
			if (hero.belongings.secondWep_ != nullptr &&
			    (picked == nullptr ||
			     hero.belongings.secondWep_->trueLevel() >
				     picked->trueLevel())) {
				picked = hero.belongings.secondWep_;
			}
			break;
		case 1:
			picked = hero.belongings.armor_;
			break;
		case 2:
			picked = hero.belongings.artifact_;
			break;
		case 3:
			picked = hero.belongings.misc_;
			break;
		case 4:
			picked = hero.belongings.ring_;
			break;
		case 5:
		case 6:
			picked = Dungeon::quickslot.randomNonePlaceholder();
			break;
		}
		if (picked == nullptr || !picked->bones) {
			return pickItem(hero);
		}
	} else {
		items::bags::Bag::ItemIterator iterator =
			hero.belongings.backpack.iterator();
		spd::ArrayList<spd::Ref<items::Item>> items;
		while (iterator.hasNext()) {
			spd::Ref<items::Item> curItem = iterator.next();
			if (curItem->bones) {
				items.add(curItem);
			}
		}

		// If there are few items, there is an increasingly high chance of
		// leaving nothing.
		if (spd::game::com::watabou::utils::Random::Int(3) < items.size()) {
			picked = *spd::game::com::watabou::utils::Random::element(items.vec());
			if (picked->stackable) {
				picked->quantity(spd::game::com::watabou::utils::Random::NormalIntRange(
					1, (picked->quantity() + 1) / 2));
				if (picked->quantity() > 3) {
					picked->quantity(3);
				}
			}
		} else {
			picked = nullptr;
		}
	}

	return picked;
}

// Java's bones-file read (:160-178). Java's IOException path is false.
bool Bones::loadFromFile() {
	spd::Bundle bundle;
	if (!watabou::utils::FileUtils::bundleFromFile(BONES_FILE, bundle)) {
		return false;
	}

	depth = bundle.getInt(LEVEL);
	branch = bundle.getInt(BRANCH);
	if (depth > 0) {
		if (bundle.contains(ITEM)) {
			// Java's blind `(Item) bundle.get(ITEM)`: only Bones::leave writes
			// an Item here, so a mismatch is a corrupt save.
			item = spd::Ref<items::Item>(
				static_cast<items::Item*>(bundle.get(ITEM)));
		} else {
			item = nullptr;
		}
		if (bundle.contains(HERO_CLASS)) {
			heroClass = actors::hero::heroClassValueOf(
				bundle.getString(HERO_CLASS).c_str());
		} else {
			heroClass = std::nullopt;
		}
	}
	return true;
}

std::optional<spd::ArrayList<spd::Ref<items::Item>>> Bones::get() {
	// Daily runs do not interact with remains.
	if (Dungeon::daily) {
		return std::nullopt;
	}

	if (depth == -1) {
		// Java (:162-184): the first call reads bones.dat; an IOException is
		// Java's `return null`.
		if (!loadFromFile()) {
			return std::nullopt;
		}
		// Java: return get();
		return get();
	}

	if (!lootAtCurLevel()) {
		return std::nullopt;
	}

	// Java (:189-195): write the cleared bones bundle back before looting.
	spd::Bundle emptyBones;
	emptyBones.putInt(LEVEL, 0);
	if (!watabou::utils::FileUtils::bundleToFile(BONES_FILE, emptyBones)) {
		ShatteredPixelDungeon::reportException(
			"Bones::get: could not clear bones.dat");
	}

	// The in-memory remainder is shared with the Bundle seam below. It sets
	// depth = 0 after its own lootAtCurLevel() check, exactly like Java.
	spd::Bundle ignoredBundle;
	return get(ignoredBundle);
}

std::optional<spd::ArrayList<spd::Ref<items::Item>>> Bones::get(
	spd::Bundle& bonesOut) {
	if (Dungeon::daily) {
		return std::nullopt;
	}
	if (depth == -1) {
		// Same file read as get(): this seam also works on a fresh process
		// now that FileUtils is real.
		if (!loadFromFile()) {
			return std::nullopt;
		}
	}
	if (!lootAtCurLevel()) {
		return std::nullopt;
	}

	// Java: emptyBones.put(LEVEL, 0); FileUtils.bundleToFile(...);
	bonesOut.putInt(LEVEL, 0);
	depth = 0;

	// Challenged or seeded runs don't get items from prior runs.
	if (Dungeon::challenges != 0 || !Dungeon::customSeedText.isEmpty()) {
		item = nullptr;
	}

	// Enforce artifact uniqueness.
	if (item != nullptr && item->isInstanceOf(kArtifact)) {
		const spd::Class* cls = spd::findClass(item->javaClassName());
		if (cls == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Bones::get: artifact class %s is not registered",
				item->javaClassName());
		}
		if (items::Generator::removeArtifact(cls)) {
			// Generates a new artifact of the same type, always +0.
			spd::Ref<items::Item> artifact(
				static_cast<items::Item*>(spd::newInstance(cls->name)));
			if (artifact != nullptr) {
				artifact->cursed = true;
				artifact->cursedKnown = true;
			}
			item = artifact;
		} else {
			item = spd::makeRef<items::Gold>(item->value());
		}
	}

	if (item != nullptr) {
		if (item->isUpgradable() && !item->isInstanceOf(kMissileWeapon)) {
			item->cursed = true;
			item->cursedKnown = true;
		}
		if (item->isUpgradable()) {
			// Caps at +3.
			if (item->level() > 3) {
				item->degrade(item->level() - 3);
			}
			// Thrown weapons are always IDed, otherwise set unknown.
			item->levelKnown = item->isInstanceOf(kMissileWeapon);
		}
		item->reset();
	}

	spd::ArrayList<spd::Ref<items::Item>> result;

	if (heroClass.has_value()) {
		result.add(items::remains::RemainsItem::get(*heroClass));
		if (Dungeon::bossLevel()) {
			Statistics::qualifiedForBossRemainsBadge = true;
		}
	}

	if (item != nullptr) {
		result.add(item);
	}

	if (result.isEmpty()) {
		return std::nullopt;
	}
	return result;
}

bool Bones::lootAtCurLevel() {
	if (branch == Dungeon::branch) {
		if (branch == 0) {
			// Always match depth exactly for the main path.
			return depth == Dungeon::depth;
		} else if (branch == 1) {
			// Just match the region for quest sub-floors.
			return depth / 5 == Dungeon::depth / 5;
		}
	}
	return false;
}

void Bones::setLevelForTest(int newDepth, int newBranch) {
	depth = newDepth;
	branch = newBranch;
}

int Bones::depthForTest() {
	return depth;
}

int Bones::branchForTest() {
	return branch;
}

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
