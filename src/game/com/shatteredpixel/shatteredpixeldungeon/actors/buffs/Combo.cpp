// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Combo (SPN v4.0.3), implementation. Combo.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Combo.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/HoldFast.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Vertigo.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/BrokenSeal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfBlastWave.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/Callback.h"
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
using BoolArray = spd::game::com::watabou::utils::BoolArray;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Combo";
const char* const kParryTrackerName = "com.shatteredpixel.shatteredpixeldungeon."
                                     "actors.buffs.Combo$ParryTracker";
const char* const kRiposteTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"Combo$RiposteTracker";
const char* const kCorruption =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Corruption";
const char* const kVulnerable =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Vulnerable";
const char* const kVertigo =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Vertigo";
const char* const kWarriorShield =
	"com.shatteredpixel.shatteredpixeldungeon.items.BrokenSeal$WarriorShield";
const char* const kDwarfKing =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing";
const char* const kLethalMomentumTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero."
	"Talent$LethalMomentumTracker";

// Java's private save keys (:147-152).
const char* const COUNT = "count";
const char* const TIME = "combotime";
const char* const INITIAL_TIME = "initialComboTime";
const char* const CLOBBER_USED = "clobber_used";
const char* const PARRY_USED = "parry_used";

// Java's (Hero)target cast; a non-Hero is Java's ClassCastException.
hero::Hero& requireHero(Char* target, const char* where) {
	if (target == nullptr || target->asHero() == nullptr) {
		spd::throwJavaException(
			"ClassCastException",
			"Combo::%s: target is not a Hero (Java cast in Combo.java)",
			where);
	}
	return *target->asHero();
}

spd::Ref<Char> requireCharRef(Char& ch, const char* where) {
	spd::Ref<Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: the char is not Ref-owned; Java's GC always produced one",
			where);
	}
	return ref;
}

levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: Dungeon.level is null (Java NPE'd at Dungeon.level)", where);
	}
	return *Dungeon::level;
}

int32_t distanceAt(int32_t pos) {
	if (pos < 0 || static_cast<size_t>(pos) >= PathFinder::distance.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Combo: PathFinder.distance[%d] is out of range", pos);
	}
	return PathFinder::distance[static_cast<size_t>(pos)];
}

// Java's Ballistica.collisionPos unboxing: nullable Integer, NPE on null.
int32_t requireCollisionPos(const mechanics::Ballistica& path) {
	if (!path.collisionPos.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"Combo: Ballistica.collisionPos is null (Java unboxed it, "
			"Combo.java:387)");
	}
	return *path.collisionPos;
}

// Java: Integer.MAX_VALUE as the unreachable sentinel.
constexpr int32_t kMaxDistance = 2147483647;

class AttackCallback final : public watabou::utils::Callback {
public:
	AttackCallback(std::weak_ptr<Actor> comboWeak, std::weak_ptr<Actor> enemyWeak)
		: comboWeak_(std::move(comboWeak)), enemyWeak_(std::move(enemyWeak)) {}

	void call() override {
		const spd::Ref<Actor> comboActor = comboWeak_.lock();
		const spd::Ref<Actor> enemyActor = enemyWeak_.lock();
		if (comboActor == nullptr || enemyActor == nullptr) {
			return;
		}
		Char* const enemyChar = enemyActor->asChar();
		if (enemyChar == nullptr) {
			return;
		}
		static_cast<Combo*>(comboActor.get())->doAttack(*enemyChar);
	}

private:
	std::weak_ptr<Actor> comboWeak_;
	std::weak_ptr<Actor> enemyWeak_;
};

class JumpThenAttackCallback final : public watabou::utils::Callback {
public:
	JumpThenAttackCallback(std::weak_ptr<Actor> comboWeak,
	                       std::weak_ptr<Actor> heroWeak,
	                       std::weak_ptr<Actor> enemyWeak,
	                       int32_t leapPos, int32_t cell)
		: comboWeak_(std::move(comboWeak)),
		  heroWeak_(std::move(heroWeak)),
		  enemyWeak_(std::move(enemyWeak)),
		  leapPos_(leapPos),
		  cell_(cell) {}

