// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// Scroll (SPN v4.0.3), implementation. Scroll.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/Scroll.h"

#include <cstddef>
#include <cstring>
#include <set>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";
// Nested classes use Java's binary name ('$'): the registry and Messages are
// both keyed by it.
const char* const kPlaceHolderName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll$PlaceHolder";

// The three buffs execute() consults. None is ported, so Char::buff() can
// only answer null for them today; the checks stay so a future port cannot
// silently change the branch.
const char* const kMagicImmuneName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
const char* const kBlindnessName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kBookRechargeName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"UnstableSpellbook$bookRecharge";

// SEAM (see Scroll.h): ItemStatusHandler.known, keyed by JVM binary name.
// Class-level like Java's handler, so identifying one instance identifies the
// class.
std::set<std::string>& knownClasses() {
	static std::set<std::string> known;
	return known;
}

}  // namespace

Scroll::Scroll() {
	// Java (:99-102).
	stackable = true;
	defaultAction_ = spd::String(AC_READ);
	// Java (:138-141): super(); reset();
	reset();
}

// Java (:147-150).
void Scroll::anonymize() {
	if (!isKnown()) {
		// image = ItemSpriteSheet.SCROLL_HOLDER -- unported asset id.
	}
	anonymous = true;
}

// Java (:153-163).
void Scroll::reset() {
	Item::reset();
	// handler != null && handler.contains(this): the handler (and the random
	// rune/sprite assignment) is not ported. Java's else branch:
	rune = spd::String("KAUNAN");
	// image = ItemSpriteSheet.SCROLL_KAUNAN -- unported asset id.
}

// Java (:165-170).
spd::ArrayList<spd::String> Scroll::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = Item::actions(hero);
	actions.add(spd::String(AC_READ));
	return actions;
}

// Java (:172-192).
void Scroll::execute(actors::hero::Hero* hero, const spd::String& action) {
	Item::execute(hero, action);

	if (action.equals(AC_READ)) {
		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Scroll::execute: hero is null (Java NPE'd at hero.buff, "
				"Scroll.java:179)");
		}
		if (hero->buff(kMagicImmuneName) != nullptr) {
			unportedMethod("Scroll::execute(READ)",
			               "MagicImmune and GLog");
		} else if (hero->buff(kBlindnessName) != nullptr) {
			unportedMethod("Scroll::execute(READ)", "Blindness and GLog");
		} else if (hero->buff(kBookRechargeName) != nullptr) {
			unportedMethod("Scroll::execute(READ)",
			               "UnstableSpellbook and GLog");
		} else {
			doRead();
		}
	}
}

// Java (:194). Abstract in Java; the generated scrolls inherit this.
void Scroll::doRead() {
	unportedMethod("Scroll::doRead", "the scroll effect");
}

// Java (:196-209).
void Scroll::readAnimation() {
	unportedMethod("Scroll::readAnimation",
	               "Invisibility.dispel, HeroSprite, Catalog and Talent");
}

// Java (:211-213) + the identification seam (see Scroll.h).
bool Scroll::isKnown() const {
	return anonymous || knownClasses().count(javaClassName()) != 0;
}

// Java (:215-227).
void Scroll::setKnown() {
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

// Java (:229-237).
Item& Scroll::identify(bool byHero) {
	Item::identify(byHero);
	if (!isKnown()) {
		setKnown();
	}
	return *this;
}

// Java (:239-242).
spd::String Scroll::name() {
	return isKnown() ? Item::name()
	                 : messages::Messages::get(messageClass(), rune);
}

// Java (:244-248).
spd::String Scroll::info() {
	// Java's anonymous && (handler == null || !handler.isKnown(this)). The
	// handler is the known-class set here, which is never null.
	return (anonymous && knownClasses().count(javaClassName()) == 0)
	           ? desc()
	           : Item::info();
}

// Java (:250-253).
spd::String Scroll::desc() {
	return isKnown()
	           ? Item::desc()
	           : messages::Messages::get(messageClass(), "unknown_desc");
}

// Java (:255-258).
bool Scroll::isUpgradable() {
	return false;
}

// Java (:260-263).
bool Scroll::isIdentified() {
	return isKnown();
}

// Java (:277-280).
int Scroll::value() {
	return 30 * quantity();
}

// Java (:282-285).
int Scroll::energyVal() {
	return 6 * quantity();
}

// ---------------------------------------------------------------------------
// PlaceHolder (:287-306)
// ---------------------------------------------------------------------------

// Java (:289-292): `{ image = ItemSpriteSheet.SCROLL_HOLDER; }`.
Scroll::PlaceHolder::PlaceHolder() {
	// image = ItemSpriteSheet.SCROLL_HOLDER -- unported asset id.
}

// Java (:293-297). LOUD STUB: ExoticScroll's maps are unported.
bool Scroll::PlaceHolder::isSimilar(const Item& item) const {
	(void)item;
	unportedMethod("Scroll::PlaceHolder::isSimilar", "ExoticScroll");
}

// Java (:299-301): empty in Java, and empty here.
void Scroll::PlaceHolder::doRead() {}

// Java (:302-305).
spd::String Scroll::PlaceHolder::info() {
	return spd::String();
}

const char* Scroll::PlaceHolder::javaClassName() const {
	return kPlaceHolderName;
}

const messages::MessageClass* Scroll::PlaceHolder::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kScrollClass{
		kName, &kItemClass};
	static const messages::MessageClass kPlaceHolderClass{
		kPlaceHolderName, &kScrollClass};
	return &kPlaceHolderClass;
}

const messages::MessageClass* Scroll::PlaceHolder::messageClass() const {
	return staticMessageClass();
}

bool Scroll::PlaceHolder::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kPlaceHolderName) == 0 ||
	       Scroll::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Scroll::javaClassName() const {
	return kName;
}

const messages::MessageClass* Scroll::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kScrollClass{kName, &kItemClass};
	return &kScrollClass;
}

const messages::MessageClass* Scroll::messageClass() const {
	return staticMessageClass();
}

bool Scroll::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredScroll = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll", Scroll);
const bool kRegisteredPlaceHolder = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll$PlaceHolder",
	Scroll::PlaceHolder);

}  // namespace

}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
