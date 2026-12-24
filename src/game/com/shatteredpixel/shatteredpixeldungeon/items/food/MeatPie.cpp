// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.food.MeatPie
// (SPN v4.0.3), implementation. MeatPie.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/MeatPie.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/WellFed.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace food {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.MeatPie";

}  // namespace

// Java (:35-38). image is an unported asset id (see the header).
MeatPie::MeatPie() {
	image_ = sprites::ItemSpriteSheet::MEAT_PIE;
	energy = Food::STARVING * 2.0f;
}

// Java (:40-44).
void MeatPie::satisfy(actors::hero::Hero* hero) {
	Food::satisfy(hero);
	// Java (:43): Buff.affect(hero, WellFed.class).reset();
	if (hero->weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"MeatPie::satisfy: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char>", hero->javaClassName());
	}
	actors::buffs::Buff::affect<actors::buffs::WellFed>(
		hero->shared_from_this(),
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.WellFed")
		->reset();
}

// Java (:46-49).
int MeatPie::value() {
	return 40 * quantity();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* MeatPie::javaClassName() const {
	return kName;
}

const messages::MessageClass* MeatPie::staticMessageClass() {
	static const messages::MessageClass kMeatPieClass{
		kName, Food::staticMessageClass()};
	return &kMeatPieClass;
}

const messages::MessageClass* MeatPie::messageClass() const {
	return staticMessageClass();
}

bool MeatPie::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Food::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredMeatPie = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.food.MeatPie", MeatPie);

}  // namespace

}  // namespace food
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
