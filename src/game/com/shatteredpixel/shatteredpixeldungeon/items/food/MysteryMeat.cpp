// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.food.MysteryMeat
// (SPN v4.0.3), implementation. MysteryMeat.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/MysteryMeat.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Roots.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Slow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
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

const char* const kBurningName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kRootsName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Roots";
const char* const kPoisonName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";
const char* const kSlowName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Slow";

}  // namespace

// Java (:39-42). image is an unported asset id (see the header).
MysteryMeat::MysteryMeat() {
	image_ = sprites::ItemSpriteSheet::MEAT;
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

// Java (:54-74).
void MysteryMeat::effect(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MysteryMeat::effect: hero is null (Java NPE'd at hero.buff, "
			"MysteryMeat.java:58)");
	}
	if (hero->weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"MysteryMeat::effect: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char>", hero->javaClassName());
	}
	const spd::Ref<actors::Char> target = hero->shared_from_this();
	switch (com::watabou::utils::Random::Int(5)) {
	case 0:
		utils::GLog::w(messages::Messages::get(staticMessageClass(), "hot"));
		actors::buffs::Buff::affect<actors::buffs::Burning>(target, kBurningName)
			->reignite(*hero);
		break;
	case 1:
		utils::GLog::w(messages::Messages::get(staticMessageClass(), "legs"));
		actors::buffs::Buff::prolong<actors::buffs::Roots>(
			target, kRootsName, actors::buffs::Roots::DURATION * 2.0f);
		break;
	case 2:
		utils::GLog::w(messages::Messages::get(staticMessageClass(), "not_well"));
		// harms the hero for ~40% of their max HP in poison
		actors::buffs::Buff::affect<actors::buffs::Poison>(target, kPoisonName)
			->set(static_cast<float>(4 + hero->lvl / 2));
		break;
	case 3:
		utils::GLog::w(messages::Messages::get(staticMessageClass(), "stuffed"));
		actors::buffs::Buff::prolong<actors::buffs::Slow>(
			target, kSlowName, actors::buffs::Slow::DURATION);
		break;
	default:
		break;
	}
}

// ---------------------------------------------------------------------------
// MysteryMeat.PlaceHolder (Java :76-92).
// ---------------------------------------------------------------------------

// Java (:78-80): the initializer only assigns the unported sprite id.
MysteryMeat::PlaceHolder::PlaceHolder() {
	image_ = sprites::ItemSpriteSheet::FOOD_HOLDER;
}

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
