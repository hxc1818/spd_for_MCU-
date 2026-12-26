// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.Recipe
// (SPN v4.0.3), implementation. Recipe.h owns the port's scope and signature
// reductions. All 39 SPD v4.0.3 alchemy recipes (23 one-ingredient, 13
// two-ingredient, 3 three-ingredient) are registered in the static tables
// below so AlchemyScene and Recipe::findRecipes() work end to end.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Recipe.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <limits>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/ArcaneResin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/LiquidMetal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/Blandfruit.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/ExoticPotion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/Scroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ExoticScroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/Runestone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/Trinket.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/TrinketCatalyst.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/AlchemyScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

namespace {

// The -fno-rtti spellings of the classes usableInRecipe() and recipes ask about.
const char* const kEquipableItemName =
	"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem";
const char* const kMissileWeaponName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"MissileWeapon";
const char* const kUpgradedSetTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"MissileWeapon$UpgradedSetTracker";
const char* const kWandName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kScrollName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";
const char* const kRunestoneName =
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.Runestone";
const char* const kSeedName =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Plant$Seed";
const char* const kTrinketName =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.Trinket";
const char* const kBlandfruitName =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Blandfruit";
const char* const kBombName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Bomb";
const char* const kArcaneBombName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.ArcaneBomb";
const char* const kShrapnelBombName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.ShrapnelBomb";
const char* const kGooBlobName =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.GooBlob";
const char* const kMetalShardName =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.MetalShard";
const char* const kPotionOfHealingName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHealing";
const char* const kFoodName =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Food";
const char* const kPastyName =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Pasty";
const char* const kPhantomMeatName =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.PhantomMeat";
const char* const kMysteryMeatName =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.MysteryMeat";
const char* const kStewedMeatName =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.StewedMeat";
const char* const kChargrilledMeatName =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.ChargrilledMeat";
const char* const kFrozenCarpaccioName =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.FrozenCarpaccio";
const char* const kMeatPieName =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.MeatPie";
const char* const kUnstableBrewName =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.UnstableBrew";
const char* const kUnstableSpellName =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.UnstableSpell";
const char* const kAlchemizeName =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.Alchemize";

const messages::MessageClass kSeedToPotionObjectClass{"java.lang.Object",
                                                      nullptr};
const messages::MessageClass kSeedToPotionClass{
	"com.shatteredpixel.shatteredpixeldungeon.items.potions."
	"Potion$SeedToPotion",
	&kSeedToPotionObjectClass};

spd::Ref<Item> createRegisteredItem(const char* javaName) {
	if (javaName == nullptr) {
		return nullptr;
	}
	spd::Bundlable* const raw = spd::newInstance(javaName);
	if (raw == nullptr) {
		return nullptr;
	}
	return spd::Ref<Item>(static_cast<Item*>(raw));
}

struct ClassPair {
	const char* key;
	const char* value;
};

const char* lookupPair(const ClassPair* pairs, size_t count, const char* key) {
	if (key == nullptr) {
		return nullptr;
	}
	for (size_t i = 0; i < count; ++i) {
		if (std::strcmp(pairs[i].key, key) == 0) {
			return pairs[i].value;
		}
	}
	return nullptr;
}

const ClassPair kSeedToPotionTable[] = {
	{"com.shatteredpixel.shatteredpixeldungeon.plants.Blindweed$Seed",
	 "com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfInvisibility"},
	{"com.shatteredpixel.shatteredpixeldungeon.plants.Mageroyal$Seed",
	 "com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfPurity"},
	{"com.shatteredpixel.shatteredpixeldungeon.plants.Earthroot$Seed",
	 "com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfParalyticGas"},
	{"com.shatteredpixel.shatteredpixeldungeon.plants.Fadeleaf$Seed",
	 "com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfMindVision"},
	{"com.shatteredpixel.shatteredpixeldungeon.plants.Firebloom$Seed",
	 "com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfLiquidFlame"},
	{"com.shatteredpixel.shatteredpixeldungeon.plants.Icecap$Seed",
	 "com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfFrost"},
	{"com.shatteredpixel.shatteredpixeldungeon.plants.Rotberry$Seed",
	 "com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfStrength"},
	{"com.shatteredpixel.shatteredpixeldungeon.plants.Sorrowmoss$Seed",
	 "com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfToxicGas"},
	{"com.shatteredpixel.shatteredpixeldungeon.plants.Starflower$Seed",
	 "com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfExperience"},
	{"com.shatteredpixel.shatteredpixeldungeon.plants.Stormvine$Seed",
	 "com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfLevitation"},
	{"com.shatteredpixel.shatteredpixeldungeon.plants.Sungrass$Seed",
	 "com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHealing"},
	{"com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle$Seed",
	 "com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHaste"},
};

const ClassPair kScrollToStoneTable[] = {
	{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfIdentify",
	 "com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfIntuition"},
	{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfLullaby",
	 "com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfDeepSleep"},
	{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfMagicMapping",
	 "com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfClairvoyance"},
	{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfMirrorImage",
	 "com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfFlock"},
	{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRetribution",
	 "com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfBlast"},
	{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRage",
	 "com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfAggression"},
	{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRecharging",
	 "com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfShock"},
	{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRemoveCurse",
	 "com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfDetectMagic"},
	{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfTeleportation",
	 "com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfBlink"},
	{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfTerror",
	 "com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfFear"},
	{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfTransmutation",
	 "com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfAugmentation"},
	{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfUpgrade",
	 "com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfEnchantment"},
};

struct BombRecipeEntry {
	const char* ingredient;
	const char* bomb;
	int32_t energyCost;
};

const BombRecipeEntry kEnhanceBombTable[] = {
	{"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfFrost",
	 "com.shatteredpixel.shatteredpixeldungeon.items.bombs.FrostBomb", 0},
	{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfMirrorImage",
	 "com.shatteredpixel.shatteredpixeldungeon.items.bombs.WoollyBomb", 0},
	{"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfLiquidFlame",
	 "com.shatteredpixel.shatteredpixeldungeon.items.bombs.Firebomb", 1},
	{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRage",
	 "com.shatteredpixel.shatteredpixeldungeon.items.bombs.Noisemaker", 1},
	{"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfInvisibility",
	 "com.shatteredpixel.shatteredpixeldungeon.items.bombs.SmokeBomb", 2},
	{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRecharging",
	 "com.shatteredpixel.shatteredpixeldungeon.items.bombs.FlashBangBomb", 2},
	{"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHealing",
	 "com.shatteredpixel.shatteredpixeldungeon.items.bombs.RegrowthBomb", 3},
	{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRemoveCurse",
	 "com.shatteredpixel.shatteredpixeldungeon.items.bombs.HolyBomb", 3},
	{kGooBlobName,
	 kArcaneBombName, 6},
	{kMetalShardName,
	 kShrapnelBombName, 6},
};

const BombRecipeEntry* findBombRecipe(const char* ingredientName) {
	if (ingredientName == nullptr) {
		return nullptr;
	}
	for (const BombRecipeEntry& entry : kEnhanceBombTable) {
		if (std::strcmp(entry.ingredient, ingredientName) == 0) {
			return &entry;
		}
	}
	return nullptr;
}

class TableSimpleRecipe;

std::vector<TableSimpleRecipe*>& simpleRecipeRegistry() {
	static std::vector<TableSimpleRecipe*> registry;
	return registry;
}

class TableSimpleRecipe : public Recipe::SimpleRecipe {
public:
	TableSimpleRecipe(std::initializer_list<const char*> inClasses,
	                  std::initializer_list<int32_t> inQty,
	                  int32_t energyCost,
	                  const char* outClass,
	                  int32_t outQty,
	                  const char* catalogUseClass = nullptr)
	    : catalogUseClass_(catalogUseClass) {
		for (const char* const cls : inClasses) {
			inputs.add(spd::String(cls));
		}
		for (const int32_t q : inQty) {
			inQuantity.push_back(q);
		}
		cost_ = energyCost;
		output = spd::String(outClass);
		outQuantity = outQty;
		simpleRecipeRegistry().push_back(this);
	}

