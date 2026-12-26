// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.Badges
// (SPN v4.0.3). See Badges.h for the scope and the representation decisions.
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <optional>
#include <string>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Rankings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindOfWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Bestiary.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Document.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/FileUtils.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace {

const char* const kBadgeClass =
	"com.shatteredpixel.shatteredpixeldungeon.Badges$Badge";
const messages::MessageClass kBadgeMessageClass = {kBadgeClass, nullptr};

// Java: Messages.get(Badges.class, "endorsed"/"new") -- the outer Badges
// class, not Badges$Badge (Badges.java:1187, :1195).
const char* const kBadgesClass =
	"com.shatteredpixel.shatteredpixeldungeon.Badges";
const messages::MessageClass kBadgesMessageClass = {kBadgesClass, nullptr};

const char* const BADGES = "badges";  // :250

const char* const kArtifact =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.Artifact";
const char* const kMeleeWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MeleeWeapon";
const char* const kRemainsItem =
	"com.shatteredpixel.shatteredpixeldungeon.items.remains.RemainsItem";

const char* const kVelvetPouch =
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.VelvetPouch";
const char* const kScrollHolder =
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.ScrollHolder";
const char* const kPotionBandolier =
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.PotionBandolier";
const char* const kMagicalHolster =
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.MagicalHolster";

const char* const kHeroClass =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";
const char* const kExplosiveCurseBomb =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
	"Explosive$ExplosiveCurseBomb";
const char* const kPickaxe =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.Pickaxe";

// Java resolves badges.dat through FileUtils' default root, which the host
// configures at startup. The headless harness may not configure it at all, and
// FileUtils deliberately treats a null default as an uncaught NPE -- the very
// crash this seam must not produce. The port has a single writable HAL
// namespace (FileUtils.h), so the natural default is Local with an empty base
// path: relative names resolve under the HAL root. Setting it here keeps a
// caller that only booted a scene safe; the HAL root remains the real location.
void ensureFileDefaults() {
	watabou::utils::FileUtils::setDefaultFileProperties(
	    watabou::utils::FileUtils::FileType::Local, spd::String(""));
}

struct BadgeDef {
	const char* name;
	int image;
	Badges::BadgeType type;
};

// Java's Badge enum constant arguments (:67-210), declaration order.
const BadgeDef kBadgeDefs[Badges::BADGE_COUNT] = {
		{"MASTERY_WARRIOR", -1, Badges::BadgeType::HIDDEN},
	{"MASTERY_MAGE", -1, Badges::BadgeType::HIDDEN},
	{"MASTERY_ROGUE", -1, Badges::BadgeType::HIDDEN},
	{"MASTERY_HUNTRESS", -1, Badges::BadgeType::HIDDEN},
	{"MASTERY_DUELIST", -1, Badges::BadgeType::HIDDEN},
	{"MASTERY_CLERIC", -1, Badges::BadgeType::HIDDEN},
	{"FOUND_RATMOGRIFY", -1, Badges::BadgeType::HIDDEN},
	{"UNLOCK_MAGE", 1, Badges::BadgeType::LOCAL},
	{"UNLOCK_ROGUE", 2, Badges::BadgeType::LOCAL},
	{"UNLOCK_HUNTRESS", 3, Badges::BadgeType::LOCAL},
	{"UNLOCK_DUELIST", 4, Badges::BadgeType::LOCAL},
	{"UNLOCK_CLERIC", 5, Badges::BadgeType::LOCAL},
	{"MONSTERS_SLAIN_1", 6, Badges::BadgeType::LOCAL},
	{"MONSTERS_SLAIN_2", 7, Badges::BadgeType::LOCAL},
	{"GOLD_COLLECTED_1", 8, Badges::BadgeType::LOCAL},
	{"GOLD_COLLECTED_2", 9, Badges::BadgeType::LOCAL},
	{"ITEM_LEVEL_1", 10, Badges::BadgeType::LOCAL},
	{"LEVEL_REACHED_1", 11, Badges::BadgeType::LOCAL},
	{"STRENGTH_ATTAINED_1", 12, Badges::BadgeType::LOCAL},
	{"FOOD_EATEN_1", 13, Badges::BadgeType::LOCAL},
	{"ITEMS_CRAFTED_1", 14, Badges::BadgeType::LOCAL},
	{"BOSS_SLAIN_1", 15, Badges::BadgeType::LOCAL},
	{"CATALOG_ONE_EQUIPMENT", 16, Badges::BadgeType::JOURNAL},
	{"DEATH_FROM_FIRE", 17, Badges::BadgeType::LOCAL},
	{"DEATH_FROM_POISON", 18, Badges::BadgeType::LOCAL},
	{"DEATH_FROM_GAS", 19, Badges::BadgeType::LOCAL},
	{"DEATH_FROM_HUNGER", 20, Badges::BadgeType::LOCAL},
	{"DEATH_FROM_FALLING", 21, Badges::BadgeType::LOCAL},
	{"RESEARCHER_1", 22, Badges::BadgeType::JOURNAL},
	{"GAMES_PLAYED_1", 23, Badges::BadgeType::GLOBAL},
	{"HIGH_SCORE_1", 24, Badges::BadgeType::LOCAL},
	{"NO_MONSTERS_SLAIN", 32, Badges::BadgeType::LOCAL},
	{"BOSS_SLAIN_REMAINS", 33, Badges::BadgeType::LOCAL},
	{"MONSTERS_SLAIN_3", 34, Badges::BadgeType::LOCAL},
	{"MONSTERS_SLAIN_4", 35, Badges::BadgeType::LOCAL},
	{"GOLD_COLLECTED_3", 36, Badges::BadgeType::LOCAL},
	{"GOLD_COLLECTED_4", 37, Badges::BadgeType::LOCAL},
	{"ITEM_LEVEL_2", 38, Badges::BadgeType::LOCAL},
	{"ITEM_LEVEL_3", 39, Badges::BadgeType::LOCAL},
	{"LEVEL_REACHED_2", 40, Badges::BadgeType::LOCAL},
	{"LEVEL_REACHED_3", 41, Badges::BadgeType::LOCAL},
	{"STRENGTH_ATTAINED_2", 42, Badges::BadgeType::LOCAL},
	{"STRENGTH_ATTAINED_3", 43, Badges::BadgeType::LOCAL},
	{"FOOD_EATEN_2", 44, Badges::BadgeType::LOCAL},
	{"FOOD_EATEN_3", 45, Badges::BadgeType::LOCAL},
	{"ITEMS_CRAFTED_2", 46, Badges::BadgeType::LOCAL},
	{"ITEMS_CRAFTED_3", 47, Badges::BadgeType::LOCAL},
	{"BOSS_SLAIN_2", 48, Badges::BadgeType::LOCAL},
	{"BOSS_SLAIN_3", 49, Badges::BadgeType::LOCAL},
	{"CATALOG_POTIONS_SCROLLS", 50, Badges::BadgeType::LOCAL},
	{"DEATH_FROM_ENEMY_MAGIC", 51, Badges::BadgeType::LOCAL},
	{"DEATH_FROM_FRIENDLY_MAGIC", 52, Badges::BadgeType::LOCAL},
	{"DEATH_FROM_SACRIFICE", 53, Badges::BadgeType::LOCAL},
	{"BOSS_SLAIN_1_WARRIOR", -1, Badges::BadgeType::HIDDEN},
	{"BOSS_SLAIN_1_MAGE", -1, Badges::BadgeType::HIDDEN},
	{"BOSS_SLAIN_1_ROGUE", -1, Badges::BadgeType::HIDDEN},
	{"BOSS_SLAIN_1_HUNTRESS", -1, Badges::BadgeType::HIDDEN},
	{"BOSS_SLAIN_1_DUELIST", -1, Badges::BadgeType::HIDDEN},
	{"BOSS_SLAIN_1_CLERIC", -1, Badges::BadgeType::HIDDEN},
	{"BOSS_SLAIN_1_ALL_CLASSES", 54, Badges::BadgeType::GLOBAL},
	{"RESEARCHER_2", 55, Badges::BadgeType::JOURNAL},
	{"GAMES_PLAYED_2", 56, Badges::BadgeType::GLOBAL},
	{"HIGH_SCORE_2", 57, Badges::BadgeType::LOCAL},
	{"ENEMY_HAZARDS", 64, Badges::BadgeType::LOCAL},
	{"PIRANHAS", 65, Badges::BadgeType::LOCAL},
	{"GRIM_WEAPON", 66, Badges::BadgeType::LOCAL},
	{"BAG_BOUGHT_VELVET_POUCH", -1, Badges::BadgeType::HIDDEN},
	{"BAG_BOUGHT_SCROLL_HOLDER", -1, Badges::BadgeType::HIDDEN},
	{"BAG_BOUGHT_POTION_BANDOLIER", -1, Badges::BadgeType::HIDDEN},
	{"BAG_BOUGHT_MAGICAL_HOLSTER", -1, Badges::BadgeType::HIDDEN},
	{"ALL_BAGS_BOUGHT", 67, Badges::BadgeType::LOCAL},
	{"MASTERY_COMBO", 68, Badges::BadgeType::LOCAL},
	{"MONSTERS_SLAIN_5", 69, Badges::BadgeType::LOCAL},
	{"GOLD_COLLECTED_5", 70, Badges::BadgeType::LOCAL},
	{"ITEM_LEVEL_4", 71, Badges::BadgeType::LOCAL},
	{"LEVEL_REACHED_4", 72, Badges::BadgeType::LOCAL},
	{"STRENGTH_ATTAINED_4", 73, Badges::BadgeType::LOCAL},
	{"STRENGTH_ATTAINED_5", 74, Badges::BadgeType::LOCAL},
	{"FOOD_EATEN_4", 75, Badges::BadgeType::LOCAL},
	{"FOOD_EATEN_5", 76, Badges::BadgeType::LOCAL},
	{"ITEMS_CRAFTED_4", 77, Badges::BadgeType::LOCAL},
	{"ITEMS_CRAFTED_5", 78, Badges::BadgeType::LOCAL},
	{"BOSS_SLAIN_4", 79, Badges::BadgeType::LOCAL},
	{"ALL_RARE_ENEMIES", 80, Badges::BadgeType::JOURNAL},
	{"DEATH_FROM_GRIM_TRAP", 81, Badges::BadgeType::LOCAL},
	{"VICTORY", 82, Badges::BadgeType::LOCAL},
	{"BOSS_CHALLENGE_1", 83, Badges::BadgeType::LOCAL},
	{"BOSS_CHALLENGE_2", 84, Badges::BadgeType::LOCAL},
	{"RESEARCHER_3", 85, Badges::BadgeType::JOURNAL},
	{"GAMES_PLAYED_3", 86, Badges::BadgeType::GLOBAL},
	{"HIGH_SCORE_3", 87, Badges::BadgeType::LOCAL},
	{"MANY_BUFFS", 96, Badges::BadgeType::LOCAL},
	{"ITEM_LEVEL_5", 97, Badges::BadgeType::LOCAL},
	{"LEVEL_REACHED_5", 98, Badges::BadgeType::LOCAL},
	{"HAPPY_END", 99, Badges::BadgeType::LOCAL},
	{"VICTORY_RANDOM", 100, Badges::BadgeType::LOCAL},
	{"HAPPY_END_REMAINS", 101, Badges::BadgeType::LOCAL},
	{"RODNEY", 102, Badges::BadgeType::JOURNAL},
	{"VICTORY_WARRIOR", -1, Badges::BadgeType::HIDDEN},
	{"VICTORY_MAGE", -1, Badges::BadgeType::HIDDEN},
	{"VICTORY_ROGUE", -1, Badges::BadgeType::HIDDEN},
	{"VICTORY_HUNTRESS", -1, Badges::BadgeType::HIDDEN},
	{"VICTORY_DUELIST", -1, Badges::BadgeType::HIDDEN},
	{"VICTORY_CLERIC", -1, Badges::BadgeType::HIDDEN},
	{"VICTORY_ALL_CLASSES", 103, Badges::BadgeType::GLOBAL},
	{"DEATH_FROM_ALL", 104, Badges::BadgeType::GLOBAL},
	{"BOSS_SLAIN_3_GLADIATOR", -1, Badges::BadgeType::HIDDEN},
	{"BOSS_SLAIN_3_BERSERKER", -1, Badges::BadgeType::HIDDEN},
	{"BOSS_SLAIN_3_WARLOCK", -1, Badges::BadgeType::HIDDEN},
	{"BOSS_SLAIN_3_BATTLEMAGE", -1, Badges::BadgeType::HIDDEN},
	{"BOSS_SLAIN_3_FREERUNNER", -1, Badges::BadgeType::HIDDEN},
	{"BOSS_SLAIN_3_ASSASSIN", -1, Badges::BadgeType::HIDDEN},
	{"BOSS_SLAIN_3_SNIPER", -1, Badges::BadgeType::HIDDEN},
	{"BOSS_SLAIN_3_WARDEN", -1, Badges::BadgeType::HIDDEN},
	{"BOSS_SLAIN_3_CHAMPION", -1, Badges::BadgeType::HIDDEN},
	{"BOSS_SLAIN_3_MONK", -1, Badges::BadgeType::HIDDEN},
	{"BOSS_SLAIN_3_PRIEST", -1, Badges::BadgeType::HIDDEN},
	{"BOSS_SLAIN_3_PALADIN", -1, Badges::BadgeType::HIDDEN},
	{"BOSS_SLAIN_3_ALL_SUBCLASSES", 105, Badges::BadgeType::GLOBAL},
	{"BOSS_CHALLENGE_3", 106, Badges::BadgeType::LOCAL},
	{"BOSS_CHALLENGE_4", 107, Badges::BadgeType::LOCAL},
	{"RESEARCHER_4", 108, Badges::BadgeType::JOURNAL},
	{"GAMES_PLAYED_4", 109, Badges::BadgeType::GLOBAL},
	{"HIGH_SCORE_4", 110, Badges::BadgeType::LOCAL},
	{"CHAMPION_1", 111, Badges::BadgeType::LOCAL},
	{"PACIFIST_ASCENT", 120, Badges::BadgeType::LOCAL},
	{"TAKING_THE_MICK", 121, Badges::BadgeType::LOCAL},
	{"BOSS_CHALLENGE_5", 122, Badges::BadgeType::LOCAL},
	{"RESEARCHER_5", 123, Badges::BadgeType::JOURNAL},
	{"GAMES_PLAYED_5", 124, Badges::BadgeType::GLOBAL},
	{"HIGH_SCORE_5", 125, Badges::BadgeType::LOCAL},
	{"CHAMPION_2", 126, Badges::BadgeType::LOCAL},
	{"CHAMPION_3", 127, Badges::BadgeType::LOCAL},
};

