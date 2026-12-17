// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// AllyBuff (SPN v4.0.3), implementation. AllyBuff.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AllyBuff.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AscensionChallenge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MonkEnergy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Bestiary.h"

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
const char* const kMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mimic";
const char* const kGoldenMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GoldenMimic";
const char* const kCrystalMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalMimic";
const char* const kMonkEnergy =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy";

// Java: enemy instanceof Mimic. -fno-rtti has no class hierarchy metadata, so
// this is the exact-name compare against every ported Mimic class (the
// hasJavaClass convention, Frost.cpp).
bool isMimic(const Char& ch) {
	const char* const name = ch.javaClassName();
	return std::strcmp(name, kMimic) == 0 ||
	       std::strcmp(name, kGoldenMimic) == 0 ||
	       std::strcmp(name, kCrystalMimic) == 0;
}

// Buff::affect takes a Ref<Char> because Char is Ref-owned. A char without a
// shared owner cannot yield one (shared_from_this would hit bad_weak_ptr and
// terminate), so refuse first -- the Shaman.cpp convention.
spd::Ref<Char> refOf(Char& ch, const char* where) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner, so Buff cannot take a Ref<Char>",
			where, ch.javaClassName());
	}
	return ch.shared_from_this();
}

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
		const spd::Ref<Buff> pinCushion = target.buff(kPinCushion);
		if (pinCushion != nullptr) {
			pinCushion->detach();
		}
		return true;
	}
	return false;
}

// Java (:56-83): apply the ally buff, and if it attached to what was an enemy,
// grant that enemy's death rewards (loot, statistics, bestiary, exp, monk
// energy) as if it had died.
//
// PORTED: every gameplay statement. The one visual line (the floating "+exp"
// over the hero, :74-76) is skipped: the sprite layer is unported.
void AllyBuff::affectAndLoot(mobs::Mob& enemy, hero::Hero& hero,
                             const char* buffCls) {
	const bool wasEnemy =
		enemy.alignment == Char::Alignment::ENEMY || isMimic(enemy);

	// Java: Buff.affect(enemy, buffCls); -- the runtime-class factory.
	Buff::affect<Buff>(refOf(enemy, "AllyBuff::affectAndLoot"), buffCls);

	if (enemy.buff(buffCls) != nullptr && wasEnemy) {
		enemy.rollToDropLoot();

		Statistics::enemiesSlain++;
		Badges::validateMonstersSlain();
		Statistics::qualifiedForNoKilling = false;
		const spd::Class* const enemyClass =
			spd::findClass(enemy.javaClassName());
		journal::Bestiary::setSeen(enemyClass);
		journal::Bestiary::countEncounter(enemyClass);

		AscensionChallenge::processEnemyKill(enemy);

		const int32_t exp = hero.lvl <= enemy.maxLvl ? enemy.EXP : 0;
		// Java: if (exp > 0) hero.sprite.showStatusWithIcon(...) -- the
		// floating exp text is a sprite effect (unported).
		hero.earnExp(exp, enemy.javaClassName());

		if (hero.subClass == hero::HeroSubClass::MONK) {
			// Java: Buff.affect(hero, MonkEnergy.class).gainEnergy(enemy);
			Buff::affect<MonkEnergy>(refOf(hero, "AllyBuff::affectAndLoot"),
			                        kMonkEnergy)
				->gainEnergy(enemy);
		}
	}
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
