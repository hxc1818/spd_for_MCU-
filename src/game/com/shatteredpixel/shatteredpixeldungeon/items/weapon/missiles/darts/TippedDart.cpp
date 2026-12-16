// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// missiles.darts.TippedDart (SPN v4.0.3), implementation. TippedDart.h owns
// the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/TippedDart.h"

#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/AdrenalineDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/BlindingDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/ChillingDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/CleansingDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/DisplacingDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/HealingDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/HolyDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/IncendiaryDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/ParalyticDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/PoisonDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/RotDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/ShockingDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace missiles {
namespace darts {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
	"TippedDart";
const char* const kChargedShotName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"Crossbow$ChargedShot";
const char* const kPlants =
	"com.shatteredpixel.shatteredpixeldungeon.plants.";
const char* const kDarts =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts.";

// Static-archive linkage anchors (Armor.cpp/Food.cpp/MeleeWeapon.cpp's kLink*
// pattern): getTipped() names the tipped dart classes only as registry strings,
// and each dart lives in its own TU whose only global effect is its
// SPD_REGISTER_CLASS initializer. A static library drops an archive member that
// no one references, and the registry then refuses the class by name. These
// never-called thunks supply the missing constructor references; the volatile
// reads in keepDartLinkersAlive() stop the optimiser from discarding them (a
// plain (void) is dropped at -O2).
spd::Ref<AdrenalineDart> (*volatile const kLinkAdrenalineDart)() = []() {
	return spd::makeRef<AdrenalineDart>();
};
spd::Ref<BlindingDart> (*volatile const kLinkBlindingDart)() = []() {
	return spd::makeRef<BlindingDart>();
};
spd::Ref<ChillingDart> (*volatile const kLinkChillingDart)() = []() {
	return spd::makeRef<ChillingDart>();
};
spd::Ref<CleansingDart> (*volatile const kLinkCleansingDart)() = []() {
	return spd::makeRef<CleansingDart>();
};
spd::Ref<DisplacingDart> (*volatile const kLinkDisplacingDart)() = []() {
	return spd::makeRef<DisplacingDart>();
};
spd::Ref<HealingDart> (*volatile const kLinkHealingDart)() = []() {
	return spd::makeRef<HealingDart>();
};
spd::Ref<HolyDart> (*volatile const kLinkHolyDart)() = []() {
	return spd::makeRef<HolyDart>();
};
spd::Ref<IncendiaryDart> (*volatile const kLinkIncendiaryDart)() = []() {
	return spd::makeRef<IncendiaryDart>();
};
spd::Ref<ParalyticDart> (*volatile const kLinkParalyticDart)() = []() {
	return spd::makeRef<ParalyticDart>();
};
spd::Ref<PoisonDart> (*volatile const kLinkPoisonDart)() = []() {
	return spd::makeRef<PoisonDart>();
};
spd::Ref<RotDart> (*volatile const kLinkRotDart)() = []() {
	return spd::makeRef<RotDart>();
};
spd::Ref<ShockingDart> (*volatile const kLinkShockingDart)() = []() {
	return spd::makeRef<ShockingDart>();
};

// Volatile reads: the anchors above must not be dropped as unused.
void keepDartLinkersAlive() {
	(void)kLinkAdrenalineDart;
	(void)kLinkBlindingDart;
	(void)kLinkChillingDart;
	(void)kLinkCleansingDart;
	(void)kLinkDisplacingDart;
	(void)kLinkHealingDart;
	(void)kLinkHolyDart;
	(void)kLinkIncendiaryDart;
	(void)kLinkParalyticDart;
	(void)kLinkPoisonDart;
	(void)kLinkRotDart;
	(void)kLinkShockingDart;
}

// Java (:223-237): the static block, in declaration order. Class objects
// become JVM binary names (-fno-rtti).
spd::ArrayList<std::pair<spd::String, spd::String>> makeTypes() {
	spd::ArrayList<std::pair<spd::String, spd::String>> list;
	list.add(std::make_pair(spd::String(kPlants) + "Rotberry$Seed",
	                        spd::String(kDarts) + "RotDart"));
	list.add(std::make_pair(spd::String(kPlants) + "Sungrass$Seed",
	                        spd::String(kDarts) + "HealingDart"));
	list.add(std::make_pair(spd::String(kPlants) + "Fadeleaf$Seed",
	                        spd::String(kDarts) + "DisplacingDart"));
	list.add(std::make_pair(spd::String(kPlants) + "Icecap$Seed",
	                        spd::String(kDarts) + "ChillingDart"));
	list.add(std::make_pair(spd::String(kPlants) + "Firebloom$Seed",
	                        spd::String(kDarts) + "IncendiaryDart"));
	list.add(std::make_pair(spd::String(kPlants) + "Sorrowmoss$Seed",
	                        spd::String(kDarts) + "PoisonDart"));
	list.add(std::make_pair(spd::String(kPlants) + "Swiftthistle$Seed",
	                        spd::String(kDarts) + "AdrenalineDart"));
	list.add(std::make_pair(spd::String(kPlants) + "Blindweed$Seed",
	                        spd::String(kDarts) + "BlindingDart"));
	list.add(std::make_pair(spd::String(kPlants) + "Stormvine$Seed",
	                        spd::String(kDarts) + "ShockingDart"));
	list.add(std::make_pair(spd::String(kPlants) + "Earthroot$Seed",
	                        spd::String(kDarts) + "ParalyticDart"));
	list.add(std::make_pair(spd::String(kPlants) + "Mageroyal$Seed",
	                        spd::String(kDarts) + "CleansingDart"));
	list.add(std::make_pair(spd::String(kPlants) + "Starflower$Seed",
	                        spd::String(kDarts) + "HolyDart"));
	return list;
}

// Java's types.get(key) / types.containsKey(key): the mapped dart class name,
// or null when the seed is not in the table.
const spd::String* dartForSeed(const spd::String& seedName) {
	for (const std::pair<spd::String, spd::String>& entry :
	     TippedDart::types) {
		if (entry.first.equals(seedName)) {
			return &entry.second;
		}
	}
	return nullptr;
}

}  // namespace

