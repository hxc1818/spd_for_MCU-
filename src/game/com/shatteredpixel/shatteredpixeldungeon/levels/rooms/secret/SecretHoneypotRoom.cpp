// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.
// SecretHoneypotRoom (SPN v4.0.3). See SecretHoneypotRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretHoneypotRoom.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Bee.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Honeypot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Bomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {
namespace rooms {
namespace secret {

using spd::game::com::watabou::utils::Point;
using spd::game::com::watabou::utils::Random;

using painters::Painter;

// Java: @Override public void paint(Level level) (:36-62)
void SecretHoneypotRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY);

	Point brokenPotPos = center();

	const spd::Ref<Door> entranceDoor = entrance();
	if (entranceDoor == nullptr) {
		// Java dereferences the null Door here.
		spd::throwJavaException(
			"NullPointerException",
			"SecretHoneypotRoom::paint(): no entrance Door connected");
	}
	brokenPotPos.x = (brokenPotPos.x + entranceDoor->x) / 2;
	brokenPotPos.y = (brokenPotPos.y + entranceDoor->y) / 2;

	const int potCell = level.pointToCell(brokenPotPos);

	const spd::Ref<items::Honeypot::ShatteredPot> pot =
		spd::makeRef<items::Honeypot::ShatteredPot>();
	level.drop(pot, potCell);

	const spd::Ref<actors::mobs::Bee> bee =
		spd::makeRef<actors::mobs::Bee>();
	bee->spawn(Dungeon::depth);
	bee->HP = bee->HT;
	bee->pos = potCell;
	level.mobs.add(bee);

	bee->setPotInfo(potCell, nullptr);

	placeItem(spd::makeRef<items::Honeypot>(), level);

	const spd::Ref<items::bombs::Bomb> bomb =
		spd::makeRef<items::bombs::Bomb>();
	bomb->random();
	placeItem(bomb, level);

	entranceDoor->set(Door::Type::HIDDEN);
}

// Java: private void placeItem(Item item, Level level) (:64-71)
void SecretHoneypotRoom::placeItem(spd::Ref<items::Item> item, Level& level) {
	int itemPos;
	do {
		itemPos = level.pointToCell(random());
	} while (level.heaps.get(itemPos) != nullptr);

	level.drop(item, itemPos);
}

bool SecretHoneypotRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SecretRoom::isInstanceOf(javaClassName);
}

const char* SecretHoneypotRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredSecretHoneypotRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretHoneypotRoom",
	SecretHoneypotRoom);

}  // namespace

}  // namespace secret
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
