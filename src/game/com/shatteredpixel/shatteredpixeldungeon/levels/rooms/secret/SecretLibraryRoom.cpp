// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.
// SecretLibraryRoom (SPN v4.0.3). See SecretLibraryRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretLibraryRoom.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_map.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ExoticScroll.h"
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

namespace {

// Java indexes level.map unchecked; a bad cell is an
// ArrayIndexOutOfBoundsException there, never undefined behaviour.
int32_t mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "SecretLibraryRoom: map index %d, map %d",
		                        cell, static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

// Java: the static scrollChances map (:58-71), in its declaration order.
// Rebuilt on each paint so no static initialisation can run before the class
// registry is populated (the SpecialRoom::crystalKeySpecials precedent).
spd::LinkedHashMap<const spd::Class*, float> scrollChances() {
	spd::LinkedHashMap<const spd::Class*, float> chances;
	const char* const prefix =
		"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.";
	chances.put(
		spd::findClass((std::string(prefix) + "ScrollOfIdentify").c_str()),
		1.0f);
	chances.put(
		spd::findClass((std::string(prefix) + "ScrollOfRemoveCurse").c_str()),
		2.0f);
	chances.put(
		spd::findClass((std::string(prefix) + "ScrollOfMirrorImage").c_str()),
		3.0f);
	chances.put(
		spd::findClass((std::string(prefix) + "ScrollOfRecharging").c_str()),
		3.0f);
	chances.put(
		spd::findClass((std::string(prefix) + "ScrollOfTeleportation").c_str()),
		3.0f);
	chances.put(
		spd::findClass((std::string(prefix) + "ScrollOfLullaby").c_str()),
		4.0f);
	chances.put(
		spd::findClass((std::string(prefix) + "ScrollOfMagicMapping").c_str()),
		4.0f);
	chances.put(spd::findClass((std::string(prefix) + "ScrollOfRage").c_str()),
	            4.0f);
	chances.put(
		spd::findClass((std::string(prefix) + "ScrollOfRetribution").c_str()),
		4.0f);
	chances.put(
		spd::findClass((std::string(prefix) + "ScrollOfTerror").c_str()),
		4.0f);
	chances.put(
		spd::findClass((std::string(prefix) + "ScrollOfTransmutation").c_str()),
		6.0f);
	return chances;
}

// Java: Random.chances(HashMap) returns the chosen key (null when the summed
// weights are not positive). The pairs are handed over in the map's iteration
// order.
const spd::Class* chanceClass(
	const spd::LinkedHashMap<const spd::Class*, float>& chances) {
	std::vector<std::pair<const spd::Class*, float>> weights;
	weights.reserve(chances.entries().size());
	for (const auto& entry : chances.entries()) {
		weights.emplace_back(entry.key, entry.value);
	}
	const spd::Class* const* const picked = Random::chances(weights);
	return picked == nullptr ? nullptr : *picked;
}

}  // namespace

// Java: @Override public int minWidth() (:48-51)
int SecretLibraryRoom::minWidth() const {
	return spd::Math::max(7, SecretRoom::minWidth());
}

// Java: @Override public int minHeight() (:53-56)
int SecretLibraryRoom::minHeight() const {
	return spd::Math::max(7, SecretRoom::minHeight());
}

// Java: public void paint(Level level) (:73-107)
void SecretLibraryRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::BOOKSHELF);

	Painter::fillEllipse(level, *this, 2, Terrain::EMPTY_SP);

	const spd::Ref<Door> entranceDoor = entrance();
	if (entranceDoor == nullptr) {
		// Java dereferences the null Door here.
		spd::throwJavaException(
			"NullPointerException",
			"SecretLibraryRoom::paint(): no entrance Door connected");
	}
	if (entranceDoor->x == left || entranceDoor->x == right) {
		Painter::drawInside(level, *this, *entranceDoor, (width() - 3) / 2,
		                    Terrain::EMPTY_SP);
	} else {
		Painter::drawInside(level, *this, *entranceDoor, (height() - 3) / 2,
		                    Terrain::EMPTY_SP);
	}
	entranceDoor->set(Door::Type::HIDDEN);

	const int n = Random::IntRange(2, 3);
	spd::LinkedHashMap<const spd::Class*, float> chances = scrollChances();
	for (int i = 0; i < n; i++) {
		int pos;
		do {
			pos = level.pointToCell(random());
		} while (mapAt(level, pos) != Terrain::EMPTY_SP ||
		         level.heaps.get(pos) != nullptr);

		const spd::Class* const scrollCls = chanceClass(chances);
		if (scrollCls == nullptr) {
			// Java: chances.put(null, 0f) then Reflection.newInstance(null)
			// -> NullPointerException.
			spd::throwJavaException(
				"NullPointerException",
				"SecretLibraryRoom::paint(): no scroll class left");
		}
		chances.put(scrollCls, 0.0f);

		const std::string scrollName = scrollCls->name;
		if (items::scrolls::exotic::ExoticScroll::regToExo().containsKey(
				scrollName)) {
			// TODO(ExoticCrystals): not ported at this commit -- Java:
			//   if (Random.Float() < ExoticCrystals.consumableExoticChance())
			//       scrollCls = ExoticScroll.regToExo.get(scrollCls);
			// The Float draw is kept so the RNG stream stays aligned; the
			// branch cannot be decided without the trinket.
			(void)Random::Float();
		}

		const spd::Ref<spd::Bundlable> raw(
			spd::newInstance(scrollName.c_str()));
		if (raw == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"SecretLibraryRoom::paint(): no class %s", scrollName.c_str());
		}
		level.drop(std::static_pointer_cast<items::Item>(raw), pos);
	}
}

bool SecretLibraryRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SecretRoom::isInstanceOf(javaClassName);
}

const char* SecretLibraryRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredSecretLibraryRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretLibraryRoom",
	SecretLibraryRoom);

}  // namespace

}  // namespace secret
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
