// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.Rankings
// (SPN v4.0.3). See Rankings.h for the scope and the documented stubs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/Rankings.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/QuickSlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ShatteredPixelDungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/Bag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/CorpseDust.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/EscapeCrystal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/Scroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/DungeonSeed.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/FileUtils.h"
#include "game/com/watabou/utils/SparseArray.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace {

const char* const kRecordClass =
	"com.shatteredpixel.shatteredpixeldungeon.Rankings$Record";
const messages::MessageClass kRecordMessageClass = {kRecordClass, nullptr};

// Java: (int)Math.signum(x).
int signum(int64_t x) {
	return x > 0 ? 1 : (x < 0 ? -1 : 0);
}

// Class names the ranking helpers test with instanceof (identity by name,
// -fno-rtti).
const char* const kEscapeCrystalName =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.EscapeCrystal";
const char* const kTrinketName =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.Trinket";
const char* const kChargerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"MeleeWeapon$Charger";
const char* const kCorpseDustName =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.CorpseDust";
const char* const kBagName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.Bag";

// Java's `new SimpleDateFormat("yyyy-MM-dd", Locale.ROOT)` over
// `new Date(Game.realTime)`. Java formats in the JVM's default time zone; the
// port pins UTC so the record does not depend on the machine (the same choice
// Dungeon::initSeed documents). The civil date is computed directly
// (Howard Hinnant's days-from-civil inverse, exact for the whole range).
std::string utcDateYmd(int64_t millis) {
	int64_t days = millis / 86400000;
	if (millis < 0 && millis % 86400000 != 0) days--;

	const int64_t z = days + 719468;
	const int64_t era = (z >= 0 ? z : z - 146096) / 146097;
	const unsigned doe = static_cast<unsigned>(z - era * 146097);
	const unsigned yoe =
		(doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
	int64_t y = static_cast<int64_t>(yoe) + era * 400;
	const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
	const unsigned mp = (5 * doy + 2) / 153;
	const unsigned d = doy - (153 * mp + 2) / 5 + 1;
	const unsigned m = mp < 10 ? mp + 3 : mp - 9;
	if (m <= 2) y++;

	char buf[32];
	std::snprintf(buf, sizeof buf, "%04lld-%02u-%02u",
	              static_cast<long long>(y), m, d);
	return std::string(buf);
}

// Java: rec.gameID = UUID.randomUUID().toString(). UUID is not ported; this
// mints a process-unique id from the clock and a counter. It deliberately does
// NOT draw from the game Random -- Java's UUID uses SecureRandom, so the
// deterministic game stream must not change.
spd::String nextGameID() {
	static int64_t counter = 0;
	char buf[48];
	std::snprintf(buf, sizeof buf, "spd-%016llx-%04llx",
	              static_cast<unsigned long long>(watabou::noosa::Game::realTime),
	              static_cast<unsigned long long>(++counter));
	return spd::String(buf);
}

// The shared-owner seam Dungeon::loadGame also installs while a hero is
// restored (Buff::attachTo -> Char::add -> selfRefAsActor).
actors::Char* rankingsHeroAsChar() {
	return Dungeon::hero.get();
}

const messages::MessageClass kMobMessageClass = {
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob", nullptr};
const messages::MessageClass kYogFistMessageClass = {
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist",
	&kMobMessageClass};
const messages::MessageClass kTrapMessageClass = {
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap", nullptr};
const messages::MessageClass kItemMessageClass = {
	"com.shatteredpixel.shatteredpixeldungeon.items.Item", nullptr};
const messages::MessageClass kBombMessageClass = {
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Bomb",
	&kItemMessageClass};
const messages::MessageClass kArmorGlyphMessageClass = {
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor$Glyph",
	nullptr};
const messages::MessageClass kWeaponEnchantMessageClass = {
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon$Enchantment",
	nullptr};

bool startsWith(const char* s, const char* prefix) {
	return std::strncmp(s, prefix, std::strlen(prefix)) == 0;
}

const messages::MessageClass* causeSuperclass(const char* name) {
	if (name == nullptr) return nullptr;
	if (startsWith(
	        name,
	        "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$")) {
		return &kYogFistMessageClass;
	}
	if (startsWith(
	        name,
	        "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.")) {
		return &kMobMessageClass;
	}
	if (startsWith(
	        name,
	        "com.shatteredpixel.shatteredpixeldungeon.levels.traps.")) {
		return &kTrapMessageClass;
	}
	if (startsWith(
	        name,
	        "com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.")) {
		return &kArmorGlyphMessageClass;
	}
	if (startsWith(
	        name,
	        "com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.") ||
	    startsWith(
	        name,
	        "com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.")) {
		return &kWeaponEnchantMessageClass;
	}
	if (startsWith(
	        name,
	        "com.shatteredpixel.shatteredpixeldungeon.items.bombs.")) {
		return &kBombMessageClass;
	}
	if (startsWith(
	        name,
	        "com.shatteredpixel.shatteredpixeldungeon.items.")) {
		return &kItemMessageClass;
	}
	return nullptr;
}

}  // namespace

Rankings Rankings::INSTANCE;

// ---------------------------------------------------------------------------
// Record (:485-599)
// ---------------------------------------------------------------------------

spd::String Rankings::Record::desc() const {
	if (win) {
		if (ascending) {
			return messages::Messages::get(&kRecordMessageClass, "ascended");
		}
		return messages::Messages::get(&kRecordMessageClass, "won");
	} else if (cause == nullptr) {
		return messages::Messages::get(&kRecordMessageClass, "something");
	}
	// Java: Messages.get(cause, "rankings_desc", Messages.get(cause, "name")).
	// Chain package-level base classes so mobs/traps/items/glyphs/enchants/bombs
	// inherit their base rankings_desc instead of falling back to "something".
	const messages::MessageClass causeClass = {cause->name,
	                                           causeSuperclass(cause->name)};
	const spd::String result = messages::Messages::get(
		&causeClass, "rankings_desc",
		messages::Messages::get(&causeClass, "name"));
	if (result.contains(
			spd::String(messages::Messages::NO_TEXT_FOUND))) {
		return messages::Messages::get(&kRecordMessageClass, "something");
	}
	return result;
}

void Rankings::Record::restoreFromBundle(spd::Bundle& bundle) {
	if (bundle.contains(CAUSE)) {
		cause = bundle.getClass(CAUSE);
	} else {
		cause = nullptr;
	}

	win = bundle.getBoolean(WIN);
	score = bundle.getInt(SCORE);
	customSeed = spd::String(bundle.getString(SEED));
	daily = bundle.getBoolean(DAILY);

	heroClass = static_cast<actors::hero::HeroClass>(bundle.getEnum(
		CLASS, actors::hero::HERO_CLASS_NAMES,
		actors::hero::HERO_CLASS_COUNT));
	armorTier = bundle.getInt(TIER);
	herolevel = bundle.getInt(LEVEL);
	depth = bundle.getInt(DEPTH);
	ascending = bundle.getBoolean(ASCEND);

	if (bundle.contains(DATE)) {
		date = spd::String(bundle.getString(DATE));
		version = spd::String(bundle.getString(VERSION));
	} else {
		date.reset();
		version.reset();
	}

	if (bundle.contains(DATA)) gameData = bundle.getBundle(DATA);
	if (bundle.contains(ID)) gameID = spd::String(bundle.getString(ID));

	// Java: if (gameID == null) gameID = UUID.randomUUID().toString();
	// UUID is not reproducible and no ported caller observes gameID, so an
	// absent id stays "" (documented in Rankings.h).
}

void Rankings::Record::storeInBundle(spd::Bundle& bundle) const {
	if (cause != nullptr) bundle.putClass(CAUSE, cause);

	bundle.putBool(WIN, win);
	bundle.putInt(SCORE, score);
	bundle.putString(SEED, customSeed.c_str());
	bundle.putBool(DAILY, daily);

	if (heroClass.has_value()) {
		bundle.putEnum(CLASS,
		               actors::hero::heroClassName(*heroClass));
	}
	bundle.putInt(TIER, armorTier);
	bundle.putInt(LEVEL, herolevel);
	bundle.putInt(DEPTH, depth);
	bundle.putBool(ASCEND, ascending);

	if (date.has_value()) bundle.putString(DATE, date->c_str());
	if (version.has_value()) bundle.putString(VERSION, version->c_str());

	if (gameData.has_value()) bundle.putBundle(DATA, *gameData);
	bundle.putString(ID, gameID.c_str());
}

const char* Rankings::Record::javaClassName() const {
	return kRecordClass;
}

// ---------------------------------------------------------------------------
// Comparators (:601-618)
// ---------------------------------------------------------------------------

int Rankings::compareScore(const Record& lhs, const Record& rhs) {
	// This covers custom seeded runs and dailies.
	if (rhs.customSeed.isEmpty() && !lhs.customSeed.isEmpty()) {
		return +1;
	} else if (lhs.customSeed.isEmpty() && !rhs.customSeed.isEmpty()) {
		return -1;
	}

	const int result = signum(static_cast<int64_t>(rhs.score) - lhs.score);
	if (result == 0) {
		// Java: (int)Math.signum(rhs.gameID.hashCode() -
		//                        lhs.gameID.hashCode());
		// The subtraction wraps in Java. Compute the wrapped int32 exactly
		// without relying on implementation-defined narrowing.
		const int64_t diff = static_cast<int64_t>(rhs.gameID.hashCode()) -
		                     static_cast<int64_t>(lhs.gameID.hashCode());
		constexpr int64_t kMin = -2147483648LL;
		constexpr int64_t kMax = 2147483647LL;
		if (diff > kMax) return -1;   // wrapped to a negative int
		if (diff < kMin) return +1;   // wrapped to a positive int
		return signum(diff);
	}
	return result;
}

// ---------------------------------------------------------------------------
// Bundle body of save()/load() (port additions, see the header)
// ---------------------------------------------------------------------------

void Rankings::store(spd::Bundle& bundle) {
	std::vector<spd::Bundlable*> collection;
	collection.reserve(static_cast<size_t>(records.size()));
	for (const spd::Ref<Record>& rec : records) {
		collection.push_back(rec.get());
	}
	bundle.putCollection(RECORDS, collection);
	bundle.putInt(LATEST, lastRecord);
	bundle.putInt(TOTAL, totalNumber);
	bundle.putInt(WON, wonNumber);

	bundle.putBundlable(LATEST_DAILY, latestDaily.get());

	std::vector<int64_t> dates;
	std::vector<int> scores;
	dates.reserve(dailyScoreHistory.entries().size());
	scores.reserve(dailyScoreHistory.entries().size());
	for (const auto& entry : dailyScoreHistory) {
		dates.push_back(entry.key);
		scores.push_back(entry.value);
	}
	bundle.putLongArray(DAILY_HISTORY_DATES, dates.data(), dates.size());
	bundle.putIntArray(DAILY_HISTORY_SCORES, scores);
}

void Rankings::restore(spd::Bundle& bundle) {
	records.clear();
	recordsLoaded = true;

	for (spd::Bundlable* record : bundle.getCollection(RECORDS)) {
		records.add(spd::Ref<Record>(static_cast<Record*>(record)));
	}
	lastRecord = bundle.getInt(LATEST);

	totalNumber = bundle.getInt(TOTAL);
	if (totalNumber == 0) {
		totalNumber = records.size();
	}

	wonNumber = bundle.getInt(WON);
	if (wonNumber == 0) {
		for (const spd::Ref<Record>& rec : records) {
			if (rec->win) wonNumber++;
		}
	}

	if (bundle.contains(LATEST_DAILY)) {
		latestDaily = spd::Ref<Record>(
			static_cast<Record*>(bundle.get(LATEST_DAILY)));

		dailyScoreHistory.clear();
		const std::vector<int> scores =
			bundle.getIntArray(DAILY_HISTORY_SCORES);
		int i = 0;
		int64_t latestDate = 0;
		for (int64_t date : bundle.getLongArray(DAILY_HISTORY_DATES)) {
			if (i >= static_cast<int>(scores.size())) {
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"Rankings::restore: scores shorter than dates");
			}
			dailyScoreHistory.put(date, scores[static_cast<size_t>(i)]);
			if (date > latestDate) latestDate = date;
			i++;
		}
		// Java: if (latestDate > SPDSettings.lastDaily())
		//           SPDSettings.lastDaily(latestDate);
		if (latestDate > SPDSettings::lastDaily()) {
			SPDSettings::lastDaily(latestDate);
		}
	}
}

// ---------------------------------------------------------------------------
// File-backed entry points and unported game-data helpers
// ---------------------------------------------------------------------------

void Rankings::save() {
	spd::Bundle bundle;
	store(bundle);

	if (!watabou::utils::FileUtils::bundleToFile(RANKINGS_FILE, bundle)) {
		// Java: catch (IOException e) { reportException(e); }
		ShatteredPixelDungeon::reportException(
			"Rankings::save: could not write rankings.dat");
	}
}

void Rankings::load() {
	if (recordsLoaded) {
		return;
	}

	// Java: records = new ArrayList<>(); then try to read. A failed read
	// leaves the empty list (the IOException is swallowed).
	records.clear();
	recordsLoaded = true;

	spd::Bundle bundle;
	if (watabou::utils::FileUtils::bundleFromFile(RANKINGS_FILE, bundle)) {
		restore(bundle);
	}
}

void Rankings::unload() {
	records.clear();
	recordsLoaded = false;
	lastRecord = totalNumber = wonNumber = 0;
	latestDaily = nullptr;
}

// Java (:83-180).
void Rankings::submit(bool win, const spd::Class* cause) {
	load();

	const spd::Ref<Record> rec = spd::makeRef<Record>();

	// Java trims ShatteredPixelDungeon.version to \d+\.\d+\.\d+ and prefixes
	// "v", or stores "". The version string is not a ported constant.
	// TODO(Wave 40 lane B): ShatteredPixelDungeon::version (Game::version) is
	// not ported; the record keeps Java's no-match branch.
	rec->version = spd::String("");

	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Rankings::submit: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.belongings, Rankings.java:98)");
	}

	spd::Ref<items::quest::EscapeCrystal> crystal;
	{
		const spd::Ref<items::Item> found =
			Dungeon::hero->belongings.getItem(kEscapeCrystalName);
		if (found != nullptr) {
			crystal = spd::Ref<items::quest::EscapeCrystal>(
				static_cast<items::quest::EscapeCrystal*>(found.get()));
		}
	}
	// yes we just use a second crystal to store current belongings lmao
	const spd::Ref<items::quest::EscapeCrystal> tempStore =
		spd::makeRef<items::quest::EscapeCrystal>();
	if (crystal != nullptr) {
		crystal->detachAll(&Dungeon::hero->belongings.backpack);
		tempStore->storeHeroBelongings(*Dungeon::hero);
		crystal->restoreHeroBelongings(*Dungeon::hero, nullptr);
		tempStore->collect();
	}

	rec->date = spd::String(utcDateYmd(watabou::noosa::Game::realTime));

	if (cause == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Rankings::submit: cause is null (Java NPE'd at cause.getClass, "
			"Rankings.java:110)");
	}
	rec->cause = cause;
	rec->win = win;
	rec->heroClass = Dungeon::hero->heroClass;
	// Java (:113): rec.armorTier = Dungeon.hero.tier(); (the armor tier, 6
	// for ClassArmor - Hero.cpp, Hero.java:464-473).
	rec->armorTier = Dungeon::hero->tier();
	rec->herolevel = Dungeon::hero->lvl;
	if (Statistics::highestAscent == 0) {
		rec->depth = Statistics::deepestFloor;
		rec->ascending = false;
	} else {
		rec->depth = Statistics::highestAscent;
		rec->ascending = true;
	}
	rec->score = calculateScore();
	rec->customSeed = Dungeon::customSeedText;
	rec->daily = Dungeon::daily;

	Badges::validateHighScore(rec->score);

	INSTANCE.saveGameData(*rec);

	rec->gameID = nextGameID();

	if (rec->daily) {
		if (Dungeon::dailyReplay) {
			latestDailyReplay = rec;
			return;
		}

		latestDaily = rec;
		if (Dungeon::seed <= utils::DungeonSeed::TOTAL_SEEDS) {
			dailyScoreHistory.put(Dungeon::seed, rec->score);
		} else {
			dailyScoreHistory.put(Dungeon::seed - utils::DungeonSeed::TOTAL_SEEDS,
			                      rec->score);
		}
		save();
		return;
	}

	records.add(rec);

	records.sort([](const spd::Ref<Record>& lhs, const spd::Ref<Record>& rhs) {
		return compareScore(*lhs, *rhs);
	});

	lastRecord = records.indexOf(rec);
	int size = records.size();
	while (size > TABLE_SIZE) {
		if (lastRecord == size - 1) {
			records.remove(size - 2);
			lastRecord--;
		} else {
			records.remove(size - 1);
		}
		size = records.size();
	}

	if (rec->customSeed.isEmpty()) {
		totalNumber++;
		if (win) {
			wonNumber++;
		}
	}

	Badges::validateGamesPlayed();

	save();

	if (crystal != nullptr) {
		tempStore->restoreHeroBelongings(*Dungeon::hero, nullptr);
	}
}

