// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.quest.
// Pickaxe (SPN v4.0.3). See Pickaxe.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/Pickaxe.h"

#include <cstring>
#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace quest {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.Pickaxe";
const char* const kMiningLevel =
	"com.shatteredpixel.shatteredpixeldungeon.levels.MiningLevel";

// Java: Dungeon.level instanceof MiningLevel. -fno-rtti: exact-name compare
// (MiningLevel has no subclasses in the Java tree).
bool inMiningLevel() {
	return Dungeon::level != nullptr &&
	       std::strcmp(Dungeon::level->javaClassName(), kMiningLevel) == 0;
}

[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

}  // namespace

// Java (:47-57). image is an unported asset id; tier is real data.
Pickaxe::Pickaxe() {
	levelKnown = true;
	unique = true;
	bones = false;
	tier = 2;
}

// Java (:59-62).
int Pickaxe::STRReq(int32_t lvl) {
	return MeleeWeapon::STRReq(lvl) + 2;
}

// Java (:64-72).
spd::ArrayList<spd::String> Pickaxe::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> list = MeleeWeapon::actions(hero);
	if (inMiningLevel()) {
		list.remove(spd::String(AC_DROP));
		list.remove(spd::String(AC_THROW));
	}
	return list;
}

// Java (:74-78). SHADOW of Item's non-virtual method.
bool Pickaxe::keptThroughLostInventory() const {
	return Item::keptThroughLostInventory() || inMiningLevel();
}

// Java (:79-82).
spd::String Pickaxe::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:84-122). LOUD STUB: Hero sprite attack callback, AttackIndicator,
// Sample, belongings.abilityWeapon. Java's `if (target == null) return;` has
// no C++ equivalent: the port's target is a plain int with no null value.
void Pickaxe::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	(void)hero;
	(void)target;
	unportedMethod("Pickaxe::duelistAbility",
	               "the Hero sprite attack callback, AttackIndicator, Sample "
	               "and belongings.abilityWeapon");
}

// Java (:124-128).
spd::String Pickaxe::abilityInfo() {
	const int dmgBoost = 8 + 2 * buffedLvl();
	return messages::Messages::get(
		messageClass(), "ability_desc",
		augment.damageFactor(min() + dmgBoost),
		augment.damageFactor(max() + dmgBoost));
}

// Java (:130-134). Java concatenates int + "-" + int into a String.
spd::String Pickaxe::upgradeAbilityStat(int32_t level) {
	const int dmgBoost = 8 + 2 * level;
	return spd::String(
		std::to_string(augment.damageFactor(min(level) + dmgBoost)) + "-" +
		std::to_string(augment.damageFactor(max(level) + dmgBoost)));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const messages::MessageClass* Pickaxe::staticMessageClass() {
	static const messages::MessageClass kPickaxeClass{
		kName, MeleeWeapon::staticMessageClass()};
	return &kPickaxeClass;
}

const messages::MessageClass* Pickaxe::messageClass() const {
	return staticMessageClass();
}

const char* Pickaxe::javaClassName() const {
	return kName;
}

bool Pickaxe::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       MeleeWeapon::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.Pickaxe", Pickaxe);

}  // namespace

}  // namespace quest
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