	void call() override {
		const spd::Ref<Actor> comboActor = comboWeak_.lock();
		const spd::Ref<Actor> heroActor = heroWeak_.lock();
		const spd::Ref<Actor> enemyActor = enemyWeak_.lock();
		if (comboActor == nullptr || heroActor == nullptr ||
		    enemyActor == nullptr) {
			return;
		}
		Char* const heroBase = heroActor->asChar();
		Char* const enemyChar = enemyActor->asChar();
		if (heroBase == nullptr || enemyChar == nullptr ||
		    Dungeon::level == nullptr) {
			return;
		}
		heroBase->move(leapPos_);
		Dungeon::level->occupyCell(*heroBase);
		Dungeon::observe();
		scenes::GameScene::updateFog();
		if (heroBase->sprite != nullptr) {
			heroBase->sprite->attack(
				cell_, spd::makeRef<AttackCallback>(comboWeak_, enemyWeak_));
		} else {
			static_cast<Combo*>(comboActor.get())->doAttack(*enemyChar);
		}
	}

private:
	std::weak_ptr<Actor> comboWeak_;
	std::weak_ptr<Actor> heroWeak_;
	std::weak_ptr<Actor> enemyWeak_;
	int32_t leapPos_;
	int32_t cell_;
};

// Java (:495-554): CellSelector.Listener for Combo moves other than PARRY.
class ComboListener final : public scenes::CellSelector::Listener {
public:
	explicit ComboListener(std::weak_ptr<Actor> comboWeak)
		: comboWeak_(std::move(comboWeak)) {}

	void onSelect(std::optional<int32_t> cell) override {
		if (!cell.has_value()) {
			return;
		}
		const spd::Ref<Actor> comboActor = comboWeak_.lock();
		if (comboActor == nullptr) {
			return;
		}
		Combo* const combo = static_cast<Combo*>(comboActor.get());
		if (combo->target == nullptr || Dungeon::level == nullptr ||
		    Dungeon::hero == nullptr) {
			return;
		}
		hero::Hero* const heroChar = combo->target->asHero();
		if (heroChar == nullptr) {
			return;
		}
		const int32_t selCell = *cell;
		Char* const enemy = Actor::findChar(selCell);
		if (enemy == nullptr || enemy == combo->target ||
		    selCell < 0 ||
		    static_cast<size_t>(selCell) >= Dungeon::level->heroFOV.size() ||
		    !Dungeon::level->heroFOV[static_cast<size_t>(selCell)] ||
		    combo->target->isCharmedBy(*enemy)) {
			utils::GLog::w(
				messages::Messages::get(combo->messageClass(), "bad_target"));
			return;
		}
		const std::weak_ptr<Actor> enemyWeak = enemy->weak_from_this();
		if (!heroChar->canAttack(enemy)) {
			if (heroChar->pointsInTalent(hero::Talent::ENHANCED_COMBO) < 3 ||
			    Dungeon::level->distance(heroChar->pos, enemy->pos) >
			        1 + combo->getComboCount() / 3) {
				utils::GLog::w(messages::Messages::get(combo->messageClass(),
				                                       "bad_target"));
				return;
			}
			const mechanics::Ballistica traj(heroChar->pos, enemy->pos,
			                                 mechanics::Ballistica::PROJECTILE);
			if (!traj.collisionPos.has_value() ||
			    *traj.collisionPos != enemy->pos || traj.dist <= 0 ||
			    traj.dist - 1 >= static_cast<int32_t>(traj.path.size())) {
				utils::GLog::w(messages::Messages::get(combo->messageClass(),
				                                       "bad_target"));
				return;
			}
			const int32_t leapPos = traj.path.get(traj.dist - 1);
			if (leapPos < 0 ||
			    static_cast<size_t>(leapPos) >=
			        Dungeon::level->passable.size() ||
			    (!Dungeon::level->passable[static_cast<size_t>(leapPos)] &&
			     !(heroChar->flying &&
			       Dungeon::level->avoid[static_cast<size_t>(leapPos)]))) {
				utils::GLog::w(messages::Messages::get(combo->messageClass(),
				                                       "bad_target"));
				return;
			}
			if (Dungeon::hero->rooted) {
				scenes::PixelScene::shake(1.0f, 1.0f);
				utils::GLog::w(messages::Messages::get(combo->messageClass(),
				                                       "bad_target"));
				return;
			}
			Dungeon::hero->busy();
			auto jumpCb = spd::makeRef<JumpThenAttackCallback>(
				comboWeak_, heroChar->weak_from_this(), enemyWeak, leapPos,
				selCell);
			if (heroChar->sprite != nullptr) {
				heroChar->sprite->jump(heroChar->pos, leapPos, jumpCb);
			} else {
				jumpCb->call();
			}
			return;
		}
		Dungeon::hero->busy();
		auto atkCb = spd::makeRef<AttackCallback>(comboWeak_, enemyWeak);
		if (heroChar->sprite != nullptr) {
			heroChar->sprite->attack(selCell, atkCb);
		} else {
			atkCb->call();
		}
	}

