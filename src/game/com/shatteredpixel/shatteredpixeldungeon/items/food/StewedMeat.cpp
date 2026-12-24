// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.food.StewedMeat
// (SPN v4.0.3), implementation. StewedMeat.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/StewedMeat.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.food.StewedMeat";

}  // namespace

// Java (:30-33). image is an unported asset id (see the header).
StewedMeat::StewedMeat() {
	image_ = sprites::ItemSpriteSheet::STEWED;
	energy = Food::HUNGRY / 2.0f;
}

// Java (:35-38).
int StewedMeat::value() {
	return 8 * quantity();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* StewedMeat::javaClassName() const {
	return kName;
}

const messages::MessageClass* StewedMeat::staticMessageClass() {
	static const messages::MessageClass kStewedMeatClass{
		kName, Food::staticMessageClass()};
	return &kStewedMeatClass;
}

const messages::MessageClass* StewedMeat::messageClass() const {
	return staticMessageClass();
}

bool StewedMeat::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Food::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredStewedMeat = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.food.StewedMeat",
	StewedMeat);

}  // namespace

}  // namespace food
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
