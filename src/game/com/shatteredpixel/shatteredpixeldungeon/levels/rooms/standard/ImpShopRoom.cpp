// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.ImpShopRoom
// (SPN v4.0.3). See ImpShopRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/ImpShopRoom.h"

#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace standard {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

using items::Heap;
using items::Item;

namespace {

// Java indexes level.map unchecked; a bad cell is an
// ArrayIndexOutOfBoundsException there, never undefined behaviour.
int32_t mapAt(const Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "ImpShopRoom: map index %d, map %d", cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

}  // namespace

// Java: @Override public int minWidth() { return 9; } (:46-48) and the three
// siblings (:51-61).
int ImpShopRoom::minWidth() const {
	return 9;
}

int ImpShopRoom::minHeight() const {
	return 9;
}

int ImpShopRoom::maxWidth() const {
	return 9;
}

int ImpShopRoom::maxHeight() const {
	return 9;
}

// Java: @Override public int maxConnections(int direction) { return 2; }
// (:63-66)
int ImpShopRoom::maxConnections(int direction) const {
	(void)direction;
	return 2;
}

// Java: @Override public void paint(Level level) (:68-75)
void ImpShopRoom::paint(Level& level) {
	(void)level;
	// Java's `itemsToSpawn == null` is the port's itemsGenerated_ flag.
	if (!itemsGenerated_) {
		itemsToSpawn = generateItems();
		itemsGenerated_ = true;
	}
}

// Java: @Override protected void placeShopkeeper(Level level) (:77-96)
void ImpShopRoom::placeShopkeeper(Level& level) {
	int pos = level.pointToCell(center());

	for (const Point& p : getPoints()) {
		if (mapAt(level, level.pointToCell(p)) == Terrain::PEDESTAL) {
			pos = level.pointToCell(p);
			break;
		}
	}

	// TODO(ImpShopkeeper): the NPC mob is not ported. Java:
	//   Mob shopkeeper = new ImpShopkeeper();
	//   shopkeeper.pos = pos;
	//   if (ShatteredPixelDungeon.scene() instanceof GameScene)
	//       GameScene.add(shopkeeper);
	//   else level.mobs.add(shopkeeper);
	// level.mobs is a HashSet<Ref<Mob>>, so the Java lines restore unchanged
	// once ImpShopkeeper lands. `pos` is computed above exactly like Java.
	(void)pos;
}

// Java: public void spawnShop(Level level) (:104-108)
void ImpShopRoom::spawnShop(Level& level) {
	impSpawned = true;
	placeShopkeeper(level);
	placeItems(level);
}

// Java: @Override protected void placeItems(Level level) (:110-126)
void ImpShopRoom::placeItems(Level& level) {
	spd::ArrayList<spd::Ref<Item>> existing;

	// Check if there are existing items and remove them.
	for (const spd::Ref<Heap>& h : level.heaps.valueList()) {
		if (inside(level.cellToPoint(h->pos))) {
			existing.addAll(h->items);
			level.heaps.remove(h->pos);
			// Java: if (h.sprite != null) h.sprite.kill();
			// TODO(ItemSprite): the sprite class is unported, and the field is
			// always null in the headless build.
		}
	}

	special::ShopRoom::placeItems(level);

	// Place any existing items below the room.
	if (!existing.isEmpty()) {
		const int pos = level.pointToCell(Point(left + 2, bottom + 2));
		for (const spd::Ref<Item>& i : existing) {
			// Java argument order: Random.Int(5) is drawn before drop().
			const int dropPos = pos + Random::Int(5);
			level.drop(i, dropPos);
		}
	}
}

// Java: public boolean shopSpawned() { return impSpawned; } (:128-130)
bool ImpShopRoom::shopSpawned() const {
	return impSpawned;
}

// Java: @Override public void storeInBundle(Bundle bundle) (:135-138)
void ImpShopRoom::storeInBundle(spd::Bundle& bundle) const {
	special::ShopRoom::storeInBundle(bundle);
	bundle.putBool(IMP, impSpawned);
	if (itemsGenerated_) {
		std::vector<spd::Bundlable*> collection;
		for (const spd::Ref<Item>& item : itemsToSpawn) {
			collection.push_back(item.get());
		}
		bundle.putCollection(ITEMS, collection);
	}
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:141-147)
void ImpShopRoom::restoreFromBundle(spd::Bundle& bundle) {
	special::ShopRoom::restoreFromBundle(bundle);
	impSpawned = bundle.getBoolean(IMP);
	if (bundle.contains(ITEMS)) {
		itemsToSpawn = spd::ArrayList<spd::Ref<Item>>();
		for (spd::Bundlable* b : bundle.getCollection(ITEMS)) {
			if (b == nullptr) {
				// Java's list may hold null, and new ArrayList(collection)
				// keeps it.
				itemsToSpawn.add(spd::Ref<Item>());
				continue;
			}
			// Java's unchecked cast `(Collection<Item>)`: every entry was
			// written by storeInBundle() from an Item list. With -fno-rtti
			// there is no general Item-subclass test to run here (Item has no
			// single registry name), so the cast is documented rather than
			// checked -- a corrupt save is the only way to mismatch it.
			itemsToSpawn.add(spd::Ref<Item>(static_cast<Item*>(b)));
		}
		itemsGenerated_ = true;
	}
}

// Java: @Override public void onLevelLoad(Level level) (:150-157)
void ImpShopRoom::onLevelLoad(Level& level) {
	special::ShopRoom::onLevelLoad(level);

	// Java: if (Imp.Quest.isCompleted() && Imp.Quest.earnedShop() &&
	//           !impSpawned) spawnShop(level);
	// TODO(Imp.Quest): the quest state is unported, and spawnShop() would hit
	// the unported shopkeeper/Level::drop anyway.
}

const char* ImpShopRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredImpShopRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.standard.ImpShopRoom",
	ImpShopRoom);

}  // namespace

}  // namespace standard
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
