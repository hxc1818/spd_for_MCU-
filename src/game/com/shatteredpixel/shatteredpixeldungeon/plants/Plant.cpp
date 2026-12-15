// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.plants.Plant
// (SPN v4.0.3), implementation. Plant.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/BlandfruitBush.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Blindweed.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Earthroot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Fadeleaf.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Firebloom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Icecap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Mageroyal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Rotberry.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Sorrowmoss.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Starflower.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Stormvine.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Sungrass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Swiftthistle.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace plants {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Plant";
// Nested classes use Java's BINARY name ('$') everywhere: it is what
// Class.getName() returns, what a save file stores as __className, and what
// the Messages properties keys use (plants.plant$seed.*).
const char* const kSeedName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Plant$Seed";
const char* const kPlaceHolderName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Plant$Seed$PlaceHolder";
const char* const kHeroName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";
const char* const kLotusName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfRegrowth$Lotus";

// Java (:109): the only save key Plant adds.
const char* const POS = "pos";

// Java: ch instanceof Hero. Hero has no subclasses in the Java tree, so the
// exact-name compare is the same test (an instanceof stand-in).
bool isHero(const actors::Char* ch) {
	return ch != nullptr &&
	       std::strcmp(ch->javaClassName(), kHeroName) == 0;
}

}  // namespace

