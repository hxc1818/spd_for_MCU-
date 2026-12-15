// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.food.MysteryMeat
// (SPN v4.0.3), implementation. MysteryMeat.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/MysteryMeat.h"

#include <cstring>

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
	"com.shatteredpixel.shatteredpixeldungeon.items.food.MysteryMeat";
const char* const kPlaceHolderName =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.MysteryMeat$PlaceHolder";

// The raw-meat family PlaceHolder::isSimilar accepts.
const char* const kStewedMeatName =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.StewedMeat";
const char* const kChargrilledMeatName =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.ChargrilledMeat";
const char* const kFrozenCarpaccioName =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.FrozenCarpaccio";

}  // namespace

// Java (:39-42). image is an unported asset id (see the header).
MysteryMeat::MysteryMeat() {
	energy = Food::HUNGRY / 2.0f;
}

// Java (:44-48).
void MysteryMeat::satisfy(actors::hero::Hero* hero) {
	Food::satisfy(hero);
	effect(hero);
}

// Java (:50-52).
int MysteryMeat::value() {
	return 5 * quantity();
}

// Java (:54-74). The Random.Int(5) draw is preserved exactly; each case then
// needs unported pieces, so it refuses with its own list.
void MysteryMeat::effect(actors::hero::Hero* hero) {
	(void)hero;
	switch (com::watabou::utils::Random::Int(5)) {
	case 0:
		// GLog.w(Messages.get(...)); Buff.affect(hero, Burning.class)
		//     .reignite(hero);
		unportedMethod("MysteryMeat::effect(hot)",
		               "GLog, Messages, Burning and CharSprite");
	case 1:
		// GLog.w(...); Buff.prolong(hero, Roots.class, DURATION*2f);
		unportedMethod("MysteryMeat::effect(legs)",
		               "GLog, Messages and the Roots buff");
	case 2:
		// GLog.w(...); Buff.affect(hero, Poison.class).set(4 + hero.lvl/2);
		unportedMethod("MysteryMeat::effect(not_well)",
		               "GLog, Messages and the Poison buff");
	case 3:
		// GLog.w(...); Buff.prolong(hero, Slow.class, DURATION);
		unportedMethod("MysteryMeat::effect(stuffed)",
		               "GLog, Messages and the Slow buff");
	default:
		break;
	}
}

// ---------------------------------------------------------------------------
// MysteryMeat.PlaceHolder (Java :76-92).
// ---------------------------------------------------------------------------

// Java (:78-80): the initializer only assigns the unported sprite id.
MysteryMeat::PlaceHolder::PlaceHolder() = default;

// Java (:82-86).
bool MysteryMeat::PlaceHolder::isSimilar(const Item& item) const {
	return item.isInstanceOf(kName) ||
	       item.isInstanceOf(kStewedMeatName) ||
	       item.isInstanceOf(kChargrilledMeatName) ||
	       item.isInstanceOf(kFrozenCarpaccioName);
}

// Java (:88-91).
spd::String MysteryMeat::PlaceHolder::info() {
	return spd::String();
}

const char* MysteryMeat::PlaceHolder::javaClassName() const {
	return kPlaceHolderName;
}

const messages::MessageClass* MysteryMeat::PlaceHolder::staticMessageClass() {
	static const messages::MessageClass kPlaceHolderClass{
		kPlaceHolderName, MysteryMeat::staticMessageClass()};
	return &kPlaceHolderClass;
}

const messages::MessageClass* MysteryMeat::PlaceHolder::messageClass() const {
	return staticMessageClass();
}

bool MysteryMeat::PlaceHolder::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kPlaceHolderName) == 0 ||
	       MysteryMeat::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* MysteryMeat::javaClassName() const {
	return kName;
}

const messages::MessageClass* MysteryMeat::staticMessageClass() {
	static const messages::MessageClass kMysteryMeatClass{
		kName, Food::staticMessageClass()};
	return &kMysteryMeatClass;
}

const messages::MessageClass* MysteryMeat::messageClass() const {
	return staticMessageClass();
}

bool MysteryMeat::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Food::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredMysteryMeat = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.food.MysteryMeat",
	MysteryMeat);

const bool kRegisteredPlaceHolder = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.food.MysteryMeat$"
	"PlaceHolder",
	MysteryMeat::PlaceHolder);

}  // namespace

}  // namespace food
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
