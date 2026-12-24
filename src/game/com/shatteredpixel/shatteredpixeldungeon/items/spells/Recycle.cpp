// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.spells.
// Recycle (SPN v4.0.3), implementation. Recycle.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/Recycle.h"

#include <cstring>
#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/ExoticPotion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ExoticScroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/TippedDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace spells {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.Recycle";
const char* const kPotion =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion";
const char* const kElixir =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs.Elixir";
const char* const kBrew =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.Brew";
const char* const kScroll =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";
const char* const kSeed =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Plant$Seed";
const char* const kRunestone =
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.Runestone";
const char* const kTippedDart =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
	"TippedDart";
const char* const kExoticPotion =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"ExoticPotion";
const char* const kExoticScroll =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ExoticScroll";
const char* const kDewdrop =
	"com.shatteredpixel.shatteredpixeldungeon.items.Dewdrop";

// Java: Reflection.newInstance(name). The registry's stubs abort for classes
// that are not ported, exactly like Java's ClassNotFoundException path.
spd::Ref<Item> instantiate(const char* javaName) {
	if (javaName == nullptr) {
		// Java: newInstance(null) NPE'd.
		spd::throwJavaException(
			"NullPointerException",
			"Recycle::transmute: no class name (the exotic mapping had no "
			"entry, so Java's newInstance(null) NPE'd)");
	}
	spd::Bundlable* const raw = spd::newInstance(javaName);
	if (raw == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"Recycle::transmute: no C++ class is registered under the Java "
			"name \"%s\"", javaName);
	}
	return spd::Ref<Item>(static_cast<Item*>(raw));
}

}  // namespace

// Java's instance initializer (:39-45).
Recycle::Recycle() {
	image_ = sprites::ItemSpriteSheet::RECYCLE;
	talentFactor = 2.0f;
	// Recipe.OUT_QUANTITY -- the nested Recipe is unported; its constant is
	// 12.
	talentChance = 1.0f / 12.0f;
}

// Java (:47-53).
bool Recycle::usableOnItem(Item& item) {
	// Elixir, Brew and TippedDart are unported, so their isInstanceOf can
	// never match today; the checks are kept for when they land.
	return (item.isInstanceOf(kPotion) && !(item.isInstanceOf(kElixir) ||
	                                       item.isInstanceOf(kBrew))) ||
	       item.isInstanceOf(kScroll) || item.isInstanceOf(kSeed) ||
	       item.isInstanceOf(kRunestone) || item.isInstanceOf(kTippedDart);
}

// Port-only seam: Java's do/while loop (:57-78).
spd::Ref<Item> Recycle::transmute(Item& item) {
	spd::Ref<Item> result;
	do {
		if (item.isInstanceOf(kPotion)) {
			result = Generator::randomUsingDefaults(Generator::Category::POTION);
			if (item.isInstanceOf(kExoticPotion)) {
				// Java: ExoticPotion.regToExo.get(result.getClass()). The
				// port's map is keyed by the JVM binary name.
				const auto& map = potions::exotic::ExoticPotion::regToExo();
				const std::string* const exoPtr =
					map.find(std::string(result->javaClassName()));
				const char* const exo =
					exoPtr != nullptr ? exoPtr->c_str() : nullptr;
				result = instantiate(exo);
			}
		} else if (item.isInstanceOf(kScroll)) {
			result = Generator::randomUsingDefaults(Generator::Category::SCROLL);
			if (item.isInstanceOf(kExoticScroll)) {
				const char* const exo = scrolls::exotic::ExoticScroll::exoticFor(
					result->javaClassName());
				result = instantiate(exo);
			}
		} else if (item.isInstanceOf(kSeed)) {
			result = Generator::randomUsingDefaults(Generator::Category::SEED);
		} else if (item.isInstanceOf(kRunestone)) {
			result = Generator::randomUsingDefaults(Generator::Category::STONE);
		} else {
			// Java (:83): result = TippedDart.randomTipped(1);
			result = weapon::missiles::darts::TippedDart::randomTipped(1);
		}
		if (result == nullptr) {
			// Generator's observer seam can return null in tests; Java would
			// NPE on the loop condition.
			spd::throwJavaException(
				"NullPointerException",
				"Recycle::transmute: the generator produced no item (Java "
				"NPE'd on result.getClass())");
		}
	} while (std::strcmp(result->javaClassName(), item.javaClassName()) == 0 ||
	         Challenges::isItemBlocked(result->isInstanceOf(kDewdrop)));
	return result;
}

// Java (:55-84).
void Recycle::onItemSelected(Item& item) {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Recycle::onItemSelected: curUser is null (Java NPE'd at "
			"curUser.belongings, Recycle.java:79)");
	}

	const spd::Ref<Item> result = transmute(item);

	// Java (:87-88): item.detach(curUser.belongings.backpack);
	//   GLog.p(Messages.get(this, "recycled", result.name()));
	item.detach(&curUser->belongings.backpack);
	utils::GLog::p(messages::Messages::get(messageClass(), "recycled",
	                                     result->name()));

	if (!result->collect()) {
		if (Dungeon::level == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Recycle::onItemSelected: Dungeon.level is null (Java NPE'd "
				"at Dungeon.level.drop, Recycle.java:73)");
		}
		Dungeon::level->drop(result, curUser->pos);
		// .sprite.drop() -- the ItemSprite layer.
	}

	// Transmuting.show(...) and curUser.sprite.emitter()... -- VFX.
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Recycle::onItemSelected: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.belongings, Recycle.java:78)");
	}
	const spd::Ref<Item> next =
		Dungeon::hero->belongings.getSimilar(curItem.get());
	if (next != nullptr && next->isInstanceOf(kName)) {
		static_cast<Recycle*>(next.get())->selectItem();
	}
}

// Java (:86-90).
int Recycle::value() {
	return static_cast<int>(60 * (quantity() / 12.0f));
}

// Java (:92-94).
int Recycle::energyVal() {
	return static_cast<int>(12 * (quantity() / 12.0f));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Recycle::javaClassName() const {
	return kName;
}

const messages::MessageClass* Recycle::staticMessageClass() {
	static const messages::MessageClass kRecycleClass{
		kName, InventorySpell::staticMessageClass()};
	return &kRecycleClass;
}

const messages::MessageClass* Recycle::messageClass() const {
	return staticMessageClass();
}

bool Recycle::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       InventorySpell::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredRecycle = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.Recycle", Recycle);

}  // namespace

}  // namespace spells
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