int badgeOrdinal(Badges::Badge b) {
	return static_cast<int>(b);
}

// Java: private static final HashSet<String> removedBadges (:252-263).
const spd::HashSet<std::string>& removedBadges() {
	static const spd::HashSet<std::string> set = {
		"ALL_WEAPONS_IDENTIFIED",
		"ALL_ARMOR_IDENTIFIED",
		"ALL_WANDS_IDENTIFIED",
		"ALL_RINGS_IDENTIFIED",
		"ALL_ARTIFACTS_IDENTIFIED",
		"ALL_POTIONS_IDENTIFIED",
		"ALL_SCROLLS_IDENTIFIED",
		"ALL_ITEMS_IDENTIFIED",
	};
	return set;
}

// Java: private static final HashMap<String, String> renamedBadges (:265-268)
// -- empty in 4.0.3.
const spd::HashMap<std::string, std::string>& renamedBadges() {
	static const spd::HashMap<std::string, std::string> map;
	return map;
}

// ---------------------------------------------------------------------------
// Badge-class lookup helpers (Java's six LinkedHashMap<HeroClass,Badge> etc.)
// ---------------------------------------------------------------------------

Badges::Badge firstBossBadge(actors::hero::HeroClass c) {
	switch (c) {
	case actors::hero::HeroClass::WARRIOR: return Badges::Badge::BOSS_SLAIN_1_WARRIOR;
	case actors::hero::HeroClass::MAGE: return Badges::Badge::BOSS_SLAIN_1_MAGE;
	case actors::hero::HeroClass::ROGUE: return Badges::Badge::BOSS_SLAIN_1_ROGUE;
	case actors::hero::HeroClass::HUNTRESS: return Badges::Badge::BOSS_SLAIN_1_HUNTRESS;
	case actors::hero::HeroClass::DUELIST: return Badges::Badge::BOSS_SLAIN_1_DUELIST;
	case actors::hero::HeroClass::CLERIC: return Badges::Badge::BOSS_SLAIN_1_CLERIC;
	}
	return Badges::Badge::BOSS_SLAIN_1_WARRIOR;
}

const std::array<Badges::Badge, 6>& firstBossBadges() {
	static const std::array<Badges::Badge, 6> a = {
		Badges::Badge::BOSS_SLAIN_1_WARRIOR,
		Badges::Badge::BOSS_SLAIN_1_MAGE,
		Badges::Badge::BOSS_SLAIN_1_ROGUE,
		Badges::Badge::BOSS_SLAIN_1_HUNTRESS,
		Badges::Badge::BOSS_SLAIN_1_DUELIST,
		Badges::Badge::BOSS_SLAIN_1_CLERIC,
	};
	return a;
}

