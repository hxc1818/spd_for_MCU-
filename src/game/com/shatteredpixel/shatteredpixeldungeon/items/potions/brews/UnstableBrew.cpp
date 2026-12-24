// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// brews.UnstableBrew (SPN v4.0.3), implementation. UnstableBrew.h owns the
// port's scope and the reduction notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/brews/UnstableBrew.h"

#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfExperience.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfFrost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHaste.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHealing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfInvisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfLevitation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfLiquidFlame.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfMindVision.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfParalyticGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfPurity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfToxicGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {
namespace brews {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.UnstableBrew";

// Java's static block (:68-80), same names.
const char* const kPotionOfHealing =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHealing";
const char* const kPotionOfMindVision =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfMindVision";
const char* const kPotionOfFrost =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfFrost";
const char* const kPotionOfLiquidFlame =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfLiquidFlame";
const char* const kPotionOfToxicGas =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfToxicGas";
const char* const kPotionOfHaste =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHaste";
const char* const kPotionOfInvisibility =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfInvisibility";
const char* const kPotionOfLevitation =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfLevitation";
const char* const kPotionOfParalyticGas =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfParalyticGas";
const char* const kPotionOfPurity =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfPurity";
const char* const kPotionOfExperience =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfExperience";

// Static-archive linkage anchors: the eleven potions are named here only as
// registry strings (and one isInstanceOf), so a static library could drop
// their .obj files and with them their SPD_REGISTER_CLASS initialisers, making
// spd::newInstance() return null for a class that IS ported. Each never-called
// thunk supplies the missing reference by naming the constructor (and vtable);
// the volatile reads below keep the optimiser from discarding them. The same
// pattern as ExoticPotion.cpp's kLink* anchors.
spd::Ref<PotionOfExperience> (*volatile const kLinkPotionOfExperience)() =
	[]() { return spd::makeRef<PotionOfExperience>(); };
spd::Ref<PotionOfFrost> (*volatile const kLinkPotionOfFrost)() =
	[]() { return spd::makeRef<PotionOfFrost>(); };
spd::Ref<PotionOfHaste> (*volatile const kLinkPotionOfHaste)() =
	[]() { return spd::makeRef<PotionOfHaste>(); };
spd::Ref<PotionOfHealing> (*volatile const kLinkPotionOfHealing)() =
	[]() { return spd::makeRef<PotionOfHealing>(); };
spd::Ref<PotionOfInvisibility> (*volatile const kLinkPotionOfInvisibility)() =
	[]() { return spd::makeRef<PotionOfInvisibility>(); };
spd::Ref<PotionOfLevitation> (*volatile const kLinkPotionOfLevitation)() =
	[]() { return spd::makeRef<PotionOfLevitation>(); };
spd::Ref<PotionOfLiquidFlame> (*volatile const kLinkPotionOfLiquidFlame)() =
	[]() { return spd::makeRef<PotionOfLiquidFlame>(); };
spd::Ref<PotionOfMindVision> (*volatile const kLinkPotionOfMindVision)() =
	[]() { return spd::makeRef<PotionOfMindVision>(); };
spd::Ref<PotionOfParalyticGas> (*volatile const kLinkPotionOfParalyticGas)() =
	[]() { return spd::makeRef<PotionOfParalyticGas>(); };
spd::Ref<PotionOfPurity> (*volatile const kLinkPotionOfPurity)() =
	[]() { return spd::makeRef<PotionOfPurity>(); };
spd::Ref<PotionOfToxicGas> (*volatile const kLinkPotionOfToxicGas)() =
	[]() { return spd::makeRef<PotionOfToxicGas>(); };

// Java: private static HashMap<Class<? extends Potion>, Float> potionChances
// (:67). A key-order-preserving vector is the port's map: Java's HashMap
// order is unspecified (see the header note), the static block's insertion
// order is deterministic.
struct PotionChance {
	const char* potion;
	float chance;
};

std::vector<PotionChance>& chanceTable() {
	static std::vector<PotionChance> table = {
		{kPotionOfHealing, 3.0f},
		{kPotionOfMindVision, 2.0f},
		{kPotionOfFrost, 2.0f},
		{kPotionOfLiquidFlame, 2.0f},
		{kPotionOfToxicGas, 2.0f},
		{kPotionOfHaste, 2.0f},
		{kPotionOfInvisibility, 2.0f},
		{kPotionOfLevitation, 2.0f},
		{kPotionOfParalyticGas, 2.0f},
		{kPotionOfPurity, 2.0f},
		{kPotionOfExperience, 1.0f},
	};
	return table;
}

// Java: potionChances.put( PotionOfHealing.class, 0f/3f ) (:86, :100).
void setChance(const char* potion, float chance) {
	for (PotionChance& entry : chanceTable()) {
		if (std::strcmp(entry.potion, potion) == 0) {
			entry.chance = chance;
			return;
		}
	}
	// Java's put() would insert a new key; every key here is pre-seeded, so a
	// miss is a port bug, not a state change to guess at.
	spd::throwJavaException("IllegalStateException",
	                        "UnstableBrew: no chance entry for %s", potion);
}

// A snapshot in iteration order, the shape Random::chances expects.
std::vector<std::pair<const char*, float>> chanceWeights() {
	std::vector<std::pair<const char*, float>> weights;
	for (const PotionChance& entry : chanceTable()) {
		weights.emplace_back(entry.potion, entry.chance);
	}
	return weights;
}

// Java's mustThrowPots is PRIVATE to Potion.java; Potion.cpp keeps the port
// file-local, so this is a verbatim mirror of the Java set (:108-122) as JVM
// binary names (the port's Class identity). Potion.h/Potion.cpp are frozen
// for this batch.
bool mustThrowPotion(const char* name) {
	static const char* const names[] = {
		// regular
		"com.shatteredpixel.shatteredpixeldungeon.items.potions."
		"PotionOfToxicGas",
		"com.shatteredpixel.shatteredpixeldungeon.items.potions."
		"PotionOfLiquidFlame",
		"com.shatteredpixel.shatteredpixeldungeon.items.potions."
		"PotionOfParalyticGas",
		"com.shatteredpixel.shatteredpixeldungeon.items.potions."
		"PotionOfFrost",
		// exotic
		"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
		"PotionOfCorrosiveGas",
		"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
		"PotionOfSnapFreeze",
		"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
		"PotionOfShroudingFog",
		"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
		"PotionOfStormClouds",
	};
	for (const char* const candidate : names) {
		if (std::strcmp(name, candidate) == 0) {
			return true;
		}
	}
	return false;
}

// Java: Reflection.newInstance( Random.chances( potionChances ) ) (:89, :93,
// :106, :112). The registry is the port's factory table; a class with no port
// is a loud refusal, never a substituted potion.
spd::Ref<Potion> randomPotion(const char* where) {
	const std::vector<std::pair<const char*, float>> weights = chanceWeights();
	const char* const* const picked =
		spd::game::com::watabou::utils::Random::chances(weights);
	if (picked == nullptr) {
		// Java: Reflection.newInstance( null ) throws NPE.
		spd::throwJavaException(
			"NullPointerException",
			"%s: Random.chances returned null (the weight sum is not "
			"positive)",
			where);
	}
	spd::Bundlable* const raw = spd::newInstance(*picked);
	if (raw == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"%s: no C++ class is registered under the Java name \"%s\"",
			where, *picked);
	}
	// Java's unchecked (Potion) cast: the catalogue only names potions.
	return spd::Ref<Potion>(static_cast<Potion*>(raw));
}

