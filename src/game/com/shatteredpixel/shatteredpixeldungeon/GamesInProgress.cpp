// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.GamesInProgress
// (SPN v4.0.3). See GamesInProgress.h for the scope and the documented stubs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/GamesInProgress.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ShatteredPixelDungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/FileUtils.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace {

// Java: (int)Math.signum(x).
int signum(int64_t x) {
	return x > 0 ? 1 : (x < 0 ? -1 : 0);
}

// Statistics.reset() reads GamesInProgress.randomizedClass through its
// documented provider seam (Statistics.java:117). Install it here, where the
// real value lives.
bool randomizedClassProvider() {
	return GamesInProgress::randomizedClass;
}

const bool kProviderInstalled = []() {
	Statistics::setRandomizedClassProvider(&randomizedClassProvider);
	return true;
}();

}  // namespace

spd::HashMap<int32_t, spd::Ref<GamesInProgress::Info>>
	GamesInProgress::slotStates;
int32_t GamesInProgress::curSlot = 0;
std::optional<actors::hero::HeroClass> GamesInProgress::selectedClass;
bool GamesInProgress::randomizedClass = false;

bool GamesInProgress::gameExists(int slot) {
	// Java: FileUtils.dirExists(gameFolder(slot))
	//       && FileUtils.fileLength(gameFile(slot)) > 1;
	return watabou::utils::FileUtils::dirExists(gameFolder(slot)) &&
	       watabou::utils::FileUtils::fileLength(gameFile(slot)) > 1;
}

spd::String GamesInProgress::gameFolder(int slot) {
	return messages::Messages::format(GAME_FOLDER, slot);
}

spd::String GamesInProgress::gameFile(int slot) {
	spd::String result = gameFolder(slot);
	result = result + "/" + GAME_FILE;
	return result;
}

spd::String GamesInProgress::depthFile(int slot, int depth, int branch) {
	if (branch == 0) {
		spd::String result = gameFolder(slot);
		result = result + "/" + messages::Messages::format(DEPTH_FILE, depth);
		return result;
	}
	spd::String result = gameFolder(slot);
	result = result + "/" +
	         messages::Messages::format(DEPTH_BRANCH_FILE, depth, branch);
	return result;
}

int GamesInProgress::firstEmpty() {
	for (int32_t i = 1; i <= MAX_SLOTS; i++) {
		if (check(i) == nullptr) return i;
	}
	return -1;
}

spd::ArrayList<spd::Ref<GamesInProgress::Info>>
GamesInProgress::checkAll() {
	spd::ArrayList<spd::Ref<Info>> result;
	for (int32_t i = 1; i <= MAX_SLOTS; i++) {
		spd::Ref<Info> curr = check(i);
		if (curr != nullptr) result.add(curr);
	}
	// Java switches on SPDSettings.gamesInProgressSort(): "level" (default)
	// sorts by level then last played, "last_played" by last played.
	if (SPDSettings::gamesInProgressSort() == "last_played") {
		result.sort([](const spd::Ref<Info>& lhs, const spd::Ref<Info>& rhs) {
			return compareLastPlayed(*lhs, *rhs);
		});
	} else {
		result.sort([](const spd::Ref<Info>& lhs, const spd::Ref<Info>& rhs) {
			return compareLevel(*lhs, *rhs);
		});
	}
	return result;
}

spd::Ref<GamesInProgress::Info> GamesInProgress::check(int slot) {
	if (slotStates.containsKey(slot)) {
		return slotStates.get(slot);
	} else if (!gameExists(slot)) {
		// Java caches the "loaded and empty" state as a stored null.
		slotStates.put(slot, nullptr);
		return nullptr;
	}

	// Java: try { Bundle bundle = FileUtils.bundleFromFile(gameFile(slot));
	//   if (bundle.getInt("version") < ShatteredPixelDungeon.v3_1_1) info = null;
	//   else { info = new Info(); info.slot = slot; Dungeon.preview(info, bundle); } }
	// catch (IOException e) { info = null; } catch (Exception e) { report; info = null; }
	spd::Ref<Info> info;
	spd::Bundle bundle;
	if (watabou::utils::FileUtils::bundleFromFile(gameFile(slot), bundle)) {
		if (bundle.getInt("version") <
		    ShatteredPixelDungeon::v3_1_1) {
			info = nullptr;
		} else {
			info = spd::makeRef<Info>();
			info->slot = slot;
			Dungeon::preview(*info, bundle);
		}
	}

	slotStates.put(slot, info);
	return info;
}

void GamesInProgress::set(int slot) {
	spd::Ref<Info> info = spd::makeRef<Info>();
	info->slot = slot;

	info->lastPlayed = Dungeon::lastPlayed;

	info->depth = Dungeon::depth;
	info->challenges = Dungeon::challenges;

	info->seed = Dungeon::seed;
	info->customSeed = Dungeon::customSeedText;
	info->daily = Dungeon::daily;
	info->dailyReplay = Dungeon::dailyReplay;

	if (Dungeon::hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "GamesInProgress::set: Dungeon.hero");
	}
	info->level = Dungeon::hero->lvl;
	info->str = Dungeon::hero->STR_;
	info->strBonus = Dungeon::hero->STR() - Dungeon::hero->STR_;
	info->exp = Dungeon::hero->exp;
	info->hp = Dungeon::hero->HP;
	info->ht = Dungeon::hero->HT;
	info->shld = Dungeon::hero->shielding();
	info->heroClass = Dungeon::hero->heroClass;
	info->subClass = Dungeon::hero->subClass;
	// Java: info.armorTier = Dungeon.hero.tier(); -- Hero::tier() is not
	// ported as a method, but its whole body is this armor lookup
	// (Hero.java: armor() != null ? armor().tier : 0).
	info->armorTier = Dungeon::hero->belongings.armor() != nullptr
	                      ? Dungeon::hero->belongings.armor()->tier
	                      : 0;

	info->goldCollected = Statistics::goldCollected;
	info->maxDepth = Statistics::deepestFloor;

	slotStates.put(slot, info);
}

void GamesInProgress::setUnknown(int slot) {
	slotStates.remove(slot);
}

void GamesInProgress::deleteSlot(int slot) {
	slotStates.put(slot, nullptr);
}

int GamesInProgress::compareLevel(const Info& lhs, const Info& rhs) {
	if (rhs.level != lhs.level) {
		return signum(static_cast<int64_t>(rhs.level) - lhs.level);
	}
	return compareLastPlayed(lhs, rhs);
}

int GamesInProgress::compareLastPlayed(const Info& lhs, const Info& rhs) {
	// (int)Math.signum(rhs.lastPlayed - lhs.lastPlayed) without the overflow.
	if (rhs.lastPlayed > lhs.lastPlayed) return 1;
	if (rhs.lastPlayed < lhs.lastPlayed) return -1;
	return 0;
}

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
