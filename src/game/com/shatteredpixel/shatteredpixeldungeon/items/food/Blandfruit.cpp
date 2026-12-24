// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.food.Blandfruit
// (SPN v4.0.3), implementation. Blandfruit.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Blandfruit.h"

#include <cstring>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndUseItem.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace food {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Blandfruit";
const char* const kChunksName =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Blandfruit$Chunks";

// The potion classes name()/desc() distinguish, by JVM binary name.
const char* const kPotionOfHealing =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHealing";
const char* const kPotionOfStrength =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfStrength";
const char* const kPotionOfParalyticGas =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions."
	"PotionOfParalyticGas";
const char* const kPotionOfInvisibility =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions."
	"PotionOfInvisibility";
const char* const kPotionOfLiquidFlame =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions."
	"PotionOfLiquidFlame";
const char* const kPotionOfFrost =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfFrost";
const char* const kPotionOfMindVision =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions."
	"PotionOfMindVision";
const char* const kPotionOfToxicGas =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfToxicGas";
const char* const kPotionOfLevitation =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions."
	"PotionOfLevitation";
const char* const kPotionOfPurity =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfPurity";
const char* const kPotionOfExperience =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions."
	"PotionOfExperience";
const char* const kPotionOfHaste =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHaste";

}  // namespace

// Java (:61-69). image is an unported asset id (see the header).
Blandfruit::Blandfruit() {
	image_ = sprites::ItemSpriteSheet::BLANDFRUIT;
	stackable = true;
	energy = Food::STARVING;
	bones = true;
}

// Java (:71-83). super.isSimilar() compares exact classes, so the Java cast
// to Blandfruit is safe exactly when it returned true.
bool Blandfruit::isSimilar(const Item& item) const {
	if (Item::isSimilar(item)) {
		const Blandfruit& other = static_cast<const Blandfruit&>(item);
		if (potionAttrib == nullptr && other.potionAttrib == nullptr) {
			return true;
		}
		if (potionAttrib != nullptr && other.potionAttrib != nullptr &&
		    potionAttrib->isSimilar(*other.potionAttrib)) {
			return true;
		}
	}
	return false;
}

// Java (:85-94). Java returns null when raw; the port's null String is empty
// (Item.h's convention).
spd::String Blandfruit::defaultAction() {
	if (potionAttrib == nullptr) {
		return spd::String();
	}
	if (potionAttrib->defaultAction().equals(potions::Potion::AC_DRINK)) {
		return spd::String(AC_EAT);
	}
	return potionAttrib->defaultAction();
}

// Java (:96-120).
void Blandfruit::execute(actors::hero::Hero* hero,
                         const spd::String& action) {
	if (action.equals(potions::Potion::AC_CHOOSE)) {
		// Java (:99-104): GameScene.show(new WndUseItem(null, this)); return;
		scenes::GameScene::show(
			spd::makeRef<windows::WndUseItem>(nullptr, selfRef()));
		return;
	}
	if (action.equals(AC_EAT) && potionAttrib == nullptr) {
		// Java (:106-111): GLog.w(Messages.get(this, "raw")); return;
		utils::GLog::w(messages::Messages::get(messageClass(), "raw"));
		return;
	}
	Food::execute(hero, action);
	if (action.equals(AC_EAT) && potionAttrib != nullptr) {
		// Java (:117): potionAttrib.apply(hero);
		potionAttrib->apply(hero);
	}
}

// Java (:122-137).
spd::String Blandfruit::name() {
	if (potionAttrib != nullptr) {
		if (potionAttrib->isInstanceOf(kPotionOfHealing)) {
			return messages::Messages::get(messageClass(), "sunfruit");
		}
		if (potionAttrib->isInstanceOf(kPotionOfStrength)) {
			return messages::Messages::get(messageClass(), "rotfruit");
		}
		if (potionAttrib->isInstanceOf(kPotionOfParalyticGas)) {
			return messages::Messages::get(messageClass(), "earthfruit");
		}
		if (potionAttrib->isInstanceOf(kPotionOfInvisibility)) {
			return messages::Messages::get(messageClass(), "blindfruit");
		}
		if (potionAttrib->isInstanceOf(kPotionOfLiquidFlame)) {
			return messages::Messages::get(messageClass(), "firefruit");
		}
		if (potionAttrib->isInstanceOf(kPotionOfFrost)) {
			return messages::Messages::get(messageClass(), "icefruit");
		}
		if (potionAttrib->isInstanceOf(kPotionOfMindVision)) {
			return messages::Messages::get(messageClass(), "fadefruit");
		}
		if (potionAttrib->isInstanceOf(kPotionOfToxicGas)) {
			return messages::Messages::get(messageClass(), "sorrowfruit");
		}
		if (potionAttrib->isInstanceOf(kPotionOfLevitation)) {
			return messages::Messages::get(messageClass(), "stormfruit");
		}
		if (potionAttrib->isInstanceOf(kPotionOfPurity)) {
			return messages::Messages::get(messageClass(), "dreamfruit");
		}
		if (potionAttrib->isInstanceOf(kPotionOfExperience)) {
			return messages::Messages::get(messageClass(), "starfruit");
		}
		if (potionAttrib->isInstanceOf(kPotionOfHaste)) {
			return messages::Messages::get(messageClass(), "swiftfruit");
		}
	}
	return Food::name();
}