// Java (:187-257).
int Rankings::calculateScore() {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Rankings::calculateScore: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.lvl, Rankings.java:190)");
	}

	if (Dungeon::initialVersion > ShatteredPixelDungeon::v1_2_3) {
		Statistics::progressScore =
			Dungeon::hero->lvl * Statistics::deepestFloor * 65;
		Statistics::progressScore =
			std::min<int32_t>(Statistics::progressScore, 50000);

		if (Statistics::heldItemValue == 0) {
			const spd::Ref<items::Item> crystalItem =
				Dungeon::hero->belongings.getItem(kEscapeCrystalName);
			if (crystalItem != nullptr) {
				items::quest::EscapeCrystal* const crystal =
					static_cast<items::quest::EscapeCrystal*>(crystalItem.get());
				if (crystal->storedItems.has_value()) {
					actors::hero::Belongings stored(Dungeon::hero.get());
					spd::Bundle storedBundle = crystal->storedItems->getBundle(
						items::quest::EscapeCrystal::BELONGINGS);
					stored.restoreFromBundle(storedBundle);

					// Java (:199-201): the loop body is EMPTY. Kept verbatim.
					for (actors::hero::Belongings::ItemIterator it =
					         stored.iterator();
					     it.hasNext();) {
						(void)it.next();
					}
				}
			}
			for (actors::hero::Belongings::ItemIterator it =
			         Dungeon::hero->belongings.iterator();
			     it.hasNext();) {
				const spd::Ref<items::Item> i = it.next();
				Statistics::heldItemValue += i->value();
				if (i->isInstanceOf(kCorpseDustName) &&
				    Statistics::deepestFloor >= 10) {
					// in case player kept the corpse dust, for a necromancer
					// run we also override the score here, ignoring penalties
					if (Statistics::questScores.size() <= 1) {
						spd::throwJavaException(
							"ArrayIndexOutOfBoundsException",
							"Rankings::calculateScore: questScores[1] of %d",
							static_cast<int>(Statistics::questScores.size()));
					}
					Statistics::questScores[1] = 2000;
				}
			}
		}
		Statistics::treasureScore =
			Statistics::goldCollected + Statistics::heldItemValue;
		Statistics::treasureScore =
			std::min<int32_t>(Statistics::treasureScore, 20000);

		Statistics::exploreScore = 0;
		const int scorePerFloor = Statistics::floorsExplored.size * 50;
		for (const float percentExplored :
		     Statistics::floorsExplored.valueList()) {
			Statistics::exploreScore += static_cast<int32_t>(std::round(
				percentExplored * static_cast<float>(scorePerFloor)));
		}

		Statistics::totalBossScore = 0;
		for (const int i : Statistics::bossScores) {
			if (i > 0) Statistics::totalBossScore += i;
		}

		Statistics::totalQuestScore = 0;
		for (const int i : Statistics::questScores) {
			if (i > 0) Statistics::totalQuestScore += i;
		}

		Statistics::winMultiplier = 1.0f;
		if (Statistics::gameWon) Statistics::winMultiplier += 1.0f;
		if (Statistics::ascended) Statistics::winMultiplier += 0.5f;

		// pre v1.3.0 runs have different score calculations
		// only progress and treasure score, and they are each up to 50% bigger
		// win multiplier is a simple 2x if run was a win, challenge multi is
		// the same as 1.3.0
	} else {
		Statistics::progressScore =
			Dungeon::hero->lvl * Statistics::deepestFloor * 100;
		Statistics::treasureScore =
			std::min<int32_t>(Statistics::goldCollected, 30000);

		Statistics::exploreScore = Statistics::totalBossScore =
			Statistics::totalQuestScore = 0;

		Statistics::winMultiplier = Statistics::gameWon ? 2.0f : 1.0f;
	}

	Statistics::chalMultiplier = static_cast<float>(
		std::pow(1.25, static_cast<double>(Challenges::activeChallenges())));
	Statistics::chalMultiplier =
		std::round(Statistics::chalMultiplier * 20.0f) / 20.0f;

	Statistics::totalScore = Statistics::progressScore +
	                         Statistics::treasureScore +
	                         Statistics::exploreScore +
	                         Statistics::totalBossScore +
	                         Statistics::totalQuestScore;

	Statistics::totalScore = static_cast<int32_t>(
		static_cast<float>(Statistics::totalScore) *
		(Statistics::winMultiplier * Statistics::chalMultiplier));

	return Statistics::totalScore;
}

