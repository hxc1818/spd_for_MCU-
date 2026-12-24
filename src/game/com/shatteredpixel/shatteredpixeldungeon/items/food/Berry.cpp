// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.food.Berry
// (SPN v4.0.3), implementation. Berry.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Berry.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Berry";
const char* const kSeedCounterName =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Berry$SeedCounter";

}  // namespace

// Java (:35-40). image is an unported asset id (see the header).
Berry::Berry() {
	image_ = sprites::ItemSpriteSheet::BERRY;
	energy = Food::HUNGRY / 3.0f;
	bones = false;
}

// Java (:42-54). Same shape as Food::eatingTime: no hero means no talent.
float Berry::eatingTime() {
	if (Dungeon::hero != nullptr &&
	    (Dungeon::hero->hasTalent(actors::hero::Talent::IRON_STOMACH) ||
	     Dungeon::hero->hasTalent(actors::hero::Talent::ENERGIZING_MEAL) ||
	     Dungeon::hero->hasTalent(actors::hero::Talent::MYSTICAL_MEAL) ||
	     Dungeon::hero->hasTalent(actors::hero::Talent::INVIGORATING_MEAL) ||
	     Dungeon::hero->hasTalent(actors::hero::Talent::FOCUSED_MEAL) ||
	     Dungeon::hero->hasTalent(actors::hero::Talent::ENLIGHTENING_MEAL))) {
		return 0.0f;
	}
	return 1.0f;
}

// Java (:56-64).
void Berry::satisfy(actors::hero::Hero* hero) {
	Food::satisfy(hero);
	// SeedCounter counter = Buff.count(hero, SeedCounter.class, 1);
	if (hero->weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Berry::satisfy: %s has no shared owner, so Buff::count cannot "
			"take a Ref<Char>", hero->javaClassName());
	}
	const spd::Ref<Berry::SeedCounter> counter =
		actors::buffs::Buff::count<Berry::SeedCounter>(
			hero->shared_from_this(), kSeedCounterName, 1.0f);
	if (counter->count() >= 2) {
		// Java: Dungeon.level.drop( Generator.randomUsingDefaults(
		//           Generator.Category.SEED ), hero.pos ).sprite.drop();
		if (Dungeon::level == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Berry::satisfy: Dungeon.level is null");
		}
		const spd::Ref<items::Heap> heap = Dungeon::level->drop(
			items::Generator::randomUsingDefaults(
				items::Generator::Category::SEED),
			hero->pos);
		if (heap->sprite != nullptr) {
			heap->sprite->drop();
		}
		counter->detach();
	}
}

// Java (:66-69).
int Berry::value() {
	return 5 * quantity();
}

// ---------------------------------------------------------------------------
// Berry.SeedCounter (Java :71).
// ---------------------------------------------------------------------------

// Java (:71): { revivePersists = true; }.
Berry::SeedCounter::SeedCounter() {
	revivePersists = true;
}

const char* Berry::SeedCounter::javaClassName() const {
	return kSeedCounterName;
}

// Java's chain: SeedCounter -> CounterBuff -> Buff -> Actor -> Object.
// CounterBuff exposes no staticMessageClass(), so the chain is spelled out.
const messages::MessageClass* Berry::SeedCounter::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kActorClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Actor",
		&kObjectClass};
	static const messages::MessageClass kBuffClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff",
		&kActorClass};
	static const messages::MessageClass kCounterBuffClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.CounterBuff",
		&kBuffClass};
	static const messages::MessageClass kSeedCounterClass{kSeedCounterName,
	                                                      &kCounterBuffClass};
	return &kSeedCounterClass;
}

const messages::MessageClass* Berry::SeedCounter::messageClass() const {
	return staticMessageClass();
}

bool Berry::SeedCounter::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kSeedCounterName) == 0 ||
	       actors::buffs::CounterBuff::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Berry::javaClassName() const {
	return kName;
}

const messages::MessageClass* Berry::staticMessageClass() {
	static const messages::MessageClass kBerryClass{
		kName, Food::staticMessageClass()};
	return &kBerryClass;
}

const messages::MessageClass* Berry::messageClass() const {
	return staticMessageClass();
}

bool Berry::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Food::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredBerry = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Berry", Berry);

const bool kRegisteredSeedCounter = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Berry$SeedCounter",
	Berry::SeedCounter);

}  // namespace

}  // namespace food
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
