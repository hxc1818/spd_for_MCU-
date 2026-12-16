// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.Generator
// (SPN v4.0.3). See Generator.h for the representation decisions.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"

#include <algorithm>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/ExoticCrystals.h"
#include "game/com/watabou/utils/GameMath.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

using spd::game::com::watabou::utils::GameMath;
using spd::game::com::watabou::utils::Random;

namespace {

constexpr int kCatCount = Generator::CATEGORY_COUNT;

int ord(Generator::Category c) {
	return static_cast<int>(c);
}

std::string asciiLower(const std::string& s) {
	std::string out(s);
	for (char& c : out) {
		if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
	}
	return out;
}

void init(std::array<Generator::CategoryInfo, kCatCount>& t,
          Generator::Category cat, const char* name, float firstProb,
          float secondProb, const char* superClassName,
          std::initializer_list<const char*> classes,
          std::initializer_list<float> defaultProbs = {},
          std::initializer_list<float> defaultProbs2 = {}) {
	Generator::CategoryInfo& c = t[static_cast<size_t>(ord(cat))];
	c.name = name;
	c.firstProb = firstProb;
	c.secondProb = secondProb;
	c.superClassName = superClassName;
	c.classes.assign(classes);
	c.defaultProbs.assign(defaultProbs);
	c.defaultProbs2.assign(defaultProbs2);
	c.probs = c.defaultProbs;  // Java: probs = defaultProbs.clone() (or empty)
}

// Java: private static final float[][] floorSetTierProbs (:613-619).
const std::array<std::array<float, 5>, 5> kFloorSetTierProbs = {{
	{{0.0f, 75.0f, 20.0f, 4.0f, 1.0f}},
	{{0.0f, 25.0f, 50.0f, 20.0f, 5.0f}},
	{{0.0f, 0.0f, 40.0f, 50.0f, 10.0f}},
	{{0.0f, 0.0f, 20.0f, 40.0f, 40.0f}},
	{{0.0f, 0.0f, 0.0f, 20.0f, 80.0f}},
}};

// Java: Category.subOrderings (:291-297), keyed by the superclass name.
struct SubOrdering {
	const char* superClassName;
	std::vector<const char*> order;
};

const std::vector<SubOrdering>& subOrderings() {
	static const std::vector<SubOrdering> table = {
		{"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.Trinket",
		 {"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.Trinket",
		  "com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
		  "TrinketCatalyst"}},
		{"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
		 "MissileWeapon",
		 {"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
		  "MissileWeapon",
		  "com.shatteredpixel.shatteredpixeldungeon.items.bombs.Bomb"}},
		{"com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion",
		 {"com.shatteredpixel.shatteredpixeldungeon.items.Waterskin",
		  "com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion",
		  "com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
		  "ExoticPotion",
		  "com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.Brew",
		  "com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs."
		  "Elixir",
		  "com.shatteredpixel.shatteredpixeldungeon.items.LiquidMetal"}},
		{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll",
		 {"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll",
		  "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
		  "ExoticScroll",
		  "com.shatteredpixel.shatteredpixeldungeon.items.spells.Spell",
		  "com.shatteredpixel.shatteredpixeldungeon.items.ArcaneResin"}},
	};
	return table;
}

}  // namespace

const std::array<Generator::Category, Generator::CATEGORY_COUNT>&
Generator::values() {
	static const std::array<Category, CATEGORY_COUNT> kValues = {{
		Category::TRINKET,  Category::WEAPON,  Category::WEP_T1,
		Category::WEP_T2,   Category::WEP_T3,  Category::WEP_T4,
		Category::WEP_T5,   Category::ARMOR,   Category::MISSILE,
		Category::MIS_T1,   Category::MIS_T2,  Category::MIS_T3,
		Category::MIS_T4,   Category::MIS_T5,  Category::WAND,
		Category::RING,     Category::ARTIFACT, Category::FOOD,
		Category::POTION,   Category::SEED,    Category::SCROLL,
		Category::STONE,    Category::GOLD,
	}};
	return kValues;
}

int Generator::ordinal(Category cat) {
	return static_cast<int>(cat);
}

