// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Preparation (SPN v4.0.3), implementation. Preparation.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Preparation.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Preparation";

// Java's private save key (:219).
const char* const TURNS = "turnsInvis";

// Java reads Dungeon.hero.pointsInTalent unconditionally; a null hero is its
// NPE and refuses loudly here.
void requireHero() {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Preparation: Dungeon.hero is null (Java NPE'd at "
			"hero.pointsInTalent, Preparation.java:73/90)");
	}
}

int32_t levelIndex(Preparation::AttackLevel level) {
	return static_cast<int32_t>(level);
}

}  // namespace

// ---------------------------------------------------------------------------
// AttackLevel (:62-126).
// ---------------------------------------------------------------------------

// Java: the enum constructor's fields (:63-67).
int32_t Preparation::turnsReq(AttackLevel level) {
	static const int32_t kTurns[ATTACK_LEVEL_COUNT] = {1, 3, 5, 9};
	return kTurns[static_cast<size_t>(levelIndex(level))];
}

float Preparation::baseDmgBonus(AttackLevel level) {
	static const float kBonus[ATTACK_LEVEL_COUNT] = {0.10f, 0.20f, 0.35f,
	                                                0.50f};
	return kBonus[static_cast<size_t>(levelIndex(level))];
}

int32_t Preparation::damageRolls(AttackLevel level) {
	static const int32_t kRolls[ATTACK_LEVEL_COUNT] = {1, 1, 2, 3};
	return kRolls[static_cast<size_t>(levelIndex(level))];
}

// Java: KOThreshold() (:75-77). 1st index is prep level, 2nd is talent level.
float Preparation::koThreshold(AttackLevel level) {
	static const float kThresholds[ATTACK_LEVEL_COUNT][4] = {
		{0.03f, 0.04f, 0.05f, 0.06f},
		{0.10f, 0.13f, 0.17f, 0.20f},
		{0.20f, 0.27f, 0.33f, 0.40f},
		{0.50f, 0.67f, 0.83f, 1.00f},
	};
	requireHero();
	const int32_t talent =
		Dungeon::hero->pointsInTalent(hero::Talent::ENHANCED_LETHALITY);
	return kThresholds[static_cast<size_t>(levelIndex(level))]
	                   [static_cast<size_t>(talent)];
}

// Java: blinkDistance() (:92-94).
int32_t Preparation::blinkDistance(AttackLevel level) {
	static const int32_t kRanges[ATTACK_LEVEL_COUNT][4] = {
		{1, 1, 2, 2},
		{2, 3, 4, 5},
		{3, 4, 6, 7},
		{4, 6, 8, 10},
	};
	requireHero();
	const int32_t talent =
		Dungeon::hero->pointsInTalent(hero::Talent::ASSASSINS_REACH);
	return kRanges[static_cast<size_t>(levelIndex(level))]
	              [static_cast<size_t>(talent)];
}

// Java: canKO(Char defender) (:96-103).
bool Preparation::canKO(AttackLevel level, Char& defender) {
	const float threshold = koThreshold(level);
	if (defender.properties().contains(Char::Property::MINIBOSS) ||
	    defender.properties().contains(Char::Property::BOSS)) {
		return (static_cast<float>(defender.HP) /
		        static_cast<float>(defender.HT)) < (threshold / 5.0f);
	} else {
		return (static_cast<float>(defender.HP) /
		        static_cast<float>(defender.HT)) < threshold;
	}
}

// Java: damageRoll(Char attacker) (:105-113): best of `damageRolls` rolls,
// scaled by the tier's bonus.
int32_t Preparation::damageRoll(AttackLevel level, Char& attacker) {
	int32_t dmg = attacker.damageRoll();
	const int32_t rolls = damageRolls(level);
	for (int32_t i = 1; i < rolls; i++) {
		const int32_t newDmg = attacker.damageRoll();
		if (newDmg > dmg) {
			dmg = newDmg;
		}
	}
	return spd::Math::round(static_cast<float>(dmg) *
	                        (1.0f + baseDmgBonus(level)));
}

// Java: getLvl(int turnsInvis) (:115-125): highest tier whose requirement is
// met, LVL_1 otherwise.
Preparation::AttackLevel Preparation::getLvl(int32_t turnsInvis) {
	AttackLevel result = AttackLevel::LVL_1;
	for (int32_t i = ATTACK_LEVEL_COUNT - 1; i >= 0; i--) {
		const AttackLevel level = static_cast<AttackLevel>(i);
		if (turnsInvis >= turnsReq(level)) {
			result = level;
			break;
		}
	}
	return result;
}

