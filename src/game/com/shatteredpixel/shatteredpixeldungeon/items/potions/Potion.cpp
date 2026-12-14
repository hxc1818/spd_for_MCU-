// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// Potion (SPN v4.0.3), implementation. Potion.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"

#include <cstddef>
#include <cstring>
#include <initializer_list>
#include <set>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion";
// Nested classes use Java's binary name ('$'): the registry and Messages are
// both keyed by it.
const char* const kPlaceHolderName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion$PlaceHolder";

// Java's mustThrowPots / canThrowPots (:108-134) are Class sets. With no RTTI
// the port's identity is the JVM binary name, so the sets are name lists; the
// exotic/elixir/brew entries name classes this build has not ported yet, which
// is fine -- a name that cannot be constructed is simply never matched.
const char* const kAquaBrew =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.AquaBrew";
const char* const kPotionOfStormClouds =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfStormClouds";
const char* const kBrew =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.Brew";

bool oneOf(const char* name, std::initializer_list<const char*> names) {
	for (const char* candidate : names) {
		if (std::strcmp(name, candidate) == 0) return true;
	}
	return false;
}

// Java (:108-122).
bool mustThrow(const char* name) {
	return oneOf(name, {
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
	});
}

// Java (:124-134).
bool canThrow(const char* name) {
	return oneOf(name, {
		"com.shatteredpixel.shatteredpixeldungeon.items.potions."
		"PotionOfPurity",
		"com.shatteredpixel.shatteredpixeldungeon.items.potions."
		"PotionOfLevitation",
		// exotic
		"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
		"PotionOfCleansing",
		// elixirs
		"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs."
		"ElixirOfHoneyedHealing",
	});
}

// SEAM (see Potion.h): ItemStatusHandler.known, keyed by JVM binary name.
// Class-level like Java's handler, so identifying one instance identifies the
// class.
std::set<std::string>& knownClasses() {
	static std::set<std::string> known;
	return known;
}

}  // namespace

Potion::Potion() {
	// Java (:145-148).
	stackable = true;
	defaultAction_ = spd::String(AC_DRINK);
	// Java (:184-187): super(); reset();
	reset();
}

// Java (:193-196).
void Potion::anonymize() {
	if (!isKnown()) {
		// image = ItemSpriteSheet.POTION_HOLDER -- unported asset id.
	}
	anonymous = true;
}

// Java (:198-208).
void Potion::reset() {
	Item::reset();
	// handler != null && handler.contains(this): the handler (and the random
	// colour/sprite assignment) is not ported. Java's else branch:
	color = spd::String("crimson");
	// image = ItemSpriteSheet.POTION_CRIMSON -- unported asset id.
}

// Java (:210-219).
spd::String Potion::defaultAction() {
	const char* const name = javaClassName();
	if (isKnown() && mustThrow(name)) {
		return spd::String(AC_THROW);
	} else if (isKnown() && canThrow(name)) {
		return spd::String(AC_CHOOSE);
	} else {
		return spd::String(AC_DRINK);
	}
}

// Java (:221-226).
spd::ArrayList<spd::String> Potion::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Item::actions(hero);
	actions.add(spd::String(AC_DRINK));
	return actions;
}

// Java (:228-260).
void Potion::execute(actors::hero::Hero* hero, const spd::String& action) {
	Item::execute(hero, action);

	if (action.equals(AC_CHOOSE)) {
		unportedMethod("Potion::execute(CHOOSE)", "GameScene and WndUseItem");
	} else if (action.equals(AC_DRINK)) {
		if (isKnown() && mustThrow(javaClassName())) {
			unportedMethod("Potion::execute(DRINK)",
			               "WndOptions, ItemSprite and GameScene");
		} else {
			drink(hero);
		}
	}
}

// Java (:262-286).
void Potion::doThrow(actors::hero::Hero* hero) {
	if (isKnown() && !mustThrow(javaClassName()) &&
	    !canThrow(javaClassName())) {
		unportedMethod("Potion::doThrow", "GameScene, WndOptions and ItemSprite");
	} else {
		Item::doThrow(hero);
	}
}

// Java (:288-306).
void Potion::drink(actors::hero::Hero* hero) {
	(void)hero;
	unportedMethod("Potion::drink",
	               "Hero::belongings.backpack, Sample, HeroSprite, Catalog and "
	               "Talent");
}