Badges::Badge victoryBadge(actors::hero::HeroClass c) {
	switch (c) {
	case actors::hero::HeroClass::WARRIOR: return Badges::Badge::VICTORY_WARRIOR;
	case actors::hero::HeroClass::MAGE: return Badges::Badge::VICTORY_MAGE;
	case actors::hero::HeroClass::ROGUE: return Badges::Badge::VICTORY_ROGUE;
	case actors::hero::HeroClass::HUNTRESS: return Badges::Badge::VICTORY_HUNTRESS;
	case actors::hero::HeroClass::DUELIST: return Badges::Badge::VICTORY_DUELIST;
	case actors::hero::HeroClass::CLERIC: return Badges::Badge::VICTORY_CLERIC;
	}
	return Badges::Badge::VICTORY_WARRIOR;
}

const std::array<Badges::Badge, 6>& victoryBadges() {
	static const std::array<Badges::Badge, 6> a = {
		Badges::Badge::VICTORY_WARRIOR,
		Badges::Badge::VICTORY_MAGE,
		Badges::Badge::VICTORY_ROGUE,
		Badges::Badge::VICTORY_HUNTRESS,
		Badges::Badge::VICTORY_DUELIST,
		Badges::Badge::VICTORY_CLERIC,
	};
	return a;
}

std::optional<Badges::Badge> thirdBossBadge(actors::hero::HeroSubClass c) {
	switch (c) {
	case actors::hero::HeroSubClass::BERSERKER: return Badges::Badge::BOSS_SLAIN_3_BERSERKER;
	case actors::hero::HeroSubClass::GLADIATOR: return Badges::Badge::BOSS_SLAIN_3_GLADIATOR;
	case actors::hero::HeroSubClass::BATTLEMAGE: return Badges::Badge::BOSS_SLAIN_3_BATTLEMAGE;
	case actors::hero::HeroSubClass::WARLOCK: return Badges::Badge::BOSS_SLAIN_3_WARLOCK;
	case actors::hero::HeroSubClass::ASSASSIN: return Badges::Badge::BOSS_SLAIN_3_ASSASSIN;
	case actors::hero::HeroSubClass::FREERUNNER: return Badges::Badge::BOSS_SLAIN_3_FREERUNNER;
	case actors::hero::HeroSubClass::SNIPER: return Badges::Badge::BOSS_SLAIN_3_SNIPER;
	case actors::hero::HeroSubClass::WARDEN: return Badges::Badge::BOSS_SLAIN_3_WARDEN;
	case actors::hero::HeroSubClass::CHAMPION: return Badges::Badge::BOSS_SLAIN_3_CHAMPION;
	case actors::hero::HeroSubClass::MONK: return Badges::Badge::BOSS_SLAIN_3_MONK;
	case actors::hero::HeroSubClass::PRIEST: return Badges::Badge::BOSS_SLAIN_3_PRIEST;
	case actors::hero::HeroSubClass::PALADIN: return Badges::Badge::BOSS_SLAIN_3_PALADIN;
	default: return std::nullopt;
	}
}

const std::array<Badges::Badge, 12>& thirdBossBadges() {
	static const std::array<Badges::Badge, 12> a = {
		Badges::Badge::BOSS_SLAIN_3_BERSERKER,
		Badges::Badge::BOSS_SLAIN_3_GLADIATOR,
		Badges::Badge::BOSS_SLAIN_3_BATTLEMAGE,
		Badges::Badge::BOSS_SLAIN_3_WARLOCK,
		Badges::Badge::BOSS_SLAIN_3_ASSASSIN,
		Badges::Badge::BOSS_SLAIN_3_FREERUNNER,
		Badges::Badge::BOSS_SLAIN_3_SNIPER,
		Badges::Badge::BOSS_SLAIN_3_WARDEN,
		Badges::Badge::BOSS_SLAIN_3_CHAMPION,
		Badges::Badge::BOSS_SLAIN_3_MONK,
		Badges::Badge::BOSS_SLAIN_3_PRIEST,
		Badges::Badge::BOSS_SLAIN_3_PALADIN,
	};
	return a;
}

// Java's tierBadgeReplacements (:1242-1255).
const std::vector<std::vector<Badges::Badge>>& tierBadgeReplacements() {
	static const std::vector<std::vector<Badges::Badge>> table = {
		{Badges::Badge::MONSTERS_SLAIN_1, Badges::Badge::MONSTERS_SLAIN_2,
		 Badges::Badge::MONSTERS_SLAIN_3, Badges::Badge::MONSTERS_SLAIN_4,
		 Badges::Badge::MONSTERS_SLAIN_5},
		{Badges::Badge::GOLD_COLLECTED_1, Badges::Badge::GOLD_COLLECTED_2,
		 Badges::Badge::GOLD_COLLECTED_3, Badges::Badge::GOLD_COLLECTED_4,
		 Badges::Badge::GOLD_COLLECTED_5},
		{Badges::Badge::ITEM_LEVEL_1, Badges::Badge::ITEM_LEVEL_2,
		 Badges::Badge::ITEM_LEVEL_3, Badges::Badge::ITEM_LEVEL_4,
		 Badges::Badge::ITEM_LEVEL_5},
		{Badges::Badge::LEVEL_REACHED_1, Badges::Badge::LEVEL_REACHED_2,
		 Badges::Badge::LEVEL_REACHED_3, Badges::Badge::LEVEL_REACHED_4,
		 Badges::Badge::LEVEL_REACHED_5},
		{Badges::Badge::STRENGTH_ATTAINED_1,
		 Badges::Badge::STRENGTH_ATTAINED_2,
		 Badges::Badge::STRENGTH_ATTAINED_3,
		 Badges::Badge::STRENGTH_ATTAINED_4,
		 Badges::Badge::STRENGTH_ATTAINED_5},
		{Badges::Badge::FOOD_EATEN_1, Badges::Badge::FOOD_EATEN_2,
		 Badges::Badge::FOOD_EATEN_3, Badges::Badge::FOOD_EATEN_4,
		 Badges::Badge::FOOD_EATEN_5},
		{Badges::Badge::ITEMS_CRAFTED_1, Badges::Badge::ITEMS_CRAFTED_2,
		 Badges::Badge::ITEMS_CRAFTED_3, Badges::Badge::ITEMS_CRAFTED_4,
		 Badges::Badge::ITEMS_CRAFTED_5},
		{Badges::Badge::BOSS_SLAIN_1, Badges::Badge::BOSS_SLAIN_2,
		 Badges::Badge::BOSS_SLAIN_3, Badges::Badge::BOSS_SLAIN_4},
		{Badges::Badge::RESEARCHER_1, Badges::Badge::RESEARCHER_2,
		 Badges::Badge::RESEARCHER_3, Badges::Badge::RESEARCHER_4,
		 Badges::Badge::RESEARCHER_5},
		{Badges::Badge::HIGH_SCORE_1, Badges::Badge::HIGH_SCORE_2,
		 Badges::Badge::HIGH_SCORE_3, Badges::Badge::HIGH_SCORE_4,
		 Badges::Badge::HIGH_SCORE_5},
		{Badges::Badge::GAMES_PLAYED_1, Badges::Badge::GAMES_PLAYED_2,
		 Badges::Badge::GAMES_PLAYED_3, Badges::Badge::GAMES_PLAYED_4,
		 Badges::Badge::GAMES_PLAYED_5},
		{Badges::Badge::CHAMPION_1, Badges::Badge::CHAMPION_2,
		 Badges::Badge::CHAMPION_3},
	};
	return table;
}

// Java's prerequisiteBadges (:1260-1268).
const std::vector<std::vector<Badges::Badge>>& prerequisiteBadges() {
	static const std::vector<std::vector<Badges::Badge>> table = {
		{Badges::Badge::BOSS_SLAIN_1, Badges::Badge::BOSS_CHALLENGE_1},
		{Badges::Badge::BOSS_SLAIN_2, Badges::Badge::BOSS_CHALLENGE_2},
		{Badges::Badge::BOSS_SLAIN_3, Badges::Badge::BOSS_CHALLENGE_3},
		{Badges::Badge::BOSS_SLAIN_4, Badges::Badge::BOSS_CHALLENGE_4},
		{Badges::Badge::VICTORY, Badges::Badge::BOSS_CHALLENGE_5},
		{Badges::Badge::HAPPY_END, Badges::Badge::PACIFIST_ASCENT},
		{Badges::Badge::VICTORY, Badges::Badge::TAKING_THE_MICK},
	};
	return table;
}

