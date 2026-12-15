// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.CrystalVaultRoom
// (SPN v4.0.3). See CrystalVaultRoom.h for the scope and representation notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/CrystalVaultRoom.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mimic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/CrystalKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/IronKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace special {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

using painters::Painter;

using items::Generator;
using items::Item;

namespace {

const char* const kCrystalMimicName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalMimic";
const char* const kDewdropName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Dewdrop";

// Java dereferences entrance() directly (a null Door is an NPE there, and an
// empty connection map is a NoSuchElementException before that).
spd::Ref<Room::Door> entranceOrThrow(const SpecialRoom& room,
                                    const char* where) {
	const spd::Ref<Room::Door> door = room.entrance();
	if (door == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: no entrance Door connected (SpecialRoom::entrance)", where);
	}
	return door;
}

}  // namespace

CrystalVaultRoom::CrystalVaultRoom() {
	// Java: prizeClasses = new ArrayList<>(Arrays.asList(WAND, RING,
	// ARTIFACT)); (:102-105)
	prizeClasses.add(Generator::Category::WAND);
	prizeClasses.add(Generator::Category::RING);
	prizeClasses.add(Generator::Category::ARTIFACT);
}

// Java: @Override public int minHeight() { return 7; } (:48)
int CrystalVaultRoom::minHeight() const {
	return 7;
}
// Java: public int maxHeight() { return 7; } (:49)
int CrystalVaultRoom::maxHeight() const {
	return 7;
}
// Java: public int minWidth() { return 7; } (:50)
int CrystalVaultRoom::minWidth() const {
	return 7;
}
// Java: public int maxWidth() { return 7; } (:51)
int CrystalVaultRoom::maxWidth() const {
	return 7;
}

// Java: public void paint( Level level ) (:53-90)
void CrystalVaultRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY_SP);
	Painter::fill(level, *this, 2, Terrain::EMPTY);

	const int c = level.pointToCell(center());
	// Java: Random.shuffle(prizeClasses);
	Random::shuffle(prizeClasses.vec());

	const spd::Ref<Item> i1 = prize();
	const spd::Ref<Item> i2 = prize();

	int i1Pos;
	int i2Pos;
	const spd::Ref<Room::Door> entrance =
		entranceOrThrow(*this, "CrystalVaultRoom::paint");
	const int doorPos = level.pointToCell(*entrance);
	do {
		const int neighbourIdx =
			Random::Int(static_cast<int32_t>(spd::game::com::watabou::utils::
			                                     PathFinder::CIRCLE8.size()));
		i1Pos = c + spd::game::com::watabou::utils::PathFinder::CIRCLE8[
			static_cast<size_t>(neighbourIdx)];
		i2Pos = c + spd::game::com::watabou::utils::PathFinder::CIRCLE8[
			static_cast<size_t>((neighbourIdx + 4) % 8)];
	} while (level.adjacent(i1Pos, doorPos) || level.adjacent(i2Pos, doorPos));

	const spd::Ref<items::Heap> heap1 = level.drop(i1, i1Pos);
	if (heap1 == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"CrystalVaultRoom::paint: Level::drop returned null");
	}
	heap1->type = items::Heap::Type::CRYSTAL_CHEST;

	// Java: float altChance = 1/10f * RatSkull.exoticChanceMultiplier();
	// TODO(RatSkull, MimicTooth): the trinkets are unported. With none
	// equipped both multipliers are exactly 1.0f, which is the only
	// representable state; the formula and the dead branch stay verbatim.
	float altChance = 1 / 10.0f;
	if (altChance > 0.1f) altChance = (altChance + 0.1f) / 2.0f;  // rat skull is 1/2 as effective here
	// altChance *= MimicTooth.mimicChanceMultiplier(); // 1.0f without the tooth
	if (Random::Float() < altChance) {
		level.mobs.add(actors::mobs::Mimic::spawnAt(
			i2Pos, kCrystalMimicName, {i2}));
	} else {
		const spd::Ref<items::Heap> heap2 = level.drop(i2, i2Pos);
		if (heap2 == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"CrystalVaultRoom::paint: Level::drop returned null");
		}
		heap2->type = items::Heap::Type::CRYSTAL_CHEST;
	}
	Painter::set(level, i1Pos, Terrain::PEDESTAL);
	Painter::set(level, i2Pos, Terrain::PEDESTAL);

	level.addItemToSpawn(spd::makeRef<items::keys::CrystalKey>(Dungeon::depth));

	entrance->set(Door::Type::LOCKED);
	level.addItemToSpawn(spd::makeRef<items::keys::IronKey>(Dungeon::depth));
}

// Java: private Item prize() (:92-100)
spd::Ref<Item> CrystalVaultRoom::prize() {
	const Generator::Category cat = prizeClasses.remove(0);
	prizeClasses.add(cat);
	spd::Ref<Item> prize;
	do {
		prize = Generator::random(cat);
	} while (prize == nullptr ||
	         Challenges::isItemBlocked(prize->isInstanceOf(kDewdropName)));
	return prize;
}

bool CrystalVaultRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SpecialRoom::isInstanceOf(javaClassName);
}

const char* CrystalVaultRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"CrystalVaultRoom",
	CrystalVaultRoom);

}  // namespace

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