// Java: the Category enum's field/static initialisers (:221-611). Every
// classes[] entry is a JVM binary name; nothing here instantiates a class.
Generator::CategoryInfo& Generator::info(Category cat) {
	static std::array<CategoryInfo, kCatCount> table = [] {
		std::array<CategoryInfo, kCatCount> t{};

		init(t, Category::TRINKET, "TRINKET", 0.0f, 0.0f,
		     "com.shatteredpixel.shatteredpixeldungeon.items.trinkets.Trinket",
		     {
				 "com.shatteredpixel.shatteredpixeldungeon.items.trinkets.RatSkull",
				 "com.shatteredpixel.shatteredpixeldungeon.items.trinkets.ParchmentScrap",
				 "com.shatteredpixel.shatteredpixeldungeon.items.trinkets.PetrifiedSeed",
				 "com.shatteredpixel.shatteredpixeldungeon.items.trinkets.ExoticCrystals",
				 "com.shatteredpixel.shatteredpixeldungeon.items.trinkets.MossyClump",
				 "com.shatteredpixel.shatteredpixeldungeon.items.trinkets.DimensionalSundial",
				 "com.shatteredpixel.shatteredpixeldungeon.items.trinkets.ThirteenLeafClover",
				 "com.shatteredpixel.shatteredpixeldungeon.items.trinkets.TrapMechanism",
				 "com.shatteredpixel.shatteredpixeldungeon.items.trinkets.MimicTooth",
				 "com.shatteredpixel.shatteredpixeldungeon.items.trinkets.WondrousResin",
				 "com.shatteredpixel.shatteredpixeldungeon.items.trinkets.EyeOfNewt",
				 "com.shatteredpixel.shatteredpixeldungeon.items.trinkets.SaltCube",
				 "com.shatteredpixel.shatteredpixeldungeon.items.trinkets.VialOfBlood",
				 "com.shatteredpixel.shatteredpixeldungeon.items.trinkets.ShardOfOblivion",
				 "com.shatteredpixel.shatteredpixeldungeon.items.trinkets.ChaoticCenser",
				 "com.shatteredpixel.shatteredpixeldungeon.items.trinkets.FerretTuft",
				 "com.shatteredpixel.shatteredpixeldungeon.items.trinkets.CrackedSpyglass",
			 },
		     {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1});

		init(t, Category::WEAPON, "WEAPON", 2.0f, 2.0f,
		     "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
		     "MeleeWeapon",
		     {});
		init(t, Category::WEP_T1, "WEP_T1", 0.0f, 0.0f,
		     "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
		     "MeleeWeapon",
		     {
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.WornShortsword",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MagesStaff",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Dagger",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Gloves",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Rapier",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Cudgel",
			 },
		     {2, 0, 2, 2, 2, 2});
		init(t, Category::WEP_T2, "WEP_T2", 0.0f, 0.0f,
		     "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
		     "MeleeWeapon",
		     {
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Shortsword",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.HandAxe",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Spear",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Quarterstaff",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Dirk",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Sickle",
				 "com.shatteredpixel.shatteredpixeldungeon.items.quest.Pickaxe",
			 },
		     {2, 2, 2, 2, 2, 2, 0});
		init(t, Category::WEP_T3, "WEP_T3", 0.0f, 0.0f,
		     "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
		     "MeleeWeapon",
		     {
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Sword",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Mace",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Scimitar",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.RoundShield",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Sai",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Whip",
			 },
		     {2, 2, 2, 2, 2, 2});
		init(t, Category::WEP_T4, "WEP_T4", 0.0f, 0.0f,
		     "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
		     "MeleeWeapon",
		     {
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Longsword",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.BattleAxe",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Flail",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.RunicBlade",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.AssassinsBlade",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Crossbow",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Katana",
			 },
		     {2, 2, 2, 2, 2, 2, 2});
		init(t, Category::WEP_T5, "WEP_T5", 0.0f, 0.0f,
		     "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
		     "MeleeWeapon",
		     {
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Greatsword",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.WarHammer",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Glaive",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Greataxe",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Greatshield",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Gauntlet",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.WarScythe",
			 },
		     {2, 2, 2, 2, 2, 2, 2});

		init(t, Category::ARMOR, "ARMOR", 2.0f, 1.0f,
		     "com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor",
		     {
				 "com.shatteredpixel.shatteredpixeldungeon.items.armor.ClothArmor",
				 "com.shatteredpixel.shatteredpixeldungeon.items.armor.LeatherArmor",
				 "com.shatteredpixel.shatteredpixeldungeon.items.armor.MailArmor",
				 "com.shatteredpixel.shatteredpixeldungeon.items.armor.ScaleArmor",
				 "com.shatteredpixel.shatteredpixeldungeon.items.armor.PlateArmor",
				 "com.shatteredpixel.shatteredpixeldungeon.items.armor.WarriorArmor",
				 "com.shatteredpixel.shatteredpixeldungeon.items.armor.MageArmor",
				 "com.shatteredpixel.shatteredpixeldungeon.items.armor.RogueArmor",
				 "com.shatteredpixel.shatteredpixeldungeon.items.armor.HuntressArmor",
				 "com.shatteredpixel.shatteredpixeldungeon.items.armor.DuelistArmor",
				 "com.shatteredpixel.shatteredpixeldungeon.items.armor.ClericArmor",
			 });
		// Java: ARMOR.probs = new float[]{ 1, 1, 1, 1, 1, 0, ... }; -- a direct
		// probs assignment, not a deck (no defaultProbs).
		{
			CategoryInfo& armor = t[static_cast<size_t>(ord(Category::ARMOR))];
			armor.defaultProbs.clear();
			armor.probs = {1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0};
		}

		init(t, Category::MISSILE, "MISSILE", 1.0f, 2.0f,
		     "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
		     "MissileWeapon",
		     {});
		init(t, Category::MIS_T1, "MIS_T1", 0.0f, 0.0f,
		     "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
		     "MissileWeapon",
		     {
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.ThrowingStone",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.ThrowingKnife",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.ThrowingSpike",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts.Dart",
			 },
		     {3, 3, 3, 0});
		init(t, Category::MIS_T2, "MIS_T2", 0.0f, 0.0f,
		     "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
		     "MissileWeapon",
		     {
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.FishingSpear",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.ThrowingClub",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.Shuriken",
			 },
		     {3, 3, 3});
		init(t, Category::MIS_T3, "MIS_T3", 0.0f, 0.0f,
		     "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
		     "MissileWeapon",
		     {
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.ThrowingSpear",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.Kunai",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.Bolas",
			 },
		     {3, 3, 3});
		init(t, Category::MIS_T4, "MIS_T4", 0.0f, 0.0f,
		     "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
		     "MissileWeapon",
		     {
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.Javelin",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.Tomahawk",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.HeavyBoomerang",
			 },
		     {3, 3, 3});
		init(t, Category::MIS_T5, "MIS_T5", 0.0f, 0.0f,
		     "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
		     "MissileWeapon",
		     {
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.Trident",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.ThrowingHammer",
				 "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.ForceCube",
			 },
		     {3, 3, 3});

		init(t, Category::WAND, "WAND", 1.0f, 1.0f,
		     "com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand",
		     {
				 "com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfMagicMissile",
				 "com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfLightning",
				 "com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfDisintegration",
				 "com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfFireblast",
				 "com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfCorrosion",
				 "com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfBlastWave",
				 "com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfLivingEarth",
				 "com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfFrost",
				 "com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfPrismaticLight",
				 "com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfWarding",
				 "com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfTransfusion",
				 "com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfCorruption",
				 "com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfRegrowth",
			 },
		     {3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3});

		init(t, Category::RING, "RING", 1.0f, 0.0f,
		     "com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring",
		     {
				 "com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfAccuracy",
				 "com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfArcana",
				 "com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfElements",
				 "com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfEnergy",
				 "com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfEvasion",
				 "com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfForce",
				 "com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfFuror",
				 "com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfHaste",
				 "com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfMight",
				 "com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfSharpshooting",
				 "com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfTenacity",
				 "com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfWealth",
			 },
		     {3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3});

		init(t, Category::ARTIFACT, "ARTIFACT", 0.0f, 1.0f,
		     "com.shatteredpixel.shatteredpixeldungeon.items.artifacts.Artifact",
		     {
				 "com.shatteredpixel.shatteredpixeldungeon.items.artifacts.AlchemistsToolkit",
				 "com.shatteredpixel.shatteredpixeldungeon.items.artifacts.ChaliceOfBlood",
				 "com.shatteredpixel.shatteredpixeldungeon.items.artifacts.CloakOfShadows",
				 "com.shatteredpixel.shatteredpixeldungeon.items.artifacts.DriedRose",
				 "com.shatteredpixel.shatteredpixeldungeon.items.artifacts.EtherealChains",
				 "com.shatteredpixel.shatteredpixeldungeon.items.artifacts.HolyTome",
				 "com.shatteredpixel.shatteredpixeldungeon.items.artifacts.HornOfPlenty",
				 "com.shatteredpixel.shatteredpixeldungeon.items.artifacts.MasterThievesArmband",
				 "com.shatteredpixel.shatteredpixeldungeon.items.artifacts.SandalsOfNature",
				 "com.shatteredpixel.shatteredpixeldungeon.items.artifacts.SkeletonKey",
				 "com.shatteredpixel.shatteredpixeldungeon.items.artifacts.TalismanOfForesight",
				 "com.shatteredpixel.shatteredpixeldungeon.items.artifacts.TimekeepersHourglass",
				 "com.shatteredpixel.shatteredpixeldungeon.items.artifacts.UnstableSpellbook",
			 },
		     {1, 1, 0, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1});

		init(t, Category::FOOD, "FOOD", 0.0f, 0.0f,
		     "com.shatteredpixel.shatteredpixeldungeon.items.food.Food",
		     {
				 "com.shatteredpixel.shatteredpixeldungeon.items.food.Food",
				 "com.shatteredpixel.shatteredpixeldungeon.items.food.Pasty",
				 "com.shatteredpixel.shatteredpixeldungeon.items.food.MysteryMeat",
			 },
		     {4, 1, 0});

		init(t, Category::POTION, "POTION", 8.0f, 8.0f,
		     "com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion",
		     {
				 "com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfStrength",
				 "com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHealing",
				 "com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfMindVision",
				 "com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfFrost",
				 "com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfLiquidFlame",
				 "com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfToxicGas",
				 "com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHaste",
				 "com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfInvisibility",
				 "com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfLevitation",
				 "com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfParalyticGas",
				 "com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfPurity",
				 "com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfExperience",
			 },
		     {0, 3, 2, 1, 2, 1, 1, 1, 1, 1, 1, 1},
		     {0, 3, 2, 2, 1, 2, 1, 1, 1, 1, 1, 0});

		init(t, Category::SEED, "SEED", 1.0f, 1.0f,
		     "com.shatteredpixel.shatteredpixeldungeon.plants.Plant$Seed",
		     {
				 "com.shatteredpixel.shatteredpixeldungeon.plants.Rotberry$Seed",
				 "com.shatteredpixel.shatteredpixeldungeon.plants.Sungrass$Seed",
				 "com.shatteredpixel.shatteredpixeldungeon.plants.Fadeleaf$Seed",
				 "com.shatteredpixel.shatteredpixeldungeon.plants.Icecap$Seed",
				 "com.shatteredpixel.shatteredpixeldungeon.plants.Firebloom$Seed",
				 "com.shatteredpixel.shatteredpixeldungeon.plants.Sorrowmoss$Seed",
				 "com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle$Seed",
				 "com.shatteredpixel.shatteredpixeldungeon.plants.Blindweed$Seed",
				 "com.shatteredpixel.shatteredpixeldungeon.plants.Stormvine$Seed",
				 "com.shatteredpixel.shatteredpixeldungeon.plants.Earthroot$Seed",
				 "com.shatteredpixel.shatteredpixeldungeon.plants.Mageroyal$Seed",
				 "com.shatteredpixel.shatteredpixeldungeon.plants.Starflower$Seed",
			 },
		     {0, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1});

		init(t, Category::SCROLL, "SCROLL", 8.0f, 8.0f,
		     "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll",
		     {
				 "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfUpgrade",
				 "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfIdentify",
				 "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRemoveCurse",
				 "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfMirrorImage",
				 "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRecharging",
				 "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfTeleportation",
				 "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfLullaby",
				 "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfMagicMapping",
				 "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRage",
				 "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRetribution",
				 "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfTerror",
				 "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfTransmutation",
			 },
		     {0, 3, 2, 1, 2, 1, 1, 1, 1, 1, 1, 1},
		     {0, 3, 2, 2, 1, 2, 1, 1, 1, 1, 1, 0});

		init(t, Category::STONE, "STONE", 1.0f, 1.0f,
		     "com.shatteredpixel.shatteredpixeldungeon.items.stones.Runestone",
		     {
				 "com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfEnchantment",
				 "com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfIntuition",
				 "com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfDetectMagic",
				 "com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfFlock",
				 "com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfShock",
				 "com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfBlink",
				 "com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfDeepSleep",
				 "com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfClairvoyance",
				 "com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfAggression",
				 "com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfBlast",
				 "com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfFear",
				 "com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfAugmentation",
			 },
		     {0, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 0});

		init(t, Category::GOLD, "GOLD", 10.0f, 10.0f,
		     "com.shatteredpixel.shatteredpixeldungeon.items.Gold",
		     {"com.shatteredpixel.shatteredpixeldungeon.items.Gold"});
		// Java: GOLD.probs = new float[]{ 1 }; (no defaultProbs, so init()
		// leaves probs empty).
		t[static_cast<size_t>(ord(Category::GOLD))].probs = {1.0f};

		// Java (:602-609): default probs of the two-deck categories combine
		// into the total used by non-deck generation.
		for (CategoryInfo& c : t) {
			if (!c.hasDefaultProbs2()) continue;
			c.defaultProbsTotal.resize(c.defaultProbs.size());
			for (size_t i = 0; i < c.defaultProbs.size(); i++) {
				c.defaultProbsTotal[i] =
					c.defaultProbs[i] + c.defaultProbs2[i];
			}
		}
		return t;
	}();
	return table[static_cast<size_t>(ord(cat))];
}

