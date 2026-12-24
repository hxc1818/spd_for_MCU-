// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.quest.
// Pickaxe (SPN v4.0.3). See Pickaxe.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/Pickaxe.h"

#include <cstring>
#include <string>
#include <utility>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Vulnerable.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/AttackIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/Callback.h"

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

const char* const kSwarmName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Swarm";
const char* const kBeeName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Bee";
const char* const kCrabName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Crab";
const char* const kSpinnerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Spinner";
const char* const kScorpioName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Scorpio";
const char* const kVulnerableName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Vulnerable";

// Static-archive linkage: Vulnerable is attached through Buff::affect<T> with
// its dotted name, which never references its TU; this never-called thunk
// keeps Vulnerable.cpp (and its SPD_REGISTER_CLASS) linked. The volatile read
// in the callback keeps the thunk. RegrowthBomb's kLinkVulnerable pattern.
spd::Ref<actors::buffs::Vulnerable> (*volatile const kLinkVulnerable)() = []() {
	return spd::makeRef<actors::buffs::Vulnerable>();
};

// Java: Dungeon.level instanceof MiningLevel. -fno-rtti: exact-name compare
// (MiningLevel has no subclasses in the Java tree).
bool inMiningLevel() {
	return Dungeon::level != nullptr &&
	       std::strcmp(Dungeon::level->javaClassName(), kMiningLevel) == 0;
}

// Java `ch instanceof X` for the five classes in duelistAbility. -fno-rtti:
// exact-name compare, and none of the five has a subclass in the Java tree
// (the registry has no `X$...` entry either).
bool isOneOf(actors::Char& ch, const char* name) {
	return std::strcmp(ch.javaClassName(), name) == 0;
}

// Java's callback in duelistAbility (:106-133).
class PickaxeHitCallback : public com::watabou::utils::Callback {
public:
	PickaxeHitCallback(spd::Ref<Pickaxe> pickaxe,
	                   spd::Ref<actors::Char> hero,
	                   spd::Ref<actors::Char> enemy)
	    : pickaxe_(std::move(pickaxe)),
	      hero_(std::move(hero)),
	      enemy_(std::move(enemy)) {}

	void call() override {
		actors::hero::Hero* const hero = hero_->asHero();
		if (hero == nullptr) {
			spd::throwJavaException(
				"ClassCastException",
				"Pickaxe::duelistAbility callback: the user is not a Hero");
		}

		int damageBoost = 0;
		if (actors::Char::hasProp(enemy_.get(),
		                         actors::Char::Property::INORGANIC) ||
		    isOneOf(*enemy_, kSwarmName) || isOneOf(*enemy_, kBeeName) ||
		    isOneOf(*enemy_, kCrabName) || isOneOf(*enemy_, kSpinnerName) ||
		    isOneOf(*enemy_, kScorpioName)) {
			// +(8+2*lvl) damage, equivalent to +100% damage.
			damageBoost =
				pickaxe_->augment.damageFactor(8 + 2 * pickaxe_->buffedLvl());
		}
		pickaxe_->beforeAbilityUsed(hero, enemy_.get());
		ui::AttackIndicator::target(enemy_.get());
		if (hero->attack(enemy_.get(), 1.0f, static_cast<float>(damageBoost),
		                 static_cast<float>(actors::Char::INFINITE_ACCURACY))) {
			if (enemy_->isAlive()) {
				(void)kLinkVulnerable;
				actors::buffs::Buff::affect<actors::buffs::Vulnerable>(
					enemy_, kVulnerableName, 3.0f);
			} else {
				weapon::melee::MeleeWeapon::onAbilityKill(hero, enemy_.get());
			}
			watabou::noosa::Sample::instance().play(
				Assets::Sounds::HIT_STRONG);
		}
		actors::buffs::Invisibility::dispel();
		hero->spendAndNext(hero->attackDelay());
		pickaxe_->afterAbilityUsed(hero);
	}

private:
	spd::Ref<Pickaxe> pickaxe_;
	spd::Ref<actors::Char> hero_;
	spd::Ref<actors::Char> enemy_;
};

}  // namespace

// Java (:47-57). image is an unported asset id; tier is real data.
Pickaxe::Pickaxe() {
	image_ = sprites::ItemSpriteSheet::PICKAXE;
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

// Java (:84-122).
void Pickaxe::duelistAbility(actors::hero::Hero* hero, int32_t target) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Pickaxe::duelistAbility: hero is null (Java NPE'd at hero, "
			"Pickaxe.java:92)");
	}
	actors::Char* const enemy = actors::Actor::findChar(target);
	if (enemy == nullptr || enemy == hero || hero->isCharmedBy(*enemy)) {
		// Java: GLog.w(Messages.get(this, "ability_no_target"));
		utils::GLog::w(
			messages::Messages::get(messageClass(), "ability_no_target"));
		return;
	}
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Pickaxe::duelistAbility: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.heroFOV, Pickaxe.java:93)");
	}
	if (target < 0 ||
	    static_cast<size_t>(target) >= Dungeon::level->heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Pickaxe::duelistAbility: heroFOV[%d] is out of range", target);
	}
	if (!Dungeon::level->heroFOV[static_cast<size_t>(target)]) {
		utils::GLog::w(
			messages::Messages::get(messageClass(), "ability_no_target"));
		return;
	}

	hero->belongings.abilityWeapon =
		std::static_pointer_cast<KindOfWeapon>(selfRef());
	if (!hero->canAttack(enemy)) {
		// Java: GLog.w(Messages.get(this, "ability_target_range"));
		utils::GLog::w(
			messages::Messages::get(messageClass(), "ability_target_range"));
		hero->belongings.abilityWeapon = nullptr;
		return;
	}
	hero->belongings.abilityWeapon = nullptr;

	const spd::Ref<actors::Char> heroRef = hero->weak_from_this().lock();
	const spd::Ref<actors::Char> enemyRef = enemy->weak_from_this().lock();
	if (!heroRef || !enemyRef) {
		spd::throwJavaException(
			"IllegalStateException",
			"Pickaxe::duelistAbility: an unmanaged Char (%s) cannot be held "
			"by Java's attack callback; construct it with spd::makeRef",
			!heroRef ? hero->javaClassName() : enemy->javaClassName());
	}
	const spd::Ref<Pickaxe> pickaxe =
		std::static_pointer_cast<Pickaxe>(selfRef());
	if (hero->sprite != nullptr) {
		hero->sprite->attack(
			enemy->pos,
			spd::makeRef<PickaxeHitCallback>(pickaxe, heroRef, enemyRef));
	} else {
		// Headless: the animation is instantaneous, so the callback body runs
		// directly (the MasterThievesArmband convention).
		PickaxeHitCallback(pickaxe, heroRef, enemyRef).call();
	}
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