// Java (:150): public static int lostDarts = 0;
int TippedDart::lostDarts = 0;

// Java (:165): private static int targetPos = -1;
int TippedDart::targetPos = -1;

// Java (:223): public static final LinkedHashMap<...> types; filled by the
// static block above.
spd::ArrayList<std::pair<spd::String, spd::String>> TippedDart::types =
	makeTypes();

// Java (:60-64) and (:167-169): both instance initialisers. The subclass
// constructor runs after Dart's, so tier/baseUses replace the plain dart's.
TippedDart::TippedDart() {
	tier = 2;
	baseUses = 1.0f;
	useRoundingInDurabilityCalc = false;
}

// Java (:68-74).
spd::ArrayList<spd::String> TippedDart::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Dart::actions(hero);
	actions.remove(spd::String(Dart::AC_TIP));
	actions.add(spd::String(AC_CLEAN));
	return actions;
}

// Java (:76-123). The CLEAN branch is the WndOptions callback that swaps
// tipped darts for plain ones; every statement in it touches an unported
// dependency (ItemSprite, detachAll/collect, the hero sprite), so it aborts
// as a whole rather than half-running a UI flow.
void TippedDart::execute(actors::hero::Hero* hero,
                         const spd::String& action) {
	Dart::execute(hero, action);
	if (action.equals(AC_CLEAN)) {
		unportedMethod("TippedDart::execute(CLEAN)",
		               "ItemSprite, Item::detachAll, Item::collect and the "
		               "hero sprite");
	}
}

// Java (:152-163).
Item& TippedDart::merge(Item& other) {
	const int total = quantity() + other.quantity();
	MissileWeapon::merge(other);
	const int extra = total - quantity();

	// need to spawn waste tipped darts as regular darts
	if (extra > 0) {
		lostDarts += extra;
	}
	return *this;
}