const std::vector<const char*>* Generator::subOrderingFor(
	const char* superClassName) {
	for (const SubOrdering& s : subOrderings()) {
		if (std::strcmp(s.superClassName, superClassName) == 0) {
			return &s.order;
		}
	}
	return nullptr;
}

// ---------------------------------------------------------------------------
// Deck management (:621-673)
// ---------------------------------------------------------------------------

namespace {
// Java: private static boolean usingFirstDeck = false; (:621)
bool usingFirstDeck = false;
// Java: private static HashMap<Category,Float> defaultCatProbs/categoryProbs
// (:622-623). LinkedHashMap == insertion order == enum order (header note).
std::array<float, kCatCount> defaultCatProbs = {{0}};
std::array<float, kCatCount> categoryProbs = {{0}};

std::vector<std::pair<Generator::Category, float>> categoryPairs(
	const std::array<float, kCatCount>& probs) {
	std::vector<std::pair<Generator::Category, float>> out;
	out.reserve(kCatCount);
	for (Generator::Category cat : Generator::values()) {
		out.emplace_back(cat, probs[static_cast<size_t>(ord(cat))]);
	}
	return out;
}
}  // namespace

// Java: public static void fullReset() (:625-636)
void Generator::fullReset() {
	usingFirstDeck = Random::Int(2) == 0;
	generalReset();
	for (Category cat : values()) {
		CategoryInfo& c = info(cat);
		// Java's && short-circuits: no draw when defaultProbs2 is null.
		c.using2ndProbs = c.hasDefaultProbs2() && Random::Int(2) == 0;
		reset(cat);
		if (c.hasDefaultProbs()) {
			c.seed = Random::Long();
			c.hasSeed = true;
			c.dropped = 0;
		}
	}
}

