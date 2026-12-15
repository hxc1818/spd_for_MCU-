// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Berserk (SPN v4.0.3), implementation. Berserk.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Berserk.h"

#include <cmath>
#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/HoldFast.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Regeneration.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/BrokenSeal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/utils/GameMath.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

using GameMath = spd::game::com::watabou::utils::GameMath;
using Random = spd::game::com::watabou::utils::Random;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Berserk";
const char* const kWarriorShield =
	"com.shatteredpixel.shatteredpixeldungeon.items.BrokenSeal$WarriorShield";

// Java's private save keys (:78-82).
const char* const STATE = "state";
const char* const LEVEL_RECOVERY = "levelrecovery";
const char* const TURN_RECOVERY = "turn_recovery";
const char* const POWER = "power";
const char* const POWER_BUFFER = "power_buffer";

// Java's (Hero)target casts; a non-Hero is Java's ClassCastException.
hero::Hero& requireHero(Char* target, const char* where) {
	if (target == nullptr || target->asHero() == nullptr) {
		spd::throwJavaException(
			"ClassCastException",
			"Berserk::%s: target is not a Hero (Java cast at Berserk.java)",
			where);
	}
	return *target->asHero();
}

// Dungeon.hero's talent points, refusing like Java's NPE when no hero exists.
int32_t dungeonHeroTalent(hero::Talent talent) {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Berserk: Dungeon.hero is null (Java NPE'd at "
			"hero.pointsInTalent, Berserk.java:347)");
	}
	return Dungeon::hero->pointsInTalent(talent);
}

}  // namespace

// Java: State.values() names, declaration order (:64-66).
const char* const Berserk::STATE_NAMES[3] = {"NORMAL", "BERSERK",
                                            "RECOVERING"};

// Java's instance initializer (:47-53).
Berserk::Berserk() {
	type = buffType::POSITIVE;
	detachesAtZero = false;
	// other shielding buffs are always consumed first
	shieldUsePriority = -1;
}

// Java (:79-107).
void Berserk::storeInBundle(spd::Bundle& bundle) const {
	ShieldBuff::storeInBundle(bundle);
	bundle.putEnum(STATE, STATE_NAMES, static_cast<int>(state));
	bundle.putFloat(POWER, power);
	bundle.putInt(POWER_BUFFER, powerLossBuffer);
	bundle.putFloat(LEVEL_RECOVERY, levelRecovery);
	bundle.putInt(TURN_RECOVERY, turnRecovery);
}

void Berserk::restoreFromBundle(spd::Bundle& bundle) {
	ShieldBuff::restoreFromBundle(bundle);
	state = static_cast<State>(bundle.getEnum(STATE, STATE_NAMES, 3));
	power = bundle.getFloat(POWER);
	powerLossBuffer = bundle.getInt(POWER_BUFFER);
	levelRecovery = bundle.getFloat(LEVEL_RECOVERY);
	turnRecovery = bundle.getInt(TURN_RECOVERY);

	if (power >= 1.0f && state == State::NORMAL) {
		// Java: ActionIndicator.setAction(this); -- unported UI.
	}
}

// Java (:109-167).
bool Berserk::act() {
	if (state == State::BERSERK) {
		if (target->shielding() > 0) {
			// lose 2.5% of shielding per turn, but no less than 1
			float dmg = static_cast<float>(spd::Math::ceil(
				static_cast<double>(static_cast<float>(target->shielding()) *
			                        0.025f))) *
			            HoldFast::buffDecayFactor(*target);
			if (Random::Float() < std::fmod(dmg, 1.0f)) {
				dmg++;
			}

			ShieldBuff::processDamage(*target, spd::Math::toInt(dmg), *this);

			if (target->shielding() <= 0) {
				state = State::RECOVERING;
				power = 0.0f;
				// Java: BuffIndicator.refreshHero(); -- unported UI.
				if (!target->isAlive()) {
					target->die();
					if (!target->isAlive()) {
						// Java: Dungeon.fail(this);
						spd::throwJavaException(
							"UnsupportedOperationException",
							"Berserk::act: Dungeon::fail is not ported "
							"(Berserk.java:129/143)");
					}
				}
			}

		} else {
			state = State::RECOVERING;
			power = 0.0f;
			if (!target->isAlive()) {
				target->die();
				if (!target->isAlive()) {
					// Java: Dungeon.fail(this);
					spd::throwJavaException(
						"UnsupportedOperationException",
						"Berserk::act: Dungeon::fail is not ported "
						"(Berserk.java:143)");
				}
			}
		}
	} else if (state == State::NORMAL) {
		if (powerLossBuffer > 0) {
			powerLossBuffer--;
		} else {
			const float hpRatio = static_cast<float>(target->HP) /
			                      static_cast<float>(target->HT);
			const double decay =
				static_cast<double>(GameMath::gate(0.1f, power, 1.0f) *
				                    0.05f) *
				spd::Math::pow(static_cast<double>(hpRatio), 2.0);
			power = static_cast<float>(static_cast<double>(power) - decay);

			if (power < 1.0f) {
				// Java: ActionIndicator.clearAction(this); -- unported UI.
			} else {
				// Java: ActionIndicator.refresh(); -- unported UI.
			}

			if (power <= 0.0f) {
				detach();
			}
		}
	} else if (state == State::RECOVERING && levelRecovery == 0.0f &&
	           Regeneration::regenOn()) {
		turnRecovery--;
		if (turnRecovery <= 0) {
			turnRecovery = 0;
			state = State::NORMAL;
		}
	}
	spend(TICK);
	return true;
}