// Java (:171-215).
float TippedDart::durabilityPerUse(int32_t level) {
	float use = MissileWeapon::durabilityPerUse(level);

	if (Dungeon::hero != nullptr) {
		use /= static_cast<float>(
			1 + Dungeon::hero->pointsInTalent(
			        actors::hero::Talent::DURABLE_TIPS));

		// Java then scans Actor.chars() for WandOfRegrowth.Lotus at
		// targetPos and at curUser/hero pos to apply seedPreservation.
		unportedMethod("TippedDart::durabilityPerUse",
		               "WandOfRegrowth::Lotus (the instanceof test has no "
		               "-fno-rtti seam on Char)");
	}

	// Java: float usages = Math.round(MAX_DURABILITY/use);
	//
	// When the base capped at 100 uses it returned 0, and Java's
	// Math.round(+infinity) saturates to Integer.MAX_VALUE -- the >= 100
	// check below then returns 0. C++'s float-to-int cast of infinity is
	// undefined, so handle that Java case explicitly.
	if (use <= 0.0f) {
		return 0.0f;
	}
	float usages = static_cast<float>(spd::Math::round(MAX_DURABILITY / use));

	// grants 3+lvl extra uses with charged shot (:206-208); bow is null
	// while Crossbow is unported.
	if (bow != nullptr && Dungeon::hero != nullptr &&
	    Dungeon::hero->buff(kChargedShotName) != nullptr) {
		unportedMethod("TippedDart::durabilityPerUse", "Crossbow$ChargedShot");
	}

	// at 100 uses, items just last forever.
	if (usages >= 100.0f) {
		return 0.0f;
	}

	// add a tiny amount to account for rounding error for calculations like
	// 1/3
	return (MAX_DURABILITY / usages) + 0.001f;
}

// Java (:217-221): value of a regular dart plus half of the seed.
int TippedDart::value() {
	return spd::Math::round(7.5f * static_cast<float>(quantity()));
}

// Java (:239-241). Reflection.newInstance(types.get(s.getClass())) becomes a
// registry lookup of the mapped JVM name; the (TippedDart) cast is Java's
// unchecked cast, safe because the table only maps to TippedDart subclasses.
spd::Ref<TippedDart> TippedDart::getTipped(plants::Plant::Seed& s,
                                          int quantity) {
	keepDartLinkersAlive();
	const spd::String* const dartName =
		dartForSeed(spd::String(s.javaClassName()));
	if (dartName == nullptr) {
		// Java: types.get(...) is null -> Reflection.newInstance(null) NPEs.
		spd::throwJavaException(
			"NullPointerException",
			"TippedDart::getTipped: no dart is mapped to seed class \"%s\" "
			"(Java NPE'd in Reflection.newInstance, TippedDart.java:240)",
			s.javaClassName());
	}
	spd::Bundlable* const raw = spd::newInstance(dartName->c_str());
	if (raw == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"TippedDart::getTipped: no C++ class is registered under \"%s\"",
			dartName->c_str());
	}
	const spd::Ref<TippedDart> dart(static_cast<TippedDart*>(raw));
	dart->quantity(quantity);
	return dart;
}

// Java (:243-251).
spd::Ref<TippedDart> TippedDart::randomTipped(int quantity) {
	spd::Ref<Item> s;
	do {
		s = Generator::randomUsingDefaults(Generator::Category::SEED);
	} while (dartForSeed(spd::String(s->javaClassName())) == nullptr);

	return getTipped(static_cast<plants::Plant::Seed&>(*s), quantity);
}

// Java (:127-147). super.rangedHit is a loud stub in this tree; the tail
// (spawn a plain dart, Catalog.countUse, stick it to the enemy through
// PinCushion or drop it) is therefore unreachable, and its first unique
// dependency is Catalog.
void TippedDart::rangedHit(actors::Char* enemy, int32_t cell) {
	targetPos = cell;
	MissileWeapon::rangedHit(enemy, cell);

	// need to spawn a dart
	if (durability <= 0 && !spawnedForEffect) {
		const spd::Ref<Dart> d = spd::makeRef<Dart>();
		d->quantity(1);
		// Java: Catalog.countUse(getClass()); then, when sticky and the
		// enemy is alive and not an ally, Buff.affect(enemy, PinCushion)
		// and p.stick(d); otherwise Dungeon.level.drop(d, enemy.pos).
		unportedMethod("TippedDart::rangedHit", "Catalog");
	}
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const messages::MessageClass* TippedDart::staticMessageClass() {
	static const messages::MessageClass kTippedDartClass{
		kName, Dart::staticMessageClass()};
	return &kTippedDartClass;
}

const messages::MessageClass* TippedDart::messageClass() const {
	return staticMessageClass();
}

bool TippedDart::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Dart::isInstanceOf(javaClassName);
}

}  // namespace darts
}  // namespace missiles
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
