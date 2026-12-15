// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Momentum (SPN v4.0.3), implementation. Momentum.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Momentum.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/utils/GameMath.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

using GameMath = spd::game::com::watabou::utils::GameMath;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Momentum";

// Java's private save keys (:201-203).
const char* const STACKS = "stacks";
const char* const FREERUN_TURNS = "freerun_turns";
const char* const FREERUN_CD = "freerun_CD";

// Java reads Dungeon.hero.pointsInTalent unconditionally; a null hero is its
// NPE and refuses loudly here.
int32_t heroTalent(hero::Talent talent) {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Momentum: Dungeon.hero is null (Java NPE'd at "
			"hero.pointsInTalent, Momentum.java:62/76/121/124)");
	}
	return Dungeon::hero->pointsInTalent(talent);
}

}  // namespace

// Java's instance initializer (:40-46).
Momentum::Momentum() {
	type = buffType::POSITIVE;
	actPriority_ = HERO_PRIO + 1;
}

// Java (:49-53).
void Momentum::detach() {
	Buff::detach();
	// Java: ActionIndicator.clearAction(this); -- unported UI.
}

// Java (:55-89).
bool Momentum::act() {
	if (freerunCooldown > 0) {
		freerunCooldown--;
	}

	if (freerunCooldown == 0 && !freerunning() && target->invisible > 0 &&
	    heroTalent(hero::Talent::SPEEDY_STEALTH) >= 1) {
		momentumStacks = spd::Math::min(momentumStacks + 2, 10);
		movedLastTurn = true;
		// ActionIndicator.setAction(this); BuffIndicator.refreshHero();
		// -- unported UI.
	}

	if (freerunTurns > 0) {
		if (target->invisible == 0 ||
		    heroTalent(hero::Talent::SPEEDY_STEALTH) < 2) {
			freerunTurns--;
		}
	} else if (!movedLastTurn) {
		momentumStacks = spd::Math::toInt(GameMath::gate(
			0.0f, static_cast<float>(momentumStacks - 1),
			static_cast<float>(spd::Math::round(
				static_cast<float>(momentumStacks) * 0.667f))));
		if (momentumStacks <= 0) {
			// ActionIndicator.clearAction(this);
			// BuffIndicator.refreshHero(); -- unported UI.
		} else {
			// ActionIndicator.refresh(); -- unported UI.
		}
	}
	movedLastTurn = false;

	spend(TICK);
	return true;
}

// Java (:91-100).
void Momentum::gainStack() {
	movedLastTurn = true;
	if (freerunCooldown <= 0 && !freerunning()) {
		postpone(target->cooldown() + (1.0f / target->speed()));
		momentumStacks = spd::Math::min(momentumStacks + 1, 10);
		// ActionIndicator.setAction(this); BuffIndicator.refreshHero();
		// -- unported UI.
	}
}

// Java (:102-104).
bool Momentum::freerunning() {
	return freerunTurns > 0;
}

// Java (:106-115).
float Momentum::speedMultiplier() {
	if (freerunning()) {
		return 2.0f;
	} else if (target->invisible > 0 &&
	           heroTalent(hero::Talent::SPEEDY_STEALTH) == 3) {
		return 2.0f;
	} else {
		return 1.0f;
	}
}

// Java (:117-125).
int32_t Momentum::evasionBonus(int32_t heroLvl, int32_t excessArmorStr) {
	if (freerunTurns > 0) {
		return heroLvl / 2 +
		       excessArmorStr * heroTalent(hero::Talent::EVASIVE_ARMOR);
	} else {
		return 0;
	}
}

// Java (:127-134): BuffIndicator.MOMENTUM (51) is not in the ported
// constants, and ui/BuffIndicator.h is read-only in this wave.
int32_t Momentum::icon() {
	if (momentumStacks > 0 || freerunCooldown > 0) {
		return ui::BuffIndicator::NONE;
	} else {
		return ui::BuffIndicator::NONE;
	}
}

// Java (:136-143).
void Momentum::tintIcon(watabou::noosa::Image& icon) {
	if (freerunCooldown == 0 || freerunTurns > 0) {
		icon.hardlight(1.0f, 1.0f, 0.0f);
	} else {
		icon.hardlight(0.5f, 0.5f, 1.0f);
	}
}

// Java (:145-154).
float Momentum::iconFadePercent() {
	if (freerunTurns > 0) {
		return static_cast<float>(20 - freerunTurns) / 20.0f;
	} else if (freerunCooldown > 0) {
		return static_cast<float>(freerunCooldown) / 30.0f;
	} else {
		return 0.0f;
	}
}

// Java (:156-166).
spd::String Momentum::iconTextDisplay() {
	if (freerunTurns > 0) {
		return spd::String(std::to_string(freerunTurns));
	} else if (freerunCooldown > 0) {
		return spd::String(std::to_string(freerunCooldown));
	} else {
		return spd::String("");
	}
}

// Java (:168-179).
spd::String Momentum::name() {
	if (freerunTurns > 0) {
		return messages::Messages::get(messageClass(), "running");
	} else if (freerunCooldown > 0) {
		return messages::Messages::get(messageClass(), "resting");
	} else {
		return messages::Messages::get(messageClass(), "momentum");
	}
}

// Java (:181-199).
spd::String Momentum::desc() {
	if (freerunTurns > 0) {
		return messages::Messages::get(messageClass(), "running_desc",
		                               freerunTurns);
	} else if (freerunCooldown > 0) {
		return messages::Messages::get(messageClass(), "resting_desc",
		                               freerunCooldown);
	} else {
		return messages::Messages::get(messageClass(), "momentum_desc",
		                               momentumStacks);
	}
}

// Java (:201-227).
void Momentum::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putInt(STACKS, momentumStacks);
	bundle.putInt(FREERUN_TURNS, freerunTurns);
	bundle.putInt(FREERUN_CD, freerunCooldown);
}

void Momentum::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	momentumStacks = bundle.getInt(STACKS);
	freerunTurns = bundle.getInt(FREERUN_TURNS);
	freerunCooldown = bundle.getInt(FREERUN_CD);
	if (momentumStacks > 0 && freerunTurns <= 0) {
		// Java: ActionIndicator.setAction(this); -- unported UI.
	}
	movedLastTurn = false;
}

// Java (:229-232).
spd::String Momentum::actionName() {
	return messages::Messages::get(messageClass(), "action_name");
}

// Java (:257-259).
int32_t Momentum::indicatorColor() {
	return 0x444444;
}

// Java (:261-273): the three state changes are real; the sound, the Speck
// emitter and SpellSprite are audio/visual only.
void Momentum::doAction() {
	freerunTurns = 2 * momentumStacks;
	// cooldown is functionally 10+2*stacks when the active effect ends
	freerunCooldown = 10 + 4 * momentumStacks;
	momentumStacks = 0;
	// BuffIndicator.refreshHero(); ActionIndicator.clearAction(this);
	// -- unported UI.
}

const char* Momentum::javaClassName() const {
	return kName;
}

bool Momentum::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Momentum::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Momentum",
	Momentum);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
