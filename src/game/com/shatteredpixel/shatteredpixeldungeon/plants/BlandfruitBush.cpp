// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.plants.BlandfruitBush
// (SPN v4.0.3), implementation. BlandfruitBush.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/BlandfruitBush.h"

#include <cstring>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Blandfruit.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace plants {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.BlandfruitBush";
const char* const kSeedName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.BlandfruitBush$Seed";

}  // namespace

// Java (:30-32).
BlandfruitBush::BlandfruitBush() {
	image = 12;
	// No seedClass: Java's comment says the seed is never dropped.
}

// Java (:35-37).
void BlandfruitBush::activate(actors::Char* ch) {
	(void)ch;  // Java ignores the char too
	if (Dungeon::level == nullptr) {
		// Java dereferences Dungeon.level directly.
		spd::throwJavaException(
			"NullPointerException",
			"BlandfruitBush::activate: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.drop, BlandfruitBush.java:36)");
	}
	// Java: Dungeon.level.drop( new Blandfruit(), pos ).sprite.drop();
	const spd::Ref<items::Heap> heap =
		Dungeon::level->drop(spd::makeRef<items::food::Blandfruit>(), pos);
	// The heap sprite is the scene layer; it is null headless.
	if (heap->sprite != nullptr) {
		heap->sprite->drop();
	}
}

const char* BlandfruitBush::javaClassName() const {
	return kName;
}

const messages::MessageClass* BlandfruitBush::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Plant::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* BlandfruitBush::messageClass() const {
	return staticMessageClass();
}

bool BlandfruitBush::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Plant::isInstanceOf(javaClassName);
}

// Java (:40-46).
BlandfruitBush::Seed::Seed() {
	plantClassName = kName;
	plantMessageClass = BlandfruitBush::staticMessageClass();
}

const char* BlandfruitBush::Seed::javaClassName() const {
	return kSeedName;
}

const messages::MessageClass* BlandfruitBush::Seed::staticMessageClass() {
	static const messages::MessageClass kChain{
		kSeedName, Plant::Seed::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* BlandfruitBush::Seed::messageClass() const {
	return staticMessageClass();
}

bool BlandfruitBush::Seed::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kSeedName) == 0 ||
	       Plant::Seed::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredPlant = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.BlandfruitBush",
	BlandfruitBush);
const bool kRegisteredSeed = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.BlandfruitBush$Seed",
	BlandfruitBush::Seed);

}  // namespace

}  // namespace plants
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