// Java: public static void generalReset() (:638-643)
void Generator::generalReset() {
	for (Category cat : values()) {
		const CategoryInfo& c = info(cat);
		const int i = ord(cat);
		categoryProbs[static_cast<size_t>(i)] =
			usingFirstDeck ? c.firstProb : c.secondProb;
		defaultCatProbs[static_cast<size_t>(i)] =
			c.firstProb + c.secondProb;
	}
}

// Java: public static void reset(Category cat) (:645-654)
void Generator::reset(Category cat) {
	CategoryInfo& c = info(cat);
	if (!c.hasDefaultProbs()) return;
	if (c.hasDefaultProbs2()) {
		c.using2ndProbs = !c.using2ndProbs;
		c.probs = c.using2ndProbs ? c.defaultProbs2 : c.defaultProbs;
	} else {
		c.probs = c.defaultProbs;
	}
}

// Java: public static void undoDrop(Item item) (:658-660)
void Generator::undoDrop(Item& item) {
	undoDrop(itemRegistryClass(item));
}

// Java: undoDrop(item.getClass()). A Class is a registry entry in the port;
// an item whose class is not registered cannot be undone and is a wiring bug.
const spd::Class* Generator::itemRegistryClass(const Item& item) {
	const spd::Class* const cls = spd::findClass(item.javaClassName());
	if (cls == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Generator::undoDrop(%s): item class is not in the registry",
			item.javaClassName());
	}
	return cls;
}

