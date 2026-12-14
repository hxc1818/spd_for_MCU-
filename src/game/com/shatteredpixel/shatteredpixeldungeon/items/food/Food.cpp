// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.food.Food
// (SPN v4.0.3), implementation. Food.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Food.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Food";

}  // namespace

// Java (:53-60). image is an unported asset id (the Dagger policy).
Food::Food() {
	stackable = true;
	defaultAction_ = spd::String(AC_EAT);
	bones = true;
}

// Java (:62-67).
spd::ArrayList<spd::String> Food::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Item::actions(hero);
	actions.add(spd::String(AC_EAT));
	return actions;
}

// Java (:69-95). LOUD STUB -- see Food.h.
void Food::execute(actors::hero::Hero* hero, const spd::String& action) {
	Item::execute(hero, action);

	if (action.equals(AC_EAT)) {
		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Food::execute(EAT): hero is null (Java NPE'd at "
				"hero.belongings, Food.java:76)");
		}
		unportedMethod("Food::execute(EAT)",
		               "Bag (belongings.backpack detach), Catalog, GLog, "
		               "HeroSprite, SpellSprite, Sample, Statistics and Badges");
	}
}

// Java (:97-99).
void Food::eatSFX() {
	unportedMethod("Food::eatSFX", "Sample and Assets.Sounds.EAT");
}

// Java (:101-112).
float Food::eatingTime() {
	if (Dungeon::hero != nullptr &&
	    (Dungeon::hero->hasTalent(actors::hero::Talent::IRON_STOMACH) ||
	     Dungeon::hero->hasTalent(actors::hero::Talent::ENERGIZING_MEAL) ||
	     Dungeon::hero->hasTalent(actors::hero::Talent::MYSTICAL_MEAL) ||
	     Dungeon::hero->hasTalent(actors::hero::Talent::INVIGORATING_MEAL) ||
	     Dungeon::hero->hasTalent(actors::hero::Talent::FOCUSED_MEAL) ||
	     Dungeon::hero->hasTalent(actors::hero::Talent::ENLIGHTENING_MEAL))) {
		return TIME_TO_EAT - 2;
	}
	return TIME_TO_EAT;
}

// Java (:114-127).
void Food::satisfy(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Food::satisfy: hero is null (Java NPE'd at hero.buff, "
			"Food.java:120)");
	}
	float foodVal = energy;
	if (Dungeon::isChallenged(Challenges::NO_FOOD)) {
		foodVal /= 3.0f;
	}
	// Java then reads HornOfPlenty's recharge buff and applies
	// Buff.affect(hero, Hunger.class).satisfy(foodVal); both classes are
	// unported. The computed value is the part that could be checked.
	(void)foodVal;
	unportedMethod("Food::satisfy", "HornOfPlenty and the Hunger buff");
}

// Java (:129-132).
bool Food::isUpgradable() {
	return false;
}

// Java (:134-137).
bool Food::isIdentified() {
	return true;
}

// Java (:139-142).
int Food::value() {
	return 10 * quantity();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Food::javaClassName() const {
	return kName;
}

const messages::MessageClass* Food::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kFoodClass{kName, &kItemClass};
	return &kFoodClass;
}

const messages::MessageClass* Food::messageClass() const {
	return staticMessageClass();
}

bool Food::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredFood = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Food", Food);

}  // namespace

}  // namespace food
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
