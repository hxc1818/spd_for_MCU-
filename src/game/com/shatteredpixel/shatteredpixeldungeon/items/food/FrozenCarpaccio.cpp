// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.food.FrozenCarpaccio
// (SPN v4.0.3), implementation. FrozenCarpaccio.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/FrozenCarpaccio.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barkskin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/MysteryMeat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHealing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.food.FrozenCarpaccio";

}  // namespace

// Java (:39-42). image is an unported asset id (see the header).
FrozenCarpaccio::FrozenCarpaccio() {
	image_ = sprites::ItemSpriteSheet::CARPACCIO;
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

// Java (:54-74).
void FrozenCarpaccio::effect(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"FrozenCarpaccio::effect: hero is null (Java NPE'd at hero.buff, "
			"FrozenCarpaccio.java:58)");
	}
	switch (com::watabou::utils::Random::Int(5)) {
	case 0:
		utils::GLog::i(messages::Messages::get(staticMessageClass(), "invis"));
		if (hero->weak_from_this().expired()) {
			spd::throwJavaException(
				"IllegalStateException",
				"FrozenCarpaccio::effect: %s has no shared owner, so "
				"Buff::affect cannot take a Ref<Char>",
				hero->javaClassName());
		}
		actors::buffs::Buff::affect<actors::buffs::Invisibility>(
			hero->shared_from_this(),
			"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
			"Invisibility",
			actors::buffs::Invisibility::DURATION);
		break;
	case 1:
		utils::GLog::i(messages::Messages::get(staticMessageClass(), "hard"));
		actors::buffs::Barkskin::conditionallyAppend(*hero, hero->HT / 4, 1);
		break;
	case 2:
		utils::GLog::i(
			messages::Messages::get(staticMessageClass(), "refresh"));
		potions::PotionOfHealing::cure(*hero);
		break;
	case 3:
		utils::GLog::i(messages::Messages::get(staticMessageClass(), "better"));
		hero->HP = Math::min(hero->HP + hero->HT / 4, hero->HT);
		if (hero->sprite != nullptr) {
			hero->sprite->showStatusWithIcon(
				actors::sprites::CharSprite::POSITIVE,
				spd::String(std::to_string(hero->HT / 4)),
				effects::FloatingText::HEALING);
		}
		break;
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