	const spd::String& outputClassName() const { return output; }
	int32_t outputQty() const { return outQuantity; }

	spd::Ref<Item> brew(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		if (catalogUseClass_ != nullptr) {
			journal::Catalog::countUse(spd::findClass(catalogUseClass_));
		}
		return Recipe::SimpleRecipe::brew(ingredients);
	}

private:
	const char* catalogUseClass_;
};

// Scroll.ScrollToStone (:296-360)
class ScrollToStoneRecipe : public Recipe {
public:
	bool testIngredients(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		if (ingredients.size() != 1 || ingredients.get(0) == nullptr ||
		    !ingredients.get(0)->isInstanceOf(kScrollName)) {
			return false;
		}
		return lookupPair(kScrollToStoneTable,
		                  sizeof(kScrollToStoneTable) /
		                      sizeof(kScrollToStoneTable[0]),
		                  ingredients.get(0)->javaClassName()) != nullptr;
	}

	int32_t cost(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		(void)ingredients;
		return 0;
	}

	spd::Ref<Item> brew(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		if (!testIngredients(ingredients)) {
			return nullptr;
		}
		const spd::Ref<Item> s = ingredients.get(0);
		s->quantity(s->quantity() - 1);
		if (scenes::AlchemyScene::instance != nullptr &&
		    watabou::noosa::Game::scene() == scenes::AlchemyScene::instance) {
			if (!s->isIdentified()) {
				scenes::AlchemyScene::instance->showIdentify(s);
			}
		} else {
			s->identify(true);
		}
		const char* const stoneCls = lookupPair(
			kScrollToStoneTable,
			sizeof(kScrollToStoneTable) / sizeof(kScrollToStoneTable[0]),
			s->javaClassName());
		spd::Ref<Item> stone = createRegisteredItem(stoneCls);
		if (stone != nullptr) {
			stone->quantity(2);
		}
		return stone;
	}

	spd::Ref<Item> sampleOutput(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		if (!testIngredients(ingredients)) {
			return nullptr;
		}
		const spd::Ref<scrolls::Scroll> s =
			std::static_pointer_cast<scrolls::Scroll>(ingredients.get(0));
		if (!s->isKnown()) {
			spd::Ref<Item> ph = spd::makeRef<stones::Runestone::PlaceHolder>();
			ph->quantity(2);
			return ph;
		}
		const char* const stoneCls = lookupPair(
			kScrollToStoneTable,
			sizeof(kScrollToStoneTable) / sizeof(kScrollToStoneTable[0]),
			s->javaClassName());
		spd::Ref<Item> stone = createRegisteredItem(stoneCls);
		if (stone != nullptr) {
			stone->quantity(2);
		}
		return stone;
	}
};

// ExoticPotion.PotionToExotic
class PotionToExoticRecipe : public Recipe {
public:
	bool testIngredients(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		return ingredients.size() == 1 && ingredients.get(0) != nullptr &&
		       potions::exotic::ExoticPotion::regToExo().containsKey(
		           ingredients.get(0)->javaClassName());
	}

	int32_t cost(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		(void)ingredients;
		return 4;
	}

	spd::Ref<Item> brew(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		if (!testIngredients(ingredients)) {
			return nullptr;
		}
		const spd::Ref<Item> ing = ingredients.get(0);
		ing->quantity(ing->quantity() - 1);
		return createRegisteredItem(
			potions::exotic::ExoticPotion::regToExo().get(ing->javaClassName()).c_str());
	}