// Java (:169-175).
void Berserk::detach() {
	ShieldBuff::detach();
	if (state == State::BERSERK) {
		state = State::RECOVERING;
	}
	// Java: ActionIndicator.clearAction(this); -- unported UI.
}

// Java (:177-179).
float Berserk::enchantFactor(float chance) {
	hero::Hero& heroChar = requireHero(target, "enchantFactor");
	return chance +
	       ((spd::Math::min(1.0f, power) * 0.15f) *
	        static_cast<float>(
	            heroChar.pointsInTalent(hero::Talent::ENRAGED_CATALYST)));
}

// Java (:181-183).
float Berserk::damageFactor(float dmg) {
	return dmg * spd::Math::min(1.5f, 1.0f + (power / 2.0f));
}

// Java (:185-195).
bool Berserk::berserking() {
	if (target->HP == 0 && state == State::NORMAL && power >= 1.0f) {
		hero::Hero& heroChar = requireHero(target, "berserking");
		if (heroChar.hasTalent(hero::Talent::DEATHLESS_FURY)) {
			startBerserking();
			// Java: ActionIndicator.clearAction(this); -- unported UI.
		}
	}

	return state == State::BERSERK && target->shielding() > 0;
}

// Java (:197-213).
void Berserk::startBerserking() {
	state = State::BERSERK;
	// Java: SpellSprite.show(target, SpellSprite.BERSERK);
	// Sample.INSTANCE.play(Assets.Sounds.CHALLENGE);
	scenes::GameScene::flash(0xFF0000);

	if (target->HP > 0) {
		turnRecovery = TURN_RECOVERY_START;
		levelRecovery = 0.0f;
	} else {
		hero::Hero& heroChar = requireHero(target, "startBerserking");
		levelRecovery =
			LEVEL_RECOVER_START -
			static_cast<float>(
				heroChar.pointsInTalent(hero::Talent::DEATHLESS_FURY));
		turnRecovery = 0;
	}

	const int32_t shieldAmount = currentShieldBoost();
	setShield(shieldAmount);
	// Java: target.sprite.showStatusWithIcon(...); -- CharSprite unported.
	// Java: BuffIndicator.refreshHero(); -- unported UI.
}

// Java (:215-233).
int32_t Berserk::currentShieldBoost() {
	// base multiplier scales at 1/1.5/2/2.5/3x at 100/37/20/9/0% HP
	const float hpRatio =
		static_cast<float>(target->HP) / static_cast<float>(target->HT);
	float shieldMultiplier =
		1.0f + 2.0f * static_cast<float>(
		                 spd::Math::pow(static_cast<double>(1.0f - hpRatio),
		                                3.0));

	// Endless rage effect on shield and cooldown
	if (power > 1.0f) {
		shieldMultiplier *= power;
		levelRecovery *= 2.0f - power;
		turnRecovery = spd::Math::toInt(
			static_cast<float>(turnRecovery) * (2.0f - power));
	}

	int32_t baseShield = 8;
	if (target->asHero() != nullptr &&
	    target->asHero()->belongings.armor() != nullptr) {
		// Armor::buffedLvl() is a loud stub while a hero exists (Item.cpp).
		baseShield += 2 * target->asHero()->belongings.armor()->buffedLvl();
	}
	return spd::Math::round(static_cast<float>(baseShield) * shieldMultiplier);
}

// Java (:236-242).
int32_t Berserk::maxShieldBoost() {
	int32_t baseShield = 8;
	if (target->asHero() != nullptr &&
	    target->asHero()->belongings.armor() != nullptr) {
		baseShield += 2 * target->asHero()->belongings.armor()->buffedLvl();
	}
	return baseShield * 3;
}

// Java (:244-253).
void Berserk::damage(int32_t damage) {
	if (state != State::NORMAL) {
		return;
	}
	hero::Hero& heroChar = requireHero(target, "damage");
	const float maxPower =
		1.0f + 0.1667f * static_cast<float>(
		                    heroChar.pointsInTalent(hero::Talent::ENDLESS_RAGE));
	const float add =
		(static_cast<float>(damage) / static_cast<float>(target->HT)) / 4.0f;
	power = spd::Math::min(maxPower, power + add);
	// Java: BuffIndicator.refreshHero(); -- unported UI.
	powerLossBuffer = 3;  // 2 turns until rage starts dropping
	if (power >= 1.0f) {
		// Java: ActionIndicator.setAction(this); -- unported UI.
	}
}

