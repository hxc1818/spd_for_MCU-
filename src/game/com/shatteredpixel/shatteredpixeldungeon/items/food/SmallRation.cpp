// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.food.SmallRation
// (SPN v4.0.3), implementation. SmallRation.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/SmallRation.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace food {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.SmallRation";

}  // namespace

// Java (:29-32). image is an unported asset id (see the header).
SmallRation::SmallRation() {
	image_ = sprites::ItemSpriteSheet::OVERPRICED;
	energy = Food::HUNGRY / 2.0f;
}

// Java (:34-37).
int SmallRation::value() {
	return 10 * quantity();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* SmallRation::javaClassName() const {
	return kName;
}

const messages::MessageClass* SmallRation::staticMessageClass() {
	static const messages::MessageClass kSmallRationClass{
		kName, Food::staticMessageClass()};
	return &kSmallRationClass;
}

const messages::MessageClass* SmallRation::messageClass() const {
	return staticMessageClass();
}

bool SmallRation::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Food::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredSmallRation = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.food.SmallRation",
	SmallRation);

}  // namespace

}  // namespace food
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
