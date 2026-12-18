// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.Badges
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/Badges.java
//   (1396 lines)
//
// PORTED
//   * loadGlobal()/saveGlobal(boolean) through com.watabou.utils.FileUtils
//     (badges.dat); a failed read becomes an empty profile, exactly like
//     Java's IOException fallback;
//   * BadgeType and the full Badge enum (declaration order is the save
//     format: Bundle stores Badge.name()), with each constant's image id and
//     type exactly as the Java constructors assign them;
//   * the badge sets: restore/store with the removed-badge and renamed-badge
//     tables ("badges" key), loadLocal/saveLocal, the local/global split,
//     isUnlocked/unlock/disown/allUnlocked/totalUnlocked, unload;
//   * the display filters (tier replacement, summary replacement,
//     prerequisites, addReplacedBadges) and showCompletionProgress;
//   * the validation methods whose dependencies are ported: the statistics
//     thresholds (monsters, gold, food, crafting, piranhas, hazards), boss
//     challenge completion, mastery combo, no-killing, grim weapon, many
//     buffs, games played, high score, champion, the death-cause badges,
//     and the Messages-only parts of mastery/victory/happy-end.
//
// LOUD STUBS
//   * validateVictory's armorAbility branch, validateHappyEnd's
//     AscensionChallenge branch, validateTakingTheMick (Pickaxe,
//     ExplosiveCurseBomb), validateItemLevelAquired's MeleeWeapon branch and
//     validateCatalogBadges' Potion/Scroll allKnown branch name the unported
//     dependency in a comment and keep the representable part.
//
// DISPLAY: displayBadge() is ported -- it logs through GLog and asks
// PixelScene::showBadge for the banner (which is headless-safe: no scene or no
// badges atlas draws nothing). The journal tab's global/local toggle update is
// still a seam in PixelScene.cpp (WndJournal has no accessor).
//
// REPRESENTATION DECISIONS
//   * Java's enums become scoped enums plus static functions (the HeroClass
//     rule: a C++ enum has no methods and no per-constant fields). Badge's
//     image/type are looked up in a table by ordinal.
//   * HashSet<Badge> becomes BadgeSet, an insertion-ordered vector set: C++17
//     has no std::hash for enum types, and the project already chooses
//     insertion order for every hash container (compat/java_map.h), so this
//     is the same deterministic policy with the same Set API.
//   * Java `Class` values (badge causes, catalog entries) are spd::Class
//     registry entries; `Class<?>` identity is pointer identity.
#pragma once

#include <array>
#include <cstdint>
#include <initializer_list>
#include <optional>
#include <vector>

#include "compat/Bundle.h"
#include "compat/java_list.h"
#include "compat/java_map.h"
#include "compat/java_string.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace items {
class Item;
}  // namespace items

class Badges {
public:
	// Java: public enum BadgeType (:60-65)
	enum class BadgeType : int32_t {
		HIDDEN,  // internal badges used for data tracking
		LOCAL,   // unlocked on a per-run basis and added to overall profile
		GLOBAL,  // unlocked for the save profile only, usually over many runs
		JOURNAL  // profile-based and also tied to the journal
	};
	static constexpr int32_t BADGE_TYPE_COUNT = 4;
	static const char* badgeTypeName(BadgeType t);
	static BadgeType badgeTypeValueOf(const char* name);