// ---------------------------------------------------------------------------
// The buff (:128-336).
// ---------------------------------------------------------------------------

// Java's instance initializer (:55-59).
Preparation::Preparation() {
	actPriority_ = BUFF_PRIO - 1;
	type = buffType::POSITIVE;
}

// Java (:133-144).
bool Preparation::act() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Preparation::act: target is null (Java NPE'd at target.invisible, "
			"Preparation.java:134)");
	}
	if (target->invisible > 0) {
		turnsInvis++;
		// Java evaluates blinkDistance() first, then compares to the hero.
		const int32_t blink = blinkDistance(getLvl(turnsInvis));
		if (blink > 0 && Dungeon::hero != nullptr &&
		    target == Dungeon::hero.get()) {
			// Java: ActionIndicator.setAction(this); -- unported UI.
		}
		spend(TICK);
	} else {
		detach();
	}
	return true;
}

// Java (:146-150).
void Preparation::detach() {
	Buff::detach();
	// Java: ActionIndicator.clearAction(this); -- unported UI.
}

// Java (:152-154).
int32_t Preparation::attackLevel() const {
	return levelIndex(getLvl(turnsInvis)) + 1;
}

// Java (:156-158).
int32_t Preparation::damageRoll(Char& attacker) {
	return Preparation::damageRoll(getLvl(turnsInvis), attacker);
}

// Java (:160-162): target.getClass() is the target's own binary name.
bool Preparation::canKO(Char& defender) {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Preparation::canKO: target is null (Java NPE'd at "
			"target.getClass(), Preparation.java:161)");
	}
	return !defender.isInvulnerable(target->javaClassName()) &&
	       Preparation::canKO(getLvl(turnsInvis), defender);
}

// Java (:164-186): BuffIndicator.PREPARATION (42) is not in the ported
// constants, and ui/BuffIndicator.h is read-only in this wave.
int32_t Preparation::icon() {
	return ui::BuffIndicator::NONE;
}

// Java (:167-186).
void Preparation::tintIcon(watabou::noosa::Image& icon) {
	switch (getLvl(turnsInvis)) {
	case AttackLevel::LVL_1:
		icon.hardlight(0.0f, 1.0f, 0.0f);
		break;
	case AttackLevel::LVL_2:
		icon.hardlight(1.0f, 1.0f, 0.0f);
		break;
	case AttackLevel::LVL_3:
		icon.hardlight(1.0f, 0.6f, 0.0f);
		break;
	case AttackLevel::LVL_4:
		icon.hardlight(1.0f, 0.0f, 0.0f);
		break;
	}
}

// Java (:188-217).
spd::String Preparation::desc() {
	spd::String desc = messages::Messages::get(messageClass(), "desc");

	const AttackLevel lvl = getLvl(turnsInvis);
	const float threshold = koThreshold(lvl);

	desc = desc + "\n\n" +
	       messages::Messages::get(
	           messageClass(), "desc_dmg",
	           spd::Math::toInt(baseDmgBonus(lvl) * 100.0f),
	           spd::Math::toInt(threshold * 100.0f),
	           spd::Math::toInt(threshold * 20.0f));

	if (damageRolls(lvl) > 1) {
		desc = desc + " " +
		       messages::Messages::get(messageClass(), "desc_dmg_likely");
	}

	const int32_t blink = blinkDistance(lvl);
	if (blink > 0) {
		desc = desc + "\n\n" +
		       messages::Messages::get(messageClass(), "desc_blink", blink);
	}

	desc = desc + "\n\n" +
	       messages::Messages::get(messageClass(), "desc_invis_time",
	                               turnsInvis);

	if (levelIndex(lvl) != ATTACK_LEVEL_COUNT - 1) {
		const AttackLevel next = static_cast<AttackLevel>(levelIndex(lvl) + 1);
		desc = desc + "\n" +
		       messages::Messages::get(messageClass(), "desc_invis_next",
		                               turnsReq(next));
	}

	return desc;
}

// Java (:234-250).
void Preparation::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putInt(TURNS, turnsInvis);
}

void Preparation::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	turnsInvis = bundle.getInt(TURNS);
	// Java: ActionIndicator.setAction(this); -- unported UI.
}

// Java (:252-255).
spd::String Preparation::actionName() {
	return messages::Messages::get(messageClass(), "action_name");
}

// Java (:280-283).
int32_t Preparation::indicatorColor() {
	return 0x444444;
}

const char* Preparation::javaClassName() const {
	return kName;
}

bool Preparation::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Preparation::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Preparation",
	Preparation);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
