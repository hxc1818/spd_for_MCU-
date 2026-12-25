// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.ExoticPotion
// (SPN v4.0.3), implementation. ExoticPotion.h owns the port's scope and the
// shadowing note.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/ExoticPotion.h"

#include <cstring>
#include <memory>
#include <string>

#include "compat/Bundle.h"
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfStrength.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfToxicGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/PotionOfCleansing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/PotionOfCorrosiveGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/PotionOfDivineInspiration.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/PotionOfDragonsBreath.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/PotionOfEarthenArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/PotionOfMagicalSight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/PotionOfMastery.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/PotionOfShielding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/PotionOfShroudingFog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/PotionOfSnapFreeze.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/PotionOfStamina.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/PotionOfStormClouds.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {
namespace exotic {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.ExoticPotion";
const char* const kPotionName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion";

// Regular potions (Java package ...items.potions).
const char* const kPotionOfStrength =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfStrength";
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

// Exotic potions (Java package ...items.potions.exotic).
const char* const kPotionOfMastery =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfMastery";
const char* const kPotionOfShielding =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfShielding";
const char* const kPotionOfMagicalSight =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfMagicalSight";
const char* const kPotionOfSnapFreeze =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfSnapFreeze";
const char* const kPotionOfDragonsBreath =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfDragonsBreath";
const char* const kPotionOfCorrosiveGas =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfCorrosiveGas";
const char* const kPotionOfStamina =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfStamina";
const char* const kPotionOfShroudingFog =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfShroudingFog";
const char* const kPotionOfStormClouds =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfStormClouds";
const char* const kPotionOfEarthenArmor =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfEarthenArmor";
const char* const kPotionOfCleansing =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfCleansing";
const char* const kPotionOfDivineInspiration =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfDivineInspiration";

// Java's static fields + static block (:50-89). Both maps live in one object so
// the interleaved puts reproduce Java's insertion order in each map exactly.
struct PotionMaps {
	spd::LinkedHashMap<std::string, std::string> regToExo;
	spd::LinkedHashMap<std::string, std::string> exoToReg;
};

const PotionMaps& potionMaps() {
	static const PotionMaps maps = [] {
		PotionMaps m;
		m.regToExo.put(kPotionOfStrength, kPotionOfMastery);
		m.exoToReg.put(kPotionOfMastery, kPotionOfStrength);

		m.regToExo.put(kPotionOfHealing, kPotionOfShielding);
		m.exoToReg.put(kPotionOfShielding, kPotionOfHealing);

		m.regToExo.put(kPotionOfMindVision, kPotionOfMagicalSight);
		m.exoToReg.put(kPotionOfMagicalSight, kPotionOfMindVision);

		m.regToExo.put(kPotionOfFrost, kPotionOfSnapFreeze);
		m.exoToReg.put(kPotionOfSnapFreeze, kPotionOfFrost);

		m.regToExo.put(kPotionOfLiquidFlame, kPotionOfDragonsBreath);
		m.exoToReg.put(kPotionOfDragonsBreath, kPotionOfLiquidFlame);

		m.regToExo.put(kPotionOfToxicGas, kPotionOfCorrosiveGas);
		m.exoToReg.put(kPotionOfCorrosiveGas, kPotionOfToxicGas);

		m.regToExo.put(kPotionOfHaste, kPotionOfStamina);
		m.exoToReg.put(kPotionOfStamina, kPotionOfHaste);

		m.regToExo.put(kPotionOfInvisibility, kPotionOfShroudingFog);
		m.exoToReg.put(kPotionOfShroudingFog, kPotionOfInvisibility);

		m.regToExo.put(kPotionOfLevitation, kPotionOfStormClouds);
		m.exoToReg.put(kPotionOfStormClouds, kPotionOfLevitation);

		m.regToExo.put(kPotionOfParalyticGas, kPotionOfEarthenArmor);
		m.exoToReg.put(kPotionOfEarthenArmor, kPotionOfParalyticGas);

		m.regToExo.put(kPotionOfPurity, kPotionOfCleansing);
		m.exoToReg.put(kPotionOfCleansing, kPotionOfPurity);

		m.regToExo.put(kPotionOfExperience, kPotionOfDivineInspiration);
		m.exoToReg.put(kPotionOfDivineInspiration, kPotionOfExperience);
		return m;
	}();
	return maps;
}

// Static-archive linkage anchors: the regular potions appear in the maps only
// as dotted strings, so a static library would drop each PotionOf*.cpp.obj and
// with it the SPD_REGISTER_CLASS initialiser, making spd::newInstance() return
// null for a class that IS ported. Each never-called thunk supplies the missing
// reference: constructing the potion names its constructor (and its vtable).
// The volatile reads in makeRegular() keep the optimiser from discarding them
// (see Warlock.cpp's kLinkDegrade).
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
spd::Ref<PotionOfStrength> (*volatile const kLinkPotionOfStrength)() =
	[]() { return spd::makeRef<PotionOfStrength>(); };
spd::Ref<PotionOfToxicGas> (*volatile const kLinkPotionOfToxicGas)() =
	[]() { return spd::makeRef<PotionOfToxicGas>(); };

// The twelve exotic potions have the same problem in the other direction:
// ExoticPotion's maps name them only as dotted strings, so a static library
// would drop each PotionOf*.cpp.obj and with it the SPD_REGISTER_CLASS
// initializer -- spd::newInstance() would then return null for a class that IS
// ported (and ScrollOfTransmutation's PotionOfHealing <-> PotionOfShielding
// round trip would break). Each never-called thunk supplies the missing
// reference; the volatile reads in reset() keep the optimiser from discarding
// them (see Acidic.cpp's kLinkOoze).
spd::Ref<PotionOfCleansing> (*volatile const kLinkPotionOfCleansing)() =
	[]() { return spd::makeRef<PotionOfCleansing>(); };
spd::Ref<PotionOfCorrosiveGas> (*volatile const kLinkPotionOfCorrosiveGas)() =
	[]() { return spd::makeRef<PotionOfCorrosiveGas>(); };
spd::Ref<PotionOfDivineInspiration> (*volatile const
	                                        kLinkPotionOfDivineInspiration)() =
	[]() { return spd::makeRef<PotionOfDivineInspiration>(); };
spd::Ref<PotionOfDragonsBreath> (*volatile const kLinkPotionOfDragonsBreath)() =
	[]() { return spd::makeRef<PotionOfDragonsBreath>(); };
spd::Ref<PotionOfEarthenArmor> (*volatile const kLinkPotionOfEarthenArmor)() =
	[]() { return spd::makeRef<PotionOfEarthenArmor>(); };
spd::Ref<PotionOfMagicalSight> (*volatile const kLinkPotionOfMagicalSight)() =
	[]() { return spd::makeRef<PotionOfMagicalSight>(); };
spd::Ref<PotionOfMastery> (*volatile const kLinkPotionOfMastery)() =
	[]() { return spd::makeRef<PotionOfMastery>(); };
spd::Ref<PotionOfShielding> (*volatile const kLinkPotionOfShielding)() =
	[]() { return spd::makeRef<PotionOfShielding>(); };
spd::Ref<PotionOfShroudingFog> (*volatile const kLinkPotionOfShroudingFog)() =
	[]() { return spd::makeRef<PotionOfShroudingFog>(); };
spd::Ref<PotionOfSnapFreeze> (*volatile const kLinkPotionOfSnapFreeze)() =
	[]() { return spd::makeRef<PotionOfSnapFreeze>(); };
spd::Ref<PotionOfStamina> (*volatile const kLinkPotionOfStamina)() =
	[]() { return spd::makeRef<PotionOfStamina>(); };
spd::Ref<PotionOfStormClouds> (*volatile const kLinkPotionOfStormClouds)() =
	[]() { return spd::makeRef<PotionOfStormClouds>(); };

// Java: exoToReg.get(getClass()). A missing key is Java's null Class; the port
// refuses instead of feeding null to the registry (never a silent wrong map).
const std::string& regularNameFor(const char* exoticName, const char* method) {
	const std::string* const found = potionMaps().exoToReg.find(exoticName);
	if (found == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: exoToReg has no entry for %s (Java NPE'd on the null Class "
			"from exoToReg.get(getClass()), ExoticPotion.java:93)", method,
			exoticName);
	}
	return *found;
}

// Java: Reflection.newInstance(exoToReg.get(getClass())). The registry owns the
// mapping from binary name to port: an unported potion class has a stub factory
// that aborts naming itself (tools/gen_class_registry.py), so this never
// substitutes a different potion.
std::unique_ptr<Item> makeRegular(const char* exoticName, const char* method) {
	const std::string& regular = regularNameFor(exoticName, method);
	// Linker anchors, not calls: see kLinkPotionOfExperience.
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
	(void)kLinkPotionOfStrength;
	(void)kLinkPotionOfToxicGas;
	spd::Bundlable* const raw = spd::newInstance(regular.c_str());
	if (raw == nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"%s: %s maps to %s, which has no registered C++ port", method,
			exoticName, regular.c_str());
	}
	// The maps only name potion classes, so the registry object is a Potion.
	return std::unique_ptr<Item>(static_cast<Item*>(raw));
}

}  // namespace