	// Java: public enum Badge (:67-237)
	enum class Badge : int32_t {
		MASTERY_WARRIOR,
		MASTERY_MAGE,
		MASTERY_ROGUE,
		MASTERY_HUNTRESS,
		MASTERY_DUELIST,
		MASTERY_CLERIC,
		FOUND_RATMOGRIFY,
		UNLOCK_MAGE,
		UNLOCK_ROGUE,
		UNLOCK_HUNTRESS,
		UNLOCK_DUELIST,
		UNLOCK_CLERIC,
		MONSTERS_SLAIN_1,
		MONSTERS_SLAIN_2,
		GOLD_COLLECTED_1,
		GOLD_COLLECTED_2,
		ITEM_LEVEL_1,
		LEVEL_REACHED_1,
		STRENGTH_ATTAINED_1,
		FOOD_EATEN_1,
		ITEMS_CRAFTED_1,
		BOSS_SLAIN_1,
		CATALOG_ONE_EQUIPMENT,
		DEATH_FROM_FIRE,
		DEATH_FROM_POISON,
		DEATH_FROM_GAS,
		DEATH_FROM_HUNGER,
		DEATH_FROM_FALLING,
		RESEARCHER_1,
		GAMES_PLAYED_1,
		HIGH_SCORE_1,
		NO_MONSTERS_SLAIN,
		BOSS_SLAIN_REMAINS,
		MONSTERS_SLAIN_3,
		MONSTERS_SLAIN_4,
		GOLD_COLLECTED_3,
		GOLD_COLLECTED_4,
		ITEM_LEVEL_2,
		ITEM_LEVEL_3,
		LEVEL_REACHED_2,
		LEVEL_REACHED_3,
		STRENGTH_ATTAINED_2,
		STRENGTH_ATTAINED_3,
		FOOD_EATEN_2,
		FOOD_EATEN_3,
		ITEMS_CRAFTED_2,
		ITEMS_CRAFTED_3,
		BOSS_SLAIN_2,
		BOSS_SLAIN_3,
		CATALOG_POTIONS_SCROLLS,
		DEATH_FROM_ENEMY_MAGIC,
		DEATH_FROM_FRIENDLY_MAGIC,
		DEATH_FROM_SACRIFICE,
		BOSS_SLAIN_1_WARRIOR,
		BOSS_SLAIN_1_MAGE,
		BOSS_SLAIN_1_ROGUE,
		BOSS_SLAIN_1_HUNTRESS,
		BOSS_SLAIN_1_DUELIST,
		BOSS_SLAIN_1_CLERIC,
		BOSS_SLAIN_1_ALL_CLASSES,
		RESEARCHER_2,
		GAMES_PLAYED_2,
		HIGH_SCORE_2,
		ENEMY_HAZARDS,
		PIRANHAS,
		GRIM_WEAPON,
		BAG_BOUGHT_VELVET_POUCH,
		BAG_BOUGHT_SCROLL_HOLDER,
		BAG_BOUGHT_POTION_BANDOLIER,
		BAG_BOUGHT_MAGICAL_HOLSTER,
		ALL_BAGS_BOUGHT,
		MASTERY_COMBO,
		MONSTERS_SLAIN_5,
		GOLD_COLLECTED_5,
		ITEM_LEVEL_4,
		LEVEL_REACHED_4,
		STRENGTH_ATTAINED_4,
		STRENGTH_ATTAINED_5,
		FOOD_EATEN_4,
		FOOD_EATEN_5,
		ITEMS_CRAFTED_4,
		ITEMS_CRAFTED_5,
		BOSS_SLAIN_4,
		ALL_RARE_ENEMIES,
		DEATH_FROM_GRIM_TRAP,
		VICTORY,
		BOSS_CHALLENGE_1,
		BOSS_CHALLENGE_2,
		RESEARCHER_3,
		GAMES_PLAYED_3,
		HIGH_SCORE_3,
		MANY_BUFFS,
		ITEM_LEVEL_5,
		LEVEL_REACHED_5,
		HAPPY_END,
		VICTORY_RANDOM,
		HAPPY_END_REMAINS,
		RODNEY,
		VICTORY_WARRIOR,
		VICTORY_MAGE,
		VICTORY_ROGUE,
		VICTORY_HUNTRESS,
		VICTORY_DUELIST,
		VICTORY_CLERIC,
		VICTORY_ALL_CLASSES,
		DEATH_FROM_ALL,
		BOSS_SLAIN_3_GLADIATOR,
		BOSS_SLAIN_3_BERSERKER,
		BOSS_SLAIN_3_WARLOCK,
		BOSS_SLAIN_3_BATTLEMAGE,
		BOSS_SLAIN_3_FREERUNNER,
		BOSS_SLAIN_3_ASSASSIN,
		BOSS_SLAIN_3_SNIPER,
		BOSS_SLAIN_3_WARDEN,
		BOSS_SLAIN_3_CHAMPION,
		BOSS_SLAIN_3_MONK,
		BOSS_SLAIN_3_PRIEST,
		BOSS_SLAIN_3_PALADIN,
		BOSS_SLAIN_3_ALL_SUBCLASSES,
		BOSS_CHALLENGE_3,
		BOSS_CHALLENGE_4,
		RESEARCHER_4,
		GAMES_PLAYED_4,
		HIGH_SCORE_4,
		CHAMPION_1,
		PACIFIST_ASCENT,
		TAKING_THE_MICK,
		BOSS_CHALLENGE_5,
		RESEARCHER_5,
		GAMES_PLAYED_5,
		HIGH_SCORE_5,
		CHAMPION_2,
		CHAMPION_3,
	};
	static constexpr int32_t BADGE_COUNT = 133;

	static const std::array<Badge, BADGE_COUNT>& badgeValues();
	// Java: name() / valueOf().
	static const char* badgeName(Badge b);
	// Java: Badge.valueOf(name); false (and a report) for an unknown name,
	// which is what Java's `catch (Exception)` in restore() does.
	static bool tryBadgeValueOf(const char* name, Badge& out);
	static Badge badgeValueOf(const char* name);

	// Java fields `image` and `type` (:214-215). `meta` is declared in Java but
	// never read or written anywhere in 4.0.3, so it is not represented.
	static int badgeImage(Badge b);
	static BadgeType badgeType(Badge b);

	// Java: public String title()/desc() (:230-236).
	static spd::String badgeTitle(Badge b);
	static spd::String badgeDesc(Badge b);

	// Java HashSet<Badge>: insertion-ordered in the port (see the header
	// note), with the Set API spelled like Java's.
	class BadgeSet {
	public:
		BadgeSet() = default;
		BadgeSet(std::initializer_list<Badge> init);
		explicit BadgeSet(const spd::ArrayList<Badge>& init);