	std::string prompt() override {
		const spd::Ref<Actor> comboActor = comboWeak_.lock();
		if (comboActor == nullptr) {
			return std::string();
		}
		Combo* const combo = static_cast<Combo*>(comboActor.get());
		return std::string(
			messages::Messages::get(combo->messageClass(), "prompt").c_str());
	}

private:
	std::weak_ptr<Actor> comboWeak_;
};

}  // namespace

// Java: private static ComboMove moveBeingUsed; (:365).
std::optional<Combo::ComboMove> Combo::moveBeingUsed;
// Java: private static int furyHitsLeft = 0; (:366).
int32_t Combo::furyHitsLeft = 0;

// Java's enum name() spellings (:304-310).
const char* const Combo::COMBO_MOVE_NAMES[COMBO_MOVE_COUNT] = {
	"CLOBBER", "SLAM", "PARRY", "CRUSH", "FURY"};

// Java: ComboMove's fields (:306-312).
int32_t Combo::comboReq(ComboMove move) {
	static const int32_t kReq[COMBO_MOVE_COUNT] = {2, 4, 6, 8, 10};
	return kReq[static_cast<size_t>(move)];
}

int32_t Combo::tintColor(ComboMove move) {
	static const int32_t kColor[COMBO_MOVE_COUNT] = {0x00FF00, 0xCCFF00,
	                                                0xFFFF00, 0xFFCC00,
	                                                0xFF0000};
	return kColor[static_cast<size_t>(move)];
}

// Java's instance initializer (:57-60).
Combo::Combo() {
	type = buffType::POSITIVE;
}

// Java (:62-65).
int32_t Combo::icon() {
	return ui::BuffIndicator::COMBO;
}

// Java (:67-74).
void Combo::tintIcon(watabou::noosa::Image& icon) {
	const std::optional<ComboMove> move = getHighestMove();
	if (move.has_value()) {
		icon.hardlight(tintColor(*move));
	} else {
		icon.resetColor();
	}
}

// Java (:76-80).
float Combo::iconFadePercent() {
	return spd::Math::max(0.0f,
	                      (initialComboTime - comboTime) / initialComboTime);
}

// Java (:82-85).
spd::String Combo::iconTextDisplay() {
	return spd::String(std::to_string(spd::Math::toInt(comboTime)));
}

// Java (:90-117).
void Combo::hit(Char& enemy) {
	count++;
	if (comboTime <= 5.0f) {
		comboTime = spd::Math::max(comboTime, 5.0f);
		initialComboTime = 5.0f;
	}

	if (!enemy.isAlive() ||
	    (enemy.buff(kCorruption) != nullptr && enemy.HP == enemy.HT)) {
		hero::Hero& heroChar = requireHero(target, "hit");
		comboTime = 15.0f +
		            15.0f * static_cast<float>(
		                       heroChar.pointsInTalent(hero::Talent::CLEAVE));
		initialComboTime = comboTime;
	}

	if (getHighestMove().has_value()) {
		// Java: ActionIndicator.setAction(this);
		Badges::validateMasteryCombo(count);
		utils::GLog::p(
			messages::Messages::get(messageClass(), "combo", count));
	}

	ui::BuffIndicator::refreshHero();
}

// Java (:119-121).
void Combo::addTime(float time) {
	comboTime += time;
}

// Java (:123-127).
void Combo::detach() {
	Buff::detach();
	// Java: ActionIndicator.clearAction(this); -- unported UI.
}

// Java (:129-138).
bool Combo::act() {
	comboTime -= TICK * HoldFast::buffDecayFactor(*target);
	spend(TICK);
	if (comboTime <= 0.0f) {
		detach();
	}
	return true;
}