// The Java ancestor chain of a Category superclass, used for
// cls.isAssignableFrom(cat.superClass). Interfaces are irrelevant to the
// callers (they pass concrete item classes), and every entry here is
// verified against the Java sources:
//   MeleeWeapon/MissileWeapon extends Weapon extends KindOfWeapon
//     extends EquipableItem extends Item
//   Armor extends EquipableItem extends Item
//   Ring/Artifact extends KindofMisc extends Item
//   the rest extend Item directly (Plant.Seed is a nested Item subclass)
std::vector<const char*> Generator::superClassChain(
	const char* superClassName) {
	static const std::vector<const char*> kWeapon = {
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MeleeWeapon",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon",
		"com.shatteredpixel.shatteredpixeldungeon.items.KindOfWeapon",
		"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem",
		"com.shatteredpixel.shatteredpixeldungeon.items.Item"};
	static const std::vector<const char*> kMissile = {
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.MissileWeapon",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon",
		"com.shatteredpixel.shatteredpixeldungeon.items.KindOfWeapon",
		"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem",
		"com.shatteredpixel.shatteredpixeldungeon.items.Item"};
	static const std::vector<const char*> kArmor = {
		"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor",
		"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem",
		"com.shatteredpixel.shatteredpixeldungeon.items.Item"};
	static const std::vector<const char*> kMisc = {
		"", "com.shatteredpixel.shatteredpixeldungeon.items.KindofMisc",
		"com.shatteredpixel.shatteredpixeldungeon.items.Item"};

	const std::string name(superClassName);
	if (name ==
	    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MeleeWeapon") {
		return kWeapon;
	}
	if (name ==
	    "com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	    "MissileWeapon") {
		return kMissile;
	}
	if (name ==
	    "com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor") {
		return kArmor;
	}
	if (name == "com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring" ||
	    name ==
		    "com.shatteredpixel.shatteredpixeldungeon.items.artifacts.Artifact") {
		// The first entry is the superclass itself; patch it per lookup.
		static std::vector<const char*> misc;
		misc = kMisc;
		misc[0] = superClassName;
		return misc;
	}
	if (name == "com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion" ||
	    name == "com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll" ||
	    name == "com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand" ||
	    name == "com.shatteredpixel.shatteredpixeldungeon.items.food.Food" ||
	    name == "com.shatteredpixel.shatteredpixeldungeon.items.stones.Runestone" ||
	    name == "com.shatteredpixel.shatteredpixeldungeon.items.trinkets.Trinket" ||
	    name == "com.shatteredpixel.shatteredpixeldungeon.items.Gold" ||
	    name == "com.shatteredpixel.shatteredpixeldungeon.plants.Plant$Seed") {
		static std::vector<const char*> direct;
		direct = {superClassName,
		          "com.shatteredpixel.shatteredpixeldungeon.items.Item"};
		return direct;
	}
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Generator::undoDrop: the Java hierarchy of %s is not recorded in the "
		"port", superClassName);
}

// Java: public static void undoDrop(Class cls) (:662-673). The Java condition
// is cls.isAssignableFrom(cat.superClass); the chain above answers it for the
// Category superclasses without RTTI.
void Generator::undoDrop(const spd::Class* cls) {
	if (cls == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "Generator::undoDrop(null)");
	}
	for (Category cat : values()) {
		CategoryInfo& c = info(cat);
		const std::vector<const char*>& chain = superClassChain(c.superClassName);
		const bool assignable =
			std::find(chain.begin(), chain.end(), cls->name) != chain.end();
		if (!assignable) continue;
		if (!c.hasDefaultProbs()) continue;
		for (size_t i = 0; i < c.classes.size(); i++) {
			if (std::strcmp(cls->name, c.classes[i]) == 0) {
				c.probs[i]++;
			}
		}
	}
}

// ---------------------------------------------------------------------------
// Selection (:675-891)
// ---------------------------------------------------------------------------

Generator::SelectionObserver Generator::selectionObserver = nullptr;

void Generator::setSelectionObserverForTest(SelectionObserver observer) {
	selectionObserver = observer;
}

// Java: ExoticPotion.regToExo / ExoticScroll.regToExo keys. The port's class
// identity is the JVM binary name, so the two Class-keyed maps are flattened
// into this name -> name table in Java's insertion order. The exotic families
// and ExoticCrystals are ported, so a hit converts for real below.
const char* Generator::exoticFor(const char* javaClassName) {
	struct Entry {
		const char* regular;
		const char* exotic;
	};
	static const Entry kEntries[] = {
		{"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfStrength",
		 "com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfMastery"},
		{"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHealing",
		 "com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfShielding"},
		{"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfMindVision",
		 "com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfMagicalSight"},
		{"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfFrost",
		 "com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfSnapFreeze"},
		{"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfLiquidFlame",
		 "com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfDragonsBreath"},
		{"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfToxicGas",
		 "com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfCorrosiveGas"},
		{"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHaste",
		 "com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfStamina"},
		{"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfInvisibility",
		 "com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfShroudingFog"},
		{"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfLevitation",
		 "com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfStormClouds"},
		{"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfParalyticGas",
		 "com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfEarthenArmor"},
		{"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfPurity",
		 "com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfCleansing"},
		{"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfExperience",
		 "com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfDivineInspiration"},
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
	for (const Entry& e : kEntries) {
		if (std::strcmp(e.regular, javaClassName) == 0) return e.exotic;
	}
	return nullptr;
}

spd::Ref<Item> Generator::instantiateSelected(Category cat,
                                              const char* javaClassName,
                                              int index,
                                              bool checkExotic) {
	if (selectionObserver != nullptr) {
		selectionObserver(cat, javaClassName, index);
		return nullptr;
	}
	// Java (:730-738, :758-766): if the selected class is a key of either
	// exotic map, consume a Random.Float() draw and convert when it is below
	// ExoticCrystals.consumableExoticChance(). The draw happens even when the
	// chance is 0, so the RNG order stays Java's.
	if (checkExotic) {
		const char* const exotic = exoticFor(javaClassName);
		if (exotic != nullptr &&
		    Random::Float() <
		        trinkets::ExoticCrystals::consumableExoticChance()) {
			javaClassName = exotic;
		}
	}
	spd::Class* const cls = spd::findClass(javaClassName);
	if (cls == nullptr) {
		// Never silently skip: the Java code would have produced an object.
		spd::throwJavaException(
			"UnsupportedOperationException",
			"Generator selected unported item class %s (category %s, index %d)",
			javaClassName, info(cat).name, index);
	}
	spd::Bundlable* const raw = cls->factory();
	if (raw == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "Generator: registry factory for %s returned null",
		                        javaClassName);
	}
	if (std::strcmp(raw->javaClassName(), javaClassName) != 0) {
		spd::throwJavaException(
			"ClassCastException",
			"Generator: registry entry %s constructed %s", javaClassName,
			raw->javaClassName());
	}
	// Same unchecked cast Item::split()/duplicate() already rely on: every
	// class in these tables is an Item by construction (Java's Class<?>[] is
	// typed by usage, and the name check above proves the factory built it).
	return spd::Ref<Item>(static_cast<Item*>(raw));
}

