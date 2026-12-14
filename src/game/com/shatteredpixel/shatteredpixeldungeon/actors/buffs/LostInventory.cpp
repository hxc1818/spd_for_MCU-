// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// LostInventory (SPN v4.0.3), implementation. LostInventory.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LostInventory.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LostInventory";
const char* const kHero =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";

bool isHero(const Char& ch) {
	return std::strcmp(ch.javaClassName(), kHero) == 0;
}

}  // namespace

// Java's instance initializer (:30-32).
LostInventory::LostInventory() {
	type = buffType::NEGATIVE;
}

// Java (:34-44): only the hero has belongings to hide. Java's
// `belongings != null` is always true in the port (a value member).
bool LostInventory::attachTo(Char& target) {
	if (!Buff::attachTo(target)) {
		return false;
	}
	if (isHero(target)) {
		static_cast<hero::Hero&>(target).belongings.lostInventory(true);
	}
	return true;
}

// Java (:46-52): clear the flag even if the target is no longer a hero (it
// always is, but the Java code does not test before the cast inside the if).
void LostInventory::detach() {
	Buff::detach();
	if (target != nullptr && isHero(*target)) {
		static_cast<hero::Hero*>(target)->belongings.lostInventory(false);
	}
}

// Java (:54-57).
int32_t LostInventory::icon() {
	return ui::BuffIndicator::NOINV;
}

const char* LostInventory::javaClassName() const {
	return kName;
}

bool LostInventory::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* LostInventory::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LostInventory",
	LostInventory);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
