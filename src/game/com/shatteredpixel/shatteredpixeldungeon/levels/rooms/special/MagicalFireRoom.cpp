// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special.MagicalFireRoom
// (SPN v4.0.3). See MagicalFireRoom.h for the scope and representation notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/MagicalFireRoom.h"

#include <cstdint>
#include <cstring>
#include <memory>
#include <type_traits>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blizzard.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Freezing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Honeypot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfFrost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/generated_standard_rooms.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/BArray.h"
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

const char* const kEternalFireName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"MagicalFireRoom$EternalFire";
const char* const kFreezingName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Freezing";
const char* const kBlizzardName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blizzard";
const char* const kFireName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kBurningName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";

// Messages class chain:
// EternalFire -> Blob -> Actor -> java.lang.Object.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kActorClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObjectClass};
const messages::MessageClass kBlobClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob",
	&kActorClass};
const messages::MessageClass kEternalFireClass{kEternalFireName, &kBlobClass};

// Java dereferences Dungeon.level directly (NPE when null); keep it loud.
Level& levelOrThrow(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes int[] unchecked and throws ArrayIndexOutOfBoundsException;
// std::vector would be undefined behaviour.
int32_t javaGet(const std::vector<int32_t>& a, int32_t i, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)];
}

void javaSet(std::vector<int32_t>& a, int32_t i, int32_t value,
             const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	a[static_cast<size_t>(i)] = value;
}

// Java boolean[] access with the same bounds contract.
bool boolAt(const spd::game::com::watabou::utils::BoolArray& a, int32_t i,
            const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)] != 0;
}

uint8_t& boolRef(spd::game::com::watabou::utils::BoolArray& a, int32_t i,
                 const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)];
}

// Java int[] access for Level.map.
int32_t mapAt(const Level& level, int32_t cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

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

const spd::Class* classOrThrow(const char* javaName, const char* where) {
	const spd::Class* const cls = spd::findClass(javaName);
	if (cls == nullptr) {
		// Java's class literal always resolves; a missing registry entry is a
		// port wiring bug, not game data.
		spd::throwJavaException(
			"NullPointerException", "%s: class %s is not in the save registry",
			where, javaName);
	}
	return cls;
}

// Java's `(T)level.blobs.get(T.class)` with the unchecked cast made checked:
// isInstanceOf first, then share the object (no RTTI, no double ownership).
template <class T>
spd::Ref<T> blobOrNull(Level& level, const char* javaName, const char* where) {
	static_assert(std::is_base_of<actors::blobs::Blob, T>::value,
	              "blobOrNull: T must extend Blob");
	const spd::Class* const cls = classOrThrow(javaName, where);
	const spd::Ref<actors::blobs::Blob> blob = level.blobs.get(cls);
	if (blob == nullptr) {
		return nullptr;
	}
	if (!blob->isInstanceOf(javaName)) {
		spd::throwJavaException("ClassCastException",
		                        "%s: registry entry %s holds %s", where,
		                        javaName, blob->javaClassName());
	}
	return std::static_pointer_cast<T>(blob);
}

}  // namespace

// ---------------------------------------------------------------------------
// The room
// ---------------------------------------------------------------------------

// Java: @Override public int minWidth() { return 7; } (:52-53)
int MagicalFireRoom::minWidth() const {
	return 7;
}

// Java: public int minHeight() { return 7; } (:54)
int MagicalFireRoom::minHeight() const {
	return 7;
}

// Java: @Override public void paint(Level level) (:56-114)
void MagicalFireRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	const spd::Ref<Room::Door> door =
		entranceOrThrow(*this, "MagicalFireRoom::paint");
	door->set(Door::Type::REGULAR);

	const spd::Class* const eternalFireClass =
		classOrThrow(kEternalFireName, "MagicalFireRoom::paint");

	Point firePos = center();
	// Java: Room behindFire = new EmptyRoom(); -- one size-category draw.
	standard::EmptyRoom behindFire;

	if (door->x == left || door->x == right) {
		firePos.y = top + 1;
		while (firePos.y != bottom) {
			// Java: Blob.seed(level.pointToCell(firePos), 1,
			//       EternalFire.class, level);
			actors::blobs::Blob::seed(level.pointToCell(firePos), 1,
			                         eternalFireClass, level);
			Painter::set(level, firePos, Terrain::EMPTY_SP);
			firePos.y++;
		}
		if (door->x == left) {
			behindFire.set(firePos.x + 1, top + 1, right - 1, bottom - 1);
		} else {
			behindFire.set(left + 1, top + 1, firePos.x - 1, bottom - 1);
		}
	} else {
		firePos.x = left + 1;
		while (firePos.x != right) {
			actors::blobs::Blob::seed(level.pointToCell(firePos), 1,
			                         eternalFireClass, level);
			Painter::set(level, firePos, Terrain::EMPTY_SP);
			firePos.x++;
		}
		if (door->y == top) {
			behindFire.set(left + 1, firePos.y + 1, right - 1, bottom - 1);
		} else {
			behindFire.set(left + 1, top + 1, right - 1, firePos.y - 1);
		}
	}

	Painter::fill(level, behindFire, Terrain::EMPTY_SP);

	bool honeyPot = Random::Int(2) == 0;

	const int n = Random::IntRange(3, 4);

	for (int i = 0; i < n; i++) {
		int pos;
		do {
			pos = level.pointToCell(behindFire.random(0));
		} while (level.heaps.get(pos) != nullptr);
		if (honeyPot) {
			level.drop(spd::makeRef<items::Honeypot>(), pos);
			honeyPot = false;
		} else {
			level.drop(prize(level), pos);
		}
	}

	level.addItemToSpawn(spd::makeRef<items::potions::PotionOfFrost>());
}