// Java (:140-143).
spd::String Combo::desc() {
	return messages::Messages::get(messageClass(), "desc", count,
	                               dispTurns(comboTime));
}

// Java (:145-187).
void Combo::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	bundle.putInt(COUNT, count);
	bundle.putFloat(TIME, comboTime);
	bundle.putFloat(INITIAL_TIME, initialComboTime);
	bundle.putBool(CLOBBER_USED, clobberUsed);
	bundle.putBool(PARRY_USED, parryUsed);
}

void Combo::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);
	count = bundle.getInt(COUNT);
	comboTime = bundle.getFloat(TIME);
	initialComboTime = bundle.getFloat(INITIAL_TIME);
	clobberUsed = bundle.getBoolean(CLOBBER_USED);
	parryUsed = bundle.getBoolean(PARRY_USED);
	if (getHighestMove().has_value()) {
		// Java: ActionIndicator.setAction(this); -- unported UI.
	}
}

// Java (:189-192).
spd::String Combo::actionName() {
	return messages::Messages::get(messageClass(), "action_name");
}

// Java (:269-278).
int32_t Combo::indicatorColor() {
	const std::optional<ComboMove> best = getHighestMove();
	if (!best.has_value()) {
		return 0xDFDFDF;
	} else {
		// take the tint color and darken slightly to match the buff icon
		const int32_t tint = tintColor(*best);
		const int32_t r = spd::Math::toInt(
			static_cast<float>(tint >> 16) * 0.875f);
		const int32_t g = spd::Math::toInt(
			static_cast<float>((tint >> 8) & 0xFF) * 0.875f);
		const int32_t b =
			spd::Math::toInt(static_cast<float>(tint & 0xFF) * 0.875f);
		return (r << 16) + (g << 8) + b;
	}
}

// Java (:280-288).
std::optional<Combo::ComboMove> Combo::getHighestMove() {
	std::optional<ComboMove> best;
	for (int32_t i = 0; i < COMBO_MOVE_COUNT; i++) {
		const ComboMove move = static_cast<ComboMove>(i);
		if (count >= comboReq(move)) {
			best = move;
		}
	}
	return best;
}

// Java (:290-292).
int32_t Combo::getComboCount() {
	return count;
}

// Java (:294-299).
bool Combo::canUseMove(ComboMove move) {
	if (move == ComboMove::CLOBBER && clobberUsed) return false;
	if (move == ComboMove::PARRY && parryUsed) return false;
	return comboReq(move) <= count;
}

// Java (:301-313).
void Combo::useMove(ComboMove move) {
	if (move == ComboMove::PARRY) {
		parryUsed = true;
		comboTime = spd::Math::max(comboTime, 5.0f);
		Invisibility::dispel();
		Buff::affect<ParryTracker>(
			requireCharRef(*target, "Combo::useMove"), kParryTrackerName,
			Actor::TICK);
		requireHero(target, "useMove").spendAndNext(Actor::TICK);
		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Combo::useMove: Dungeon.hero is null (Java NPE'd at "
				"Dungeon.hero.busy, Combo.java:310)");
		}
		Dungeon::hero->busy();
	} else {
		moveBeingUsed = move;
		scenes::GameScene::selectCell(
			spd::makeRef<ComboListener>(weak_from_this()));
	}
}