// Java's summaryBadgeReplacements (:1271-1281).
const std::vector<std::vector<Badges::Badge>>& summaryBadgeReplacements() {
	static const std::vector<std::vector<Badges::Badge>> table = {
		{Badges::Badge::DEATH_FROM_FIRE, Badges::Badge::DEATH_FROM_ALL},
		{Badges::Badge::DEATH_FROM_GAS, Badges::Badge::DEATH_FROM_ALL},
		{Badges::Badge::DEATH_FROM_HUNGER, Badges::Badge::DEATH_FROM_ALL},
		{Badges::Badge::DEATH_FROM_POISON, Badges::Badge::DEATH_FROM_ALL},
		{Badges::Badge::DEATH_FROM_FALLING, Badges::Badge::DEATH_FROM_ALL},
		{Badges::Badge::DEATH_FROM_ENEMY_MAGIC, Badges::Badge::DEATH_FROM_ALL},
		{Badges::Badge::DEATH_FROM_FRIENDLY_MAGIC, Badges::Badge::DEATH_FROM_ALL},
		{Badges::Badge::DEATH_FROM_SACRIFICE, Badges::Badge::DEATH_FROM_ALL},
		{Badges::Badge::DEATH_FROM_GRIM_TRAP, Badges::Badge::DEATH_FROM_ALL},
	};
	return table;
}

// Java: private static void displayBadge(Badge badge) (:1178-1199).
void displayBadge(std::optional<Badges::Badge> badge) {
	if (!badge ||
	    (Badges::badgeType(*badge) != Badges::BadgeType::JOURNAL &&
	     !Dungeon::customSeedText.isEmpty())) {
		return;
	}

	if (Badges::isUnlocked(*badge)) {
		if (Badges::badgeType(*badge) == Badges::BadgeType::LOCAL) {
			utils::GLog::h(messages::Messages::get(
			    &kBadgesMessageClass, "endorsed",
			    Badges::badgeTitle(*badge)));
			utils::GLog::newLine();
		}
	} else {
		Badges::unlock(*badge);

		utils::GLog::h(messages::Messages::get(
		    &kBadgesMessageClass, "new",
		    Badges::badgeTitle(*badge) + " (" + Badges::badgeDesc(*badge) +
		        ")"));
		utils::GLog::newLine();
		// The banner is skipped headless (no scene / no badges atlas); see
		// PixelScene::showBadge.
		scenes::PixelScene::showBadge(*badge);
	}
}

}  // namespace

// ---------------------------------------------------------------------------
// Enum tables
// ---------------------------------------------------------------------------

const char* Badges::badgeTypeName(BadgeType t) {
	static const char* const kNames[BADGE_TYPE_COUNT] = {
		"HIDDEN", "LOCAL", "GLOBAL", "JOURNAL",
	};
	return kNames[static_cast<int32_t>(t)];
}

Badges::BadgeType Badges::badgeTypeValueOf(const char* name) {
	for (int32_t i = 0; i < BADGE_TYPE_COUNT; i++) {
		if (std::strcmp(badgeTypeName(static_cast<BadgeType>(i)), name) == 0) {
			return static_cast<BadgeType>(i);
		}
	}
	spd::throwJavaException("IllegalArgumentException",
	                        "BadgeType.valueOf(%s): no such constant",
	                        name != nullptr ? name : "null");
}

const std::array<Badges::Badge, Badges::BADGE_COUNT>& Badges::badgeValues() {
	// The Java enum has no explicit numeric values, so ordinal order is the
	// declaration order and the cast is exact.
	static const std::array<Badge, BADGE_COUNT> kValues = [] {
		std::array<Badge, BADGE_COUNT> a{};
		for (int32_t i = 0; i < BADGE_COUNT; i++) {
			a[static_cast<size_t>(i)] = static_cast<Badge>(i);
		}
		return a;
	}();
	return kValues;
}

const char* Badges::badgeName(Badge b) {
	return kBadgeDefs[badgeOrdinal(b)].name;
}

bool Badges::tryBadgeValueOf(const char* name, Badge& out) {
	if (name == nullptr) return false;
	for (Badge b : badgeValues()) {
		if (std::strcmp(badgeName(b), name) == 0) {
			out = b;
			return true;
		}
	}
	// Java's restore() catches the IllegalArgumentException and reports it.
	spd::javaLog("Badges::restore: unknown badge '%s'", name);
	return false;
}

Badges::Badge Badges::badgeValueOf(const char* name) {
	Badge out{};
	if (!tryBadgeValueOf(name, out)) {
		spd::throwJavaException("IllegalArgumentException",
		                        "Badge.valueOf(%s): no such constant",
		                        name != nullptr ? name : "null");
	}
	return out;
}

int Badges::badgeImage(Badge b) {
	return kBadgeDefs[badgeOrdinal(b)].image;
}

Badges::BadgeType Badges::badgeType(Badge b) {
	return kBadgeDefs[badgeOrdinal(b)].type;
}

spd::String Badges::badgeTitle(Badge b) {
	return messages::Messages::get(&kBadgeMessageClass,
	                               spd::String(badgeName(b)) + ".title");
}

spd::String Badges::badgeDesc(Badge b) {
	return messages::Messages::get(&kBadgeMessageClass,
	                               spd::String(badgeName(b)) + ".desc");
}

// ---------------------------------------------------------------------------
// BadgeSet -- Java HashSet<Badge>, insertion-ordered (see Badges.h).
// ---------------------------------------------------------------------------

Badges::BadgeSet::BadgeSet(std::initializer_list<Badge> init) {
	for (Badge b : init) add(b);
}

Badges::BadgeSet::BadgeSet(const spd::ArrayList<Badge>& init) {
	for (Badge b : init) add(b);
}

int Badges::BadgeSet::size() const {
	return static_cast<int>(v_.size());
}

bool Badges::BadgeSet::isEmpty() const {
	return v_.empty();
}

void Badges::BadgeSet::clear() {
	v_.clear();
}

bool Badges::BadgeSet::add(Badge b) {
	if (contains(b)) return false;
	v_.push_back(b);
	return true;
}

bool Badges::BadgeSet::remove(Badge b) {
	for (size_t i = 0; i < v_.size(); i++) {
		if (v_[i] == b) {
			v_.erase(v_.begin() + static_cast<long>(i));
			return true;
		}
	}
	return false;
}

bool Badges::BadgeSet::contains(Badge b) const {
	for (Badge x : v_) {
		if (x == b) return true;
	}
	return false;
}

spd::ArrayList<Badges::Badge> Badges::BadgeSet::toArray() const {
	spd::ArrayList<Badge> out;
	out.vec().assign(v_.begin(), v_.end());
	return out;
}

std::vector<Badges::Badge>::const_iterator Badges::BadgeSet::begin() const {
	return v_.begin();
}

std::vector<Badges::Badge>::const_iterator Badges::BadgeSet::end() const {
	return v_.end();
}

// ---------------------------------------------------------------------------
// The profile sets
// ---------------------------------------------------------------------------

Badges::BadgeSet Badges::global;
bool Badges::globalLoaded = false;
Badges::BadgeSet Badges::local;
bool Badges::saveNeeded = false;

Badges::BadgeSet& Badges::requireGlobal() {
	if (!globalLoaded) {
		spd::throwJavaException("NullPointerException",
		                        "Badges.global is null: loadGlobal() has not "
		                        "run");
	}
	return global;
}

void Badges::reset() {
	local.clear();
	loadGlobal();
}

Badges::BadgeSet Badges::restore(spd::Bundle& bundle) {
	BadgeSet badges;
	const std::vector<std::string> names = bundle.getStringArray(BADGES);

	for (std::string name : names) {
		const std::string* renamed = renamedBadges().find(name);
		if (renamed != nullptr) {
			name = *renamed;
		}
		if (!removedBadges().contains(name)) {
			Badge badge{};
			if (tryBadgeValueOf(name.c_str(), badge)) {
				badges.add(badge);
			}
		}
	}

	addReplacedBadges(badges);
	return badges;
}

void Badges::store(spd::Bundle& bundle, BadgeSet& badges) {
	addReplacedBadges(badges);

	std::vector<std::string> names;
	names.reserve(static_cast<size_t>(badges.size()));
	for (Badge badge : badges) {
		names.push_back(badgeName(badge));
	}
	bundle.putStringArray(BADGES, names);
}

void Badges::loadLocal(spd::Bundle& bundle) {
	local = restore(bundle);
}

void Badges::saveLocal(spd::Bundle& bundle) {
	store(bundle, local);
}

void Badges::loadGlobal() {
	if (globalLoaded) return;

	ensureFileDefaults();

	// Java (:315-325): a read failure (no file yet, unreadable storage) is an
	// IOException caught into an empty HashSet, never a fatal error.
	spd::Bundle bundle;
	if (watabou::utils::FileUtils::bundleFromFile(BADGES_FILE, bundle)) {
		global = restore(bundle);
	} else {
		global = BadgeSet();
	}
	globalLoaded = true;
}

void Badges::loadGlobal(spd::Bundle& bundle) {
	if (globalLoaded) return;
	global = restore(bundle);
	globalLoaded = true;
}

void Badges::saveGlobal() {
	saveGlobal(false);
}