// ---------------------------------------------------------------------------
// Link anchors for the hand-ported plant TUs
// ---------------------------------------------------------------------------
// spd_core is a STATIC library: a TU holding only static registration objects
// is dropped by the linker unless something references it. Each anchor below
// constructs one concrete plant or seed, and linkConcretePlants() -- called
// from Plant::trigger(), which the vtable always keeps -- reads every anchor.
// The volatile read is what stops the optimiser from discarding the reference
// at -O2 (the GrippingTrap precedent).
namespace {

spd::Ref<BlandfruitBush> (*volatile const kLinkBlandfruitBush)() = []() {
	return spd::Ref<BlandfruitBush>(new BlandfruitBush());
};
spd::Ref<BlandfruitBush::Seed> (*volatile const kLinkBlandfruitBushSeed)() =
	[]() { return spd::Ref<BlandfruitBush::Seed>(new BlandfruitBush::Seed()); };

spd::Ref<Blindweed> (*volatile const kLinkBlindweed)() = []() {
	return spd::Ref<Blindweed>(new Blindweed());
};
spd::Ref<Blindweed::Seed> (*volatile const kLinkBlindweedSeed)() = []() {
	return spd::Ref<Blindweed::Seed>(new Blindweed::Seed());
};

spd::Ref<Earthroot> (*volatile const kLinkEarthroot)() = []() {
	return spd::Ref<Earthroot>(new Earthroot());
};
spd::Ref<Earthroot::Seed> (*volatile const kLinkEarthrootSeed)() = []() {
	return spd::Ref<Earthroot::Seed>(new Earthroot::Seed());
};

spd::Ref<Fadeleaf> (*volatile const kLinkFadeleaf)() = []() {
	return spd::Ref<Fadeleaf>(new Fadeleaf());
};
spd::Ref<Fadeleaf::Seed> (*volatile const kLinkFadeleafSeed)() = []() {
	return spd::Ref<Fadeleaf::Seed>(new Fadeleaf::Seed());
};

spd::Ref<Firebloom> (*volatile const kLinkFirebloom)() = []() {
	return spd::Ref<Firebloom>(new Firebloom());
};
spd::Ref<Firebloom::Seed> (*volatile const kLinkFirebloomSeed)() = []() {
	return spd::Ref<Firebloom::Seed>(new Firebloom::Seed());
};

spd::Ref<Icecap> (*volatile const kLinkIcecap)() = []() {
	return spd::Ref<Icecap>(new Icecap());
};
spd::Ref<Icecap::Seed> (*volatile const kLinkIcecapSeed)() = []() {
	return spd::Ref<Icecap::Seed>(new Icecap::Seed());
};

spd::Ref<Mageroyal> (*volatile const kLinkMageroyal)() = []() {
	return spd::Ref<Mageroyal>(new Mageroyal());
};
spd::Ref<Mageroyal::Seed> (*volatile const kLinkMageroyalSeed)() = []() {
	return spd::Ref<Mageroyal::Seed>(new Mageroyal::Seed());
};

spd::Ref<Rotberry> (*volatile const kLinkRotberry)() = []() {
	return spd::Ref<Rotberry>(new Rotberry());
};
spd::Ref<Rotberry::Seed> (*volatile const kLinkRotberrySeed)() = []() {
	return spd::Ref<Rotberry::Seed>(new Rotberry::Seed());
};

spd::Ref<Sorrowmoss> (*volatile const kLinkSorrowmoss)() = []() {
	return spd::Ref<Sorrowmoss>(new Sorrowmoss());
};
spd::Ref<Sorrowmoss::Seed> (*volatile const kLinkSorrowmossSeed)() = []() {
	return spd::Ref<Sorrowmoss::Seed>(new Sorrowmoss::Seed());
};

spd::Ref<Starflower> (*volatile const kLinkStarflower)() = []() {
	return spd::Ref<Starflower>(new Starflower());
};
spd::Ref<Starflower::Seed> (*volatile const kLinkStarflowerSeed)() = []() {
	return spd::Ref<Starflower::Seed>(new Starflower::Seed());
};

spd::Ref<Stormvine> (*volatile const kLinkStormvine)() = []() {
	return spd::Ref<Stormvine>(new Stormvine());
};
spd::Ref<Stormvine::Seed> (*volatile const kLinkStormvineSeed)() = []() {
	return spd::Ref<Stormvine::Seed>(new Stormvine::Seed());
};

spd::Ref<Swiftthistle> (*volatile const kLinkSwiftthistle)() = []() {
	return spd::Ref<Swiftthistle>(new Swiftthistle());
};
spd::Ref<Swiftthistle::Seed> (*volatile const kLinkSwiftthistleSeed)() = []() {
	return spd::Ref<Swiftthistle::Seed>(new Swiftthistle::Seed());
};

// The nested types each plant TU also registers: the anchor keeps the TU (and
// with it those static registrations) in the link even when only the plant or
// seed constructor is referenced.
spd::Ref<Plant::Seed::PlaceHolder> (*volatile const kLinkPlantSeedPlaceHolder)() =
	[]() { return spd::Ref<Plant::Seed::PlaceHolder>(new Plant::Seed::PlaceHolder()); };
spd::Ref<Earthroot::Armor> (*volatile const kLinkEarthrootArmor)() = []() {
	return spd::Ref<Earthroot::Armor>(new Earthroot::Armor());
};
spd::Ref<Sungrass::Health> (*volatile const kLinkSungrassHealth)() = []() {
	return spd::Ref<Sungrass::Health>(new Sungrass::Health());
};
spd::Ref<Swiftthistle::TimeBubble> (*volatile const kLinkSwiftthistleTimeBubble)() =
	[]() { return spd::Ref<Swiftthistle::TimeBubble>(new Swiftthistle::TimeBubble()); };

void linkConcretePlants() {
	(void)kLinkBlandfruitBush;
	(void)kLinkBlandfruitBushSeed;
	(void)kLinkBlindweed;
	(void)kLinkBlindweedSeed;
	(void)kLinkEarthroot;
	(void)kLinkEarthrootSeed;
	(void)kLinkFadeleaf;
	(void)kLinkFadeleafSeed;
	(void)kLinkFirebloom;
	(void)kLinkFirebloomSeed;
	(void)kLinkIcecap;
	(void)kLinkIcecapSeed;
	(void)kLinkMageroyal;
	(void)kLinkMageroyalSeed;
	(void)kLinkRotberry;
	(void)kLinkRotberrySeed;
	(void)kLinkSorrowmoss;
	(void)kLinkSorrowmossSeed;
	(void)kLinkStarflower;
	(void)kLinkStarflowerSeed;
	(void)kLinkStormvine;
	(void)kLinkStormvineSeed;
	(void)kLinkSwiftthistle;
	(void)kLinkSwiftthistleSeed;
	(void)kLinkPlantSeedPlaceHolder;
	(void)kLinkEarthrootArmor;
	(void)kLinkSungrassHealth;
	(void)kLinkSwiftthistleTimeBubble;
}

}  // namespace