// Java: private static Item prize( Level level ) (:116-130)
spd::Ref<Item> MagicalFireRoom::prize(Level& level) {
	if (Random::Int(3) != 0) {
		const spd::Ref<Item> prize = level.findPrizeItem();
		if (prize != nullptr) {
			return prize;
		}
	}

	Generator::Category cats[4] = {
		Generator::Category::POTION, Generator::Category::SCROLL,
		Generator::Category::FOOD, Generator::Category::GOLD};
	return Generator::random(Random::oneOf(cats, 4));
}

// Java: @Override public boolean canPlaceGrass(Point p) (:132-135)
bool MagicalFireRoom::canPlaceGrass(const Point& p) const {
	(void)p;
	return false;
}

// Java: @Override public boolean canPlaceCharacter(Point p, Level l)
// (:137-154)
bool MagicalFireRoom::canPlaceCharacter(const Point& p, Level& l) const {
	const spd::Class* const fireClass =
		classOrThrow(kEternalFireName, "MagicalFireRoom::canPlaceCharacter");
	const spd::Ref<actors::blobs::Blob> fire = l.blobs.get(fireClass);

	// disallow placing on special tiles or next to fire if fire is present.
	// note that this is slightly brittle, assumes the fire is either all
	// there or totally gone
	if (fire != nullptr && fire->volume > 0) {
		const int cell = l.pointToCell(p);
		if (mapAt(l, cell, "MagicalFireRoom::canPlaceCharacter") ==
		    Terrain::EMPTY_SP) {
			return false;
		}

		if (javaGet(fire->cur, cell, "MagicalFireRoom::canPlaceCharacter") > 0) {
			return false;
		}
		for (const int32_t i :
		     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS4) {
			if (javaGet(fire->cur, cell + i,
			            "MagicalFireRoom::canPlaceCharacter") > 0) {
				return false;
			}
		}
	}

	return Room::canPlaceCharacter(p, l);
}

bool MagicalFireRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SpecialRoom::isInstanceOf(javaClassName);
}

const char* MagicalFireRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// ---------------------------------------------------------------------------
// EternalFire (:156-287)
// ---------------------------------------------------------------------------

// Java: @Override protected void evolve() (:158-239)
void MagicalFireRoom::EternalFire::evolve() {
	const char* const where = "MagicalFireRoom$EternalFire::evolve";
	Level& l = levelOrThrow(where);

	const spd::Ref<actors::blobs::Freezing> freeze =
		blobOrNull<actors::blobs::Freezing>(l, kFreezingName, where);
	const spd::Ref<actors::blobs::Blizzard> bliz =
		blobOrNull<actors::blobs::Blizzard>(l, kBlizzardName, where);
	const spd::Ref<actors::blobs::Fire> fire =
		blobOrNull<actors::blobs::Fire>(l, kFireName, where);

	// if any part of the fire is cleared, cleanse the whole thing
	// Note that this is a bit brittle atm, it assumes only one group of
	// eternal fire per floor
	bool clearAll = false;

	const int width = l.width();
	for (int i = area.left - 1; i <= area.right; i++) {
		for (int j = area.top - 1; j <= area.bottom; j++) {
			const int cell = i + j * width;

			if (javaGet(cur, cell, where) > 0) {
				// evaporates in the presence of water, frost, or blizzard
				// this blob is not considered interchangeable with fire, so
				// those blobs do not interact with it otherwise
				// potion of purity can cleanse it though
				if (boolAt(l.water, cell, where)) {
					javaSet(cur, cell, 0, where);
					clearAll = true;
				}
				// overrides fire
				if (fire != nullptr && fire->volume > 0 &&
				    javaGet(fire->cur, cell, where) > 0) {
					fire->clear(cell);
				}

				// clears itself if there is frost/blizzard on or next to it
				for (const int32_t k :
				     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS9) {
					if (freeze != nullptr && freeze->volume > 0 &&
					    javaGet(freeze->cur, cell + k, where) > 0) {
						freeze->clear(cell);
						javaSet(cur, cell, 0, where);
						clearAll = true;
					}
					if (bliz != nullptr && bliz->volume > 0 &&
					    javaGet(bliz->cur, cell + k, where) > 0) {
						bliz->clear(cell);
						javaSet(cur, cell, 0, where);
						clearAll = true;
					}
				}
			}

			if (javaGet(cur, cell, where) > 0 ||
			    javaGet(cur, cell - 1, where) > 0 ||
			    javaGet(cur, cell + 1, where) > 0 ||
			    javaGet(cur, cell - width, where) > 0 ||
			    javaGet(cur, cell + width, where) > 0) {
				// spread fire to nearby flammable cells
				if (boolAt(l.flamable, cell, where) &&
				    (fire == nullptr || fire->volume == 0 ||
				     javaGet(fire->cur, cell, where) == 0)) {
					// Java: GameScene.add(Blob.seed(cell, 4, Fire.class));
					const spd::Class* const fireClass =
						classOrThrow(kFireName, where);
					actors::blobs::Blob::seed(cell, 4, fireClass);
					// TODO(GameScene.add): the scene has no add() in the
					// headless port; the blob is already seeded in
					// level.blobs.
				}

				// ignite adjacent chars
				actors::Char* const ch = actors::Actor::findChar(cell);
				if (ch != nullptr &&
				    !ch->isImmune(actors::Char::DamageSource(kEternalFireName))) {
					const spd::Ref<actors::buffs::Burning> burning =
						actors::buffs::Buff::affect<actors::buffs::Burning>(
							ch->shared_from_this(), kBurningName);
					if (burning != nullptr) {
						burning->reignite(*ch, 4.0f);
					}
				}

				// burn adjacent heaps, but only on outside and non-water
				// cells
				const spd::Ref<items::Heap> heap = l.heaps.get(cell);
				if (heap != nullptr &&
				    mapAt(l, cell, where) != Terrain::EMPTY_SP &&
				    mapAt(l, cell, where) != Terrain::WATER) {
					heap->burn();
				}
			}

			const int32_t value = javaGet(cur, cell, where);
			javaSet(off, cell, value, where);
			volume += value;
		}
	}

	if (clearAll) {
		fullyClear();
	}
}