// Java (:255-264).
void Berserk::recover(float percent) {
	if (state == State::RECOVERING && levelRecovery > 0.0f) {
		levelRecovery -= percent;
		if (levelRecovery <= 0.0f) {
			levelRecovery = 0.0f;
			if (turnRecovery == 0) {
				state = State::NORMAL;
			}
		}
	}
}

// Java (:266-269).
spd::String Berserk::actionName() {
	return messages::Messages::get(messageClass(), "action_name");
}

// Java (:329-376).
spd::String Berserk::name() {
	switch (state) {
	case State::BERSERK:
		return messages::Messages::get(messageClass(), "berserk");
	case State::RECOVERING:
		return messages::Messages::get(messageClass(), "recovering");
	case State::NORMAL:
	default:
		return messages::Messages::get(messageClass(), "angered");
	}
}

spd::String Berserk::desc() {
	const float dispDamage =
		(static_cast<float>(spd::Math::toInt(damageFactor(10000.0f))) /
		 100.0f) -
		100.0f;
	switch (state) {
	case State::BERSERK:
		return messages::Messages::get(messageClass(), "berserk_desc",
		                               shielding());
	case State::RECOVERING:
		if (levelRecovery > 0.0f) {
			return messages::Messages::get(messageClass(),
			                               "recovering_desc") +
			       "\n\n" +
			       messages::Messages::get(
			           messageClass(), "recovering_desc_levels",
			           levelRecovery);
		} else {
			return messages::Messages::get(messageClass(),
			                               "recovering_desc") +
			       "\n\n" +
			       messages::Messages::get(
			           messageClass(), "recovering_desc_turns",
			           turnRecovery);
		}
	case State::NORMAL:
	default:
		return messages::Messages::get(
			messageClass(), "angered_desc",
			spd::Math::floor(static_cast<double>(power * 100.0f)),
			dispDamage, currentShieldBoost());
	}
}

// Java (:301-309).
void Berserk::doAction() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Berserk::doAction: target is null (Java NPE'd at target.buff, "
			"Berserk.java:302)");
	}
	const spd::Ref<Buff> shieldBuff = target->buff(kWarriorShield);
	items::BrokenSeal::WarriorShield* const shield =
		shieldBuff == nullptr
			? nullptr
			: static_cast<items::BrokenSeal::WarriorShield*>(shieldBuff.get());
	if (shield != nullptr && shield->maxShield() > 0) {
		startBerserking();
		// Java: ActionIndicator.clearAction(this); -- unported UI.
	} else {
		// Java: GLog.w(Messages.get(this, "no_seal")); -- unported UI.
	}
}

// Java (:311-314): BuffIndicator.BERSERK (40) is not in the ported constants,
// and ui/BuffIndicator.h is read-only in this wave.
int32_t Berserk::icon() {
	return ui::BuffIndicator::NONE;
}

// Java (:316-327).
void Berserk::tintIcon(watabou::noosa::Image& icon) {
	switch (state) {
	case State::BERSERK:
		icon.hardlight(1.0f, 0.0f, 0.0f);
		break;
	case State::RECOVERING:
		icon.hardlight(0.0f, 0.0f, 1.0f);
		break;
	case State::NORMAL:
	default:
		if (power < 1.0f) {
			icon.hardlight(1.0f, 0.5f, 0.0f);
		} else {
			icon.hardlight(1.0f, 0.0f, 0.0f);
		}
		break;
	}
}

// Java (:336-350).
float Berserk::iconFadePercent() {
	switch (state) {
	case State::BERSERK:
		return 1.0f - static_cast<float>(shielding()) /
		                  static_cast<float>(maxShieldBoost());
	case State::RECOVERING:
		if (levelRecovery > 0.0f) {
			return levelRecovery /
			       (LEVEL_RECOVER_START -
			        static_cast<float>(dungeonHeroTalent(
			            hero::Talent::DEATHLESS_FURY)));
		} else {
			return static_cast<float>(turnRecovery) /
			       static_cast<float>(TURN_RECOVERY_START);
		}
	case State::NORMAL:
	default: {
		const float maxPower =
			1.0f +
			0.1667f * static_cast<float>(dungeonHeroTalent(
			              hero::Talent::ENDLESS_RAGE));
		return (maxPower - power) / maxPower;
	}
	}
}

// Java (:352-364).
spd::String Berserk::iconTextDisplay() {
	switch (state) {
	case State::BERSERK:
		return spd::String(std::to_string(shielding()));
	case State::RECOVERING:
		if (levelRecovery > 0.0f) {
			return messages::Messages::decimalFormat(
				"#.##", static_cast<double>(levelRecovery));
		} else {
			return spd::String(std::to_string(turnRecovery));
		}
	case State::NORMAL:
	default:
		return spd::String(
			std::to_string(spd::Math::toInt(power * 100.0f)) + "%");
	}
}

const char* Berserk::javaClassName() const {
	return kName;
}

bool Berserk::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       ShieldBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Berserk::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            ShieldBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Berserk",
	Berserk);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
