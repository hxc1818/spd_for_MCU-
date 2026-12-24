// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// MossyClump (SPN v4.0.3), implementation. MossyClump.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/MossyClump.h"

#include <cstring>
#include <memory>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace trinkets {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.MossyClump";

// Java (:94-95): private static final String FEELS/SHUFFLES.
const char* const FEELS = "feels";
const char* const SHUFFLES = "shuffles";

}  // namespace

MossyClump::MossyClump() {
	image_ = sprites::ItemSpriteSheet::MOSSY_CLUMP;
	// Java's initializer only sets the sprite image, which is unported.
}

// Java (:39-43).
int32_t MossyClump::upgradeEnergyCost() {
	return 10 + 5 * level();
}

// Java (:45-52).
spd::String MossyClump::statsDesc() {
	if (isIdentified()) {
		return messages::Messages::get(
			messageClass(), "stats_desc",
			static_cast<int32_t>(
				100 * overrideNormalLevelChance(buffedLvl())));
	}
	return messages::Messages::get(
		messageClass(), "typical_stats_desc",
		static_cast<int32_t>(100 * overrideNormalLevelChance(0)));
}

// Java (:54-56).
float MossyClump::overrideNormalLevelChance() {
	return overrideNormalLevelChance(trinketLevel(kName));
}

// Java (:58-64).
float MossyClump::overrideNormalLevelChance(int32_t level) {
	if (level == -1) {
		return 0.0f;
	}
	return 0.25f + 0.25f * level;
}

// Java (:71-92).
levels::Level::Feeling MossyClump::getNextFeeling() {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"MossyClump::getNextFeeling: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.belongings, MossyClump.java:72)");
	}
	const spd::Ref<Item> item = Dungeon::hero->belongings.getItem(kName);
	MossyClump* const clump =
		item != nullptr ? static_cast<MossyClump*>(item.get()) : nullptr;
	if (clump == nullptr) {
		return levels::Level::Feeling::NONE;
	}
	if (clump->levelFeels.empty()) {
		watabou::utils::Random::pushGenerator(Dungeon::seed + 1);
		clump->levelFeels.push_back(true);
		clump->levelFeels.push_back(true);
		clump->levelFeels.push_back(false);
		clump->levelFeels.push_back(false);
		clump->levelFeels.push_back(false);
		clump->levelFeels.push_back(false);
		for (int32_t i = 0; i <= clump->shuffles; i++) {
			watabou::utils::Random::shuffle(clump->levelFeels);
		}
		clump->shuffles++;
		watabou::utils::Random::popGenerator();
	}

	const bool next = clump->levelFeels.front();
	clump->levelFeels.erase(clump->levelFeels.begin());
	return next ? levels::Level::Feeling::GRASS
	            : levels::Level::Feeling::WATER;
}

// Java (:97-108).
void MossyClump::storeInBundle(spd::Bundle& bundle) const {
	Item::storeInBundle(bundle);
	if (!levelFeels.empty()) {
		// Bundle writes a boolean[]; std::vector<bool> is not contiguous.
		std::unique_ptr<bool[]> storeFeels(new bool[levelFeels.size()]);
		for (size_t i = 0; i < levelFeels.size(); i++) {
			storeFeels[i] = levelFeels[i];
		}
		bundle.putBooleanArray(FEELS, storeFeels.get(), levelFeels.size());
	}
	bundle.putInt(SHUFFLES, shuffles);
}

// Java (:110-120).
void MossyClump::restoreFromBundle(spd::Bundle& bundle) {
	Item::restoreFromBundle(bundle);
	levelFeels.clear();
	if (bundle.contains(FEELS)) {
		for (const bool b : bundle.getBooleanArray(FEELS)) {
			levelFeels.push_back(b);
		}
	}
	shuffles = bundle.getInt(SHUFFLES);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* MossyClump::javaClassName() const {
	return kName;
}

const messages::MessageClass* MossyClump::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Trinket::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* MossyClump::messageClass() const {
	return staticMessageClass();
}

bool MossyClump::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trinket::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.MossyClump",
	MossyClump);

}  // namespace

}  // namespace trinkets
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
