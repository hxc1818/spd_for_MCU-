// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.Rankings
// (SPN v4.0.3). See Rankings.h for the scope and the documented stubs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/Rankings.h"

#include <cstring>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ShatteredPixelDungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/FileUtils.h"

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
	// The registry Class has no superclass link here; a missing key falls back
	// to NO_TEXT_FOUND and then to "something", exactly like Java.
	const messages::MessageClass causeClass = {cause->name, nullptr};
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

void Rankings::submit(bool win, const spd::Class* cause) {
	(void)win;
	(void)cause;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Rankings::submit() needs the hero, EscapeCrystal, "
		"SimpleDateFormat and Badges, which are not all ported yet");
}

int Rankings::calculateScore() {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Rankings::calculateScore() needs ShatteredPixelDungeon's version "
		"constants and EscapeCrystal, which are not ported yet");
}

void Rankings::saveGameData(Record& rec) {
	(void)rec;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Rankings::saveGameData() needs QuickSlotButton, Toolbar and the "
		"Scroll/Potion/Ring handlers, which are not ported yet");
}

void Rankings::loadGameData(Record& rec) {
	(void)rec;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Rankings::loadGameData() needs QuickSlotButton, Toolbar and the "
		"Scroll/Potion/Ring handlers, which are not ported yet");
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
