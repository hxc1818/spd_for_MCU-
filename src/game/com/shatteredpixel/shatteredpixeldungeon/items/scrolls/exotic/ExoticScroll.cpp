// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.
// ExoticScroll (SPN v4.0.3), implementation. ExoticScroll.h owns the port's
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ExoticScroll.h"

#include <cstring>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfIdentify.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfLullaby.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfMagicMapping.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfMirrorImage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRecharging.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRemoveCurse.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRetribution.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTerror.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTransmutation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfUpgrade.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfAntiMagic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfChallenge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfDivination.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfDread.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfEnchantment.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfForesight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfMetamorphosis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfMysticalEnergy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfPassage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfPrismaticImage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfPsionicBlast.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfSirensSong.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {
namespace exotic {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ExoticScroll";
const char* const kScrollName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";

// Java (:50-84): the 12 pairs of the static initialiser, in the same insertion
// order (LinkedHashMap). JVM binary names are the port's class identity.
struct Pair {
	const char* regular;
	const char* exotic;
};

const Pair kPairs[] = {
	{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfUpgrade",
	 "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfEnchantment"},
	{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfIdentify",
	 "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfDivination"},
	{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRemoveCurse",
	 "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfAntiMagic"},
	{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfMirrorImage",
	 "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfPrismaticImage"},
	{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRecharging",
	 "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfMysticalEnergy"},
	{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfTeleportation",
	 "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfPassage"},
	{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfLullaby",
	 "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfSirensSong"},
	{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfMagicMapping",
	 "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfForesight"},
	{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRage",
	 "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfChallenge"},
	{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRetribution",
	 "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfPsionicBlast"},
	{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfTerror",
	 "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfDread"},
	{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfTransmutation",
	 "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfMetamorphosis"},
};

// Static-archive linkage anchors: the regular scrolls are named in the pair
// table only by their dotted strings, so a static library would drop each
// ScrollOf*.cpp.obj and with it the SPD_REGISTER_CLASS initializer, making
// spd::newInstance() return null for a class that IS ported. Each never-called
// thunk supplies the missing reference: constructing the scroll names its
// constructor (and its vtable). The volatile reads in newRegularCounterpart()
// keep the optimiser from discarding them (see Warlock.cpp's kLinkDegrade).
spd::Ref<ScrollOfIdentify> (*volatile const kLinkScrollOfIdentify)() =
	[]() { return spd::makeRef<ScrollOfIdentify>(); };
spd::Ref<ScrollOfLullaby> (*volatile const kLinkScrollOfLullaby)() =
	[]() { return spd::makeRef<ScrollOfLullaby>(); };
spd::Ref<ScrollOfMagicMapping> (*volatile const kLinkScrollOfMagicMapping)() =
	[]() { return spd::makeRef<ScrollOfMagicMapping>(); };
spd::Ref<ScrollOfMirrorImage> (*volatile const kLinkScrollOfMirrorImage)() =
	[]() { return spd::makeRef<ScrollOfMirrorImage>(); };
spd::Ref<ScrollOfRage> (*volatile const kLinkScrollOfRage)() =
	[]() { return spd::makeRef<ScrollOfRage>(); };
spd::Ref<ScrollOfRecharging> (*volatile const kLinkScrollOfRecharging)() =
	[]() { return spd::makeRef<ScrollOfRecharging>(); };
spd::Ref<ScrollOfRemoveCurse> (*volatile const kLinkScrollOfRemoveCurse)() =
	[]() { return spd::makeRef<ScrollOfRemoveCurse>(); };
spd::Ref<ScrollOfRetribution> (*volatile const kLinkScrollOfRetribution)() =
	[]() { return spd::makeRef<ScrollOfRetribution>(); };
spd::Ref<ScrollOfTeleportation> (*volatile const kLinkScrollOfTeleportation)() =
	[]() { return spd::makeRef<ScrollOfTeleportation>(); };
spd::Ref<ScrollOfTerror> (*volatile const kLinkScrollOfTerror)() =
	[]() { return spd::makeRef<ScrollOfTerror>(); };
spd::Ref<ScrollOfTransmutation> (*volatile const kLinkScrollOfTransmutation)() =
	[]() { return spd::makeRef<ScrollOfTransmutation>(); };
spd::Ref<ScrollOfUpgrade> (*volatile const kLinkScrollOfUpgrade)() =
	[]() { return spd::makeRef<ScrollOfUpgrade>(); };

// The same anchor for the twelve hand-ported exotic scrolls: nothing in this
// TU constructs them, yet their SPD_REGISTER_CLASS initializers must run for
// the save registry (and ExoticScroll's own map-driven lookups) to know them.
// The volatile reads in reset() keep the thunks.
spd::Ref<ScrollOfAntiMagic> (*volatile const kLinkScrollOfAntiMagic)() =
	[]() { return spd::makeRef<ScrollOfAntiMagic>(); };
spd::Ref<ScrollOfChallenge> (*volatile const kLinkScrollOfChallenge)() =
	[]() { return spd::makeRef<ScrollOfChallenge>(); };
spd::Ref<ScrollOfDivination> (*volatile const kLinkScrollOfDivination)() =
	[]() { return spd::makeRef<ScrollOfDivination>(); };
spd::Ref<ScrollOfDread> (*volatile const kLinkScrollOfDread)() =
	[]() { return spd::makeRef<ScrollOfDread>(); };
spd::Ref<ScrollOfEnchantment> (*volatile const kLinkScrollOfEnchantment)() =
	[]() { return spd::makeRef<ScrollOfEnchantment>(); };
spd::Ref<ScrollOfForesight> (*volatile const kLinkScrollOfForesight)() =
	[]() { return spd::makeRef<ScrollOfForesight>(); };
spd::Ref<ScrollOfMetamorphosis> (*volatile const kLinkScrollOfMetamorphosis)() =
	[]() { return spd::makeRef<ScrollOfMetamorphosis>(); };
spd::Ref<ScrollOfMysticalEnergy> (*volatile const kLinkScrollOfMysticalEnergy)() =
	[]() { return spd::makeRef<ScrollOfMysticalEnergy>(); };
spd::Ref<ScrollOfPassage> (*volatile const kLinkScrollOfPassage)() =
	[]() { return spd::makeRef<ScrollOfPassage>(); };
spd::Ref<ScrollOfPrismaticImage> (*volatile const kLinkScrollOfPrismaticImage)() =
	[]() { return spd::makeRef<ScrollOfPrismaticImage>(); };
spd::Ref<ScrollOfPsionicBlast> (*volatile const kLinkScrollOfPsionicBlast)() =
	[]() { return spd::makeRef<ScrollOfPsionicBlast>(); };
spd::Ref<ScrollOfSirensSong> (*volatile const kLinkScrollOfSirensSong)() =
	[]() { return spd::makeRef<ScrollOfSirensSong>(); };

// Java: Reflection.newInstance(exoToReg.get(getClass())). The mapping itself is
// always representable; constructing the counterpart is not when it is
// unported, and the registry's stub then aborts naming the Java class. A class
// with no mapping at all is refused here (Java NPEs on newInstance(null)).
spd::Ref<Scroll> newRegularCounterpart(const ExoticScroll& exotic,
                                      const char* method) {
	const char* const regular = ExoticScroll::regularFor(exotic.javaClassName());
	if (regular == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ExoticScroll::%s: %s is not a key of exoToReg (Java: "
			"Reflection.newInstance(null))",
			method, exotic.javaClassName());
	}
	// Linker anchors, not calls: see kLinkScrollOfIdentify. The volatile
	// loads are what keep the ScrollOf*.cpp.obj files (and their
	// registrations) in the link.
	(void)kLinkScrollOfIdentify;
	(void)kLinkScrollOfLullaby;
	(void)kLinkScrollOfMagicMapping;
	(void)kLinkScrollOfMirrorImage;
	(void)kLinkScrollOfRage;
	(void)kLinkScrollOfRecharging;
	(void)kLinkScrollOfRemoveCurse;
	(void)kLinkScrollOfRetribution;
	(void)kLinkScrollOfTeleportation;
	(void)kLinkScrollOfTerror;
	(void)kLinkScrollOfTransmutation;
	(void)kLinkScrollOfUpgrade;
	spd::Bundlable* const raw = spd::newInstance(regular);
	if (raw == nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"ExoticScroll::%s: %s has no entry in the class registry", method,
			regular);
	}
	return spd::Ref<Scroll>(static_cast<Scroll*>(raw));
}

}  // namespace

