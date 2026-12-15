// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.
// SecretChestChasmRoom (SPN v4.0.3). See SecretChestChasmRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretChestChasmRoom.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/GoldenKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfLevitation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/Point.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace secret {

using spd::game::com::watabou::utils::Point;

using painters::Painter;

namespace {

// Java's repeated chest block (:67-68, :72-73, :77-78, :82-83):
//   Painter.set(level, p, Terrain.EMPTY_SP);
//   level.drop(Generator.randomUsingDefaults(), level.pointToCell(p)).type
//       = Heap.Type.LOCKED_CHEST;
//   if (level.heaps.get(level.pointToCell(p)) != null) chests++;
void placeLockedChest(Level& level, const Point& p, int& chests) {
	const int cell = level.pointToCell(p);
	const spd::Ref<items::Heap> heap =
		level.drop(items::Generator::randomUsingDefaults(), cell);
	if (heap == nullptr) {
		// Java: level.drop(...).type -> NullPointerException.
		spd::throwJavaException(
			"NullPointerException",
			"SecretChestChasmRoom::paint(): Level::drop returned null");
	}
	heap->type = items::Heap::Type::LOCKED_CHEST;
	if (level.heaps.get(cell) != nullptr) chests++;
}

// Java's repeated key block (:85-90, :92-97, :99-104, :106-111):
//   Painter.set(level, p, Terrain.EMPTY_SP);
//   if (chests > 0) { level.drop(new GoldenKey(Dungeon.depth),
//                                level.pointToCell(p)); chests--; }
void placeGoldenKey(Level& level, const Point& p, int& chests) {
	Painter::set(level, p, Terrain::EMPTY_SP);
	if (chests > 0) {
		level.drop(spd::makeRef<items::keys::GoldenKey>(Dungeon::depth),
		           level.pointToCell(p));
		chests--;
	}
}

}  // namespace

// Java: @Override public int minWidth() (:38-41)
int SecretChestChasmRoom::minWidth() const {
	return 8;
}

// Java: @Override public int maxWidth() (:43-46)
int SecretChestChasmRoom::maxWidth() const {
	return 9;
}

// Java: @Override public int minHeight() (:48-51)
int SecretChestChasmRoom::minHeight() const {
	return 8;
}

// Java: @Override public int maxHeight() (:53-56)
int SecretChestChasmRoom::maxHeight() const {
	return 9;
}

// Java: @Override public void paint(Level level) (:58-116)
void SecretChestChasmRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::CHASM);

	int chests = 0;

	Point p(left + 3, top + 3);
	Painter::set(level, p, Terrain::EMPTY_SP);
	placeLockedChest(level, p, chests);

	p.x = right - 3;
	Painter::set(level, p, Terrain::EMPTY_SP);
	placeLockedChest(level, p, chests);

	p.y = bottom - 3;
	Painter::set(level, p, Terrain::EMPTY_SP);
	placeLockedChest(level, p, chests);

	p.x = left + 3;
	Painter::set(level, p, Terrain::EMPTY_SP);
	placeLockedChest(level, p, chests);

	Point q(left + 1, top + 1);
	placeGoldenKey(level, q, chests);
	q.x = right - 1;
	placeGoldenKey(level, q, chests);
	q.y = bottom - 1;
	placeGoldenKey(level, q, chests);
	q.x = left + 1;
	placeGoldenKey(level, q, chests);

	level.addItemToSpawn(spd::makeRef<items::potions::PotionOfLevitation>());

	const spd::Ref<Door> entranceDoor = entrance();
	if (entranceDoor == nullptr) {
		// Java dereferences the null Door here.
		spd::throwJavaException(
			"NullPointerException",
			"SecretChestChasmRoom::paint(): no entrance Door connected");
	}
	entranceDoor->set(Door::Type::HIDDEN);
}

bool SecretChestChasmRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SecretRoom::isInstanceOf(javaClassName);
}

const char* SecretChestChasmRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredSecretChestChasmRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretChestChasmRoom",
	SecretChestChasmRoom);

}  // namespace

}  // namespace secret
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