// Java (:368-523). The sprite-callback branches run their callback bodies
// inline: no animation exists headless.
void Combo::doAttack(Char& enemy) {
	// Java: AttackIndicator.target(enemy); -- unported UI.

	const bool wasAlly = enemy.alignment == target->alignment;
	hero::Hero& heroChar = requireHero(target, "doAttack");

	float dmgMulti = 1.0f;
	int32_t dmgBonus = 0;

	// variance in damage dealt
	if (moveBeingUsed.has_value()) {
		switch (*moveBeingUsed) {
		case ComboMove::CLOBBER:
			dmgMulti = 0.0f;
			break;
		case ComboMove::SLAM:
			dmgBonus = spd::Math::round(
				static_cast<float>(target->drRoll()) *
				static_cast<float>(count) / 5.0f);
			break;
		case ComboMove::CRUSH:
			dmgMulti = 0.25f * static_cast<float>(count);
			break;
		case ComboMove::FURY:
			dmgMulti = 0.6f;
			break;
		case ComboMove::PARRY:
		default:
			break;
		}
	}

	const int32_t oldPos = enemy.pos;
	if (heroChar.attack(&enemy, dmgMulti, static_cast<float>(dmgBonus),
	                    static_cast<float>(Char::INFINITE_ACCURACY))) {
		if (moveBeingUsed.has_value()) {
			switch (*moveBeingUsed) {
			case ComboMove::CLOBBER: {
				// trace a ballistica to the target, then trim it to the part
				// that goes past them
				mechanics::Ballistica trajectory(target->pos, enemy.pos,
				                                 mechanics::Ballistica::STOP_TARGET);
				trajectory = mechanics::Ballistica(
					requireCollisionPos(trajectory),
					trajectory.path.get(trajectory.path.size() - 1),
					mechanics::Ballistica::PROJECTILE);
				int32_t dist = 2;
				if (enemy.isAlive() && count >= 7 &&
				    heroChar.pointsInTalent(hero::Talent::ENHANCED_COMBO) >=
				        1) {
					dist++;
					Buff::prolong<Vertigo>(
						requireCharRef(enemy, "Combo::doAttack"), kVertigo,
						3.0f);
				} else if (!enemy.flying) {
					levels::Level& level = requireLevel("Combo::doAttack");
					while (dist > trajectory.dist ||
					       (dist > 0 &&
					        level.pit[static_cast<size_t>(
					            trajectory.path.get(dist))])) {
						dist--;
					}
				}
				if (!wasAlly) hit(enemy);
				if (enemy.pos == oldPos) {
					items::wands::WandOfBlastWave::throwChar(
						enemy, trajectory, dist, true, false, &heroChar);
				}
				break;
			}
			case ComboMove::PARRY:
				hit(enemy);
				break;
			case ComboMove::CRUSH: {
				// Java: WandOfBlastWave.BlastWave.blast(enemy.pos); -- the
				// ripple effect (noosa) is unported, no gameplay state.
				levels::Level& level = requireLevel("Combo::doAttack");
				PathFinder::buildDistanceMap(
					target->pos,
					spd::game::com::watabou::utils::BArray::not_(
						level.solid, nullptr),
					3);
				for (const spd::Ref<Actor>& actorRef : Actor::chars()) {
					Char* const ch = actorRef->asChar();
					if (ch == nullptr) continue;
					if (ch != &enemy &&
					    ch->alignment == Char::Alignment::ENEMY &&
					    distanceAt(ch->pos) < kMaxDistance) {
						int32_t aoeHit = spd::Math::round(
							static_cast<float>(target->damageRoll()) *
							0.25f * static_cast<float>(count));
						aoeHit /= 2;
						aoeHit -= ch->drRoll();
						if (ch->buff(kVulnerable) != nullptr) {
							aoeHit = spd::Math::toInt(
								static_cast<float>(aoeHit) * 1.33f);
						}
						if (std::strcmp(ch->javaClassName(),
						                kDwarfKing) == 0) {
							// change damage type for DK so the crush AOE
							// doesn't count for DK's challenge badge
							ch->damage(aoeHit, *this);
						} else {
							ch->damage(aoeHit, *target);
						}
						// Java: ch.sprite.bloodBurstA(...); ch.sprite.flash();
						// -- CharSprite unported.

						if (!ch->isAlive() &&
						    heroChar.hasTalent(
						        hero::Talent::LETHAL_DEFENSE)) {
							Buff::affect<items::BrokenSeal::WarriorShield>(
								requireCharRef(heroChar,
								               "Combo::doAttack"),
								kWarriorShield)
								->reduceCooldown(
									static_cast<float>(
										heroChar.pointsInTalent(
											hero::Talent::
												LETHAL_DEFENSE)) /
									3.0f);
						}
					}
				}
				break;
			}
			default:
				// nothing
				break;
			}
		}
	}

	Invisibility::dispel();

	// Post-attack behaviour
	if (moveBeingUsed.has_value()) {
		switch (*moveBeingUsed) {
		case ComboMove::CLOBBER:
			clobberUsed = true;
			if (!getHighestMove().has_value()) {
				// Java: ActionIndicator.clearAction(Combo.this);
			}
			heroChar.spendAndNext(heroChar.attackDelay());
			break;
		case ComboMove::PARRY:
			// do nothing
			break;
		case ComboMove::FURY:
			if (count > 0) {
				furyHitsLeft = count;
				count = 0;
				detach();
				// we spend time at the start of fury; this is awkward but
				// needed to prevent exploits (quit during fury for 0 turns)
				heroChar.spend(heroChar.attackDelay());
				heroChar.cancelNext();
			}
			furyHitsLeft--;
			// fury attacks as many times as you have combo count
			if (furyHitsLeft > 0 && enemy.isAlive() &&
			    heroChar.canAttack(&enemy) && heroChar.paralysed == 0 &&
			    (wasAlly || enemy.alignment != target->alignment)) {
				// Java: target.sprite.attack(enemy.pos, callback ->
				// doAttack(enemy)); -- inline here.
				doAttack(enemy);
			} else {
				furyHitsLeft = 0;
				// Sample.INSTANCE.play(Assets.Sounds.HIT_STRONG);
				// ActionIndicator.clearAction(Combo.this);
				// revert time spent due to lethal momentum
				const spd::Ref<Buff> tracker =
					heroChar.buff(kLethalMomentumTracker);
				if (tracker != nullptr) {
					tracker->detach();
					heroChar.spend(-heroChar.attackDelay());
				}
				heroChar.next();
			}
			break;
		default:
			detach();
			// Java: ActionIndicator.clearAction(Combo.this);
			heroChar.spendAndNext(heroChar.attackDelay());
			break;
		}
	}

	if (!enemy.isAlive() ||
	    (!wasAlly && enemy.alignment == target->alignment)) {
		if (heroChar.hasTalent(hero::Talent::LETHAL_DEFENSE)) {
			Buff::affect<items::BrokenSeal::WarriorShield>(
				requireCharRef(heroChar, "Combo::doAttack"), kWarriorShield)
				->reduceCooldown(
					static_cast<float>(
						heroChar.pointsInTalent(
							hero::Talent::LETHAL_DEFENSE)) /
					3.0f);
		}
	}
}