// Java (:139-155).
spd::String Blandfruit::desc() {
	if (potionAttrib == nullptr) {
		return Food::desc();
	}
	spd::String desc =
		messages::Messages::get(messageClass(), "desc_cooked") + "\n\n";
	if (potionAttrib->isInstanceOf(kPotionOfFrost) ||
	    potionAttrib->isInstanceOf(kPotionOfLiquidFlame) ||
	    potionAttrib->isInstanceOf(kPotionOfToxicGas) ||
	    potionAttrib->isInstanceOf(kPotionOfParalyticGas)) {
		desc = desc + messages::Messages::get(messageClass(), "desc_throw");
	} else {
		desc = desc + messages::Messages::get(messageClass(), "desc_eat");
	}
	return desc;
}

// Java (:157-160).
int Blandfruit::value() {
	return 20 * quantity();
}

// Java (:166-187).
Item& Blandfruit::imbuePotion(const spd::Ref<potions::Potion>& potion) {
	if (potion == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Blandfruit::imbuePotion: potion is null (Java NPE'd at "
			"potionAttrib.anonymize(), Blandfruit.java:169)");
	}
	potionAttrib = potion;
	potionAttrib->anonymize();
	potionAttrib->setImage(sprites::ItemSpriteSheet::BLANDFRUIT);
	return *this;
}

// Java (:212-218).
void Blandfruit::reset() {
	Food::reset();
	if (potionAttrib != nullptr) {
		imbuePotion(potionAttrib);
	}
}

// Java (:220-224). Bundle.put skips a null object, exactly like Java.
void Blandfruit::storeInBundle(spd::Bundle& bundle) const {
	Food::storeInBundle(bundle);
	bundle.putBundlable(POTIONATTRIB, potionAttrib.get());
}

// Java (:226-232).
void Blandfruit::restoreFromBundle(spd::Bundle& bundle) {
	Food::restoreFromBundle(bundle);
	if (bundle.contains(POTIONATTRIB)) {
		spd::Bundlable* const raw = bundle.get(POTIONATTRIB);
		if (raw == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Blandfruit::restoreFromBundle: potionattrib is null (Java "
				"NPE'd in imbuePotion, Blandfruit.java:169)");
		}
		imbuePotion(
			spd::Ref<potions::Potion>(static_cast<potions::Potion*>(raw)));
	}
}

// ---------------------------------------------------------------------------
// Blandfruit.Chunks (Java :298-309).
// ---------------------------------------------------------------------------

// Java (:300-307). image is an unported asset id.
Blandfruit::Chunks::Chunks() {
	image_ = sprites::ItemSpriteSheet::BLAND_CHUNKS;
	stackable = true;
	energy = Food::STARVING;
	bones = true;
}

const char* Blandfruit::Chunks::javaClassName() const {
	return kChunksName;
}

const messages::MessageClass* Blandfruit::Chunks::staticMessageClass() {
	static const messages::MessageClass kChunksClass{
		kChunksName, Food::staticMessageClass()};
	return &kChunksClass;
}

const messages::MessageClass* Blandfruit::Chunks::messageClass() const {
	return staticMessageClass();
}

bool Blandfruit::Chunks::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kChunksName) == 0 ||
	       Food::isInstanceOf(javaClassName);
}

// Java (:191-210). Defined here, after Chunks, so makeRef<Chunks> sees the
// complete nested type.
void Blandfruit::onThrow(int32_t cell) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Blandfruit::onThrow: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.map, Blandfruit.java:193)");
	}
	levels::Level& level = *Dungeon::level;
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Blandfruit::onThrow: cell %d outside the level (length %d)",
			cell, static_cast<int>(level.map.size()));
	}

	if (level.map[static_cast<size_t>(cell)] == levels::Terrain::WELL ||
	    level.pit[static_cast<size_t>(cell)] != 0) {
		Food::onThrow(cell);
	} else if (potionAttrib != nullptr &&
	           (potionAttrib->isInstanceOf(kPotionOfLiquidFlame) ||
	            potionAttrib->isInstanceOf(kPotionOfToxicGas) ||
	            potionAttrib->isInstanceOf(kPotionOfParalyticGas) ||
	            potionAttrib->isInstanceOf(kPotionOfFrost) ||
	            potionAttrib->isInstanceOf(kPotionOfLevitation) ||
	            potionAttrib->isInstanceOf(kPotionOfPurity))) {
		journal::Catalog::countUse(spd::findClass(javaClassName()));
		potionAttrib->shatter(cell);
		// Java: Dungeon.level.drop(new Chunks(), cell).sprite.drop();
		// -- the heap is real, the sprite drop is visual.
		level.drop(spd::makeRef<Chunks>(), cell);
	} else {
		Food::onThrow(cell);
	}
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Blandfruit::javaClassName() const {
	return kName;
}

const messages::MessageClass* Blandfruit::staticMessageClass() {
	static const messages::MessageClass kBlandfruitClass{
		kName, Food::staticMessageClass()};
	return &kBlandfruitClass;
}

const messages::MessageClass* Blandfruit::messageClass() const {
	return staticMessageClass();
}

bool Blandfruit::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Food::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredBlandfruit = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Blandfruit",
	Blandfruit);

const bool kRegisteredChunks = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Blandfruit$Chunks",
	Blandfruit::Chunks);

}  // namespace

}  // namespace food
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
