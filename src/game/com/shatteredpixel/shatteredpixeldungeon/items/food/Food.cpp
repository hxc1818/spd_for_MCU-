// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.food.Food
// (SPN v4.0.3), implementation. Food.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Food.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hunger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/SpellSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/Artifact.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Berry.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Blandfruit.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/ChargrilledMeat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/FrozenCarpaccio.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/MeatPie.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/MysteryMeat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Pasty.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/PhantomMeat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/SmallRation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/StewedMeat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/SupplyRation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/audio/Sample.h"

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
const char* const kHungerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hunger";
const char* const kHornRechargeName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"HornOfPlenty$hornRecharge";

// Linker anchors for the concrete food classes. spd_core is a STATIC library:
// a translation unit holding only static registration objects is dropped
// unless something references it. Each thunk is never called; constructing
// the class names its constructor (and its vtable), and the volatile reads in
// Food::Food() stop the optimiser from discarding the reference. Same pattern
// as ExoticPotion.cpp's kLink* thunks.
spd::Ref<Berry> (*volatile const kLinkBerry)() = []() {
	return spd::Ref<Berry>(new Berry());
};
spd::Ref<Blandfruit> (*volatile const kLinkBlandfruit)() = []() {
	return spd::Ref<Blandfruit>(new Blandfruit());
};
spd::Ref<ChargrilledMeat> (*volatile const kLinkChargrilledMeat)() = []() {
	return spd::Ref<ChargrilledMeat>(new ChargrilledMeat());
};
spd::Ref<FrozenCarpaccio> (*volatile const kLinkFrozenCarpaccio)() = []() {
	return spd::Ref<FrozenCarpaccio>(new FrozenCarpaccio());
};
spd::Ref<MeatPie> (*volatile const kLinkMeatPie)() = []() {
	return spd::Ref<MeatPie>(new MeatPie());
};
spd::Ref<MysteryMeat> (*volatile const kLinkMysteryMeat)() = []() {
	return spd::Ref<MysteryMeat>(new MysteryMeat());
};
spd::Ref<Pasty> (*volatile const kLinkPasty)() = []() {
	return spd::Ref<Pasty>(new Pasty());
};
spd::Ref<PhantomMeat> (*volatile const kLinkPhantomMeat)() = []() {
	return spd::Ref<PhantomMeat>(new PhantomMeat());
};
spd::Ref<SmallRation> (*volatile const kLinkSmallRation)() = []() {
	return spd::Ref<SmallRation>(new SmallRation());
};
spd::Ref<StewedMeat> (*volatile const kLinkStewedMeat)() = []() {
	return spd::Ref<StewedMeat>(new StewedMeat());
};
spd::Ref<SupplyRation> (*volatile const kLinkSupplyRation)() = []() {
	return spd::Ref<SupplyRation>(new SupplyRation());
};

}  // namespace

// Java (:53-60). image is an unported asset id (the Dagger policy).
Food::Food() {
	image_ = sprites::ItemSpriteSheet::RATION;
	// Keep the concrete food translation units in the link (see kLinkBerry).
	(void)kLinkBerry;
	(void)kLinkBlandfruit;
	(void)kLinkChargrilledMeat;
	(void)kLinkFrozenCarpaccio;
	(void)kLinkMeatPie;
	(void)kLinkMysteryMeat;
	(void)kLinkPasty;
	(void)kLinkPhantomMeat;
	(void)kLinkSmallRation;
	(void)kLinkStewedMeat;
	(void)kLinkSupplyRation;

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

// Java (:69-95).
void Food::execute(actors::hero::Hero* hero, const spd::String& action) {
	Item::execute(hero, action);

	if (action.equals(AC_EAT)) {
		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Food::execute(EAT): hero is null (Java NPE'd at "
				"hero.belongings, Food.java:76)");
		}
		// Java: detach( hero.belongings.backpack );
		detach(&hero->belongings.backpack);
		// Java: Catalog.countUse(getClass());
		const spd::Class* const cls = spd::findClass(javaClassName());
		if (cls != nullptr) {
			journal::Catalog::countUse(cls);
		}

		satisfy(hero);
		utils::GLog::i(messages::Messages::get(messageClass(), "eat_msg"));

		// Java: hero.sprite.operate( hero.pos ); -- headless keeps no sprite.
		if (hero->sprite != nullptr) {
			hero->sprite->operate(hero->pos);
		}
		hero->busy();
		effects::SpellSprite::show(*hero, effects::SpellSprite::FOOD);
		eatSFX();

		hero->spend(eatingTime());

		actors::hero::talent::onFoodEaten(*hero, energy, *this);

		Statistics::foodEaten++;
		Badges::validateFoodEaten();
	}
}

// Java (:97-99).
void Food::eatSFX() {
	watabou::noosa::Sample::instance().play(Assets::Sounds::EAT);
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

	// Artifact.ArtifactBuff buff = hero.buff( HornOfPlenty.hornRecharge.class );
	// if (buff != null && buff.isCursed()) { foodVal *= 0.67f; GLog.n(...); }
	const spd::Ref<actors::buffs::Buff> hornBuff =
		hero->buff(kHornRechargeName);
	if (hornBuff != nullptr) {
		const spd::Ref<artifacts::Artifact::ArtifactBuff> horn =
			std::static_pointer_cast<artifacts::Artifact::ArtifactBuff>(
				hornBuff);
		if (horn->isCursed()) {
			foodVal *= 0.67f;
			utils::GLog::n(messages::Messages::get(
				spd::String("actors.buffs.Hunger.cursedhorn")));
		}
	}

	// Buff.affect(hero, Hunger.class).satisfy(foodVal);
	if (hero->weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Food::satisfy: %s has no shared owner, so Buff::affect cannot "
			"take a Ref<Char>", hero->javaClassName());
	}
	actors::buffs::Buff::affect<actors::buffs::Hunger>(
		hero->shared_from_this(), kHungerName)
		->satisfy(foodVal);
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