// Java (:308-330).
void Potion::onThrow(int32_t cell) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Potion::onThrow: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.map, Potion.java:310)");
	}
	if (Dungeon::level->map[static_cast<size_t>(cell)] == levels::Terrain::WELL ||
	    Dungeon::level->pit[static_cast<size_t>(cell)]) {
		Item::onThrow(cell);
	} else {
		const char* const name = javaClassName();
		// aqua brew and storm clouds specifically don't press cells.
		if (std::strcmp(name, kAquaBrew) != 0 &&
		    std::strcmp(name, kPotionOfStormClouds) != 0) {
			Dungeon::level->pressCell(cell);
		}
		shatter(cell);
		if (!anonymous &&
		    (mustThrow(name) || canThrow(name) ||
		     std::strcmp(name, kBrew) == 0)) {
			unportedMethod("Potion::onThrow",
			               "Catalog.countUse and Talent.onPotionUsed");
		}
	}
}

// Java (:332-334).
void Potion::apply(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Potion::apply: hero is null (Java NPE'd at hero.pos, "
			"Potion.java:333)");
	}
	shatter(hero->pos);
}

// Java (:336-342).
void Potion::shatter(int32_t cell) {
	(void)cell;
	unportedMethod("Potion::shatter", "Splash, GLog and Sample");
}

// Java (:344-347).
void Potion::cast(actors::hero::Hero* user, int32_t dst) {
	Item::cast(user, dst);
}

// Java (:349-351) + the identification seam (see Potion.h).
bool Potion::isKnown() const {
	return anonymous ||
	       knownClasses().count(javaClassName()) != 0;
}

// Java (:353-365).
void Potion::setKnown() {
	if (!anonymous) {
		if (!isKnown()) {
			knownClasses().insert(javaClassName());
			updateQuickslot();
		}
		if (Dungeon::hero != nullptr && Dungeon::hero->isAlive()) {
			// TODO: Catalog::setSeen(getClass()) and
			// Statistics::itemTypesDiscovered.add(getClass()) once those
			// classes are ported.
		}
	}
}

// Java (:367-375).
Item& Potion::identify(bool byHero) {
	Item::identify(byHero);
	if (!isKnown()) {
		setKnown();
	}
	return *this;
}

// Java (:377-380).
spd::String Potion::name() {
	return isKnown() ? Item::name()
	                 : messages::Messages::get(messageClass(), color);
}

// Java (:382-386).
spd::String Potion::info() {
	// Java's anonymous && (handler == null || !handler.isKnown(this)). The
	// handler is the known-class set here, which is never null.
	return (anonymous && knownClasses().count(javaClassName()) == 0)
	           ? desc()
	           : Item::info();
}

// Java (:388-391).
spd::String Potion::desc() {
	return isKnown()
	           ? Item::desc()
	           : messages::Messages::get(messageClass(), "unknown_desc");
}

// Java (:393-396).
bool Potion::isIdentified() {
	return isKnown();
}

// Java (:398-401).
bool Potion::isUpgradable() {
	return false;
}

// Java (:440-443).
int Potion::value() {
	return 30 * quantity();
}

// Java (:445-448).
int Potion::energyVal() {
	return 6 * quantity();
}

// Java (:415-417).
int Potion::splashColor() {
	unportedMethod("Potion::splashColor", "ItemSprite colour picking");
}

// Java (:419-438).
void Potion::splash(int32_t cell) {
	(void)cell;
	unportedMethod("Potion::splash", "Fire, Char, Buff and Splash");
}

// ---------------------------------------------------------------------------
// PlaceHolder (:450-466)
// ---------------------------------------------------------------------------

// Java (:452-455): `{ image = ItemSpriteSheet.POTION_HOLDER; }`.
Potion::PlaceHolder::PlaceHolder() {
	// image = ItemSpriteSheet.POTION_HOLDER -- unported asset id.
}

// Java (:457-460). LOUD STUB: ExoticPotion's maps are unported.
bool Potion::PlaceHolder::isSimilar(const Item& item) const {
	(void)item;
	unportedMethod("Potion::PlaceHolder::isSimilar", "ExoticPotion");
}

// Java (:462-465).
spd::String Potion::PlaceHolder::info() {
	return spd::String();
}

const char* Potion::PlaceHolder::javaClassName() const {
	return kPlaceHolderName;
}

const messages::MessageClass* Potion::PlaceHolder::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kPotionClass{
		kName, &kItemClass};
	static const messages::MessageClass kPlaceHolderClass{
		kPlaceHolderName, &kPotionClass};
	return &kPlaceHolderClass;
}

const messages::MessageClass* Potion::PlaceHolder::messageClass() const {
	return staticMessageClass();
}

bool Potion::PlaceHolder::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kPlaceHolderName) == 0 ||
	       Potion::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Potion::javaClassName() const {
	return kName;
}

const messages::MessageClass* Potion::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kPotionClass{kName, &kItemClass};
	return &kPotionClass;
}

const messages::MessageClass* Potion::messageClass() const {
	return staticMessageClass();
}

bool Potion::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredPotion = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion", Potion);
const bool kRegisteredPlaceHolder = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion$PlaceHolder",
	Potion::PlaceHolder);

}  // namespace

}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