// Java (:46-48): the instance initializer only assigns the sprite ("equivalent
// potion sprite but one row down"), an unported asset id. Potion's constructor
// does the rest.
ExoticPotion::ExoticPotion() = default;

// Java (:91-94). SHADOW of Potion::isKnown (see the header note).
bool ExoticPotion::isKnown() const {
	if (anonymous) return true;
	const std::unique_ptr<Item> regular =
		makeRegular(javaClassName(), "ExoticPotion::isKnown");
	return static_cast<Potion*>(regular.get())->Potion::isKnown();
}

// Java (:96-102). SHADOW of Potion::setKnown (see the header note).
void ExoticPotion::setKnown() {
	if (!isKnown()) {
		const std::unique_ptr<Item> regular =
			makeRegular(javaClassName(), "ExoticPotion::setKnown");
		static_cast<Potion*>(regular.get())->Potion::setKnown();
		updateQuickslot();
	}
}

int32_t ExoticPotion::image() const {
	if (image_ != 0) {
		return image_;
	}
	ItemStatusHandler<Potion>* const handler = Potion::statusHandler();
	const std::string* const regular =
		potionMaps().exoToReg.find(std::string(javaClassName()));
	if (handler != nullptr && regular != nullptr &&
	    handler->contains(spd::String(regular->c_str()))) {
		return handler->image(spd::String(regular->c_str())) + 16;
	}
	return sprites::ItemSpriteSheet::POTION_CRIMSON + 16;
}

