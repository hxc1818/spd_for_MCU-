// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.food.FrozenCarpaccio
// (SPN v4.0.3), implementation. FrozenCarpaccio.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/FrozenCarpaccio.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/MysteryMeat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/Random.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.food.FrozenCarpaccio";

}  // namespace

// Java (:39-42). image is an unported asset id (see the header).
FrozenCarpaccio::FrozenCarpaccio() {
	energy = Food::HUNGRY / 2.0f;
}

// Java (:44-48).
void FrozenCarpaccio::satisfy(actors::hero::Hero* hero) {
	Food::satisfy(hero);
	effect(hero);
}

// Java (:50-52).
int FrozenCarpaccio::value() {
	return 10 * quantity();
}

// Java (:54-74). The Random.Int(5) draw is preserved exactly; each case then
// needs unported pieces, so it refuses with its own list.
void FrozenCarpaccio::effect(actors::hero::Hero* hero) {
	(void)hero;
	switch (com::watabou::utils::Random::Int(5)) {
	case 0:
		// GLog.i(Messages.get(...)); Buff.affect(hero, Invisibility.class,
		//     Invisibility.DURATION);
		unportedMethod("FrozenCarpaccio::effect(invis)",
		               "GLog, Messages and the Invisibility buff");
	case 1:
		// GLog.i(...); Barkskin.conditionallyAppend(hero, hero.HT/4, 1);
		unportedMethod("FrozenCarpaccio::effect(hard)",
		               "GLog and Messages (Barkskin itself is ported)");
	case 2:
		// GLog.i(...); PotionOfHealing.cure(hero);
		unportedMethod("FrozenCarpaccio::effect(refresh)",
		               "GLog and Messages (PotionOfHealing.cure is ported)");
	case 3:
		// GLog.i(...); hero.HP = min(hero.HP + hero.HT/4, hero.HT);
		// hero.sprite.showStatusWithIcon(...);
		unportedMethod("FrozenCarpaccio::effect(better)",
		               "GLog, Messages and the HeroSprite status text");
	default:
		break;
	}
}

// Java (:76-80).
spd::Ref<Food> FrozenCarpaccio::cook(const MysteryMeat& ingredient) {
	const spd::Ref<FrozenCarpaccio> result =
		spd::makeRef<FrozenCarpaccio>();
	result->quantity(ingredient.quantity());
	return result;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* FrozenCarpaccio::javaClassName() const {
	return kName;
}

const messages::MessageClass* FrozenCarpaccio::staticMessageClass() {
	static const messages::MessageClass kFrozenCarpaccioClass{
		kName, Food::staticMessageClass()};
	return &kFrozenCarpaccioClass;
}

const messages::MessageClass* FrozenCarpaccio::messageClass() const {
	return staticMessageClass();
}

bool FrozenCarpaccio::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Food::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredFrozenCarpaccio = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.food.FrozenCarpaccio",
	FrozenCarpaccio);

}  // namespace

}  // namespace food
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