void readAnchors() {
	(void)kLinkPotionOfExperience;
	(void)kLinkPotionOfFrost;
	(void)kLinkPotionOfHaste;
	(void)kLinkPotionOfHealing;
	(void)kLinkPotionOfInvisibility;
	(void)kLinkPotionOfLevitation;
	(void)kLinkPotionOfLiquidFlame;
	(void)kLinkPotionOfMindVision;
	(void)kLinkPotionOfParalyticGas;
	(void)kLinkPotionOfPurity;
	(void)kLinkPotionOfToxicGas;
}

}  // namespace

// Java (:55-60): Brew's list (DROP, THROW) plus DRINK.
UnstableBrew::UnstableBrew() {
	image_ = sprites::ItemSpriteSheet::BREW_UNSTABLE;
}

spd::ArrayList<spd::String> UnstableBrew::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Brew::actions(hero);
	actions.add(spd::String(AC_DRINK));
	return actions;
}

// Java (:62-65).
spd::String UnstableBrew::defaultAction() {
	return spd::String(AC_CHOOSE);
}

// Java (:82-102).
void UnstableBrew::apply(actors::hero::Hero* hero) {
	readAnchors();

	const bool noHealing =
		Dungeon::isChallenged(Challenges::NO_HEALING);
	// Don't allow this to roll healing in pharma.
	if (noHealing) {
		setChance(kPotionOfHealing, 0.0f);
	}

	spd::Ref<Potion> p = randomPotion("UnstableBrew::apply");

	// reroll the potion if it wasn't a good potion to drink
	while (mustThrowPotion(p->javaClassName())) {
		p = randomPotion("UnstableBrew::apply");
	}

	p->anonymize();
	p->apply(hero);

	if (noHealing) {
		setChance(kPotionOfHealing, 3.0f);
	}
}

// Java (:104-118).
void UnstableBrew::shatter(int32_t cell) {
	readAnchors();

	spd::Ref<Potion> p = randomPotion("UnstableBrew::shatter");

	// reroll the potion if it wasn't a 'harmful' potion to throw
	// levitation does harm enemies, but purity doesn't so it's skipped here
	while (!mustThrowPotion(p->javaClassName()) &&
	       !p->isInstanceOf(kPotionOfLevitation)) {
		p = randomPotion("UnstableBrew::shatter");
	}

	p->anonymize();
	curItem = p;
	p->shatter(cell);
}

// Java (:125-129): lower values, as it's cheaper to make.
int UnstableBrew::value() {
	return 40 * quantity();
}

// Java (:131-134).
int UnstableBrew::energyVal() {
	return 8 * quantity();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* UnstableBrew::javaClassName() const {
	return kName;
}

const messages::MessageClass* UnstableBrew::staticMessageClass() {
	static const messages::MessageClass kUnstableBrewClass{
		kName, Brew::staticMessageClass()};
	return &kUnstableBrewClass;
}

const messages::MessageClass* UnstableBrew::messageClass() const {
	return staticMessageClass();
}

bool UnstableBrew::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Brew::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredUnstableBrew = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.UnstableBrew",
	UnstableBrew);

}  // namespace

}  // namespace brews
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