	spd::Ref<Item> sampleOutput(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		if (!testIngredients(ingredients)) {
			return nullptr;
		}
		return createRegisteredItem(
			potions::exotic::ExoticPotion::regToExo()
				.get(ingredients.get(0)->javaClassName())
				.c_str());
	}
};

// ExoticScroll.ScrollToExotic
class ScrollToExoticRecipe : public Recipe {
public:
	bool testIngredients(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		return ingredients.size() == 1 && ingredients.get(0) != nullptr &&
		       scrolls::exotic::ExoticScroll::regToExo().containsKey(
		           ingredients.get(0)->javaClassName());
	}

	int32_t cost(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		(void)ingredients;
		return 6;
	}

	spd::Ref<Item> brew(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		if (!testIngredients(ingredients)) {
			return nullptr;
		}
		const spd::Ref<Item> ing = ingredients.get(0);
		ing->quantity(ing->quantity() - 1);
		return createRegisteredItem(
			scrolls::exotic::ExoticScroll::regToExo().get(ing->javaClassName()).c_str());
	}

	spd::Ref<Item> sampleOutput(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		if (!testIngredients(ingredients)) {
			return nullptr;
		}
		return createRegisteredItem(
			scrolls::exotic::ExoticScroll::regToExo()
				.get(ingredients.get(0)->javaClassName())
				.c_str());
	}
};

// LiquidMetal.Recipe (:190-243)
class LiquidMetalRecipe : public Recipe {
public:
	bool testIngredients(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		return ingredients.size() == 1 && ingredients.get(0) != nullptr &&
		       ingredients.get(0)->isInstanceOf(kMissileWeaponName) &&
		       ingredients.get(0)->cursedKnown &&
		       !ingredients.get(0)->cursed;
	}

	int32_t cost(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		(void)ingredients;
		return 3;
	}

	spd::Ref<Item> brew(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		if (!testIngredients(ingredients)) {
			return nullptr;
		}
		spd::Ref<Item> result = sampleOutput(ingredients);
		const spd::Ref<weapon::missiles::MissileWeapon> m =
			std::static_pointer_cast<weapon::missiles::MissileWeapon>(
				ingredients.get(0));
		if (!m->levelKnown && result != nullptr) {
			result->quantity(metalQuantity(*m));
		}
		m->quantity(0);
		if (Dungeon::hero != nullptr) {
			const spd::Ref<weapon::missiles::MissileWeapon::UpgradedSetTracker>
				tracker = actors::buffs::Buff::affect<
					weapon::missiles::MissileWeapon::UpgradedSetTracker>(
					std::static_pointer_cast<actors::Char>(Dungeon::hero),
					kUpgradedSetTrackerName);
			if (tracker != nullptr) {
				tracker->levelThresholds.put(
					m->setID, std::numeric_limits<int32_t>::max());
			}
		}
		return result;
	}

	spd::Ref<Item> sampleOutput(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		if (!testIngredients(ingredients)) {
			return nullptr;
		}
		const spd::Ref<weapon::missiles::MissileWeapon> m =
			std::static_pointer_cast<weapon::missiles::MissileWeapon>(
				ingredients.get(0));
		spd::Ref<LiquidMetal> out = spd::makeRef<LiquidMetal>();
		if (m->levelKnown) {
			out->quantity(metalQuantity(*m));
		}
		return out;
	}

private:
	static int32_t metalQuantity(weapon::missiles::MissileWeapon& m) {
		float quantityPerWeapon = static_cast<float>(5 * (m.tier + 1));
		if (m.defaultQuantity() != 3) {
			quantityPerWeapon =
				3.0f / static_cast<float>(m.defaultQuantity());
		}
		const int32_t clampedLvl = m.level() < 5 ? m.level() : 5;
		quantityPerWeapon *= std::pow(1.35f, static_cast<float>(clampedLvl));

		float qty = static_cast<float>(m.quantity() - 1);
		qty += 0.25f + 0.0075f * m.durabilityLeft();

		return static_cast<int32_t>(std::lround(qty * quantityPerWeapon));
	}
};

// Trinket.UpgradeTrinket
class UpgradeTrinketRecipe : public Recipe {
public:
	bool testIngredients(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		return ingredients.size() == 1 && ingredients.get(0) != nullptr &&
		       ingredients.get(0)->isInstanceOf(kTrinketName) &&
		       ingredients.get(0)->level() < 3;
	}

	int32_t cost(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		if (!testIngredients(ingredients)) {
			return 0;
		}
		return std::static_pointer_cast<trinkets::Trinket>(ingredients.get(0))
			->upgradeEnergyCost();
	}

	spd::Ref<Item> brew(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		if (!testIngredients(ingredients)) {
			return nullptr;
		}
		spd::Ref<Item> result = ingredients.get(0)->duplicate();
		ingredients.get(0)->quantity(0);
		if (result != nullptr) {
			result->upgrade();
			journal::Catalog::countUse(spd::findClass(result->javaClassName()));
		}
		return result;
	}

	spd::Ref<Item> sampleOutput(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		if (!testIngredients(ingredients)) {
			return nullptr;
		}
		spd::Ref<Item> result = ingredients.get(0)->duplicate();
		if (result != nullptr) {
			result->upgrade();
		}
		return result;
	}
};

// Blandfruit.CookFruit
class CookFruitRecipe : public Recipe {
public:
	bool testIngredients(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		if (ingredients.size() != 2 || ingredients.get(0) == nullptr ||
		    ingredients.get(1) == nullptr) {
			return false;
		}
		spd::Ref<Item> fruitItem;
		spd::Ref<Item> seedItem;
		if (ingredients.get(0)->isInstanceOf(kBlandfruitName) &&
		    ingredients.get(1)->isInstanceOf(kSeedName)) {
			fruitItem = ingredients.get(0);
			seedItem = ingredients.get(1);
		} else if (ingredients.get(0)->isInstanceOf(kSeedName) &&
		           ingredients.get(1)->isInstanceOf(kBlandfruitName)) {
			fruitItem = ingredients.get(1);
			seedItem = ingredients.get(0);
		} else {
			return false;
		}
		const spd::Ref<food::Blandfruit> fruit =
			std::static_pointer_cast<food::Blandfruit>(fruitItem);
		return fruit->quantity() >= 1 && fruit->potionAttrib == nullptr &&
		       seedItem->quantity() >= 1;
	}