// Java (:270-341).
void Rankings::saveGameData(Record& rec) {
	if (Dungeon::hero == nullptr) {
		rec.gameData.reset();
		return;
	}

	rec.gameData = spd::Bundle();
	spd::Bundle& data = *rec.gameData;

	actors::hero::Belongings& belongings = Dungeon::hero->belongings;

	// save the hero and belongings
	const spd::ArrayList<spd::Ref<items::Item>> allItems =
		belongings.backpack.items;
	// remove items that won't show up in the rankings screen; the snapshot
	// mirrors Java's toArray() so the live list may change while walked
	const spd::ArrayList<spd::Ref<items::Item>> snapshot =
		belongings.backpack.items;
	for (const spd::Ref<items::Item>& item : snapshot) {
		if (item->isInstanceOf(kBagName)) {
			items::bags::Bag* const bag =
				static_cast<items::bags::Bag*>(item.get());
			const spd::ArrayList<spd::Ref<items::Item>> bagSnapshot =
				bag->items;
			for (const spd::Ref<items::Item>& bagItem : bagSnapshot) {
				if (Dungeon::quickslot.contains(bagItem) &&
				    !Dungeon::quickslot.contains(item)) {
					belongings.backpack.items.add(bagItem);
				}
			}
		}
		if (!item->isInstanceOf(kTrinketName) &&
		    !item->isInstanceOf(kEscapeCrystalName) &&
		    !Dungeon::quickslot.contains(item)) {
			belongings.backpack.items.remove(item);
		}
	}

	// remove all buffs (ones tied to equipment will be re-applied)
	for (const spd::Ref<actors::buffs::Buff>& b : Dungeon::hero->buffs()) {
		// except Duelist's melee weapon charge buff
		if (!b->isInstanceOf(kChargerName)) {
			Dungeon::hero->remove(b);
		}
	}

	data.putBundlable(HERO, Dungeon::hero.get());

	// save stats
	spd::Bundle stats;
	Statistics::storeInBundle(stats);
	data.putBundle(STATS, stats);

	// save badges
	spd::Bundle badges;
	Badges::saveLocal(badges);
	data.putBundle(BADGES, badges);

	// save handler information
	spd::Bundle handler;
	items::scrolls::Scroll::saveSelectively(handler,
	                                        belongings.backpack.items);
	items::potions::Potion::saveSelectively(handler,
	                                        belongings.backpack.items);
	// include potentially worn rings
	if (belongings.misc() != nullptr) {
		belongings.backpack.items.add(belongings.misc());
	}
	if (belongings.ring() != nullptr) {
		belongings.backpack.items.add(belongings.ring());
	}
	items::rings::Ring::saveSelectively(handler, belongings.backpack.items);
	data.putBundle(HANDLERS, handler);

	// restore items now that we're done saving
	belongings.backpack.items = allItems;

	// save challenges
	data.putInt(CHALLENGES, Dungeon::challenges);

	data.putInt(GAME_VERSION, Dungeon::initialVersion);

	data.putLong(SEED, Dungeon::seed);
	data.putString(CUSTOM_SEED, Dungeon::customSeedText.c_str());
	data.putBool(DAILY, Dungeon::daily);
	data.putBool(DAILY_REPLAY, Dungeon::dailyReplay);
}