		int size() const;
		bool isEmpty() const;
		void clear();
		bool add(Badge b);
		bool remove(Badge b);
		bool contains(Badge b) const;
		spd::ArrayList<Badge> toArray() const;

		std::vector<Badge>::const_iterator begin() const;
		std::vector<Badge>::const_iterator end() const;

	private:
		std::vector<Badge> v_;
	};

	// Java: public static final String BADGES_FILE = "badges.dat"; (:249)
	static constexpr const char* BADGES_FILE = "badges.dat";

	// Java: reset (:244-247). Calls loadGlobal().
	static void reset();

	// Java: restore (:270-293) / store (:295-305).
	static BadgeSet restore(spd::Bundle& bundle);
	static void store(spd::Bundle& bundle, BadgeSet& badges);

	// Java: loadLocal (:307-309) / saveLocal (:311-313).
	static void loadLocal(spd::Bundle& bundle);
	static void saveLocal(spd::Bundle& bundle);

	// Java: loadGlobal (:315-325). Reads badges.dat; a failed read leaves an
	// empty global set and still latches the profile as loaded.
	static void loadGlobal();
	// PORT ADDITION: loadGlobal() with the file already parsed.
	static void loadGlobal(spd::Bundle& bundle);

	// Java: saveGlobal (:327-329) / saveGlobal(boolean force) (:331-344).
	static void saveGlobal();
	static void saveGlobal(bool force);
	// PORT ADDITION: the bundle-building part of saveGlobal(boolean).
	// Returns true when a bundle was written (and saveNeeded cleared).
	static bool saveGlobalToBundle(spd::Bundle& bundle, bool force);

	// Java: unload (:346-351).
	static void unload();

	// Java: totalUnlocked (:353-356).
	static int totalUnlocked(bool global);

	// Java: isUnlocked (:1201-1203), allUnlocked (:1205-1208),
	// disown (:1210-1214), unlock (:1216-1221).
	static bool isUnlocked(Badge badge);
	static BadgeSet allUnlocked();
	static void disown(Badge badge);
	static void unlock(Badge badge);

	// ---------------------------------------------------------- validation
	static void validateMonstersSlain();
	static void validateGoldCollected();
	static void validateLevelReached();
	static void validateStrengthAttained();
	static void validateFoodEaten();
	static void validateItemsCrafted();
	static void validateHazardAssists();
	static void validatePiranhasKilled();
	static void validateItemLevelAquired(items::Item& item);
	static void validateAllBagsBought(items::Item& bag);
	static void validateCatalogBadges();
	static void validateDeathFromFire();
	static void validateDeathFromPoison();
	static void validateDeathFromGas();
	static void validateDeathFromHunger();
	static void validateDeathFromFalling();
	static void validateDeathFromEnemyMagic();
	static void validateDeathFromFriendlyMagic();
	static void validateDeathFromSacrifice();
	static void validateDeathFromGrimOrDisintTrap();
	static void validateBossSlain();
	static void validateBossChallengeCompleted();
	static void validateMastery();
	static void validateRatmogrify();
	static void validateMageUnlock();
	static void validateRogueUnlock();
	static void validateHuntressUnlock();
	static void validateDuelistUnlock();
	static void validateClericUnlock();
	static void validateMasteryCombo(int n);
	static void validateVictory();
	static void validateTakingTheMick(const spd::Class* cause);
	static void validateNoKilling();
	static void validateGrimWeapon();
	static void validateManyBuffs();
	static void validateGamesPlayed();
	static void validateHighScore(int score);
	static void validateHappyEnd();
	static void validateChampion(int challenges);

	// Java: filterReplacedBadges(boolean) (:1223-1239),
	// filterReplacedBadges(List) (:1283-1294),
	// filterBadgesWithoutPrerequisites (:1307-1320),
	// addReplacedBadges (:1333-1344), showCompletionProgress (:1358-1395).
	static spd::ArrayList<Badge> filterReplacedBadges(bool global);
	static spd::ArrayList<Badge> filterReplacedBadges(
		spd::ArrayList<Badge> badges);
	static spd::ArrayList<Badge> filterBadgesWithoutPrerequisites(
		spd::ArrayList<Badge> badges);
	static void addReplacedBadges(BadgeSet& badges);
	static std::optional<spd::String> showCompletionProgress(Badge badge);

private:
	// Java: private static HashSet<Badge> global; (:239) -- null until loaded.
	static BadgeSet global;
	static bool globalLoaded;
	// Java: private static HashSet<Badge> local = new HashSet<>(); (:240)
	static BadgeSet local;
	// Java: private static boolean saveNeeded = false; (:242)
	static bool saveNeeded;

	static BadgeSet& requireGlobal();

	// Java: private static void leaveBest/leaveWorst/addLower
	// (:1296-1305, :1322-1331, :1346-1355).
	static void leaveBest(spd::ArrayList<Badge>& list,
	                      const std::vector<Badge>& badges);
	static void leaveWorst(spd::ArrayList<Badge>& list,
	                       const std::vector<Badge>& badges);
	static void addLower(BadgeSet& list,
	                     const std::vector<Badge>& badges);
};

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