	int32_t cost(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		(void)ingredients;
		return 2;
	}

	spd::Ref<Item> brew(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		if (!testIngredients(ingredients)) {
			return nullptr;
		}
		ingredients.get(0)->quantity(ingredients.get(0)->quantity() - 1);
		ingredients.get(1)->quantity(ingredients.get(1)->quantity() - 1);
		return makeCooked(ingredients);
	}

	spd::Ref<Item> sampleOutput(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		if (!testIngredients(ingredients)) {
			return nullptr;
		}
		return makeCooked(ingredients);
	}

private:
	static spd::Ref<Item> makeCooked(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) {
		const spd::Ref<Item> seedItem =
			ingredients.get(0)->isInstanceOf(kSeedName) ? ingredients.get(0)
			                                            : ingredients.get(1);
		const char* const potCls = lookupPair(
			kSeedToPotionTable,
			sizeof(kSeedToPotionTable) / sizeof(kSeedToPotionTable[0]),
			seedItem->javaClassName());
		const spd::Ref<Item> potItem = createRegisteredItem(potCls);
		if (potItem == nullptr) {
			return nullptr;
		}
		const spd::Ref<food::Blandfruit> out =
			spd::makeRef<food::Blandfruit>();
		out->imbuePotion(std::static_pointer_cast<potions::Potion>(potItem));
		return out;
	}
};

// Bomb.EnhanceBomb
class EnhanceBombRecipe : public Recipe {
public:
	bool testIngredients(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		bool bomb = false;
		bool ingredient = false;
		for (int i = 0; i < ingredients.size(); ++i) {
			const spd::Ref<Item>& item = ingredients.get(i);
			if (item == nullptr || !item->isIdentified()) {
				return false;
			}
			if (std::strcmp(item->javaClassName(), kBombName) == 0) {
				bomb = true;
			} else if (findBombRecipe(item->javaClassName()) != nullptr) {
				ingredient = true;
			}
		}
		return bomb && ingredient;
	}

	int32_t cost(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		for (int i = 0; i < ingredients.size(); ++i) {
			const spd::Ref<Item>& item = ingredients.get(i);
			if (item != nullptr) {
				const BombRecipeEntry* const entry =
					findBombRecipe(item->javaClassName());
				if (entry != nullptr) {
					return entry->energyCost;
				}
			}
		}
		return 0;
	}

	spd::Ref<Item> brew(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		spd::Ref<Item> result;
		for (int i = 0; i < ingredients.size(); ++i) {
			const spd::Ref<Item>& item = ingredients.get(i);
			if (item == nullptr) {
				continue;
			}
			item->quantity(item->quantity() - 1);
			const BombRecipeEntry* const entry =
				findBombRecipe(item->javaClassName());
			if (entry != nullptr) {
				result = createRegisteredItem(entry->bomb);
			}
		}
		if (result != nullptr) {
			if (result->isInstanceOf(kArcaneBombName)) {
				journal::Catalog::countUse(spd::findClass(kGooBlobName));
			} else if (result->isInstanceOf(kShrapnelBombName)) {
				journal::Catalog::countUse(spd::findClass(kMetalShardName));
			}
		}
		return result;
	}

	spd::Ref<Item> sampleOutput(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		for (int i = 0; i < ingredients.size(); ++i) {
			const spd::Ref<Item>& item = ingredients.get(i);
			if (item != nullptr) {
				const BombRecipeEntry* const entry =
					findBombRecipe(item->javaClassName());
				if (entry != nullptr) {
					return createRegisteredItem(entry->bomb);
				}
			}
		}
		return nullptr;
	}
};

// UnstableBrew.Recipe
class UnstableBrewRecipe : public Recipe {
public:
	bool testIngredients(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		bool potion = false;
		bool seed = false;
		for (int i = 0; i < ingredients.size(); ++i) {
			const spd::Ref<Item>& item = ingredients.get(i);
			if (item == nullptr) {
				continue;
			}
			if (item->isInstanceOf(kSeedName)) {
				seed = true;
			} else if (potions::exotic::ExoticPotion::regToExo().containsKey(
			               item->javaClassName()) ||
			           potions::exotic::ExoticPotion::regToExo().containsValue(
			               item->javaClassName())) {
				potion = true;
			}
		}
		return potion && seed;
	}

	int32_t cost(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		(void)ingredients;
		return 1;
	}

	spd::Ref<Item> brew(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		for (int i = 0; i < ingredients.size(); ++i) {
			if (ingredients.get(i) != nullptr) {
				ingredients.get(i)->quantity(ingredients.get(i)->quantity() -
				                             1);
			}
		}
		return createRegisteredItem(kUnstableBrewName);
	}

	spd::Ref<Item> sampleOutput(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		(void)ingredients;
		return createRegisteredItem(kUnstableBrewName);
	}
};

// UnstableSpell.Recipe
class UnstableSpellRecipe : public Recipe {
public:
	bool testIngredients(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		bool scroll = false;
		bool stone = false;
		for (int i = 0; i < ingredients.size(); ++i) {
			const spd::Ref<Item>& item = ingredients.get(i);
			if (item == nullptr) {
				continue;
			}
			if (item->isInstanceOf(kRunestoneName)) {
				stone = true;
			} else if (scrolls::exotic::ExoticScroll::regToExo().containsKey(
			               item->javaClassName()) ||
			           scrolls::exotic::ExoticScroll::regToExo().containsValue(
			               item->javaClassName())) {
				scroll = true;
			}
		}
		return scroll && stone;
	}

