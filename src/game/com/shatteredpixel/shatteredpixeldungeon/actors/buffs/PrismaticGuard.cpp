// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// PrismaticGuard (SPN v4.0.3), implementation. The header owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/PrismaticGuard.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/cleric/PowerOfMany.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/PrismaticImage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Regeneration.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

using PathFinder = spd::game::com::watabou::utils::PathFinder;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.PrismaticGuard";
const char* const kPrismaticImage = "com.shatteredpixel.shatteredpixeldungeon."
                                   "actors.mobs.npcs.PrismaticImage";
const char* const kPowerBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"PowerOfMany$PowerBuff";

// Java's private save keys (:162-163).
const char* const HEALTH = "hp";
const char* const POWER_TURNS = "power_turns";

// Java dereferences Dungeon.level unconditionally; the port refuses loudly.
levels::Level& requireLevel() {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"PrismaticGuard: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level, PrismaticGuard.java:61)");
	}
	return *Dungeon::level;
}

}  // namespace

// Java's instance initializer (:41-43).
PrismaticGuard::PrismaticGuard() {
	type = buffType::POSITIVE;
}

// Java (:47-104).
bool PrismaticGuard::act() {
	hero::Hero* const hero = target == nullptr ? nullptr : target->asHero();
	if (hero == nullptr) {
		// Java: Hero hero = (Hero)target; -- a ClassCastException for any
		// other target.
		spd::throwJavaException(
			"ClassCastException",
			"PrismaticGuard::act: target is not a Hero (Java cast at "
			"PrismaticGuard.java:49)");
	}
	levels::Level& level = requireLevel();

	spd::Ref<mobs::Mob> closest;
	const int32_t v = hero->visibleEnemies();
	for (int32_t i = 0; i < v; i++) {
		const spd::Ref<mobs::Mob> mob = hero->visibleEnemy(i);
		if (mob->isAlive() && !mob->isInvulnerable(kPrismaticImage) &&
		    mob->state != mob->PASSIVE && mob->state != mob->WANDERING &&
		    mob->state != mob->SLEEPING &&
		    !hero->mindVisionEnemies.contains(mob) &&
		    (closest == nullptr ||
		     level.distance(hero->pos, mob->pos) <
		         level.distance(hero->pos, closest->pos))) {
			closest = mob;
		}
	}

	if (closest != nullptr && level.distance(hero->pos, closest->pos) < 5) {
		// spawn guardian
		int32_t bestPos = -1;
		for (size_t i = 0; i < PathFinder::NEIGHBOURS8.size(); i++) {
			const int32_t p = hero->pos + PathFinder::NEIGHBOURS8[i];
			if (Actor::findChar(p) == nullptr && level.passable[p]) {
				if (bestPos == -1 ||
				    level.trueDistance(p, closest->pos) <
				        level.trueDistance(bestPos, closest->pos)) {
					bestPos = p;
				}
			}
		}
		if (bestPos != -1) {
			// Java (:78-87): new PrismaticImage().duplicate(hero, (int)
			// Math.floor(HP)); if (powerOfManyTurns > 0) Buff.affect(pris,
			// PowerOfMany.PowerBuff.class, powerOfManyTurns); pris.state =
			// pris.HUNTING; GameScene.add(pris, 1);
			// ScrollOfTeleportation.appear(pris, bestPos); detach();
			const spd::Ref<mobs::npcs::PrismaticImage> pris =
				spd::makeRef<mobs::npcs::PrismaticImage>();
			pris->duplicate(*hero,
			                spd::Math::toInt(spd::Math::floor(HP)));
			if (powerOfManyTurns > 0) {
				Buff::affect<hero::abilities::cleric::PowerBuff>(
					pris, kPowerBuffName, powerOfManyTurns);
			}
			pris->state = pris->HUNTING;
			scenes::GameScene::add(
				std::static_pointer_cast<mobs::Mob>(pris), 1.0f);
			items::scrolls::ScrollOfTeleportation::appear(*pris, bestPos);
			detach();
		} else {
			spend(TICK);
		}
	} else {
		spend(TICK);
	}

	if (HP < static_cast<float>(maxHP()) && Regeneration::regenOn()) {
		HP += 0.1f;
	}
	if (powerOfManyTurns > 0) {
		powerOfManyTurns--;
		if (powerOfManyTurns <= 0) {
			powerOfManyTurns = 0;
			// Java: BuffIndicator.refreshHero(); -- UI only.
		}
	}

	return true;
}

// Java (:108-111).
void PrismaticGuard::set(int32_t hp) {
	HP = static_cast<float>(hp);
	powerOfManyTurns = 0.0f;
}

// Java (:114-121).
void PrismaticGuard::set(mobs::npcs::PrismaticImage& img) {
	HP = static_cast<float>(img.HP);
	const spd::Ref<Buff> powerBuff = img.buff(kPowerBuffName);
	if (powerBuff != nullptr) {
		powerOfManyTurns = powerBuff->cooldown() + 1.0f;
	} else {
		powerOfManyTurns = 0.0f;
	}
}

// Java (:125-127): the cast is Java's (Hero)target.
int32_t PrismaticGuard::maxHP() {
	hero::Hero* const hero = target == nullptr ? nullptr : target->asHero();
	if (hero == nullptr) {
		spd::throwJavaException(
			"ClassCastException",
			"PrismaticGuard::maxHP: target is not a Hero (Java cast at "
			"PrismaticGuard.java:126)");
	}
	return maxHP(*hero);
}

// Java (:129-131): 10 + (int)Math.floor(hero.lvl * 2.5f) -- half of the
// hero's HP.
int32_t PrismaticGuard::maxHP(hero::Hero& hero) {
	return 10 + spd::Math::toInt(spd::Math::floor(
	               static_cast<float>(hero.lvl) * 2.5f));
}

// Java (:133-135).
bool PrismaticGuard::isEmpowered() {
	return powerOfManyTurns > 0;
}

// Java (:137-140).
int32_t PrismaticGuard::icon() {
	return ui::BuffIndicator::ARMOR;
}

// Java (:142-148).
void PrismaticGuard::tintIcon(watabou::noosa::Image& icon) {
	if (isEmpowered()) {
		icon.hardlight(3.0f, 3.0f, 2.0f);
	} else {
		icon.hardlight(1.0f, 1.0f, 2.0f);
	}
}

// Java (:150-153).
float PrismaticGuard::iconFadePercent() {
	return 1.0f - HP / static_cast<float>(maxHP());
}

// Java (:155-158).
spd::String PrismaticGuard::iconTextDisplay() {
	return spd::String(std::to_string(spd::Math::toInt(HP)));
}

// Java (:160-167).
spd::String PrismaticGuard::desc() {
	spd::String desc = messages::Messages::get(
		messageClass(), "desc", spd::Math::toInt(HP), maxHP());
	if (isEmpowered()) {
		desc = desc + "\n\n" +
		       messages::Messages::get(messageClass(), "desc_many",
		                               spd::Math::toInt(powerOfManyTurns));
	}
	return desc;
}

// Java (:169-184).
void PrismaticGuard::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putFloat(HEALTH, HP);
	bundle.putFloat(POWER_TURNS, powerOfManyTurns);
}

void PrismaticGuard::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	HP = bundle.getFloat(HEALTH);
	powerOfManyTurns = bundle.getFloat(POWER_TURNS);
}

const char* PrismaticGuard::javaClassName() const {
	return kName;
}

bool PrismaticGuard::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* PrismaticGuard::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.PrismaticGuard",
	PrismaticGuard);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