// Java: public static Item random() (:675-692)
spd::Ref<Item> Generator::random() {
	std::vector<std::pair<Category, float>> pairs =
		categoryPairs(categoryProbs);
	const Category* cat = Random::chances(pairs);
	if (cat == nullptr) {
		usingFirstDeck = !usingFirstDeck;
		generalReset();
		pairs = categoryPairs(categoryProbs);
		cat = Random::chances(pairs);
	}
	if (cat == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Generator::random(): every category probability is 0");
	}
	const Category chosen = *cat;
	categoryProbs[static_cast<size_t>(ord(chosen))] -= 1.0f;

	if (chosen == Category::SEED) {
		// Java's comment: seeds predominantly come from grass, so levelgen
		// seeds always use the default probs (no deck).
		return randomUsingDefaults(chosen);
	}
	return random(chosen);
}

// Java: public static Item randomUsingDefaults() (:694-696)
spd::Ref<Item> Generator::randomUsingDefaults() {
	std::vector<std::pair<Category, float>> pairs =
		categoryPairs(defaultCatProbs);
	const Category* cat = Random::chances(pairs);
	if (cat == nullptr) {
		// Java passes null to randomUsingDefaults(Category); the switch inside
		// would throw a NullPointerException.
		spd::throwJavaException(
			"NullPointerException",
			"Generator::randomUsingDefaults(): no category has a chance");
	}
	return randomUsingDefaults(*cat);
}

// Java: public static Item random( Category cat ) (:698-742)
spd::Ref<Item> Generator::random(Category cat) {
	switch (cat) {
	case Category::ARMOR:
		return randomArmor();
	case Category::WEAPON:
		return randomWeapon();
	case Category::MISSILE:
		return randomMissile();
	case Category::ARTIFACT: {
		bool selected = false;
		const spd::Ref<Item> item = randomArtifact(&selected);
		// out of artifacts -> a ring, and specifically without a deck (the
		// number of artifacts generated varies with gameplay).
		return selected ? item : randomUsingDefaults(Category::RING);
	}
	default: {
		CategoryInfo& c = info(cat);
		if (c.hasDefaultProbs() && c.hasSeed) {
			Random::pushGenerator(c.seed);
			for (int i = 0; i < c.dropped; i++) Random::Long();
		}

		int i = Random::chances(c.probs);
		if (i == -1) {
			reset(cat);
			i = Random::chances(c.probs);
		}
		if (i == -1) {
			// Java: cat.classes[-1] -> ArrayIndexOutOfBoundsException.
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"Generator::random(%s): no class has a positive chance", c.name);
		}
		if (c.hasDefaultProbs()) c.probs[static_cast<size_t>(i)]--;

		const char* const itemCls = c.classes[static_cast<size_t>(i)];

		if (c.hasDefaultProbs() && c.hasSeed) {
			Random::popGenerator();
			c.dropped++;
		}

		const spd::Ref<Item> item = instantiateSelected(cat, itemCls, i, true);
		if (item != nullptr) item->random();
		return item;
	}
	}
}

// Java: public static Item randomUsingDefaults( Category cat ) (:746-770)
spd::Ref<Item> Generator::randomUsingDefaults(Category cat) {
	if (cat == Category::WEAPON) {
		return randomWeapon(true);
	} else if (cat == Category::MISSILE) {
		return randomMissile(true);
	}

	CategoryInfo& c = info(cat);
	if (!c.hasDefaultProbs() || cat == Category::ARTIFACT) {
		return random(cat);
	} else if (!c.defaultProbsTotal.empty()) {
		const int i = Random::chances(c.defaultProbsTotal);
		if (i == -1) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"Generator::randomUsingDefaults(%s): no class has a positive "
				"chance", c.name);
		}
		const spd::Ref<Item> item =
			instantiateSelected(cat, c.classes[static_cast<size_t>(i)], i, false);
		if (item != nullptr) item->random();
		return item;
	} else {
		const int i = Random::chances(c.defaultProbs);
		if (i == -1) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"Generator::randomUsingDefaults(%s): no class has a positive "
				"chance", c.name);
		}
		const spd::Ref<Item> item =
			instantiateSelected(cat, c.classes[static_cast<size_t>(i)], i, true);
		if (item != nullptr) item->random();
		return item;
	}
}

