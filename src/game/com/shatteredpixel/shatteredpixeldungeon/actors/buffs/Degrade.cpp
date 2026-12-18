// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Degrade (SPN v4.0.3), implementation. Degrade.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Degrade.h"

#include <cstring>

#include "compat/Bundle.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Degrade";

}  // namespace

// Java's instance initializer (:34-37).
Degrade::Degrade() {
	type = buffType::NEGATIVE;
	announced = true;
}

// Java: @Override public boolean attachTo(Char target) (:39-47)
//   if (super.attachTo(target)){
//       Item.updateQuickslot();
//       if (target == Dungeon.hero) ((Hero) target).updateHT(false);
//       return true;
//   }
//   return false;
//
// The parameter deliberately keeps Java's name and shadows the member
// `target`; the comparison is Java's parameter-vs-Dungeon.hero. The (Hero)
// cast is safe exactly because the pointer comparison proved it.
bool Degrade::attachTo(Char& target) {
	if (FlavourBuff::attachTo(target)) {
		// Item.updateQuickslot() is real (Wave 51): it flags the GameScene
		// item-display refresh.
		items::Item::updateQuickslot();
		if (&target == Dungeon::hero.get()) {
			static_cast<hero::Hero&>(target).updateHT(false);
		}
		return true;
	}
	return false;
}

// Java: @Override public void detach() (:49-54)
//   super.detach();
//   if (target == Dungeon.hero) ((Hero) target).updateHT(false);
//   Item.updateQuickslot();
void Degrade::detach() {
	FlavourBuff::detach();
	if (target == Dungeon::hero.get()) {
		static_cast<hero::Hero&>(*target).updateHT(false);
	}
	items::Item::updateQuickslot();
}

// Java: public static int reduceLevel( int level ) (:56-68)
//   if (level <= 0){
//       //zero or negative levels are unaffected
//       return level;
//   } else {
//       //Otherwise returns the rounded result of sqrt(2*(lvl-1)) + 1
//       return (int)Math.round(Math.sqrt(2*(level-1)) + 1);
//   }
int32_t Degrade::reduceLevel(int32_t level) {
	if (level <= 0) {
		return level;
	}
	// Java's `2*(level-1)` is int arithmetic and wraps on overflow. The
	// unsigned intermediate reproduces that wrap without C++'s signed-
	// overflow UB.
	const int32_t span = static_cast<int32_t>(
		(static_cast<uint32_t>(level) - 1u) * 2u);
	if (span < 0) {
		// Math.sqrt of a negative is NaN and Math.round(NaN) is 0 in Java;
		// only reachable for levels near Integer.MAX_VALUE.
		return 0;
	}
	// Math.sqrt widens the int to double; Math.round(double) returns long
	// and the (int) cast narrows it, which static_cast spells.
	return static_cast<int32_t>(
		Math::round(Math::sqrt(static_cast<double>(span)) + 1.0));
}

// Java: @Override public int icon() (:70-73)
int32_t Degrade::icon() {
	return ui::BuffIndicator::DEGRADE;
}

// Java: @Override public float iconFadePercent() (:75-78)
//   return (DURATION - visualcooldown())/DURATION;
float Degrade::iconFadePercent() {
	return (DURATION - visualcooldown()) / DURATION;
}

const char* Degrade::javaClassName() const {
	return kName;
}

bool Degrade::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Degrade::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Degrade", Degrade);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