// Java: @Override public void seed(Level level, int cell, int amount)
// (:242-245)
void MagicalFireRoom::EternalFire::seed(Level& level, int32_t cell,
                                       int32_t amount) {
	Blob::seed(level, cell, amount);
	level.updateCellFlags(cell);
}

// Java: @Override public void clear(int cell) (:247-252)
void MagicalFireRoom::EternalFire::clear(int32_t cell) {
	if (volume > 0 &&
	    javaGet(cur, cell, "MagicalFireRoom$EternalFire::clear") > 0) {
		fullyClear();
	}
}

// Java: @Override public void fullyClear() (:254-258)
void MagicalFireRoom::EternalFire::fullyClear() {
	Blob::fullyClear();
	levelOrThrow("MagicalFireRoom$EternalFire::fullyClear").buildFlagMaps();
}

// Java: @Override public void use( BlobEmitter emitter ) (:260-264)
void MagicalFireRoom::EternalFire::use(effects::BlobEmitter* emitter) {
	Blob::use(emitter);
	if (emitter == nullptr) {
		// Java NPEs at emitter.pour.
		spd::throwJavaException(
			"NullPointerException",
			"MagicalFireRoom$EternalFire::use: emitter is null");
	}
	// TODO(ElmoParticle): BlobEmitter::pour and ElmoParticle.FACTORY are not
	// ported. Java: emitter.pour( ElmoParticle.FACTORY, 0.02f );
	spd::throwJavaException(
		"UnsupportedOperationException",
		"MagicalFireRoom$EternalFire::use: effects.BlobEmitter::pour and "
		"effects.particles.ElmoParticle are not ported");
}

// Java: @Override public String tileDesc() (:266-269)
spd::String MagicalFireRoom::EternalFire::tileDesc() {
	return messages::Messages::get(&kEternalFireClass, "desc");
}

// Java: @Override public void onBuildFlagMaps( Level l ) (:271-278)
void MagicalFireRoom::EternalFire::onBuildFlagMaps(Level& l) {
	if (volume > 0) {
		for (int i = 0; i < l.length(); i++) {
			onUpdateCellFlags(l, i);
		}
	}
}

// Java: @Override public void onUpdateCellFlags(Level l, int cell) (:280-286)
void MagicalFireRoom::EternalFire::onUpdateCellFlags(Level& l, int32_t cell) {
	const char* const where =
		"MagicalFireRoom$EternalFire::onUpdateCellFlags";
	if (volume > 0 && javaGet(cur, cell, where) > 0) {
		boolRef(l.passable, cell, where) = 0;
		boolRef(l.avoid, cell, where) = 0;
	}
}

const char* MagicalFireRoom::EternalFire::javaClassName() const {
	return kEternalFireName;
}

bool MagicalFireRoom::EternalFire::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kEternalFireName) == 0 ||
	       Blob::isInstanceOf(javaClassName);
}

// The generated registry drops its unportedClass() stub for these names when
// these registrations exist (tools/gen_class_registry.py). The names are
// LITERALS on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"MagicalFireRoom",
	MagicalFireRoom);

const bool kRegisteredEternalFire = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"MagicalFireRoom$EternalFire",
	MagicalFireRoom::EternalFire);

}  // namespace

}  // namespace special
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