// Java: public static Item random( Class<? extends Item> cl ) (:772-774)
spd::Ref<Item> Generator::random(const spd::Class* itemClass) {
	if (itemClass == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "Generator::random(null class)");
	}
	spd::Bundlable* const raw = itemClass->factory();
	if (raw == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "Generator::random(%s): factory returned null",
		                        itemClass->name);
	}
	const spd::Ref<Item> item(static_cast<Item*>(raw));
	item->random();
	return item;
}

// Java: public static Armor randomArmor() (:776-778)
spd::Ref<Item> Generator::randomArmor() {
	return randomArmor(Dungeon::depth / 5);
}

// Java: public static Armor randomArmor(int floorSet) (:780-787)
spd::Ref<Item> Generator::randomArmor(int floorSet) {
	const int gated = static_cast<int>(GameMath::gate(
		0.0f, static_cast<float>(floorSet),
		static_cast<float>(static_cast<int>(kFloorSetTierProbs.size()) - 1)));

	const std::array<float, 5>& probs = kFloorSetTierProbs[static_cast<size_t>(gated)];
	const int i = Random::chances(probs.data(), static_cast<int>(probs.size()));
	const CategoryInfo& c = info(Category::ARMOR);
	const spd::Ref<Item> item =
		instantiateSelected(Category::ARMOR, c.classes[static_cast<size_t>(i)], i, false);
	if (item != nullptr) item->random();
	return item;
}

const std::array<Generator::Category, 5>& Generator::wepTiers() {
	static const std::array<Category, 5> kTiers = {{
		Category::WEP_T1, Category::WEP_T2, Category::WEP_T3,
		Category::WEP_T4, Category::WEP_T5,
	}};
	return kTiers;
}

// Java: public static MeleeWeapon randomWeapon() (:797-799)
spd::Ref<Item> Generator::randomWeapon() {
	return randomWeapon(Dungeon::depth / 5);
}

// Java: randomWeapon(int) (:801-803)
spd::Ref<Item> Generator::randomWeapon(int floorSet) {
	return randomWeapon(floorSet, false);
}

// Java: randomWeapon(boolean) (:805-807)
spd::Ref<Item> Generator::randomWeapon(bool useDefaults) {
	return randomWeapon(Dungeon::depth / 5, useDefaults);
}

// Java: randomWeapon(int floorSet, boolean useDefaults) (:809-820)
spd::Ref<Item> Generator::randomWeapon(int floorSet, bool useDefaults) {
	const int gated = static_cast<int>(GameMath::gate(
		0.0f, static_cast<float>(floorSet),
		static_cast<float>(static_cast<int>(kFloorSetTierProbs.size()) - 1)));
	const std::array<float, 5>& probs = kFloorSetTierProbs[static_cast<size_t>(gated)];
	const int tierIndex =
		Random::chances(probs.data(), static_cast<int>(probs.size()));
	const Category tier = wepTiers()[static_cast<size_t>(tierIndex)];
	return useDefaults ? randomUsingDefaults(tier) : random(tier);
}

const std::array<Generator::Category, 5>& Generator::misTiers() {
	static const std::array<Category, 5> kTiers = {{
		Category::MIS_T1, Category::MIS_T2, Category::MIS_T3,
		Category::MIS_T4, Category::MIS_T5,
	}};
	return kTiers;
}

// Java: public static MissileWeapon randomMissile() (:830-832)
spd::Ref<Item> Generator::randomMissile() {
	return randomMissile(Dungeon::depth / 5);
}

// Java: randomMissile(int) (:834-836)
spd::Ref<Item> Generator::randomMissile(int floorSet) {
	return randomMissile(floorSet, false);
}

// Java: randomMissile(boolean) (:838-840)
spd::Ref<Item> Generator::randomMissile(bool useDefaults) {
	return randomMissile(Dungeon::depth / 5, useDefaults);
}

// Java: randomMissile(int floorSet, boolean useDefaults) (:842-853)
spd::Ref<Item> Generator::randomMissile(int floorSet, bool useDefaults) {
	const int gated = static_cast<int>(GameMath::gate(
		0.0f, static_cast<float>(floorSet),
		static_cast<float>(static_cast<int>(kFloorSetTierProbs.size()) - 1)));
	const std::array<float, 5>& probs = kFloorSetTierProbs[static_cast<size_t>(gated)];
	const int tierIndex =
		Random::chances(probs.data(), static_cast<int>(probs.size()));
	const Category tier = misTiers()[static_cast<size_t>(tierIndex)];
	return useDefaults ? randomUsingDefaults(tier) : random(tier);
}

// Java: public static Artifact randomArtifact() (:855-880)
spd::Ref<Item> Generator::randomArtifact(bool* selected) {
	CategoryInfo& c = info(Category::ARTIFACT);

	if (c.hasDefaultProbs() && c.hasSeed) {
		Random::pushGenerator(c.seed);
		for (int i = 0; i < c.dropped; i++) Random::Long();
	}

	const int i = Random::chances(c.probs);

	if (c.hasDefaultProbs() && c.hasSeed) {
		Random::popGenerator();
		c.dropped++;
	}

	if (selected != nullptr) *selected = i != -1;

	// if no artifacts are left, return null
	if (i == -1) {
		return nullptr;
	}

	c.probs[static_cast<size_t>(i)]--;
	const spd::Ref<Item> item = instantiateSelected(
		Category::ARTIFACT, c.classes[static_cast<size_t>(i)], i, false);
	if (item != nullptr) item->random();
	return item;
}