// ---------------------------------------------------------------------------
// Combo$ParryTracker (:315-331).
// ---------------------------------------------------------------------------

Combo::ParryTracker::ParryTracker() {
	actPriority_ = HERO_PRIO + 1;
}

// Java (:321-327): a parry that never happened cancels the Combo.
void Combo::ParryTracker::detach() {
	if (!parried) {
		const spd::Ref<Buff> combo = target->buff(kName);
		if (combo != nullptr) {
			combo->detach();
		}
	}
	FlavourBuff::detach();
}

const char* Combo::ParryTracker::javaClassName() const {
	return kParryTrackerName;
}

bool Combo::ParryTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kParryTrackerName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Combo::ParryTracker::messageClass() const {
	static const messages::MessageClass kChain{kParryTrackerName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// Combo$RiposteTracker (:333-363).
// ---------------------------------------------------------------------------

Combo::RiposteTracker::RiposteTracker() {
	actPriority_ = VFX_PRIO;
}

// Java (:341-361).
bool Combo::RiposteTracker::act() {
	const spd::Ref<Buff> combo = target->buff(kName);
	if (combo != nullptr) {
		Combo::moveBeingUsed = ComboMove::PARRY;
		// Java: target.sprite.attack(enemy.pos, callback { target
		// .buff(Combo.class).doAttack(enemy); next(); }); -- the animation is
		// unported, so the callback body runs inline (the RipperDemon/Ghoul
		// reduction).
		detach();
		static_cast<Combo*>(combo.get())->doAttack(*enemy);
		next();
		return false;
	} else {
		detach();
		return true;
	}
}

const char* Combo::RiposteTracker::javaClassName() const {
	return kRiposteTrackerName;
}

bool Combo::RiposteTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kRiposteTrackerName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Combo::RiposteTracker::messageClass() const {
	static const messages::MessageClass kChain{kRiposteTrackerName,
	                                            Buff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// The Combo itself.
// ---------------------------------------------------------------------------

const char* Combo::javaClassName() const {
	return kName;
}

bool Combo::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Combo::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Combo", Combo);
const bool kParryRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"Combo$ParryTracker",
	Combo::ParryTracker);
const bool kRiposteRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"Combo$RiposteTracker",
	Combo::RiposteTracker);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
