// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// AllyBuff (SPN v4.0.3), implementation. AllyBuff.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AllyBuff.h"

#include <cstring>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AllyBuff";
const char* const kPinCushion =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.PinCushion";

}  // namespace

// Java's instance initializer (:36-38).
AllyBuff::AllyBuff() {
	revivePersists = true;
}

// Java (:41-54): super first, then the alignment change (a refused attach
// leaves the target untouched), then PinCushion's detach.
bool AllyBuff::attachTo(Char& target) {
	if (Buff::attachTo(target)) {
		target.alignment = Char::Alignment::ALLY;
		if (target.buff(kPinCushion) != nullptr) {
			spd::throwJavaException(
				"UnsupportedOperationException",
				"AllyBuff::attachTo(): PinCushion is attached and unported "
				"(AllyBuff.java:48-50)");
		}
		return true;
	}
	return false;
}

// Java: public static void affectAndLoot(Mob enemy, Hero hero,
// Class<?extends AllyBuff> buffCls) (:58-77) -- LOUD REFUSAL: every statement
// after the attach reads unported state (loot, Badges, Bestiary, Ascension,
// Hero exp, MonkEnergy).
void AllyBuff::affectAndLoot(mobs::Mob& enemy, hero::Hero& hero,
                             const char* buffCls) {
	(void)enemy;
	(void)hero;
	(void)buffCls;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"AllyBuff::affectAndLoot() is not implemented yet: it needs "
		"Mob::rollToDropLoot, Badges, Bestiary, AscensionChallenge, "
		"Hero::earnExp and MonkEnergy (AllyBuff.java:58-77), none of which "
		"is ported");
}

const char* AllyBuff::javaClassName() const {
	return kName;
}

bool AllyBuff::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* AllyBuff::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            Buff::messageClass()};
	return &kChain;
}

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
