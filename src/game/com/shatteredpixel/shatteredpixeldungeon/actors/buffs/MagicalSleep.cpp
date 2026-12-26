// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// MagicalSleep (SPN v4.0.3), implementation. MagicalSleep.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MagicalSleep.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName = "com.shatteredpixel.shatteredpixeldungeon.actors."
                          "buffs.MagicalSleep";
// Java: target.isImmune(Sleep.class) (:38). The port's immunity entries are
// dotted class names, so the exact Sleep name is the query token.
const char* const kSleep =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Sleep";

// Java: private static final float STEP = 1f; (:34). Private to the class,
// so file-local here like Buff.cpp's private save key.
constexpr float kStep = 1.0f;

}  // namespace

// Java (:36-60).
bool MagicalSleep::attachTo(Char& target) {
	// Java: !target.isImmune(Sleep.class) && super.attachTo(target). The
	// bare class token can only match an exact immunity entry (Char.cpp
	// documents that limitation of the DamageSource form).
	if (target.isImmune(Char::DamageSource(kSleep))) {
		return false;
	}
	if (!Buff::attachTo(target)) {
		return false;
	}

	target.paralysed++;

	if (target.alignment == Char::Alignment::ALLY) {
		if (target.HP == target.HT) {
			if (target.asHero() != nullptr) {
				utils::GLog::i(
					messages::Messages::get(messageClass(), "toohealthy"));
			}
			detach();
			return true;
		}
		if (target.asHero() != nullptr) {
			utils::GLog::i(
				messages::Messages::get(messageClass(), "fallasleep"));
		}
	}

	// Java: if (target instanceof Mob) ((Mob) target).state = SLEEPING;
	if (target.asHero() == nullptr) {
		mobs::Mob* const mob = static_cast<mobs::Mob*>(&target);
		mob->state = mob->SLEEPING;
	}

	return true;
}

// Java (:62-78).
bool MagicalSleep::act() {
	// Java: target instanceof Mob && state != SLEEPING.
	if (target->asHero() == nullptr) {
		mobs::Mob* const mob = static_cast<mobs::Mob*>(target);
		if (mob->state != mob->SLEEPING) {
			detach();
			return true;
		}
	}

	if (target->alignment == Char::Alignment::ALLY) {
		target->HP = spd::Math::min(target->HP + 1, target->HT);
		if (hero::Hero* const hero = target->asHero()) {
			hero->resting = true;
		}
		if (target->HP == target->HT) {
			if (target->asHero() != nullptr) {
				utils::GLog::p(
					messages::Messages::get(messageClass(), "wakeup"));
			}
			detach();
		}
	}

	spend(kStep);
	return true;
}

// Java (:80-91): release the paralysis count first, then the hero/mob state,
// then the base detach (which owns the null-target NPE).
void MagicalSleep::detach() {
	if (target == nullptr) {
		Buff::detach();
		return;
	}
	if (target->paralysed > 0) {
		target->paralysed--;
	}
	if (hero::Hero* const hero = target->asHero()) {
		hero->resting = false;
	} else {
		mobs::Mob* const mob = static_cast<mobs::Mob*>(target);
		if (target->alignment == Char::Alignment::ALLY &&
		    mob->state == mob->SLEEPING) {
			mob->state = mob->WANDERING;
		}
	}
	Buff::detach();
}

// Java (:93-96).
int32_t MagicalSleep::icon() {
	return ui::BuffIndicator::MAGIC_SLEEP;
}

// Java (:98-104): only the visual removal is left, and CharSprite is
// unported. Headless (null sprite) nothing can happen; a real sprite refuses.
void MagicalSleep::fx(bool on) {
	if (target == nullptr || target->sprite == nullptr) {
		return;
	}
	if (!on && target->paralysed <= 1) {
		target->sprite->remove(sprites::CharSprite::State::PARALYSED);
	}
}

const char* MagicalSleep::javaClassName() const {
	return kName;
}

bool MagicalSleep::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* MagicalSleep::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicalSleep",
	MagicalSleep);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