	int32_t cost(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		(void)ingredients;
		return 1;
	}

	spd::Ref<Item> brew(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		for (int i = 0; i < ingredients.size(); ++i) {
			if (ingredients.get(i) != nullptr) {
				ingredients.get(i)->quantity(ingredients.get(i)->quantity() -
				                             1);
			}
		}
		return createRegisteredItem(kUnstableSpellName);
	}

	spd::Ref<Item> sampleOutput(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		(void)ingredients;
		return createRegisteredItem(kUnstableSpellName);
	}
};

// Alchemize.Recipe
class AlchemizeRecipe : public Recipe {
public:
	bool testIngredients(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		if (ingredients.size() != 2 || ingredients.get(0) == nullptr ||
		    ingredients.get(1) == nullptr) {
			return false;
		}
		return (ingredients.get(0)->isInstanceOf(kSeedName) &&
		        ingredients.get(1)->isInstanceOf(kRunestoneName)) ||
		       (ingredients.get(0)->isInstanceOf(kRunestoneName) &&
		        ingredients.get(1)->isInstanceOf(kSeedName));
	}

	int32_t cost(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		(void)ingredients;
		return 2;
	}

	spd::Ref<Item> brew(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		if (!testIngredients(ingredients)) {
			return nullptr;
		}
		ingredients.get(0)->quantity(ingredients.get(0)->quantity() - 1);
		ingredients.get(1)->quantity(ingredients.get(1)->quantity() - 1);
		spd::Ref<Item> out = createRegisteredItem(kAlchemizeName);
		if (out != nullptr) {
			out->quantity(8);
		}
		return out;
	}

	spd::Ref<Item> sampleOutput(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		(void)ingredients;
		spd::Ref<Item> out = createRegisteredItem(kAlchemizeName);
		if (out != nullptr) {
			out->quantity(8);
		}
		return out;
	}
};

// Potion.SeedToPotion
class SeedToPotionPlaceholder : public windows::WndBag::Placeholder {
public:
	SeedToPotionPlaceholder()
	    : Placeholder(sprites::ItemSpriteSheet::POTION_HOLDER) {}

	spd::String name() override {
		return messages::Messages::get(&kSeedToPotionClass, "name");
	}

	spd::String info() override { return spd::String(""); }
};

class SeedToPotionRecipe : public Recipe {
public:
	bool testIngredients(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		if (ingredients.size() != 3) {
			return false;
		}
		for (int i = 0; i < ingredients.size(); ++i) {
			const spd::Ref<Item>& ing = ingredients.get(i);
			if (ing == nullptr || !ing->isInstanceOf(kSeedName) ||
			    ing->quantity() < 1 ||
			    lookupPair(kSeedToPotionTable,
			               sizeof(kSeedToPotionTable) /
			                   sizeof(kSeedToPotionTable[0]),
			               ing->javaClassName()) == nullptr) {
				return false;
			}
		}
		return true;
	}

	int32_t cost(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		(void)ingredients;
		return 0;
	}

	spd::Ref<Item> brew(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		if (!testIngredients(ingredients)) {
			return nullptr;
		}
		std::vector<const char*> distinctSeeds;
		for (int i = 0; i < ingredients.size(); ++i) {
			const spd::Ref<Item>& ing = ingredients.get(i);
			ing->quantity(ing->quantity() - 1);
			bool seen = false;
			for (const char* const cls : distinctSeeds) {
				if (std::strcmp(cls, ing->javaClassName()) == 0) {
					seen = true;
					break;
				}
			}
			if (!seen) {
				distinctSeeds.push_back(ing->javaClassName());
			}
		}

		spd::Ref<Item> result;
		if ((distinctSeeds.size() == 2 &&
		     watabou::utils::Random::Int(4) == 0) ||
		    (distinctSeeds.size() == 3 &&
		     watabou::utils::Random::Int(2) == 0)) {
			result = Generator::randomUsingDefaults(Generator::Category::POTION);
		} else {
			const int pick = watabou::utils::Random::Int(ingredients.size());
			const char* const potCls = lookupPair(
				kSeedToPotionTable,
				sizeof(kSeedToPotionTable) / sizeof(kSeedToPotionTable[0]),
				ingredients.get(pick)->javaClassName());
			result = createRegisteredItem(potCls);
		}

		if (distinctSeeds.size() == 1 && result != nullptr) {
			result->identify(true);
		}

		while (result != nullptr &&
		       result->isInstanceOf(kPotionOfHealingName) &&
		       watabou::utils::Random::Int(10) <
		           Dungeon::LimitedDrops::COOKING_HP.count) {
			result = Generator::randomUsingDefaults(Generator::Category::POTION);
		}

		if (result != nullptr && result->isInstanceOf(kPotionOfHealingName)) {
			Dungeon::LimitedDrops::COOKING_HP.count++;
		}

		return result;
	}

	spd::Ref<Item> sampleOutput(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		(void)ingredients;
		return spd::makeRef<SeedToPotionPlaceholder>();
	}
};

// MeatPie.Recipe
class MeatPieRecipe : public Recipe {
public:
	bool testIngredients(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		bool pasty = false;
		bool ration = false;
		bool meat = false;
		for (int i = 0; i < ingredients.size(); ++i) {
			const spd::Ref<Item>& ing = ingredients.get(i);
			if (ing == nullptr || ing->quantity() <= 0) {
				continue;
			}
			if (ing->isInstanceOf(kPastyName) ||
			    ing->isInstanceOf(kPhantomMeatName)) {
				pasty = true;
			} else if (std::strcmp(ing->javaClassName(), kFoodName) == 0) {
				ration = true;
			} else if (ing->isInstanceOf(kMysteryMeatName) ||
			           ing->isInstanceOf(kStewedMeatName) ||
			           ing->isInstanceOf(kChargrilledMeatName) ||
			           ing->isInstanceOf(kFrozenCarpaccioName)) {
				meat = true;
			}
		}
		return pasty && ration && meat;
	}