// ---------------------------------------------------------------------------
// Plant
// ---------------------------------------------------------------------------

// Java (:82): public abstract void activate(Char ch). The concrete plants are
// generated (generated_plants.generated.*) and inherit this loud stub; a plant
// whose effect is not ported aborts with its Java name instead of doing
// nothing.
void Plant::activate(actors::Char* ch) {
	(void)ch;
	unportedMethod("Plant::activate", "the plant effect");
}

// Java (:60-80).
void Plant::trigger() {
	// Keep every hand-ported plant TU in the link (see the anchor block).
	linkConcretePlants();

	actors::Char* const ch = actors::Actor::findChar(pos);

	if (ch != nullptr && isHero(ch)) {
		unportedMethod("Plant::trigger(Hero)",
		               "Hero, Talent and Barkskin");
	}

	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Plant::trigger: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.heroFOV, Plant.java:71)");
	}
	if (Dungeon::level->heroFOV[static_cast<size_t>(pos)]) {
		// Java then calls Dungeon.hero.hasTalent(NATURES_AID).
		unportedMethod("Plant::trigger(hero in FOV)", "Hero and Talent");
	}

	wither();
	activate(ch);
	unportedMethod("Plant::trigger", "Bestiary");
}

// Java (:84-107).
void Plant::wither() {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Plant::wither: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.uproot, Plant.java:85)");
	}
	Dungeon::level->uproot(pos);

	if (Dungeon::level->heroFOV[static_cast<size_t>(pos)]) {
		unportedMethod("Plant::wither(leaf burst)", "CellEmitter and LeafParticle");
	}

	float seedChance = 0.0f;
	for (const spd::Ref<actors::Actor>& actor : actors::Actor::chars()) {
		actors::Char* const c = actor->asChar();
		if (c != nullptr &&
		    std::strcmp(c->javaClassName(), kLotusName) == 0) {
			unportedMethod("Plant::wither(seed preservation)",
			               "WandOfRegrowth.Lotus");
		}
	}

	if (watabou::utils::Random::Float() < seedChance) {
		if (seedClassName != nullptr) {
			unportedMethod("Plant::wither(seed drop)",
			               "Seed registry instance and Level::drop");
		}
	}
}

// Java (:109-119).
void Plant::restoreFromBundle(spd::Bundle& bundle) {
	pos = bundle.getInt(POS);
}

void Plant::storeInBundle(spd::Bundle& bundle) const {
	bundle.putInt(POS, pos);
}

// Java (:121-123).
spd::String Plant::name() {
	return messages::Messages::get(messageClass(), "name");
}

// Java (:125-131).
spd::String Plant::desc() {
	spd::String desc = messages::Messages::get(messageClass(), "desc");
	if (Dungeon::hero != nullptr) {
		unportedMethod("Plant::desc", "Hero, HeroSubClass and WARDEN");
	}
	return desc;
}

const messages::MessageClass* Plant::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kPlantClass{kName, &kObjectClass};
	return &kPlantClass;
}

const messages::MessageClass* Plant::messageClass() const {
	return staticMessageClass();
}

bool Plant::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0;
}

// ---------------------------------------------------------------------------
// Plant::Seed (:133-252)
// ---------------------------------------------------------------------------

// Java's initializer (:139-142).
Plant::Seed::Seed() {
	// Keep every hand-ported plant TU in the link (see the anchor block).
	linkConcretePlants();

	stackable = true;
	defaultAction_ = spd::String(AC_THROW);
}

// Java (:146-151).
spd::ArrayList<spd::String> Plant::Seed::actions(
	actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Item::actions(hero);
	actions.add(spd::String(AC_PLANT));
	return actions;
}

// Java (:153-175).
void Plant::Seed::onThrow(int32_t cell) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Plant::Seed::onThrow: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.map, Plant.java:155)");
	}
	if (Dungeon::level->map[static_cast<size_t>(cell)] ==
	        levels::Terrain::ALCHEMY ||
	    Dungeon::level->pit[static_cast<size_t>(cell)] != 0 ||
	    Dungeon::level->traps.get(cell) != nullptr ||
	    Dungeon::isChallenged(Challenges::NO_HERBALISM)) {
		Item::onThrow(cell);
	} else {
		unportedMethod("Plant::Seed::onThrow",
		               "Catalog, Level::plant, GameScene and Warden");
	}
}

