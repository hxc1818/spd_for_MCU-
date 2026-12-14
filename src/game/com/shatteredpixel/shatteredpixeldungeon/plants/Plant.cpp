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

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.plants.Plant$Seed",
	Plant::Seed);

}  // namespace

}  // namespace plants
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
