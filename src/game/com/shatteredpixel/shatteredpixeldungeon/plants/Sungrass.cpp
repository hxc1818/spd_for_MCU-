// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.plants.Sungrass
// (SPN v4.0.3), implementation. Sungrass.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Sungrass.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace plants {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Sungrass";
// Nested classes use Java's BINARY name ('$') everywhere (see Plant.cpp).
const char* const kSeedName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Sungrass$Seed";
const char* const kHeroName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";

bool isHero(const actors::Char* ch) {
	return ch != nullptr &&
	       std::strcmp(ch->javaClassName(), kHeroName) == 0;
}

}  // namespace

// Java (:41-44).
Sungrass::Sungrass() {
	image = 3;
	seedClassName = kSeedName;
}

// Java (:46-60).
void Sungrass::activate(actors::Char* ch) {
	if (ch != nullptr) {
		if (isHero(ch)) {
			unportedMethod("Sungrass::activate(Warden)",
			               "Hero, HeroSubClass and Healing");
		}
		unportedMethod("Sungrass::activate", "the Health buff");
	}
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Sungrass::activate: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.heroFOV, Sungrass.java:57)");
	}
	if (Dungeon::level->heroFOV[static_cast<size_t>(pos)]) {
		unportedMethod("Sungrass::activate(fx)",
		               "CellEmitter and ShaftParticle");
	}
}

const char* Sungrass::javaClassName() const {
	return kName;
}

const messages::MessageClass* Sungrass::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kPlantClass{
		"com.shatteredpixel.shatteredpixeldungeon.plants.Plant",
		&kObjectClass};
	static const messages::MessageClass kSungrassClass{kName, &kPlantClass};
	return &kSungrassClass;
}

const messages::MessageClass* Sungrass::messageClass() const {
	return staticMessageClass();
}

bool Sungrass::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Plant::isInstanceOf(javaClassName);
}

// Java (:62-70).
Sungrass::Seed::Seed() {
	// image = ItemSpriteSheet.SEED_SUNGRASS -- unported asset id.
	plantClassName = kName;
	plantMessageClass = Sungrass::staticMessageClass();
	bones = true;
}

const char* Sungrass::Seed::javaClassName() const {
	return kSeedName;
}

const messages::MessageClass* Sungrass::Seed::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kSeedClass{
		"com.shatteredpixel.shatteredpixeldungeon.plants.Plant$Seed",
		&kItemClass};
	static const messages::MessageClass kSungrassSeedClass{
		kSeedName, &kSeedClass};
	return &kSungrassSeedClass;
}

const messages::MessageClass* Sungrass::Seed::messageClass() const {
	return staticMessageClass();
}

bool Sungrass::Seed::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kSeedName) == 0 ||
	       Plant::Seed::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPlant =
	SPD_REGISTER_CLASS("com.shatteredpixel.shatteredpixeldungeon.plants.Sungrass",
	                   Sungrass);
const bool kRegisteredSeed = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Sungrass$Seed",
	Sungrass::Seed);

}  // namespace

}  // namespace plants
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