// Java: public static boolean removeArtifact(Class<? extends Artifact>) (:882-891)
bool Generator::removeArtifact(const spd::Class* artifact) {
	if (artifact == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "Generator::removeArtifact(null)");
	}
	CategoryInfo& c = info(Category::ARTIFACT);
	for (size_t i = 0; i < c.classes.size(); i++) {
		if (std::strcmp(c.classes[i], artifact->name) == 0 && c.probs[i] > 0) {
			c.probs[i] = 0;
			return true;
		}
	}
	return false;
}

// Java: public static int order( Item item ) (:300-322)
int Generator::order(Item& item) {
	int catResult = -1;
	int subResult = 0;
	int i = 0;
	for (Category cat : values()) {
		const CategoryInfo& c = info(cat);
		const std::vector<const char*>* const subOrdering =
			subOrderingFor(c.superClassName);
		if (subOrdering != nullptr) {
			for (size_t j = 0; j < subOrdering->size(); j++) {
				if (item.isInstanceOf((*subOrdering)[j])) {
					catResult = i;
					subResult = static_cast<int>(j);
				}
			}
		} else {
			if (item.isInstanceOf(c.superClassName)) {
				catResult = i;
				subResult = 0;
			}
		}
		i++;
	}
	if (catResult != -1) return catResult * 100 + subResult;

	// items without a category-defined order are sorted by spritesheet
	return 32767 + item.image();  // Java: Short.MAX_VALUE + item.image()
}

const std::array<std::array<float, 5>, 5>& Generator::floorSetTierProbs() {
	return kFloorSetTierProbs;
}

// ---------------------------------------------------------------------------
// Save format (:893-973)
// ---------------------------------------------------------------------------

// Java: private static final String FIRST_DECK = "first_deck"; etc.
namespace {
const char* const FIRST_DECK = "first_deck";
const char* const GENERAL_PROBS = "general_probs";
const char* const CATEGORY_PROBS = "_probs";
const char* const CATEGORY_USING_PROBS2 = "_using_probs2";
const char* const CATEGORY_SEED = "_seed";
const char* const CATEGORY_DROPPED = "_dropped";
}  // namespace

// Java: public static void storeInBundle(Bundle bundle) (:900-924)
void Generator::storeInBundle(spd::Bundle& bundle) {
	bundle.putBool(FIRST_DECK, usingFirstDeck);

	std::vector<float> storeProbs(categoryProbs.begin(), categoryProbs.end());
	bundle.putFloatArray(GENERAL_PROBS, storeProbs);

	for (Category cat : values()) {
		const CategoryInfo& c = info(cat);
		if (!c.hasDefaultProbs()) continue;

		const std::string base = asciiLower(c.name);
		bundle.putFloatArray((base + CATEGORY_PROBS).c_str(), c.probs);

		if (c.hasDefaultProbs2()) {
			bundle.putBool((base + CATEGORY_USING_PROBS2).c_str(),
			               c.using2ndProbs);
		}

		if (c.hasSeed) {
			bundle.putLong((base + CATEGORY_SEED).c_str(), c.seed);
			bundle.putInt((base + CATEGORY_DROPPED).c_str(), c.dropped);
		}
	}
}

// Java: public static void restoreFromBundle(Bundle bundle) (:926-973)
void Generator::restoreFromBundle(spd::Bundle& bundle) {
	fullReset();

	usingFirstDeck = bundle.getBoolean(FIRST_DECK);

	if (bundle.contains(GENERAL_PROBS)) {
		const std::vector<float> probs = bundle.getFloatArray(GENERAL_PROBS);
		if (probs.size() == values().size()) {
			for (size_t i = 0; i < probs.size(); i++) {
				categoryProbs[i] = probs[i];
			}
		}
	}

	for (Category cat : values()) {
		CategoryInfo& c = info(cat);
		const std::string base = asciiLower(c.name);

		const std::string probsKey = base + CATEGORY_PROBS;
		if (!bundle.contains(probsKey.c_str())) continue;

		const std::vector<float> probs = bundle.getFloatArray(probsKey.c_str());
		if (c.hasDefaultProbs() && probs.size() == c.defaultProbs.size()) {
			c.probs = probs;
		}

		const std::string usingKey = base + CATEGORY_USING_PROBS2;
		if (bundle.contains(usingKey.c_str())) {
			c.using2ndProbs = bundle.getBoolean(usingKey.c_str());
		} else {
			c.using2ndProbs = false;
		}

		const std::string seedKey = base + CATEGORY_SEED;
		if (bundle.contains(seedKey.c_str())) {
			c.seed = bundle.getLong(seedKey.c_str());
			c.hasSeed = true;
			c.dropped = bundle.getInt((base + CATEGORY_DROPPED).c_str());
		}

		// pre-v3.3.0 conversion for artifacts (addition of tome and key)
		if (cat == Category::ARTIFACT &&
		    probs.size() != c.defaultProbs.size()) {
			const int keyIDX = 9;
			int j = 0;
			for (size_t i = 0; i < probs.size(); i++) {
				if (j == keyIDX) {
					c.probs[static_cast<size_t>(j)] = 1.0f;
					j++;
				}
				c.probs[static_cast<size_t>(j)] = probs[i];
				j++;
			}
		}
	}
}

}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