// Java (:177-191).
void Plant::Seed::execute(actors::hero::Hero* hero,
                          const spd::String& action) {
	Item::execute(hero, action);
	if (action.equals(AC_PLANT)) {
		unportedMethod("Plant::Seed::execute(PLANT)",
		               "Hero::busy, detach, onThrow, sprite and spend");
	}
}

// Java (:193-200).
spd::Ref<Plant> Plant::Seed::couch(int32_t pos, levels::Level* level) {
	if (level != nullptr && level->heroFOV[static_cast<size_t>(pos)]) {
		unportedMethod("Plant::Seed::couch", "Sample");
	}
	if (plantClassName == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Plant::Seed::couch: plantClassName is null (Java NPE'd at "
			"Reflection.newInstance(null), Plant.java:197)");
	}
	spd::Bundlable* const raw = spd::newInstance(plantClassName);
	if (raw == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Plant::Seed::couch: no C++ class for \"%s\" (Java's "
			"Reflection.newInstance returned null and plant.pos NPE'd, "
			"Plant.java:198)", plantClassName);
	}
	const spd::Ref<Plant> plant(static_cast<Plant*>(raw));
	plant->pos = pos;
	return plant;
}

// Java (:202-205).
bool Plant::Seed::isUpgradable() {
	return false;
}

// Java (:207-210).
bool Plant::Seed::isIdentified() {
	return true;
}

// Java (:212-215).
int Plant::Seed::value() {
	return 10 * quantity_;
}

// Java (:217-220).
int Plant::Seed::energyVal() {
	return 2 * quantity_;
}

// Java (:222-229).
spd::String Plant::Seed::desc() {
	if (plantMessageClass == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Plant::Seed::desc: plantMessageClass is null (the seed's "
			"initializer did not set it; Java had plantClass)");
	}
	spd::String desc = messages::Messages::get(plantMessageClass, "desc");
	if (Dungeon::hero != nullptr) {
		unportedMethod("Plant::Seed::desc", "Hero, HeroSubClass and WARDEN");
	}
	return desc;
}

// Java (:231-234).
spd::String Plant::Seed::info() {
	return messages::Messages::get(staticMessageClass(), "info",
	                               Item::info());
}

const char* Plant::Seed::javaClassName() const {
	return kSeedName;
}

const messages::MessageClass* Plant::Seed::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kSeedClass{kSeedName,
	                                                   &kItemClass};
	return &kSeedClass;
}

const messages::MessageClass* Plant::Seed::messageClass() const {
	return staticMessageClass();
}

bool Plant::Seed::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kSeedName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// Plant::Seed::PlaceHolder (:236-251)
// ---------------------------------------------------------------------------

// Java (:238-240): `{ image = ItemSpriteSheet.SEED_HOLDER; }`.
Plant::Seed::PlaceHolder::PlaceHolder() {
	// image = ItemSpriteSheet.SEED_HOLDER -- unported asset id.
}

// Java (:242-245).
bool Plant::Seed::PlaceHolder::isSimilar(const Item& item) const {
	return item.isInstanceOf(kSeedName);
}

// Java (:247-250).
spd::String Plant::Seed::PlaceHolder::info() {
	return spd::String();
}

const char* Plant::Seed::PlaceHolder::javaClassName() const {
	return kPlaceHolderName;
}

const messages::MessageClass*
Plant::Seed::PlaceHolder::staticMessageClass() {
	static const messages::MessageClass kChain{
		kPlaceHolderName, Plant::Seed::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* Plant::Seed::PlaceHolder::messageClass() const {
	return staticMessageClass();
}

bool Plant::Seed::PlaceHolder::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kPlaceHolderName) == 0 ||
	       Seed::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for each name when a
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Plant$Seed",
	Plant::Seed);
const bool kRegisteredPlaceHolder = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Plant$Seed$PlaceHolder",
	Plant::Seed::PlaceHolder);

}  // namespace

}  // namespace plants
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