void Badges::saveGlobal(bool force) {
	if (!saveNeeded && !force) return;

	BadgeSet& badges = requireGlobal();
	spd::Bundle bundle;
	store(bundle, badges);

	ensureFileDefaults();

	// Java (:331-344): saveNeeded is cleared only after a successful write;
	// an IOException is reported and the pending save stays pending.
	if (watabou::utils::FileUtils::bundleToFile(BADGES_FILE, bundle)) {
		saveNeeded = false;
	} else {
		spd::javaLog("Badges::saveGlobal: could not write %s", BADGES_FILE);
	}
}

bool Badges::saveGlobalToBundle(spd::Bundle& bundle, bool force) {
	if (!saveNeeded && !force) return false;
	BadgeSet& g = requireGlobal();
	store(bundle, g);
	saveNeeded = false;
	return true;
}

void Badges::unload() {
	global.clear();
	globalLoaded = false;
	local.clear();
	saveNeeded = false;
}

int Badges::totalUnlocked(bool global) {
	if (global) return requireGlobal().size();
	return local.size();
}

bool Badges::isUnlocked(Badge badge) {
	return requireGlobal().contains(badge);
}

Badges::BadgeSet Badges::allUnlocked() {
	loadGlobal();
	return BadgeSet(requireGlobal());
}

void Badges::disown(Badge badge) {
	loadGlobal();
	requireGlobal().remove(badge);
	saveNeeded = true;
}

void Badges::unlock(Badge badge) {
	if (!isUnlocked(badge) &&
	    (badgeType(badge) == BadgeType::JOURNAL ||
	     Dungeon::customSeedText.isEmpty())) {
		requireGlobal().add(badge);
		saveNeeded = true;
	}
}

// ---------------------------------------------------------------------------
// Validation (:358-1176)
// ---------------------------------------------------------------------------

void Badges::validateMonstersSlain() {
	std::optional<Badge> badge;

	if (!local.contains(Badge::MONSTERS_SLAIN_1) &&
	    Statistics::enemiesSlain >= 10) {
		badge = Badge::MONSTERS_SLAIN_1;
		local.add(*badge);
	}
	if (!local.contains(Badge::MONSTERS_SLAIN_2) &&
	    Statistics::enemiesSlain >= 50) {
		if (badge) unlock(*badge);
		badge = Badge::MONSTERS_SLAIN_2;
		local.add(*badge);
	}
	if (!local.contains(Badge::MONSTERS_SLAIN_3) &&
	    Statistics::enemiesSlain >= 100) {
		if (badge) unlock(*badge);
		badge = Badge::MONSTERS_SLAIN_3;
		local.add(*badge);
	}
	if (!local.contains(Badge::MONSTERS_SLAIN_4) &&
	    Statistics::enemiesSlain >= 250) {
		if (badge) unlock(*badge);
		badge = Badge::MONSTERS_SLAIN_4;
		local.add(*badge);
	}
	if (!local.contains(Badge::MONSTERS_SLAIN_5) &&
	    Statistics::enemiesSlain >= 500) {
		if (badge) unlock(*badge);
		badge = Badge::MONSTERS_SLAIN_5;
		local.add(*badge);
	}

	displayBadge(badge);
}

void Badges::validateGoldCollected() {
	std::optional<Badge> badge;

	if (!local.contains(Badge::GOLD_COLLECTED_1) &&
	    Statistics::goldCollected >= 250) {
		if (badge) unlock(*badge);
		badge = Badge::GOLD_COLLECTED_1;
		local.add(*badge);
	}
	if (!local.contains(Badge::GOLD_COLLECTED_2) &&
	    Statistics::goldCollected >= 1000) {
		if (badge) unlock(*badge);
		badge = Badge::GOLD_COLLECTED_2;
		local.add(*badge);
	}
	if (!local.contains(Badge::GOLD_COLLECTED_3) &&
	    Statistics::goldCollected >= 2500) {
		if (badge) unlock(*badge);
		badge = Badge::GOLD_COLLECTED_3;
		local.add(*badge);
	}
	if (!local.contains(Badge::GOLD_COLLECTED_4) &&
	    Statistics::goldCollected >= 7500) {
		if (badge) unlock(*badge);
		badge = Badge::GOLD_COLLECTED_4;
		local.add(*badge);
	}
	if (!local.contains(Badge::GOLD_COLLECTED_5) &&
	    Statistics::goldCollected >= 15000) {
		if (badge) unlock(*badge);
		badge = Badge::GOLD_COLLECTED_5;
		local.add(*badge);
	}

	displayBadge(badge);
}

void Badges::validateLevelReached() {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "Badges::validateLevelReached: Dungeon.hero");
	}
	std::optional<Badge> badge;

	if (!local.contains(Badge::LEVEL_REACHED_1) && Dungeon::hero->lvl >= 6) {
		badge = Badge::LEVEL_REACHED_1;
		local.add(*badge);
	}
	if (!local.contains(Badge::LEVEL_REACHED_2) && Dungeon::hero->lvl >= 12) {
		if (badge) unlock(*badge);
		badge = Badge::LEVEL_REACHED_2;
		local.add(*badge);
	}
	if (!local.contains(Badge::LEVEL_REACHED_3) && Dungeon::hero->lvl >= 18) {
		if (badge) unlock(*badge);
		badge = Badge::LEVEL_REACHED_3;
		local.add(*badge);
	}
	if (!local.contains(Badge::LEVEL_REACHED_4) && Dungeon::hero->lvl >= 24) {
		if (badge) unlock(*badge);
		badge = Badge::LEVEL_REACHED_4;
		local.add(*badge);
	}
	if (!local.contains(Badge::LEVEL_REACHED_5) && Dungeon::hero->lvl >= 30) {
		if (badge) unlock(*badge);
		badge = Badge::LEVEL_REACHED_5;
		local.add(*badge);
	}

	displayBadge(badge);
}

void Badges::validateStrengthAttained() {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "Badges::validateStrengthAttained: Dungeon.hero");
	}
	std::optional<Badge> badge;

	if (!local.contains(Badge::STRENGTH_ATTAINED_1) &&
	    Dungeon::hero->STR_ >= 12) {
		badge = Badge::STRENGTH_ATTAINED_1;
		local.add(*badge);
	}
	if (!local.contains(Badge::STRENGTH_ATTAINED_2) &&
	    Dungeon::hero->STR_ >= 14) {
		if (badge) unlock(*badge);
		badge = Badge::STRENGTH_ATTAINED_2;
		local.add(*badge);
	}
	if (!local.contains(Badge::STRENGTH_ATTAINED_3) &&
	    Dungeon::hero->STR_ >= 16) {
		if (badge) unlock(*badge);
		badge = Badge::STRENGTH_ATTAINED_3;
		local.add(*badge);
	}
	if (!local.contains(Badge::STRENGTH_ATTAINED_4) &&
	    Dungeon::hero->STR_ >= 18) {
		if (badge) unlock(*badge);
		badge = Badge::STRENGTH_ATTAINED_4;
		local.add(*badge);
	}
	if (!local.contains(Badge::STRENGTH_ATTAINED_5) &&
	    Dungeon::hero->STR_ >= 20) {
		if (badge) unlock(*badge);
		badge = Badge::STRENGTH_ATTAINED_5;
		local.add(*badge);
	}

	displayBadge(badge);
}

void Badges::validateFoodEaten() {
	std::optional<Badge> badge;

	if (!local.contains(Badge::FOOD_EATEN_1) && Statistics::foodEaten >= 10) {
		badge = Badge::FOOD_EATEN_1;
		local.add(*badge);
	}
	if (!local.contains(Badge::FOOD_EATEN_2) && Statistics::foodEaten >= 20) {
		if (badge) unlock(*badge);
		badge = Badge::FOOD_EATEN_2;
		local.add(*badge);
	}
	if (!local.contains(Badge::FOOD_EATEN_3) && Statistics::foodEaten >= 30) {
		if (badge) unlock(*badge);
		badge = Badge::FOOD_EATEN_3;
		local.add(*badge);
	}
	if (!local.contains(Badge::FOOD_EATEN_4) && Statistics::foodEaten >= 40) {
		if (badge) unlock(*badge);
		badge = Badge::FOOD_EATEN_4;
		local.add(*badge);
	}
	if (!local.contains(Badge::FOOD_EATEN_5) && Statistics::foodEaten >= 50) {
		if (badge) unlock(*badge);
		badge = Badge::FOOD_EATEN_5;
		local.add(*badge);
	}

	displayBadge(badge);
}