ExoticScroll::ExoticScroll() = default;

// Java (:47-48) + (:50-84).
const ExoticScroll::ClassMap& ExoticScroll::regToExo() {
	static const ClassMap map = []() {
		ClassMap m;
		for (const Pair& p : kPairs) m.put(p.regular, p.exotic);
		return m;
	}();
	return map;
}

const ExoticScroll::ClassMap& ExoticScroll::exoToReg() {
	// Built from the same ordered pairs as regToExo, so the two maps cannot
	// drift; the result is Java's exoToReg exactly (same keys, same order).
	static const ClassMap map = []() {
		ClassMap m;
		for (const Pair& p : kPairs) m.put(p.exotic, p.regular);
		return m;
	}();
	return map;
}

const char* ExoticScroll::exoticFor(const char* regularName) {
	if (regularName == nullptr) return nullptr;
	const std::string* const found = regToExo().find(std::string(regularName));
	return found == nullptr ? nullptr : found->c_str();
}

const char* ExoticScroll::regularFor(const char* exoticName) {
	if (exoticName == nullptr) return nullptr;
	const std::string* const found = exoToReg().find(std::string(exoticName));
	return found == nullptr ? nullptr : found->c_str();
}

// Java (:87-90).
bool ExoticScroll::isKnown() const {
	if (anonymous) return true;
	// handler != null: the handler is the known-class set (Scroll.h), never
	// null, and handler.isKnown(regular) is the regular's Scroll::isKnown().
	return newRegularCounterpart(*this, "isKnown")->isKnown();
}