	int32_t cost(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		(void)ingredients;
		return 6;
	}

	spd::Ref<Item> brew(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		if (!testIngredients(ingredients)) {
			return nullptr;
		}
		for (int i = 0; i < ingredients.size(); ++i) {
			if (ingredients.get(i) != nullptr) {
				ingredients.get(i)->quantity(ingredients.get(i)->quantity() -
				                             1);
			}
		}
		return createRegisteredItem(kMeatPieName);
	}

	spd::Ref<Item> sampleOutput(
		const spd::ArrayList<spd::Ref<Item>>& ingredients) override {
		(void)ingredients;
		return createRegisteredItem(kMeatPieName);
	}
};

// -------------------------------------------------------------------------
// Java's four static tables (Recipe.java:170-220).
// -------------------------------------------------------------------------

const std::vector<std::unique_ptr<Recipe>>& variableRecipes() {
	static const std::vector<std::unique_ptr<Recipe>> table;
	return table;
}

const std::vector<std::unique_ptr<Recipe>>& oneIngredientRecipes() {
	static const std::vector<std::unique_ptr<Recipe>> table = []() {
		std::vector<std::unique_ptr<Recipe>> t;
		t.push_back(std::make_unique<ScrollToStoneRecipe>());
		t.push_back(std::make_unique<PotionToExoticRecipe>());
		t.push_back(std::make_unique<ScrollToExoticRecipe>());
		t.push_back(std::make_unique<ArcaneResin::Recipe>());
		t.push_back(std::make_unique<LiquidMetalRecipe>());
		t.push_back(std::make_unique<TableSimpleRecipe>(
			std::initializer_list<const char*>{
				"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfFrost"},
			std::initializer_list<int32_t>{1}, 8,
			"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.BlizzardBrew",
			1));
		t.push_back(std::make_unique<TableSimpleRecipe>(
			std::initializer_list<const char*>{
				"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfLiquidFlame"},
			std::initializer_list<int32_t>{1}, 12,
			"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.InfernalBrew",
			1));
		t.push_back(std::make_unique<TableSimpleRecipe>(
			std::initializer_list<const char*>{
				"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfStormClouds"},
			std::initializer_list<int32_t>{1}, 8,
			"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.AquaBrew",
			8));
		t.push_back(std::make_unique<TableSimpleRecipe>(
			std::initializer_list<const char*>{
				"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfParalyticGas"},
			std::initializer_list<int32_t>{1}, 10,
			"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.ShockingBrew",
			1));
		t.push_back(std::make_unique<TableSimpleRecipe>(
			std::initializer_list<const char*>{
				"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfDragonsBreath"},
			std::initializer_list<int32_t>{1}, 10,
			"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs.ElixirOfDragonsBlood",
			1));
		t.push_back(std::make_unique<TableSimpleRecipe>(
			std::initializer_list<const char*>{
				"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfSnapFreeze"},
			std::initializer_list<int32_t>{1}, 6,
			"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs.ElixirOfIcyTouch",
			1));
		t.push_back(std::make_unique<TableSimpleRecipe>(
			std::initializer_list<const char*>{
				"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfCorrosiveGas"},
			std::initializer_list<int32_t>{1}, 8,
			"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs.ElixirOfToxicEssence",
			1));
		t.push_back(std::make_unique<TableSimpleRecipe>(
			std::initializer_list<const char*>{
				"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfStrength"},
			std::initializer_list<int32_t>{1}, 16,
			"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs.ElixirOfMight",
			1));
		t.push_back(std::make_unique<TableSimpleRecipe>(
			std::initializer_list<const char*>{
				"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfLevitation"},
			std::initializer_list<int32_t>{1}, 10,
			"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs.ElixirOfFeatherFall",
			1));
		t.push_back(std::make_unique<TableSimpleRecipe>(
			std::initializer_list<const char*>{
				"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfUpgrade"},
			std::initializer_list<int32_t>{1}, 12,
			"com.shatteredpixel.shatteredpixeldungeon.items.spells.MagicalInfusion",
			1));
		t.push_back(std::make_unique<TableSimpleRecipe>(
			std::initializer_list<const char*>{
				"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic.ScrollOfPassage"},
			std::initializer_list<int32_t>{1}, 12,
			"com.shatteredpixel.shatteredpixeldungeon.items.spells.BeaconOfReturning",
			5));
		t.push_back(std::make_unique<TableSimpleRecipe>(
			std::initializer_list<const char*>{
				"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfTeleportation"},
			std::initializer_list<int32_t>{1}, 10,
			"com.shatteredpixel.shatteredpixeldungeon.items.spells.PhaseShift",
			6));
		t.push_back(std::make_unique<TableSimpleRecipe>(
			std::initializer_list<const char*>{
				"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfTransmutation"},
			std::initializer_list<int32_t>{1}, 12,
			"com.shatteredpixel.shatteredpixeldungeon.items.spells.Recycle",
			12));
		t.push_back(std::make_unique<TableSimpleRecipe>(
			std::initializer_list<const char*>{
				"com.shatteredpixel.shatteredpixeldungeon.items.LiquidMetal"},
			std::initializer_list<int32_t>{10}, 10,
			"com.shatteredpixel.shatteredpixeldungeon.items.spells.TelekineticGrab",
			8));
		t.push_back(std::make_unique<TableSimpleRecipe>(
			std::initializer_list<const char*>{
				"com.shatteredpixel.shatteredpixeldungeon.items.quest.Embers"},
			std::initializer_list<int32_t>{1}, 10,
			"com.shatteredpixel.shatteredpixeldungeon.items.spells.SummonElemental",
			6));
		t.push_back(std::make_unique<TableSimpleRecipe>(
			std::initializer_list<const char*>{kMysteryMeatName},
			std::initializer_list<int32_t>{1}, 1, kStewedMeatName, 1));
		t.push_back(std::make_unique<trinkets::TrinketCatalyst::Recipe>());
		t.push_back(std::make_unique<UpgradeTrinketRecipe>());
		return t;
	}();
	return table;
}

const std::vector<std::unique_ptr<Recipe>>& twoIngredientRecipes() {
	static const std::vector<std::unique_ptr<Recipe>> table = []() {
		std::vector<std::unique_ptr<Recipe>> t;
		t.push_back(std::make_unique<CookFruitRecipe>());
		t.push_back(std::make_unique<EnhanceBombRecipe>());
		t.push_back(std::make_unique<UnstableBrewRecipe>());
		t.push_back(std::make_unique<TableSimpleRecipe>(
			std::initializer_list<const char*>{
				"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfToxicGas",
				kGooBlobName},
			std::initializer_list<int32_t>{1, 1}, 1,
			"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.CausticBrew",
			1, kGooBlobName));
		t.push_back(std::make_unique<TableSimpleRecipe>(
			std::initializer_list<const char*>{
				"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfEarthenArmor",
				kGooBlobName},
			std::initializer_list<int32_t>{1, 1}, 8,
			"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs.ElixirOfArcaneArmor",
			1, kGooBlobName));
		t.push_back(std::make_unique<TableSimpleRecipe>(
			std::initializer_list<const char*>{kPotionOfHealingName,
			                                   kGooBlobName},
			std::initializer_list<int32_t>{1, 1}, 6,
			"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs.ElixirOfAquaticRejuvenation",
			1, kGooBlobName));
		t.push_back(std::make_unique<TableSimpleRecipe>(
			std::initializer_list<const char*>{
				kPotionOfHealingName,
				"com.shatteredpixel.shatteredpixeldungeon.items.Honeypot$ShatteredPot"},
			std::initializer_list<int32_t>{1, 1}, 2,
			"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs.ElixirOfHoneyedHealing",
			1));
		t.push_back(std::make_unique<UnstableSpellRecipe>());
		t.push_back(std::make_unique<AlchemizeRecipe>());
		t.push_back(std::make_unique<TableSimpleRecipe>(
			std::initializer_list<const char*>{
				"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRemoveCurse",
				kMetalShardName},
			std::initializer_list<int32_t>{1, 1}, 6,
			"com.shatteredpixel.shatteredpixeldungeon.items.spells.CurseInfusion",
			4, kMetalShardName));
		t.push_back(std::make_unique<TableSimpleRecipe>(
			std::initializer_list<const char*>{
				"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfMagicMapping",
				kMetalShardName},
			std::initializer_list<int32_t>{1, 1}, 8,
			"com.shatteredpixel.shatteredpixeldungeon.items.spells.ReclaimTrap",
			5, kMetalShardName));
		t.push_back(std::make_unique<TableSimpleRecipe>(
			std::initializer_list<const char*>{
				"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRecharging",
				kMetalShardName},
			std::initializer_list<int32_t>{1, 1}, 4,
			"com.shatteredpixel.shatteredpixeldungeon.items.spells.WildEnergy",
			5, kMetalShardName));
		t.push_back(std::make_unique<TableSimpleRecipe>(
			std::initializer_list<const char*>{kMysteryMeatName},
			std::initializer_list<int32_t>{2}, 2, kStewedMeatName, 2));
		return t;
	}();
	return table;
}

const std::vector<std::unique_ptr<Recipe>>& threeIngredientRecipes() {
	static const std::vector<std::unique_ptr<Recipe>> table = []() {
		std::vector<std::unique_ptr<Recipe>> t;
		t.push_back(std::make_unique<SeedToPotionRecipe>());
		t.push_back(std::make_unique<TableSimpleRecipe>(
			std::initializer_list<const char*>{kMysteryMeatName},
			std::initializer_list<int32_t>{3}, 2, kStewedMeatName, 3));
		t.push_back(std::make_unique<MeatPieRecipe>());
		return t;
	}();
	return table;
}

void addMatching(const std::vector<std::unique_ptr<Recipe>>& table,
                 const spd::ArrayList<spd::Ref<Item>>& ingredients,
                 spd::ArrayList<Recipe*>& result) {
	for (const std::unique_ptr<Recipe>& recipe : table) {
		if (recipe->testIngredients(ingredients)) {
			result.add(recipe.get());
		}
	}
}

}  // namespace

