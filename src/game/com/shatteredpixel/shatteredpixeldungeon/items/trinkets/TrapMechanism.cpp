// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// TrapMechanism (SPN v4.0.3), implementation. TrapMechanism.h owns the port's
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/TrapMechanism.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets.TrapMechanism";

// Java (:106-107): private static final String FEELS/SHUFFLES.
const char* const FEELS = "feels";
const char* const SHUFFLES = "shuffles";

}  // namespace

TrapMechanism::TrapMechanism() {
	image_ = sprites::ItemSpriteSheet::TRAP_MECHANISM;
	// Java's initializer only sets the sprite image, which is unported.
}

// Java (:39-43).
int32_t TrapMechanism::upgradeEnergyCost() {
	return 6 + 2 * level();
}

// Java (:45-52).
spd::String TrapMechanism::statsDesc() {
	if (isIdentified()) {
		return messages::Messages::get(
			messageClass(), "stats_desc",
			static_cast<int32_t>(
				100 * overrideNormalLevelChance(buffedLvl())),
			static_cast<int32_t>(100 * revealHiddenTrapChance(buffedLvl())));
	}
	return messages::Messages::get(
		messageClass(), "typical_stats_desc",
		static_cast<int32_t>(100 * overrideNormalLevelChance(0)),
		static_cast<int32_t>(100 * revealHiddenTrapChance(0)));
}

// Java (:54-56).
float TrapMechanism::overrideNormalLevelChance() {
	return overrideNormalLevelChance(trinketLevel(kName));
}

// Java (:58-64).
float TrapMechanism::overrideNormalLevelChance(int32_t level) {
	if (level == -1) {
		return 0.0f;
	}
	return 0.25f + 0.25f * level;
}

// Java (:66-68).
float TrapMechanism::revealHiddenTrapChance() {
	return revealHiddenTrapChance(trinketLevel(kName));
}

// Java (:70-76).
float TrapMechanism::revealHiddenTrapChance(int32_t level) {
	if (level == -1) {
		return 0.0f;
	}
	return 0.1f + 0.1f * level;
}

// Java (:83-104).
levels::Level::Feeling TrapMechanism::getNextFeeling() {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"TrapMechanism::getNextFeeling: Dungeon.hero is null (Java NPE'd "
			"at Dungeon.hero.belongings, TrapMechanism.java:84)");
	}
	const spd::Ref<Item> item = Dungeon::hero->belongings.getItem(kName);
	TrapMechanism* const mech =
		item != nullptr ? static_cast<TrapMechanism*>(item.get()) : nullptr;
	if (mech == nullptr) {
		return levels::Level::Feeling::NONE;
	}
	if (mech->levelFeels.empty()) {
		watabou::utils::Random::pushGenerator(Dungeon::seed + 1);
		mech->levelFeels.push_back(true);
		mech->levelFeels.push_back(true);
		mech->levelFeels.push_back(true);
		mech->levelFeels.push_back(false);
		mech->levelFeels.push_back(false);
		mech->levelFeels.push_back(false);
		for (int32_t i = 0; i <= mech->shuffles; i++) {
			watabou::utils::Random::shuffle(mech->levelFeels);
		}
		mech->shuffles++;
		watabou::utils::Random::popGenerator();
	}

	const bool next = mech->levelFeels.front();
	mech->levelFeels.erase(mech->levelFeels.begin());
	return next ? levels::Level::Feeling::TRAPS
	            : levels::Level::Feeling::CHASM;
}

// Java (:109-119).
void TrapMechanism::storeInBundle(spd::Bundle& bundle) const {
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

// Java (:122-132).
void TrapMechanism::restoreFromBundle(spd::Bundle& bundle) {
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

const char* TrapMechanism::javaClassName() const {
	return kName;
}

const messages::MessageClass* TrapMechanism::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Trinket::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* TrapMechanism::messageClass() const {
	return staticMessageClass();
}

bool TrapMechanism::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Trinket::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.trinkets."
	"TrapMechanism",
	TrapMechanism);

}  // namespace

}  // namespace trinkets
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
