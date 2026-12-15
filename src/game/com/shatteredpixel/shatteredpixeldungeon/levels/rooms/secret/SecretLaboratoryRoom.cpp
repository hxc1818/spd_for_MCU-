// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret.
// SecretLaboratoryRoom (SPN v4.0.3). See SecretLaboratoryRoom.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretLaboratoryRoom.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_map.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/ExoticPotion.h"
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

constexpr const char* kAlchemyName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Alchemy";
constexpr const char* kEnergyCrystalName =
	"com.shatteredpixel.shatteredpixeldungeon.items.EnergyCrystal";

// Java indexes level.map unchecked; a bad cell is an
// ArrayIndexOutOfBoundsException there, never undefined behaviour.
int32_t mapAt(Level& level, int cell) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "SecretLaboratoryRoom: map index %d, map %d",
		                        cell, static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

// Java: the static potionChances map (:52-65), in its declaration order.
// Rebuilt on each paint so no static initialisation can run before the class
// registry is populated (the SpecialRoom::crystalKeySpecials precedent).
spd::LinkedHashMap<const spd::Class*, float> potionChances() {
	spd::LinkedHashMap<const spd::Class*, float> chances;
	const char* const prefix =
		"com.shatteredpixel.shatteredpixeldungeon.items.potions.";
	chances.put(spd::findClass((std::string(prefix) + "PotionOfHealing").c_str()),
	            1.0f);
	chances.put(
		spd::findClass((std::string(prefix) + "PotionOfMindVision").c_str()),
		2.0f);
	chances.put(spd::findClass((std::string(prefix) + "PotionOfFrost").c_str()),
	            3.0f);
	chances.put(
		spd::findClass((std::string(prefix) + "PotionOfLiquidFlame").c_str()),
		3.0f);
	chances.put(
		spd::findClass((std::string(prefix) + "PotionOfToxicGas").c_str()),
		3.0f);
	chances.put(spd::findClass((std::string(prefix) + "PotionOfHaste").c_str()),
	            4.0f);
	chances.put(
		spd::findClass((std::string(prefix) + "PotionOfInvisibility").c_str()),
		4.0f);
	chances.put(
		spd::findClass((std::string(prefix) + "PotionOfLevitation").c_str()),
		4.0f);
	chances.put(
		spd::findClass((std::string(prefix) + "PotionOfParalyticGas").c_str()),
		4.0f);
	chances.put(spd::findClass((std::string(prefix) + "PotionOfPurity").c_str()),
	            4.0f);
	chances.put(
		spd::findClass((std::string(prefix) + "PotionOfExperience").c_str()),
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

// Java: level.drop(new EnergyCrystal().quantity(Random.IntRange(3, 5)), pos)
// (:83/:88). EnergyCrystal has no C++ port, so it comes from the registry and
// the quantity draw stays in Java's argument order.
void dropEnergyCrystal(Level& level, int pos) {
	const spd::Ref<spd::Bundlable> raw(spd::newInstance(kEnergyCrystalName));
	if (raw == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SecretLaboratoryRoom::paint(): no class %s", kEnergyCrystalName);
	}
	const spd::Ref<items::Item> crystal =
		std::static_pointer_cast<items::Item>(raw);
	crystal->quantity(Random::IntRange(3, 5));
	level.drop(crystal, pos);
}

}  // namespace

// Java: public void paint(Level level) (:67-109)
void SecretLaboratoryRoom::paint(Level& level) {
	Painter::fill(level, *this, Terrain::WALL);
	Painter::fill(level, *this, 1, Terrain::EMPTY_SP);

	const spd::Ref<Door> entranceDoor = entrance();
	if (entranceDoor == nullptr) {
		// Java dereferences the null Door here.
		spd::throwJavaException(
			"NullPointerException",
			"SecretLaboratoryRoom::paint(): no entrance Door connected");
	}
	entranceDoor->set(Door::Type::HIDDEN);

	const Point pot = center();
	Painter::set(level, pot, Terrain::ALCHEMY);

	// Java: Blob.seed(pot.x + level.width() * pot.y, 1, Alchemy.class, level);
	// The class is a registry entry, so the real Blob::seed() runs (it
	// constructs through the registry exactly like Java's Reflection).
	actors::blobs::Blob::seed(pot.x + level.width() * pot.y, 1,
	                         spd::findClass(kAlchemyName), level);

	int pos;
	do {
		pos = level.pointToCell(random());
	} while (mapAt(level, pos) != Terrain::EMPTY_SP ||
	         level.heaps.get(pos) != nullptr);
	dropEnergyCrystal(level, pos);

	do {
		pos = level.pointToCell(random());
	} while (mapAt(level, pos) != Terrain::EMPTY_SP ||
	         level.heaps.get(pos) != nullptr);
	dropEnergyCrystal(level, pos);

	const int n = Random::IntRange(2, 3);
	spd::LinkedHashMap<const spd::Class*, float> chances = potionChances();
	for (int i = 0; i < n; i++) {
		do {
			pos = level.pointToCell(random());
		} while (mapAt(level, pos) != Terrain::EMPTY_SP ||
		         level.heaps.get(pos) != nullptr);

		const spd::Class* const potionCls = chanceClass(chances);
		if (potionCls == nullptr) {
			// Java: chances.put(null, 0f) then Reflection.newInstance(null)
			// -> NullPointerException.
			spd::throwJavaException(
				"NullPointerException",
				"SecretLaboratoryRoom::paint(): no potion class left");
		}
		chances.put(potionCls, 0.0f);

		const std::string potionName = potionCls->name;
		if (items::potions::exotic::ExoticPotion::regToExo().containsKey(
				potionName)) {
			// TODO(ExoticCrystals): not ported at this commit -- Java:
			//   if (Random.Float() < ExoticCrystals.consumableExoticChance())
			//       potionCls = ExoticPotion.regToExo.get(potionCls);
			// The Float draw is kept so the RNG stream stays aligned; the
			// branch cannot be decided without the trinket.
			(void)Random::Float();
		}

		const spd::Ref<spd::Bundlable> raw(
			spd::newInstance(potionName.c_str()));
		if (raw == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"SecretLaboratoryRoom::paint(): no class %s",
				potionName.c_str());
		}
		level.drop(std::static_pointer_cast<items::Item>(raw), pos);
	}
}

bool SecretLaboratoryRoom::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, JAVA_CLASS_NAME) == 0 ||
	       SecretRoom::isInstanceOf(javaClassName);
}

const char* SecretLaboratoryRoom::javaClassName() const {
	return JAVA_CLASS_NAME;
}

// The generated registry drops its unportedClass() stub for this name when
// this registration exists (tools/gen_class_registry.py). The name is a
// LITERAL on purpose: the generator only recognises string-literal
// registrations.
namespace {

const bool kRegisteredSecretLaboratoryRoom = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.secret."
	"SecretLaboratoryRoom",
	SecretLaboratoryRoom);

}  // namespace

}  // namespace secret
}  // namespace rooms
}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