// Java (:222-255).
spd::ArrayList<Recipe*> Recipe::findRecipes(
	const spd::ArrayList<spd::Ref<Item>>& ingredients) {
	spd::ArrayList<Recipe*> result;

	addMatching(variableRecipes(), ingredients, result);

	if (ingredients.size() == 1) {
		addMatching(oneIngredientRecipes(), ingredients, result);
	} else if (ingredients.size() == 2) {
		addMatching(twoIngredientRecipes(), ingredients, result);
	} else if (ingredients.size() == 3) {
		addMatching(threeIngredientRecipes(), ingredients, result);
	}

	return result;
}

// Java (:257-268).
bool Recipe::usableInRecipe(Item& item) {
	// only upgradeable thrown weapons and wands allowed among equipment items
	if (item.isInstanceOf(kEquipableItemName)) {
		return item.cursedKnown && !item.cursed &&
		       item.isInstanceOf(kMissileWeaponName) && item.isUpgradable();
	} else if (item.isInstanceOf(kWandName)) {
		return item.cursedKnown && !item.cursed;
	} else {
		// other items can be unidentified, but not cursed
		return !item.cursed;
	}
}

Recipe* Recipe::seedToPotionRecipe() {
	static SeedToPotionRecipe instance;
	return &instance;
}

