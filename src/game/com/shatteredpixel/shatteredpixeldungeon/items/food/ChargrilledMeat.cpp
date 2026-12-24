// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.food.ChargrilledMeat
// (SPN v4.0.3), implementation. ChargrilledMeat.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/ChargrilledMeat.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.food.ChargrilledMeat";

}  // namespace

// Java (:29-32). image is an unported asset id (see the header).
ChargrilledMeat::ChargrilledMeat() {
	image_ = sprites::ItemSpriteSheet::STEAK;
	energy = Food::HUNGRY / 2.0f;
}

// Java (:34-37).
int ChargrilledMeat::value() {
	return 8 * quantity();
}

// Java (:39-43). Reflection-free: Java's `new ChargrilledMeat()` is makeRef,
// and `result.quantity = quantity` is the quantity setter (the field is
// protected in Item).
spd::Ref<Food> ChargrilledMeat::cook(int32_t quantity) {
	const spd::Ref<ChargrilledMeat> result = spd::makeRef<ChargrilledMeat>();
	result->quantity(quantity);
	return result;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ChargrilledMeat::javaClassName() const {
	return kName;
}

const messages::MessageClass* ChargrilledMeat::staticMessageClass() {
	static const messages::MessageClass kChargrilledMeatClass{
		kName, Food::staticMessageClass()};
	return &kChargrilledMeatClass;
}

const messages::MessageClass* ChargrilledMeat::messageClass() const {
	return staticMessageClass();
}

bool ChargrilledMeat::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Food::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredChargrilledMeat = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.food.ChargrilledMeat",
	ChargrilledMeat);

}  // namespace

}  // namespace food
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