// Java (:92-98).
void ExoticScroll::setKnown() {
	if (!isKnown()) {
		// handler.know(regular) + updateQuickslot(): Scroll::setKnown on the
		// regular counterpart does both. Java's ExoticScroll override skips
		// Scroll's Catalog/Statistics block; that block is a TODO no-op in the
		// port, so the observable state is the same.
		newRegularCounterpart(*this, "setKnown")->setKnown();
	}
}

int32_t ExoticScroll::image() const {
	if (image_ != 0) {
		return image_;
	}
	ItemStatusHandler<Scroll>* const handler = Scroll::statusHandler();
	const char* const regular = ExoticScroll::regularFor(javaClassName());
	if (handler != nullptr && regular != nullptr &&
	    handler->contains(spd::String(regular))) {
		return handler->image(spd::String(regular)) + 16;
	}
	return sprites::ItemSpriteSheet::SCROLL_KAUNAN + 16;
}

spd::String ExoticScroll::name() {
	const char* const regular = ExoticScroll::regularFor(javaClassName());
	if (regular == nullptr) {
		return Scroll::name();
	}
	if (isKnown()) {
		return Item::name();
	}
	ItemStatusHandler<Scroll>* const handler = Scroll::statusHandler();
	const spd::String regularName(regular);
	const spd::String label =
		(handler != nullptr && handler->contains(regularName))
			? handler->label(regularName)
			: rune;
	return messages::Messages::get(messageClass(), label);
}

// Java (:100-107).
void ExoticScroll::reset() {
	Scroll::reset();
	ItemStatusHandler<Scroll>* const handler = Scroll::statusHandler();
	const char* const regular = ExoticScroll::regularFor(javaClassName());
	if (handler != nullptr && regular != nullptr &&
	    handler->contains(spd::String(regular))) {
		image_ = handler->image(spd::String(regular)) + 16;
		rune = handler->label(spd::String(regular));
	}

	// Linker anchors, not calls: see kLinkScrollOfAntiMagic. reset() actually
	// runs (tests call it; every concrete scroll's own reset chain reaches
	// it), so the volatile reads keep the thunks from being optimised away.
	(void)kLinkScrollOfAntiMagic;
	(void)kLinkScrollOfChallenge;
	(void)kLinkScrollOfDivination;
	(void)kLinkScrollOfDread;
	(void)kLinkScrollOfEnchantment;
	(void)kLinkScrollOfForesight;
	(void)kLinkScrollOfMetamorphosis;
	(void)kLinkScrollOfMysticalEnergy;
	(void)kLinkScrollOfPassage;
	(void)kLinkScrollOfPrismaticImage;
	(void)kLinkScrollOfPsionicBlast;
	(void)kLinkScrollOfSirensSong;
}

// Java (:109-113).
int ExoticScroll::value() {
	return (newRegularCounterpart(*this, "value")->value() + 30) * quantity();
}

// Java (:115-119).
int ExoticScroll::energyVal() {
	return (newRegularCounterpart(*this, "energyVal")->energyVal() + 6) *
	       quantity();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ExoticScroll::javaClassName() const {
	return kName;
}

const messages::MessageClass* ExoticScroll::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kScrollClass{kScrollName,
	                                                 &kItemClass};
	static const messages::MessageClass kExoticScrollClass{
		kName, &kScrollClass};
	return &kExoticScrollClass;
}

const messages::MessageClass* ExoticScroll::messageClass() const {
	return staticMessageClass();
}

bool ExoticScroll::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Scroll::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredExoticScroll = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ExoticScroll",
	ExoticScroll);

}  // namespace

}  // namespace exotic
}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