void Badges::validateItemsCrafted() {
	std::optional<Badge> badge;

	if (!local.contains(Badge::ITEMS_CRAFTED_1) &&
	    Statistics::itemsCrafted >= 3) {
		badge = Badge::ITEMS_CRAFTED_1;
		local.add(*badge);
	}
	if (!local.contains(Badge::ITEMS_CRAFTED_2) &&
	    Statistics::itemsCrafted >= 8) {
		if (badge) unlock(*badge);
		badge = Badge::ITEMS_CRAFTED_2;
		local.add(*badge);
	}
	if (!local.contains(Badge::ITEMS_CRAFTED_3) &&
	    Statistics::itemsCrafted >= 15) {
		if (badge) unlock(*badge);
		badge = Badge::ITEMS_CRAFTED_3;
		local.add(*badge);
	}
	if (!local.contains(Badge::ITEMS_CRAFTED_4) &&
	    Statistics::itemsCrafted >= 24) {
		if (badge) unlock(*badge);
		badge = Badge::ITEMS_CRAFTED_4;
		local.add(*badge);
	}
	if (!local.contains(Badge::ITEMS_CRAFTED_5) &&
	    Statistics::itemsCrafted >= 35) {
		if (badge) unlock(*badge);
		badge = Badge::ITEMS_CRAFTED_5;
		local.add(*badge);
	}

	displayBadge(badge);
}

void Badges::validateHazardAssists() {
	if (!local.contains(Badge::ENEMY_HAZARDS) &&
	    Statistics::hazardAssistedKills >= 10) {
		local.add(Badge::ENEMY_HAZARDS);
		displayBadge(Badge::ENEMY_HAZARDS);
	}
}

void Badges::validatePiranhasKilled() {
	std::optional<Badge> badge;

	if (!local.contains(Badge::PIRANHAS) && Statistics::piranhasKilled >= 6) {
		badge = Badge::PIRANHAS;
		local.add(*badge);
	}

	displayBadge(badge);
}

void Badges::validateItemLevelAquired(items::Item& item) {
	if (!item.levelKnown || item.isInstanceOf(kArtifact)) {
		return;
	}

	if (item.isInstanceOf(kMeleeWeapon)) {
		validateDuelistUnlock();
	}

	std::optional<Badge> badge;
	if (!local.contains(Badge::ITEM_LEVEL_1) && item.level() >= 3) {
		badge = Badge::ITEM_LEVEL_1;
		local.add(*badge);
	}
	if (!local.contains(Badge::ITEM_LEVEL_2) && item.level() >= 6) {
		if (badge) unlock(*badge);
		badge = Badge::ITEM_LEVEL_2;
		local.add(*badge);
	}
	if (!local.contains(Badge::ITEM_LEVEL_3) && item.level() >= 9) {
		if (badge) unlock(*badge);
		badge = Badge::ITEM_LEVEL_3;
		local.add(*badge);
	}
	if (!local.contains(Badge::ITEM_LEVEL_4) && item.level() >= 12) {
		if (badge) unlock(*badge);
		badge = Badge::ITEM_LEVEL_4;
		local.add(*badge);
	}
	if (!local.contains(Badge::ITEM_LEVEL_5) && item.level() >= 15) {
		if (badge) unlock(*badge);
		badge = Badge::ITEM_LEVEL_5;
		local.add(*badge);
	}

	displayBadge(badge);
}

void Badges::validateAllBagsBought(items::Item& bag) {
	std::optional<Badge> badge;
	if (bag.isInstanceOf(kVelvetPouch)) {
		badge = Badge::BAG_BOUGHT_VELVET_POUCH;
	} else if (bag.isInstanceOf(kScrollHolder)) {
		badge = Badge::BAG_BOUGHT_SCROLL_HOLDER;
	} else if (bag.isInstanceOf(kPotionBandolier)) {
		badge = Badge::BAG_BOUGHT_POTION_BANDOLIER;
	} else if (bag.isInstanceOf(kMagicalHolster)) {
		badge = Badge::BAG_BOUGHT_MAGICAL_HOLSTER;
	}

	if (badge) {
		local.add(*badge);

		if (!local.contains(Badge::ALL_BAGS_BOUGHT) &&
		    local.contains(Badge::BAG_BOUGHT_VELVET_POUCH) &&
		    local.contains(Badge::BAG_BOUGHT_SCROLL_HOLDER) &&
		    local.contains(Badge::BAG_BOUGHT_POTION_BANDOLIER) &&
		    local.contains(Badge::BAG_BOUGHT_MAGICAL_HOLSTER)) {
			badge = Badge::ALL_BAGS_BOUGHT;
			local.add(*badge);
			displayBadge(*badge);
		}
	}
}

void Badges::validateCatalogBadges() {
	int totalSeen = 0;
	int totalThings = 0;

	for (journal::Catalog::Type cat : journal::Catalog::values()) {
		totalSeen += journal::Catalog::totalSeen(cat);
		totalThings += journal::Catalog::totalItems(cat);
	}
	for (journal::Bestiary::Type cat : journal::Bestiary::values()) {
		totalSeen += journal::Bestiary::totalSeen(cat);
		totalThings += journal::Bestiary::totalEntities(cat);
	}
	for (journal::Document::Type doc : journal::Document::values()) {
		if (!journal::Document::isLoreDoc(doc)) {
			for (const spd::String& page : journal::Document::pageNames(doc)) {
				if (journal::Document::isPageFound(doc, page)) totalSeen++;
				totalThings++;
			}
		}
	}

	std::optional<Badge> badge;
	if (totalSeen >= 40) {
		badge = Badge::RESEARCHER_1;
	}
	if (totalSeen >= 80) {
		if (badge) unlock(*badge);
		badge = Badge::RESEARCHER_2;
	}
	if (totalSeen >= 160) {
		if (badge) unlock(*badge);
		badge = Badge::RESEARCHER_3;
	}
	if (totalSeen >= 320) {
		if (badge) unlock(*badge);
		badge = Badge::RESEARCHER_4;
	}
	if (totalSeen == totalThings) {
		if (badge) unlock(*badge);
		badge = Badge::RESEARCHER_5;
	}
	displayBadge(badge);

	bool qualified = true;
	for (journal::Catalog::Type cat : journal::Catalog::equipmentCatalogs) {
		if (cat != journal::Catalog::Type::ENCHANTMENTS &&
		    cat != journal::Catalog::Type::GLYPHS) {
			if (journal::Catalog::totalSeen(cat) == 0) {
				qualified = false;
				break;
			}
		}
	}
	if (qualified) {
		displayBadge(Badge::CATALOG_ONE_EQUIPMENT);
	}

	// Java also checks Potion.allKnown() && Scroll.allKnown() here
	// (:702-707). Both tables are unported, so that one conditional badge is
	// not evaluated (documented in Badges.h).

	if (journal::Bestiary::totalSeen(journal::Bestiary::RARE) >= 10) {
		displayBadge(Badge::ALL_RARE_ENEMIES);
	}

	if (journal::Document::isPageRead(journal::Document::HALLS_KING, journal::Document::KING_ATTRITION)) {
		displayBadge(Badge::RODNEY);
	}
}

namespace {

// Java: private static void validateDeathFromAll() (:791-807).
void validateDeathFromAll() {
	if (Badges::isUnlocked(Badges::Badge::DEATH_FROM_FIRE) &&
	    Badges::isUnlocked(Badges::Badge::DEATH_FROM_POISON) &&
	    Badges::isUnlocked(Badges::Badge::DEATH_FROM_GAS) &&
	    Badges::isUnlocked(Badges::Badge::DEATH_FROM_HUNGER) &&
	    Badges::isUnlocked(Badges::Badge::DEATH_FROM_FALLING) &&
	    Badges::isUnlocked(Badges::Badge::DEATH_FROM_ENEMY_MAGIC) &&
	    Badges::isUnlocked(Badges::Badge::DEATH_FROM_FRIENDLY_MAGIC) &&
	    Badges::isUnlocked(Badges::Badge::DEATH_FROM_SACRIFICE) &&
	    Badges::isUnlocked(Badges::Badge::DEATH_FROM_GRIM_TRAP)) {
		if (!Badges::isUnlocked(Badges::Badge::DEATH_FROM_ALL)) {
			displayBadge(Badges::Badge::DEATH_FROM_ALL);
		}
	}
}

}  // namespace

void Badges::validateDeathFromFire() {
	local.add(Badge::DEATH_FROM_FIRE);
	displayBadge(Badge::DEATH_FROM_FIRE);
	validateDeathFromAll();
}

void Badges::validateDeathFromPoison() {
	local.add(Badge::DEATH_FROM_POISON);
	displayBadge(Badge::DEATH_FROM_POISON);
	validateDeathFromAll();
}

void Badges::validateDeathFromGas() {
	local.add(Badge::DEATH_FROM_GAS);
	displayBadge(Badge::DEATH_FROM_GAS);
	validateDeathFromAll();
}

void Badges::validateDeathFromHunger() {
	local.add(Badge::DEATH_FROM_HUNGER);
	displayBadge(Badge::DEATH_FROM_HUNGER);
	validateDeathFromAll();
}

void Badges::validateDeathFromFalling() {
	local.add(Badge::DEATH_FROM_FALLING);
	displayBadge(Badge::DEATH_FROM_FALLING);
	validateDeathFromAll();
}

void Badges::validateDeathFromEnemyMagic() {
	local.add(Badge::DEATH_FROM_ENEMY_MAGIC);
	displayBadge(Badge::DEATH_FROM_ENEMY_MAGIC);
	validateDeathFromAll();
}