Recipe* Recipe::scrollToStoneRecipe() {
	static ScrollToStoneRecipe instance;
	return &instance;
}

Recipe* Recipe::potionToExoticRecipe() {
	static PotionToExoticRecipe instance;
	return &instance;
}

Recipe* Recipe::scrollToExoticRecipe() {
	static ScrollToExoticRecipe instance;
	return &instance;
}

Recipe* Recipe::enhanceBombRecipe() {
	static EnhanceBombRecipe instance;
	return &instance;
}

const std::vector<const char*>& Recipe::enhanceBombIngredients() {
	static const std::vector<const char*> list = []() {
		std::vector<const char*> out;
		out.reserve(sizeof(kEnhanceBombTable) / sizeof(kEnhanceBombTable[0]));
		for (const BombRecipeEntry& entry : kEnhanceBombTable) {
			out.push_back(entry.ingredient);
		}
		return out;
	}();
	return list;
}

Recipe* Recipe::liquidMetalRecipe() {
	static LiquidMetalRecipe instance;
	return &instance;
}

Recipe* Recipe::cookFruitRecipe() {
	static CookFruitRecipe instance;
	return &instance;
}

Recipe* Recipe::meatPieRecipe() {
	static MeatPieRecipe instance;
	return &instance;
}

Recipe* Recipe::unstableBrewRecipe() {
	static UnstableBrewRecipe instance;
	return &instance;
}

Recipe* Recipe::unstableSpellRecipe() {
	static UnstableSpellRecipe instance;
	return &instance;
}

Recipe* Recipe::alchemizeRecipe() {
	static AlchemizeRecipe instance;
	return &instance;
}

Recipe::SimpleRecipe* Recipe::findSimpleRecipe(const char* outputClassName,
                                                int32_t outQty) {
	if (outputClassName == nullptr) {
		return nullptr;
	}
	(void)oneIngredientRecipes();
	(void)twoIngredientRecipes();
	(void)threeIngredientRecipes();
	for (TableSimpleRecipe* entry : simpleRecipeRegistry()) {
		if (entry != nullptr &&
		    entry->outputClassName().equals(outputClassName) &&
		    (outQty < 0 || entry->outputQty() == outQty)) {
			return entry;
		}
	}
	return nullptr;
}

// ---------------------------------------------------------------------------
// SimpleRecipe (:77-163).
// ---------------------------------------------------------------------------

spd::ArrayList<spd::Ref<Item>> Recipe::SimpleRecipe::getIngredients() {
	spd::ArrayList<spd::Ref<Item>> result;
	for (int i = 0; i < inputs.size(); i++) {
		spd::Bundlable* const raw = spd::newInstance(inputs.get(i).c_str());
		if (raw == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Recipe::SimpleRecipe::getIngredients: no C++ class is "
				"registered under the Java name \"%s\" (Java's "
				"Reflection.newInstance returned null and the next line "
				"NPE'd)",
				inputs.get(i).c_str());
		}
		const spd::Ref<Item> ingredient(static_cast<Item*>(raw));
		ingredient->quantity(inQuantity[static_cast<size_t>(i)]);
		result.add(ingredient);
	}
	return result;
}

bool Recipe::SimpleRecipe::testIngredients(
	const spd::ArrayList<spd::Ref<Item>>& ingredients) {
	std::vector<int32_t> needed = inQuantity;

	for (const spd::Ref<Item>& ingredient : ingredients) {
		if (!ingredient->isIdentified()) return false;
		for (int i = 0; i < inputs.size(); i++) {
			if (inputs.get(i).equals(ingredient->javaClassName())) {
				needed[static_cast<size_t>(i)] -= ingredient->quantity();
				break;
			}
		}
	}

	for (const int32_t i : needed) {
		if (i > 0) {
			return false;
		}
	}

	return true;
}

int32_t Recipe::SimpleRecipe::cost(
	const spd::ArrayList<spd::Ref<Item>>& ingredients) {
	(void)ingredients;
	return cost_;
}

spd::Ref<Item> Recipe::SimpleRecipe::brew(
	const spd::ArrayList<spd::Ref<Item>>& ingredients) {
	if (!testIngredients(ingredients)) return nullptr;

	std::vector<int32_t> needed = inQuantity;

	for (const spd::Ref<Item>& ingredient : ingredients) {
		for (int i = 0; i < inputs.size(); i++) {
			if (inputs.get(i).equals(ingredient->javaClassName()) &&
			    needed[static_cast<size_t>(i)] > 0) {
				if (needed[static_cast<size_t>(i)] <= ingredient->quantity()) {
					ingredient->quantity(
						ingredient->quantity() -
						needed[static_cast<size_t>(i)]);
					needed[static_cast<size_t>(i)] = 0;
				} else {
					needed[static_cast<size_t>(i)] -= ingredient->quantity();
					ingredient->quantity(0);
				}
			}
		}
	}

	return sampleOutput(spd::ArrayList<spd::Ref<Item>>());
}

spd::Ref<Item> Recipe::SimpleRecipe::sampleOutput(
	const spd::ArrayList<spd::Ref<Item>>& ingredients) {
	(void)ingredients;
	spd::Bundlable* const raw = spd::newInstance(output.c_str());
	if (raw == nullptr) {
		spd::javaLog(
			"Recipe::SimpleRecipe::sampleOutput: no C++ class is registered "
			"under the Java name \"%s\" (Java caught the reflection "
			"exception and returned null)",
			output.c_str());
		return nullptr;
	}
	const spd::Ref<Item> result(static_cast<Item*>(raw));
	result->quantity(outQuantity);
	return result;
}

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