spd::String ExoticPotion::name() {
	const std::string* const regular =
		potionMaps().exoToReg.find(std::string(javaClassName()));
	if (regular == nullptr) {
		return Potion::name();
	}
	if (isKnown()) {
		return Item::name();
	}
	ItemStatusHandler<Potion>* const handler = Potion::statusHandler();
	const spd::String regularName(regular->c_str());
	const spd::String label =
		(handler != nullptr && handler->contains(regularName))
			? handler->label(regularName)
			: color;
	return messages::Messages::get(messageClass(), label);
}

// Java (:104-111).
void ExoticPotion::reset() {
	Potion::reset();
	ItemStatusHandler<Potion>* const handler = Potion::statusHandler();
	const std::string* const regular =
		potionMaps().exoToReg.find(std::string(javaClassName()));
	if (handler != nullptr && regular != nullptr &&
	    handler->contains(spd::String(regular->c_str()))) {
		image_ = handler->image(spd::String(regular->c_str())) + 16;
		color = handler->label(spd::String(regular->c_str()));
	}

	// Linker anchors, not calls: see kLinkPotionOfCleansing. A volatile read is
	// never optimised away, so each PotionOf*.cpp.obj stays in a static link.
	(void)kLinkPotionOfCleansing;
	(void)kLinkPotionOfCorrosiveGas;
	(void)kLinkPotionOfDivineInspiration;
	(void)kLinkPotionOfDragonsBreath;
	(void)kLinkPotionOfEarthenArmor;
	(void)kLinkPotionOfMagicalSight;
	(void)kLinkPotionOfMastery;
	(void)kLinkPotionOfShielding;
	(void)kLinkPotionOfShroudingFog;
	(void)kLinkPotionOfSnapFreeze;
	(void)kLinkPotionOfStamina;
	(void)kLinkPotionOfStormClouds;
}

// Java (:113-117): 20 gold more than its non-exotic equivalent.
int ExoticPotion::value() {
	const std::unique_ptr<Item> regular =
		makeRegular(javaClassName(), "ExoticPotion::value");
	return (regular->value() + 20) * quantity();
}

// Java (:119-123): 4 more energy than its non-exotic equivalent.
int ExoticPotion::energyVal() {
	const std::unique_ptr<Item> regular =
		makeRegular(javaClassName(), "ExoticPotion::energyVal");
	return (regular->energyVal() + 4) * quantity();
}

// Java (:50-51). Function-local statics instead of namespace-scope objects:
// C++ gives no cross-TU initialisation order, and callers may ask for the maps
// from another static initialiser.
const spd::LinkedHashMap<std::string, std::string>& ExoticPotion::regToExo() {
	return potionMaps().regToExo;
}

const spd::LinkedHashMap<std::string, std::string>& ExoticPotion::exoToReg() {
	return potionMaps().exoToReg;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* ExoticPotion::javaClassName() const {
	return kName;
}

const messages::MessageClass* ExoticPotion::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kPotionClass{kPotionName, &kItemClass};
	static const messages::MessageClass kExoticPotionClass{kName, &kPotionClass};
	return &kExoticPotionClass;
}

const messages::MessageClass* ExoticPotion::messageClass() const {
	return staticMessageClass();
}

bool ExoticPotion::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Potion::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredExoticPotion = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.ExoticPotion",
	ExoticPotion);

}  // namespace

}  // namespace exotic
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