void Badges::validateDeathFromFriendlyMagic() {
	local.add(Badge::DEATH_FROM_FRIENDLY_MAGIC);
	displayBadge(Badge::DEATH_FROM_FRIENDLY_MAGIC);
	validateDeathFromAll();
}

void Badges::validateDeathFromSacrifice() {
	local.add(Badge::DEATH_FROM_SACRIFICE);
	displayBadge(Badge::DEATH_FROM_SACRIFICE);
	validateDeathFromAll();
}

void Badges::validateDeathFromGrimOrDisintTrap() {
	local.add(Badge::DEATH_FROM_GRIM_TRAP);
	displayBadge(Badge::DEATH_FROM_GRIM_TRAP);
	validateDeathFromAll();
}

void Badges::validateBossSlain() {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "Badges::validateBossSlain: Dungeon.hero");
	}
	std::optional<Badge> badge;
	switch (Dungeon::depth) {
	case 5: badge = Badge::BOSS_SLAIN_1; break;
	case 10: badge = Badge::BOSS_SLAIN_2; break;
	case 15: badge = Badge::BOSS_SLAIN_3; break;
	case 20: badge = Badge::BOSS_SLAIN_4; break;
	default: break;
	}

	if (badge) {
		local.add(*badge);
		displayBadge(*badge);

		if (*badge == Badge::BOSS_SLAIN_1) {
			const Badge classBadge = firstBossBadge(Dungeon::hero->heroClass);
			local.add(classBadge);
			unlock(classBadge);

			bool allUnlocked = true;
			for (Badge b : firstBossBadges()) {
				if (!isUnlocked(b)) {
					allUnlocked = false;
					break;
				}
			}
			if (allUnlocked) {
				if (!isUnlocked(Badge::BOSS_SLAIN_1_ALL_CLASSES)) {
					displayBadge(Badge::BOSS_SLAIN_1_ALL_CLASSES);
				}
			}
		} else if (*badge == Badge::BOSS_SLAIN_3) {
			const std::optional<Badge> subBadge =
				thirdBossBadge(Dungeon::hero->subClass);
			if (!subBadge) return;
			local.add(*subBadge);
			unlock(*subBadge);

			bool allUnlocked = true;
			for (Badge b : thirdBossBadges()) {
				if (!isUnlocked(b)) {
					allUnlocked = false;
					break;
				}
			}
			if (allUnlocked) {
				if (!isUnlocked(Badge::BOSS_SLAIN_3_ALL_SUBCLASSES)) {
					displayBadge(Badge::BOSS_SLAIN_3_ALL_SUBCLASSES);
				}
			}
		}

		if (Statistics::qualifiedForBossRemainsBadge &&
		    Dungeon::hero->belongings.getItem(kRemainsItem) != nullptr) {
			local.add(Badge::BOSS_SLAIN_REMAINS);
			displayBadge(Badge::BOSS_SLAIN_REMAINS);
		}
	}
}

void Badges::validateBossChallengeCompleted() {
	std::optional<Badge> badge;
	switch (Dungeon::depth) {
	case 5: badge = Badge::BOSS_CHALLENGE_1; break;
	case 10: badge = Badge::BOSS_CHALLENGE_2; break;
	case 15: badge = Badge::BOSS_CHALLENGE_3; break;
	case 20: badge = Badge::BOSS_CHALLENGE_4; break;
	case 25: badge = Badge::BOSS_CHALLENGE_5; break;
	default: break;
	}

	if (badge) {
		local.add(*badge);
		displayBadge(*badge);
	}
}

void Badges::validateMastery() {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "Badges::validateMastery: Dungeon.hero");
	}
	Badge badge = Badge::MASTERY_WARRIOR;
	switch (Dungeon::hero->heroClass) {
	case actors::hero::HeroClass::WARRIOR: badge = Badge::MASTERY_WARRIOR; break;
	case actors::hero::HeroClass::MAGE: badge = Badge::MASTERY_MAGE; break;
	case actors::hero::HeroClass::ROGUE: badge = Badge::MASTERY_ROGUE; break;
	case actors::hero::HeroClass::HUNTRESS: badge = Badge::MASTERY_HUNTRESS; break;
	case actors::hero::HeroClass::DUELIST: badge = Badge::MASTERY_DUELIST; break;
	case actors::hero::HeroClass::CLERIC: badge = Badge::MASTERY_CLERIC; break;
	}
	unlock(badge);
}

void Badges::validateRatmogrify() {
	unlock(Badge::FOUND_RATMOGRIFY);
}

void Badges::validateMageUnlock() {
	if (Statistics::upgradesUsed >= 1 && !isUnlocked(Badge::UNLOCK_MAGE)) {
		displayBadge(Badge::UNLOCK_MAGE);
	}
}

void Badges::validateRogueUnlock() {
	if (Statistics::sneakAttacks >= 10 && !isUnlocked(Badge::UNLOCK_ROGUE)) {
		displayBadge(Badge::UNLOCK_ROGUE);
	}
}

void Badges::validateHuntressUnlock() {
	if (Statistics::thrownAttacks >= 10 &&
	    !isUnlocked(Badge::UNLOCK_HUNTRESS)) {
		displayBadge(Badge::UNLOCK_HUNTRESS);
	}
}

void Badges::validateDuelistUnlock() {
	if (isUnlocked(Badge::UNLOCK_DUELIST) || Dungeon::hero == nullptr) {
		return;
	}
	spd::Ref<items::KindOfWeapon> weapon =
		Dungeon::hero->belongings.weapon_;
	if (weapon == nullptr || !weapon->isInstanceOf(kMeleeWeapon)) {
		return;
	}
	items::weapon::melee::MeleeWeapon& mw =
		static_cast<items::weapon::melee::MeleeWeapon&>(*weapon);
	if (mw.tier >= 2 && mw.STRReq() <= Dungeon::hero->STR()) {
		if (weapon->isIdentified() &&
		    mw.STRReq() <= Dungeon::hero->STR()) {
			displayBadge(Badge::UNLOCK_DUELIST);
		} else if (!weapon->isIdentified() &&
		           mw.STRReq(0) <= Dungeon::hero->STR()) {
			displayBadge(Badge::UNLOCK_DUELIST);
		}
	}
}

void Badges::validateClericUnlock() {
	if (!isUnlocked(Badge::UNLOCK_CLERIC)) {
		displayBadge(Badge::UNLOCK_CLERIC);
	}
}

void Badges::validateMasteryCombo(int n) {
	if (!local.contains(Badge::MASTERY_COMBO) && n == 10) {
		local.add(Badge::MASTERY_COMBO);
		displayBadge(Badge::MASTERY_COMBO);
	}
}

void Badges::validateVictory() {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "Badges::validateVictory: Dungeon.hero");
	}
	local.add(Badge::VICTORY);
	displayBadge(Badge::VICTORY);

	// Java: subClass != null && armorAbility != null.
	if (Statistics::qualifiedForRandomVictoryBadge &&
	    Dungeon::hero->subClass != actors::hero::HeroSubClass::NONE &&
	    Dungeon::hero->armorAbility != nullptr) {
		local.add(Badge::VICTORY_RANDOM);
		displayBadge(Badge::VICTORY_RANDOM);
	}

	const Badge badge = victoryBadge(Dungeon::hero->heroClass);
	local.add(badge);
	unlock(badge);

	bool allUnlocked = true;
	for (Badge b : victoryBadges()) {
		if (!isUnlocked(b)) {
			allUnlocked = false;
			break;
		}
	}
	if (allUnlocked) {
		displayBadge(Badge::VICTORY_ALL_CLASSES);
	}
}

void Badges::validateTakingTheMick(const spd::Class* cause) {
	if (cause == nullptr || Dungeon::hero == nullptr) {
		return;
	}
	if (std::strcmp(cause->name, kHeroClass) != 0 &&
	    std::strcmp(cause->name, kExplosiveCurseBomb) != 0) {
		return;
	}
	const spd::Ref<items::KindOfWeapon> weapon =
		Dungeon::hero->belongings.attackingWeapon();
	if (weapon != nullptr && weapon->isInstanceOf(kPickaxe) &&
	    weapon->level() >= 20) {
		local.add(Badge::TAKING_THE_MICK);
		displayBadge(Badge::TAKING_THE_MICK);
	}
}

void Badges::validateNoKilling() {
	if (!local.contains(Badge::NO_MONSTERS_SLAIN) &&
	    Statistics::completedWithNoKilling) {
		local.add(Badge::NO_MONSTERS_SLAIN);
		displayBadge(Badge::NO_MONSTERS_SLAIN);
		Statistics::completedWithNoKilling = false;
	}
}

void Badges::validateGrimWeapon() {
	if (!local.contains(Badge::GRIM_WEAPON)) {
		local.add(Badge::GRIM_WEAPON);
		displayBadge(Badge::GRIM_WEAPON);
	}
}

