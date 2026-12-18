// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.Rankings
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/Rankings.java
//   (619 lines)
//
// PORTED
//   * the singleton state (Java's enum INSTANCE becomes a static instance),
//     every field and every save key;
//   * the nested Bundlable Record: all fields, desc() through the Messages
//     seam, and the exact store/restore format (including nullable cause,
//     hero class enum, optional date/version and nested gameData Bundle);
//   * scoreComparator, including the custom-seed ordering and the
//     gameID.hashCode tie-break;
//   * save()/load() through the ported FileUtils layer, plus unload();
//   * submit() (the EscapeCrystal inventory swap included), calculateScore()
//     (both the 1.3.0+ and the pre-1.3.0 formula) and saveGameData()/
//     loadGameData() over the ported Scroll/Potion/Ring identification
//     handlers, Statistics, Badges and Generator.
//
// DOCUMENTED SEAMS (all depend on classes outside this file's ownership)
//   * ShatteredPixelDungeon.version (the "vX.Y.Z" record tag) is not a ported
//     constant; submit() leaves rec.version empty.
//   * UUID.randomUUID() is not ported. submit() mints a process-unique
//     "spd-<realTime>-<counter>" id instead, deliberately not from the game
//     Random (Java's UUID does not draw from it either). A record restored
//     without an id keeps "".
//   * Belongings.identify() (loadGameData) is not declared yet.
//   * Item's "quickslotpos" restore is wired through Belongings: while
//     Belongings::bundleRestoring is set, Item::restoreFromBundle stashes the
//     saved slot and Belongings::restoreFromBundle applies it after adoption
//     (items/Item.h, actors/hero/Belongings.h).
//   * QuickSlotButton.reset() and Toolbar.swappedQuickslots are ported, but
//     loadGameData() does not call them yet (UI-only state).
//
// PORT ADDITIONS
//   - store(Bundle)/restore(Bundle): the exact bundle body of save()/load().
//
// REPRESENTATION DECISIONS
//   * Java nullable String date/version and Bundle gameData are
//     std::optional. customSeed/gameID keep Java's ""-when-missing Bundle
//     behaviour.
//   * HeroClass in a Record is nullable in Java; std::optional models it.
#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_map.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

class Rankings {
public:
	// Java: public static class Record implements Bundlable (:485-599).
	class Record : public spd::Bundlable {
	public:
		// Java's Record save keys (:487-501), verbatim.
		static constexpr const char* CAUSE = "cause";
		static constexpr const char* WIN = "win";
		static constexpr const char* SCORE = "score";
		static constexpr const char* CLASS = "class";
		static constexpr const char* TIER = "tier";
		static constexpr const char* LEVEL = "level";
		static constexpr const char* DEPTH = "depth";
		static constexpr const char* ASCEND = "ascending";
		static constexpr const char* DATA = "gameData";
		static constexpr const char* ID = "gameID";
		static constexpr const char* SEED = "custom_seed";
		static constexpr const char* DAILY = "daily";
		static constexpr const char* DATE = "date";
		static constexpr const char* VERSION = "version";

		const spd::Class* cause = nullptr;
		bool win = false;

		std::optional<actors::hero::HeroClass> heroClass;
		int32_t armorTier = 0;
		int32_t herolevel = 0;
		int32_t depth = 0;
		bool ascending = false;

		std::optional<spd::Bundle> gameData;
		spd::String gameID;

		// Summary score; the visible score is recalculated from game data.
		int32_t score = 0;

		spd::String customSeed;
		bool daily = false;

		std::optional<spd::String> date;
		std::optional<spd::String> version;

		// Java: public String desc() (:524-541).
		spd::String desc() const;

		void restoreFromBundle(spd::Bundle& bundle) override;
		void storeInBundle(spd::Bundle& bundle) const override;
		const char* javaClassName() const override;
	};

	// Java: public enum Rankings { INSTANCE; } -- one static object.
	static Rankings INSTANCE;

	// Java: public static final int TABLE_SIZE = 11; (:66)
	static constexpr int32_t TABLE_SIZE = 11;
	// Java: public static final String RANKINGS_FILE = "rankings.dat"; (:68)
	static constexpr const char* RANKINGS_FILE = "rankings.dat";

	// Java fields (:70-81).
	spd::ArrayList<spd::Ref<Record>> records;
	bool recordsLoaded = false;  // Java's records == null
	int32_t lastRecord = 0;
	int32_t totalNumber = 0;
	int32_t wonNumber = 0;
	int32_t localTotal = 0;
	int32_t localWon = 0;
	spd::Ref<Record> latestDaily;
	spd::Ref<Record> latestDailyReplay;
	spd::LinkedHashMap<int64_t, int32_t> dailyScoreHistory;

	// Java's save keys (:259-268, :390-397), verbatim.
	static constexpr const char* HERO = "hero";
	static constexpr const char* STATS = "stats";
	static constexpr const char* BADGES = "badges";
	static constexpr const char* HANDLERS = "handlers";
	static constexpr const char* CHALLENGES = "challenges";
	static constexpr const char* GAME_VERSION = "game_version";
	static constexpr const char* SEED = "seed";
	static constexpr const char* CUSTOM_SEED = "custom_seed";
	static constexpr const char* DAILY = "daily";
	static constexpr const char* DAILY_REPLAY = "daily_replay";
	static constexpr const char* RECORDS = "records";
	static constexpr const char* LATEST = "latest";
	static constexpr const char* TOTAL = "total";
	static constexpr const char* WON = "won";
	static constexpr const char* LATEST_DAILY = "latest_daily";
	static constexpr const char* DAILY_HISTORY_DATES = "daily_history_dates";
	static constexpr const char* DAILY_HISTORY_SCORES = "daily_history_scores";

	// Java: public void submit(boolean win, Object cause) (:83-180).
	// The Object cause is reduced to a Class, which is all the Record keeps.
	void submit(bool win, const spd::Class* cause);

	// Java: public int calculateScore() (:187-257).
	int calculateScore();

	// Java: public void saveGameData(Record rec) (:270-341) /
	// public void loadGameData(Record rec) (:343-388).
	void saveGameData(Record& rec);
	void loadGameData(Record& rec);

	// Java: public void save() (:399-425) / public void load() (:427-476).
	// The file read/write goes through the ported FileUtils layer; the bundle
	// body is store()/restore() below.
	void save();
	void load();

	// The bundle body of save()/load(), kept public so tests can pin the
	// format without touching the filesystem.
	void store(spd::Bundle& bundle);
	void restore(spd::Bundle& bundle);

	// Java: public void unload() (:479-483).
	void unload();

	// Java: public static final Comparator<Record> scoreComparator
	// (:601-618). Returns a negative/zero/positive int like Java.
	static int compareScore(const Record& lhs, const Record& rhs);
};

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