// Java (:343-388).
void Rankings::loadGameData(Record& rec) {
	spd::Bundle* const data =
		rec.gameData.has_value() ? &*rec.gameData : nullptr;

	actors::Actor::clear();
	Dungeon::hero = nullptr;
	Dungeon::level = nullptr;
	items::Generator::fullReset();
	journal::Notes::reset();
	Dungeon::quickslot.reset();
	// Java: QuickSlotButton.reset(); Toolbar.swappedQuickslots = false;
	// Both are UI-only (unported).

	if (data == nullptr) return;

	spd::Bundle handler = data->getBundle(HANDLERS);
	items::scrolls::Scroll::restore(handler);
	items::potions::Potion::restore(handler);
	items::rings::Ring::restore(handler);

	spd::Bundle badgesData = data->getBundle(BADGES);
	Badges::loadLocal(badgesData);

	// Java: Dungeon.hero = (Hero)data.get(HERO). Mirror Dungeon::loadGame:
	// construct through makeRef first so the hero's buff restore finds a
	// shared owner, and install the hero before restoring.
	spd::Bundle heroData = data->getBundle(HERO);
	if (heroData.isNull()) {
		spd::throwJavaException(
			"NullPointerException",
			"Rankings::loadGameData: no hero in gameData (Java NPE'd at "
			"Dungeon.hero.belongings, Rankings.java:365)");
	}
	const spd::Ref<actors::hero::Hero> restored =
		spd::makeRef<actors::hero::Hero>();
	Dungeon::hero = restored;
	Dungeon::setHeroCharProvider(&rankingsHeroAsChar);
	restored->restoreFromBundle(heroData);
	// TODO(Wave 40 lane B): Dungeon.hero.belongings.identify() -- Belongings
	// has no identify() in the port yet (lane C owns actors/hero/**).

	spd::Bundle statsData = data->getBundle(STATS);
	Statistics::restoreFromBundle(statsData);

	Dungeon::challenges = data->getInt(CHALLENGES);

	Dungeon::initialVersion = data->getInt(GAME_VERSION);

	if (Dungeon::initialVersion <= ShatteredPixelDungeon::v1_2_3) {
		Statistics::gameWon = rec.win;
	}
	rec.score = calculateScore();

	if (data->contains(SEED)) {
		Dungeon::seed = data->getLong(SEED);
		Dungeon::customSeedText = spd::String(data->getString(CUSTOM_SEED));
		Dungeon::daily = data->getBoolean(DAILY);
		Dungeon::dailyReplay = data->getBoolean(DAILY_REPLAY);
	} else {
		Dungeon::seed = -1;
		Dungeon::customSeedText = spd::String("");
		Dungeon::daily = Dungeon::dailyReplay = false;
	}
}

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd

namespace {

const bool kRegisteredRecord = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.Rankings$Record",
	spd::game::com::shatteredpixel::shatteredpixeldungeon::Rankings::Record);

}  // namespace