void Badges::validateManyBuffs() {
	if (!local.contains(Badge::MANY_BUFFS)) {
		local.add(Badge::MANY_BUFFS);
		displayBadge(Badge::MANY_BUFFS);
	}
}

void Badges::validateGamesPlayed() {
	std::optional<Badge> badge;
	if (Rankings::INSTANCE.totalNumber >= 10 ||
	    Rankings::INSTANCE.wonNumber >= 1) {
		badge = Badge::GAMES_PLAYED_1;
	}
	if (Rankings::INSTANCE.totalNumber >= 25 ||
	    Rankings::INSTANCE.wonNumber >= 3) {
		if (badge) unlock(*badge);
		badge = Badge::GAMES_PLAYED_2;
	}
	if (Rankings::INSTANCE.totalNumber >= 50 ||
	    Rankings::INSTANCE.wonNumber >= 5) {
		if (badge) unlock(*badge);
		badge = Badge::GAMES_PLAYED_3;
	}
	if (Rankings::INSTANCE.totalNumber >= 200 ||
	    Rankings::INSTANCE.wonNumber >= 10) {
		if (badge) unlock(*badge);
		badge = Badge::GAMES_PLAYED_4;
	}
	if (Rankings::INSTANCE.totalNumber >= 1000 ||
	    Rankings::INSTANCE.wonNumber >= 25) {
		if (badge) unlock(*badge);
		badge = Badge::GAMES_PLAYED_5;
	}
	displayBadge(badge);
}

void Badges::validateHighScore(int score) {
	std::optional<Badge> badge;
	if (score >= 5000) {
		badge = Badge::HIGH_SCORE_1;
		local.add(*badge);
	}
	if (score >= 25000) {
		if (badge) unlock(*badge);
		badge = Badge::HIGH_SCORE_2;
		local.add(*badge);
	}
	if (score >= 100000) {
		if (badge) unlock(*badge);
		badge = Badge::HIGH_SCORE_3;
		local.add(*badge);
	}
	if (score >= 250000) {
		if (badge) unlock(*badge);
		badge = Badge::HIGH_SCORE_4;
		local.add(*badge);
	}
	if (score >= 1000000) {
		if (badge) unlock(*badge);
		badge = Badge::HIGH_SCORE_5;
		local.add(*badge);
	}
	displayBadge(badge);
}

void Badges::validateHappyEnd() {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "Badges::validateHappyEnd: Dungeon.hero");
	}
	local.add(Badge::HAPPY_END);
	displayBadge(Badge::HAPPY_END);

	if (Dungeon::hero->belongings.getItem(kRemainsItem) != nullptr) {
		local.add(Badge::HAPPY_END_REMAINS);
		displayBadge(Badge::HAPPY_END_REMAINS);
	}

	// Java: AscensionChallenge.qualifiedForPacifist() -- unported, so the
	// PACIFIST_ASCENT branch is not evaluated (documented in Badges.h).
}

void Badges::validateChampion(int challenges) {
	if (challenges == 0) return;
	std::optional<Badge> badge;
	if (challenges >= 1) {
		badge = Badge::CHAMPION_1;
	}
	if (challenges >= 3) {
		if (badge) unlock(*badge);
		badge = Badge::CHAMPION_2;
	}
	if (challenges >= 6) {
		if (badge) unlock(*badge);
		badge = Badge::CHAMPION_3;
	}
	local.add(*badge);
	displayBadge(*badge);
}

// ---------------------------------------------------------------------------
// Display filters (:1223-1355)
// ---------------------------------------------------------------------------

void Badges::leaveBest(spd::ArrayList<Badge>& list,
                       const std::vector<Badge>& badges) {
	const std::vector<Badge>& v = badges;
	for (int i = static_cast<int>(v.size()) - 1; i > 0; i--) {
		if (list.contains(v[static_cast<size_t>(i)])) {
			for (int j = 0; j < i; j++) {
				list.remove(v[static_cast<size_t>(j)]);
			}
			break;
		}
	}
}

void Badges::leaveWorst(spd::ArrayList<Badge>& list,
                        const std::vector<Badge>& badges) {
	const std::vector<Badge>& v = badges;
	for (size_t i = 0; i < v.size(); i++) {
		if (list.contains(v[i])) {
			for (size_t j = i + 1; j < v.size(); j++) {
				list.remove(v[j]);
			}
			break;
		}
	}
}

void Badges::addLower(BadgeSet& list, const std::vector<Badge>& badges) {
	const std::vector<Badge>& v = badges;
	for (int i = static_cast<int>(v.size()) - 1; i > 0; i--) {
		if (list.contains(v[static_cast<size_t>(i)])) {
			for (int j = 0; j < i; j++) {
				list.add(v[static_cast<size_t>(j)]);
			}
			break;
		}
	}
}

spd::ArrayList<Badges::Badge> Badges::filterReplacedBadges(bool global) {
	spd::ArrayList<Badge> badges;
	const BadgeSet& source = global ? requireGlobal() : local;
	for (Badge b : source) badges.add(b);

	for (int i = badges.size() - 1; i >= 0; i--) {
		const Badge badge = badges.get(i);
		if ((!global && badgeType(badge) != BadgeType::LOCAL) ||
		    badgeType(badge) == BadgeType::HIDDEN) {
			badges.remove(i);
		}
	}

	badges.sort();
	return filterReplacedBadges(badges);
}

spd::ArrayList<Badges::Badge> Badges::filterReplacedBadges(
	spd::ArrayList<Badge> badges) {
	for (const std::vector<Badge>& tierReplace : tierBadgeReplacements()) {
		leaveBest(badges, tierReplace);
	}
	for (const std::vector<Badge>& metaReplace : summaryBadgeReplacements()) {
		leaveBest(badges, metaReplace);
	}
	return badges;
}

spd::ArrayList<Badges::Badge> Badges::filterBadgesWithoutPrerequisites(
	spd::ArrayList<Badge> badges) {
	for (const std::vector<Badge>& prereqReplace : prerequisiteBadges()) {
		leaveWorst(badges, prereqReplace);
	}
	for (const std::vector<Badge>& tierReplace : tierBadgeReplacements()) {
		leaveWorst(badges, tierReplace);
	}
	badges.sort();
	return badges;
}

void Badges::addReplacedBadges(BadgeSet& badges) {
	for (const std::vector<Badge>& tierReplace : tierBadgeReplacements()) {
		addLower(badges, tierReplace);
	}
	for (const std::vector<Badge>& metaReplace : summaryBadgeReplacements()) {
		addLower(badges, metaReplace);
	}
}

std::optional<spd::String> Badges::showCompletionProgress(Badge badge) {
	if (isUnlocked(badge)) return std::nullopt;

	spd::String result = "\n";

	if (badge == Badge::BOSS_SLAIN_1_ALL_CLASSES) {
		for (int32_t i = 0; i < actors::hero::HERO_CLASS_COUNT; i++) {
			const actors::hero::HeroClass cls =
				static_cast<actors::hero::HeroClass>(i);
			result = result + "\n";
			if (isUnlocked(firstBossBadge(cls))) {
				result = result + "_" +
				         messages::Messages::titleCase(
							 actors::hero::heroClassTitle(cls)) +
				         "_";
			} else {
				result = result +
				         messages::Messages::titleCase(
							 actors::hero::heroClassTitle(cls));
			}
		}
		return result;
	} else if (badge == Badge::VICTORY_ALL_CLASSES) {
		for (int32_t i = 0; i < actors::hero::HERO_CLASS_COUNT; i++) {
			const actors::hero::HeroClass cls =
				static_cast<actors::hero::HeroClass>(i);
			result = result + "\n";
			if (isUnlocked(victoryBadge(cls))) {
				result = result + "_" +
				         messages::Messages::titleCase(
							 actors::hero::heroClassTitle(cls)) +
				         "_";
			} else {
				result = result +
				         messages::Messages::titleCase(
							 actors::hero::heroClassTitle(cls));
			}
		}
		return result;
	} else if (badge == Badge::BOSS_SLAIN_3_ALL_SUBCLASSES) {
		for (int32_t i = 0; i < actors::hero::HERO_SUB_CLASS_COUNT; i++) {
			const actors::hero::HeroSubClass cls =
				static_cast<actors::hero::HeroSubClass>(i);
			if (cls == actors::hero::HeroSubClass::NONE) continue;
			result = result + "\n";
			const std::optional<Badge> sub = thirdBossBadge(cls);
			if (sub && isUnlocked(*sub)) {
				result = result + "_" +
				         messages::Messages::titleCase(
							 actors::hero::heroSubClassTitle(cls)) +
				         "_";
			} else {
				result = result +
				         messages::Messages::titleCase(
							 actors::hero::heroSubClassTitle(cls));
			}
		}
		return result;
	}

	return std::nullopt;
}

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
