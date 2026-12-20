// SPD-MCU -- port of ...actors.mobs.Ghoul. See Ghoul.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Ghoul.h"

#include <cmath>
#include <cstddef>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Pushing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GhoulSprite.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Ghoul";
// The JVM binary name of the static nested class: '$', not '.'.
const char* const kLifeLinkName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Ghoul$GhoulLifeLink";

// Ghoul subclasses in the Java tree. Both are unported, so the exact-name
// stand-ins for `instanceof Ghoul` / the `(Ghoul)` cast refuse loudly on them
// instead of silently treating them as plain Ghouls.
const char* const kDKGhoul =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$DKGhoul";
const char* const kVaultGhoul =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultGhoul";

// -fno-rtti class queries, as exact dotted names.
const char* const kSacrificialFireMarked =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs."
	"SacrificialFire$Marked";
const char* const kDuelParticipant =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	"duelist.Challenge$DuelParticipant";
const char* const kSpectatorFreeze =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	"duelist.Challenge$SpectatorFreeze";

// Java: private static final String PARTNER_ID = "partner_id"; (:87)
const char* const PARTNER_ID = "partner_id";
// Java: private static final String TIMES_DOWNED = "times_downed"; (:88)
const char* const TIMES_DOWNED = "times_downed";
// Java: private static final String GHOUL = "ghoul"; (:340)
const char* const GHOUL = "ghoul";
// Java: private static final String LEFT = "left"; (:341)
const char* const LEFT = "left";

// Loud refusal for a dependency that has no port yet. Same policy as the
// registry's unportedClass(): a silent skip would drop gameplay state.
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Dungeon.level for the direct dereferences. Java throws
// NullPointerException; the port has no null Ref dereference.
levels::Level& levelOrThrow(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes boolean[] unchecked and throws when the cell is outside the
// level; the port's BoolArray is a std::vector, so reproduce Java's throw.
void requireLevelCell(const levels::Level& level, int32_t cell,
                      const char* where) {
	if (cell < 0 ||
	    static_cast<std::size_t>(cell) >=
	        static_cast<std::size_t>(level.length())) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: cell %d outside the %d-cell level", where, cell,
			level.length());
	}
}

// Java's fieldOfView[cell] read. A null array is Java's NPE, an out-of-range
// cell its ArrayIndexOutOfBoundsException.
//
// Deliberately not named fovAt: GhoulLifeLink is nested in Ghoul, so unqualified
// lookup inside it also searches Ghoul's bases and would find Mob's private
// fovAt(int), hiding this helper (Mob.h is frozen).
bool fieldOfViewAt(const Char& ch, int32_t cell, const char* where) {
	if (ch.fieldOfView.empty()) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: fieldOfView is null (Java dereferences it)", where);
	}
	if (cell < 0 ||
	    static_cast<std::size_t>(cell) >= ch.fieldOfView.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: fieldOfView[%d] outside the %d-cell array", where, cell,
			static_cast<int>(ch.fieldOfView.size()));
	}
	return ch.fieldOfView[static_cast<std::size_t>(cell)] != 0;
}

// Registered by hand, so the generated registry drops their stubs. The
// literals must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Ghoul", Ghoul);
const bool kLifeLinkRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Ghoul$GhoulLifeLink",
	Ghoul::GhoulLifeLink);

}  // namespace

// Java's instance initializer (:45-62).
Ghoul::Ghoul() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.GhoulSprite";

	HP = HT = 45;
	defenseSkill_ = 20;

	EXP = 5;
	maxLvl = 20;

	// Java replaces Mob's own Sleeping/Wandering instances, then points state
	// at the new Sleeping.
	SLEEPING = spd::makeRef<Sleeping>(*this);
	WANDERING = spd::makeRef<Wandering>(*this);
	state = SLEEPING;

	loot = "com.shatteredpixel.shatteredpixeldungeon.items.Gold";
	lootChance_ = 0.2f;

	properties_.add(Char::Property::UNDEAD);
}

const char* Ghoul::javaClassName() const {
	return kName;
}

// Java: private int timesDowned = 0; protected int partnerID = -1; and
// private boolean beingLifeLinked = false; are public fields (see Ghoul.h).

// Java: @Override protected boolean act() (:104-148)
bool Ghoul::act() {
	// create a child
	if (partnerID == -1) {
		if (!Dungeon::level) {
			spd::throwJavaException(
				"NullPointerException",
				"Ghoul::act(): Dungeon.level is null (Java NPEs at "
				"Dungeon.level.width, Ghoul.java:111)");
		}
		levels::Level& level = *Dungeon::level;

		std::vector<int32_t> candidates;

		// Java: int[] neighbours = {pos + 1, pos - 1, pos + Dungeon.level.width(),
		//                           pos - Dungeon.level.width()}; (:111)
		// The order is load-bearing: Random.element() indexes this array.
		const int32_t neighbours[4] = {
			pos + 1, pos - 1, pos + level.width(), pos - level.width()};
		for (const int32_t n : neighbours) {
			requireLevelCell(level, n, "Ghoul::act()");
			// Java (:113-115), in Java's short-circuit order.
			if (level.passable[static_cast<std::size_t>(n)] &&
			    Actor::findChar(n) == nullptr &&
			    (!Char::hasProp(this, Char::Property::LARGE) ||
			     level.openSpace[static_cast<std::size_t>(n)])) {
				candidates.push_back(n);
			}
		}

		if (!candidates.empty()) {
			// Java: Ghoul child = new Ghoul(); (:121)
			const spd::Ref<Ghoul> child = spd::makeRef<Ghoul>();
			// Java: child.partnerID = this.id(); this.partnerID = child.id();
			// (:122-123)
			child->partnerID = this->id();
			this->partnerID = child->id();
			// Java: if (state != SLEEPING) child.state = child.WANDERING;
			// (:124-126)
			if (state != SLEEPING) {
				child->state = child->WANDERING;
			}

			// Java: child.pos = Random.element(candidates); (:128)
			child->pos = *Random::element(candidates);

			// Java: GameScene.add(child); (:130). GameScene::add(Mob) is not
			// in the M1 GameScene port, so its body is reproduced here
			// (GameScene.java:1176-1185):
			//   Dungeon.level.mobs.add(mob);
			//   delay = (float)Math.ceil(Actor.now() + delay) - Actor.now();
			//   if (scene != null) {
			//       scene.addMobSprite(mob);
			//       Actor.addDelayed(mob, delay);
			//       mob.spendToWhole();
			//   }
			level.mobs.add(child);
			const float delay =
				static_cast<float>(std::ceil(
					static_cast<double>(Actor::now()))) -
				Actor::now();
			if (scenes::GameScene::scene != nullptr) {
				// Java: scene.addMobSprite(child) -- the scene owns mob
				// sprites (GameScene.h; the sprite factory is not public
				// here). The scheduler half below is what game logic needs.
				Actor::addDelayed(child, delay);
				child->spendToWhole();
			}

			// Java: Dungeon.level.occupyCell(child); (:131)
			level.occupyCell(*child);

			// Java: if (sprite.visible) Actor.add(new Pushing(child, pos,
			// child.pos)); (:133-135). Pushing is ported (Wave 64);
			// `sprite.visible` is Java's own dereference, kept behind the
			// headless null check.
			if (static_cast<Char&>(*this).sprite != nullptr &&
			    static_cast<Char&>(*this).sprite->visible) {
				Actor::add(spd::makeRef<effects::Pushing>(
					std::static_pointer_cast<Char>(child), pos, child->pos));
			}

			// champion buff, mainly.
			// Java: for (Buff b : buffs()) if (b.revivePersists)
			//           Buff.affect(child, b.getClass()); (:137-142)
			for (const spd::Ref<buffs::Buff>& b : buffs()) {
				if (b->revivePersists) {
					buffs::Buff::affect<buffs::Buff>(child,
					                                b->javaClassName());
				}
			}
		}
	}
	return Mob::act();
}

// Java: @Override public void die(Object cause) (:152-168)
//
//   if (cause != Chasm.class && cause != GhoulLifeLink.class
//           && !Dungeon.level.pit[pos]) {
//       Ghoul nearby = GhoulLifeLink.searchForHost(this);
//       if (nearby != null) {
//           beingLifeLinked = true;
//           timesDowned++;
//           Actor.remove(this);
//           Dungeon.level.mobs.remove(this);
//           Buff.append(nearby, GhoulLifeLink.class).set(timesDowned*5, this);
//           ((GhoulSprite)sprite).crumple();
//           return;
//       }
//   }
//   super.die(cause);
//
// The cause parameter is gone with Char's (Char.h). GhoulLifeLink's own calls
// go through dieWhileLifeLinked(), which is Java's cause == GhoulLifeLink path.
// Chasm is unported and no ported path can produce it, so the search below
// equals Java for every reachable cause; the unreachable Chasm case is
// documented, not guessed.
void Ghoul::die() {
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"Ghoul::die(): Dungeon.level is null (Java NPEs at "
			"Dungeon.level.pit, Ghoul.java:154)");
	}
	levels::Level& level = *Dungeon::level;
	requireLevelCell(level, pos, "Ghoul::die()");

	if (!level.pit[static_cast<std::size_t>(pos)]) {
		const spd::Ref<Ghoul> nearby = GhoulLifeLink::searchForHost(*this);
		if (nearby != nullptr) {
			beingLifeLinked = true;
			++timesDowned;

			const spd::Ref<Ghoul> self = selfRef();
			// Java: Actor.remove(this); (:159)
			Actor::remove(self);
			// Java: Dungeon.level.mobs.remove(this); (:160)
			level.mobs.remove(self);

			// Java: Buff.append(nearby, GhoulLifeLink.class)
			//           .set(timesDowned*5, this); (:161)
			buffs::Buff::append<GhoulLifeLink>(nearby, kLifeLinkName)
				->set(timesDowned * 5, self);

			// Java: ((GhoulSprite)sprite).crumple(); (:162)
			// GhoulSprite is ported; the downcast is Java's cast (a Ghoul's
			// spriteClass is GhoulSprite). Headless has no sprite.
			if (static_cast<Char&>(*this).sprite != nullptr) {
				static_cast<sprites::GhoulSprite*>(
					static_cast<Char&>(*this).sprite)
					->crumple();
			}
			return;
		}
	}

	Mob::die();
}

// Java: @Override public boolean isAlive() (:170-173)
//   return super.isAlive() || beingLifeLinked;
bool Ghoul::isAlive() const {
	return Char::isAlive() || beingLifeLinked;
}

// Java: @Override public boolean isActive() (:175-178)
//   return !beingLifeLinked && isAlive();
//
// C++ SHADOW, NOT AN OVERRIDE: frozen Char.h declares isActive() non-virtual (the
// same divergence Mob.h documents for fixTime), so a Char-typed expression binds
// Char::isActive, which calls the virtual isAlive() -- it still sees
// beingLifeLinked, only the extra !beingLifeLinked gate is skipped. Direct calls
// on a Ghoul dispatch here. A downed Ghoul is removed from the scheduler anyway.
bool Ghoul::isActive() const {
	return !beingLifeLinked && isAlive();
}

// Java: @Override public void storeInBundle(Bundle bundle) (:90-95)
void Ghoul::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putInt(PARTNER_ID, partnerID);
	bundle.putInt(TIMES_DOWNED, timesDowned);
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:97-102)
// Java's JSONObject.getInt throws when a key is missing; the port's
// Bundle::getInt follows org.json's opt-style fallback and returns 0
// (compat/Bundle.cpp). Since storeInBundle always writes both keys, a save
// written by the game round-trips exactly; only a hand-built bundle differs.
void Ghoul::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	partnerID = bundle.getInt(PARTNER_ID);
	timesDowned = bundle.getInt(TIMES_DOWNED);
}

// Java: @Override public int damageRoll() (:64-67)
int32_t Ghoul::damageRoll() {
	return Random::NormalIntRange(16, 22);
}

// Java: @Override public int attackSkill(Char target) (:69-72)
int32_t Ghoul::attackSkill(Char* target) {
	(void)target;
	return 24;
}

// Java: @Override public int drRoll() (:74-77)
//   return super.drRoll() + Random.NormalIntRange(0, 4);
// The two calls are sequenced explicitly: both draw from Random and C++ does
// not order operands of `+`, while Java evaluates left to right.
int32_t Ghoul::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 4);
}

// Java: @Override public float spawningWeight() (:79-82)
float Ghoul::spawningWeight() {
	return 0.5f;
}

// Java: @Override protected synchronized void onRemove() (:180-196)
void Ghoul::onRemove() {
	if (!beingLifeLinked) {
		Mob::onRemove();
		return;
	}

	for (const spd::Ref<buffs::Buff>& buff : buffs()) {
		if (buff->isInstanceOf(kSacrificialFireMarked)) {
			// Java: Buff.prolong(this, SacrificialFire.Marked.class,
			//                    timesDowned*5);
			// SacrificialFire is unported; prolonging a Marked we cannot
			// construct would silently drop the fire mark.
			unportedMethod("Ghoul::onRemove()",
			               "SacrificialFire.Marked (Ghoul.java:184-186)");
		} else if (buff->revivePersists) {
			// don't remove
		} else {
			buff->detach();
		}
	}
}

// Java: private class Sleeping extends Mob.Sleeping (:198-210)
bool Ghoul::Sleeping::act(bool enemyInFOV, bool justAlerted) {
	// Java: Ghoul partner = (Ghoul) Actor.findById(partnerID); (:201)
	const spd::Ref<Ghoul> partner = ghoul_.findPartner();
	if (partner != nullptr && partner->state != partner->SLEEPING) {
		// Java (:202-205): wake and walk toward the partner.
		ghoul_.state = ghoul_.WANDERING;
		ghoul_.target = partner->pos;
		return true;
	}
	return Mob::Sleeping::act(enemyInFOV, justAlerted);
}

// Java: private class Wandering extends Mob.Wandering (:212-233)
//
// Mob.Wandering.act is reproduced verbatim because Java's virtual
// continueWandering() override cannot dispatch through the frozen Mob.h's
// non-virtual base method; this class's act calls this class's
// continueWandering() instead.
bool Ghoul::Wandering::act(bool enemyInFOV, bool justAlerted) {
	// ghoul_.enemy, not mob_.enemy: a member of Ghoul may only touch Mob's
	// protected members through a Ghoul object (the C++ protected-access rule).
	if (enemyInFOV &&
	    (justAlerted || Random::Float() < detectionChance(ghoul_.enemy))) {
		return noticeEnemy();
	}
	return continueWandering();
}

// Java: @Override protected boolean continueWandering() (:215-232)
bool Ghoul::Wandering::continueWandering() {
	ghoul_.enemySeen = false;

	// Java: Ghoul partner = (Ghoul) Actor.findById(partnerID); (:218)
	// The `||` keeps Java's short-circuit: the distance is only read when the
	// partner is already wandering.
	const spd::Ref<Ghoul> partner = ghoul_.findPartner();
	if (partner != nullptr &&
	    (partner->state != partner->WANDERING ||
	     levelOrThrow("Ghoul::Wandering::continueWandering()")
	             .distance(ghoul_.pos, partner->target) > 1)) {
		ghoul_.target = partner->pos;
		const int oldPos = ghoul_.pos;
		if (ghoul_.getCloser(ghoul_.target)) {
			ghoul_.spend(1.0f / ghoul_.speed());
			return ghoul_.moveSprite(oldPos, ghoul_.pos);
		}
		ghoul_.spend(Actor::TICK);
		return true;
	}
	return Mob::Wandering::continueWandering();
}

// ---------------------------------------------------------------------------
// Ghoul$GhoulLifeLink (:235-376).
// ---------------------------------------------------------------------------

// Java: @Override public boolean act() (:240-306)
bool Ghoul::GhoulLifeLink::act() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"GhoulLifeLink::act(): target is null (Java NPEs at "
			"target.alignment, Ghoul.java:242)");
	}
	if (ghoul == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"GhoulLifeLink::act(): ghoul is null (Java NPEs at "
			"ghoul.alignment, Ghoul.java:242)");
	}

	// Java: if (target.alignment != ghoul.alignment) { detach(); return true; }
	if (target->alignment != ghoul->alignment) {
		detach();
		return true;
	}

	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"GhoulLifeLink::act(): Dungeon.level is null (Java NPEs at "
			"Dungeon.level.length, Ghoul.java:248)");
	}
	levels::Level& level = *Dungeon::level;

	// Java: if (target.fieldOfView == null) {
	//           target.fieldOfView = new boolean[Dungeon.level.length()];
	//           Dungeon.level.updateFieldOfView(target, target.fieldOfView);
	//       } (:247-250)
	if (target->fieldOfView.empty()) {
		target->fieldOfView.assign(
			static_cast<std::size_t>(level.length()), 0);
		level.updateFieldOfView(*target, target->fieldOfView);
	}

	// Java: if (!target.fieldOfView[ghoul.pos]
	//           && Dungeon.level.distance(ghoul.pos, target.pos) >= 4)
	//           { detach(); return true; } (:252-255)
	if (!fieldOfViewAt(*target, ghoul->pos, "GhoulLifeLink::act()") &&
	    level.distance(ghoul->pos, target->pos) >= 4) {
		detach();
		return true;
	}

	requireLevelCell(level, ghoul->pos, "GhoulLifeLink::act()");
	if (level.pit[static_cast<std::size_t>(ghoul->pos)]) {
		// Java: super.detach(); ghoul.beingLifeLinked = false;
		//       ghoul.die(this); return true; (:257-262)
		Buff::detach();
		ghoul->beingLifeLinked = false;
		ghoul->dieWhileLifeLinked();
		return true;
	}

	// have to delay this manually here as a downed ghoul can't be directly
	// frozen otherwise.
	// Java: if (target.buff(Challenge.DuelParticipant.class) == null)
	//           turnsToRevive--; (:265-267)
	if (target->buff(kDuelParticipant) == nullptr) {
		--turnsToRevive;
	}

	if (turnsToRevive <= 0) {
		// Java: if (Actor.findChar(ghoul.pos) != null) { ... find a free
		// neighbouring cell, Pushing, or spend and retry ... } (:269-288)
		if (Actor::findChar(ghoul->pos) != nullptr) {
			std::vector<int32_t> candidates;
			for (const int32_t n : PathFinder::NEIGHBOURS8) {
				const int32_t cell = ghoul->pos + n;
				requireLevelCell(level, cell, "GhoulLifeLink::act()");
				if (level.passable[static_cast<std::size_t>(cell)] &&
				    Actor::findChar(cell) == nullptr &&
				    (!Char::hasProp(ghoul.get(), Char::Property::LARGE) ||
				     level.openSpace[static_cast<std::size_t>(cell)])) {
					candidates.push_back(cell);
				}
			}
			if (!candidates.empty()) {
				const int32_t newPos = *Random::element(candidates);
				// Java: Actor.add(new Pushing(ghoul, ghoul.pos, newPos));
				// (:281) -- Pushing is ported; with the headless null sprite
				// its act() simply retires itself.
				Actor::add(spd::makeRef<effects::Pushing>(
					std::static_pointer_cast<Char>(ghoul), ghoul->pos, newPos));
				ghoul->pos = newPos;
			} else {
				spend(Actor::TICK);
				return true;
			}
		}

		// Java: ghoul.HP = Math.round(ghoul.HT/10f); (:289)
		ghoul->HP = spd::Math::round(
			static_cast<float>(ghoul->HT) / 10.0f);
		ghoul->beingLifeLinked = false;
		// Java: Actor.add(ghoul); ghoul.timeToNow();
		//       Dungeon.level.mobs.add(ghoul);
		//       Dungeon.level.occupyCell(ghoul); (:291-294)
		Actor::add(ghoul);
		ghoul->timeToNow();
		level.mobs.add(ghoul);
		level.occupyCell(*ghoul);

		// Java: ghoul.sprite.idle();
		//       ghoul.sprite.showStatusWithIcon(CharSprite.POSITIVE,
		//           Integer.toString(Math.round(ghoul.HT/10f)),
		//           FloatingText.HEALING); (:295-296)
		sprites::CharSprite* const reviveSprite =
			static_cast<Char&>(*ghoul).sprite;
		if (reviveSprite != nullptr) {
			reviveSprite->idle();
			reviveSprite->showStatusWithIcon(
				sprites::CharSprite::POSITIVE,
				spd::String(std::to_string(spd::Math::round(
					static_cast<float>(ghoul->HT) / 10.0f))),
				effects::FloatingText::HEALING);
		}

		// Java: if (ghoul.enemy != null
		//           && ghoul.enemy.alignment == ghoul.alignment)
		//           ghoul.enemy = null; // reset enemy (:297-299)
		if (ghoul->enemy != nullptr &&
		    ghoul->enemy->alignment == ghoul->alignment) {
			ghoul->enemy = nullptr;
		}

		// Java: super.detach(); return true; (:300-301)
		Buff::detach();
		return true;
	}

	// Java: spend(TICK); return true; (:304-305)
	spend(Actor::TICK);
	return true;
}

// Java: public void updateVisibility() (:308-312)
//   if (ghoul != null && ghoul.sprite != null){
//       ghoul.sprite.visible = Dungeon.level.heroFOV[ghoul.pos];
//   }
// The link's host sprite is hidden while the downed Ghoul is outside the
// hero's FOV; GameScene.afterObserve calls this for every Ghoul's links.
void Ghoul::GhoulLifeLink::updateVisibility() {
	if (ghoul == nullptr) return;
	actors::sprites::CharSprite* const sprite =
		static_cast<Char&>(*ghoul).sprite;
	if (sprite == nullptr) return;
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"GhoulLifeLink::updateVisibility(): Dungeon.level is null (Java "
			"NPEs at Dungeon.level.heroFOV, Ghoul.java:310)");
	}
	levels::Level& level = *Dungeon::level;
	requireLevelCell(level, ghoul->pos, "GhoulLifeLink::updateVisibility()");
	sprite->visible =
		level.heroFOV[static_cast<std::size_t>(ghoul->pos)] != 0;
}

// Port-only: the Ghoul half of GameScene.afterObserve() (GameScene.java:
// 1513-1520). The scene owns the sprite loop there; this helper owns the
// Ghoul-specific part so the scene only needs one call.
void Ghoul::updateLifeLinkVisibility(levels::Level& level) {
	for (const spd::Ref<Mob>& mob : level.mobs) {
		if (mob == nullptr) continue;
		// Java: mob instanceof Ghoul. The exact name is the -fno-rtti form;
		// the two unported subclasses cannot exist, so an unknown name is
		// skipped instead of refusing (this runs on every observe).
		if (std::strcmp(mob->javaClassName(), kName) != 0) continue;
		for (const spd::Ref<buffs::Buff>& b : mob->buffs(kLifeLinkName)) {
			static_cast<GhoulLifeLink*>(b.get())->updateVisibility();
		}
	}
}

// Java: public void set(int turns, Ghoul ghoul) (:314-317)
void Ghoul::GhoulLifeLink::set(int32_t turns, spd::Ref<Ghoul> ghoul) {
	this->ghoul = ghoul;
	turnsToRevive = turns;
}

// Java: @Override public void fx(boolean on) (:319-325)
//   if (on && ghoul != null && ghoul.sprite == null) {
//       GameScene.addSprite(ghoul);
//       ((GhoulSprite)ghoul.sprite).crumple();
//   }
void Ghoul::GhoulLifeLink::fx(bool on) {
	if (on && ghoul != nullptr &&
	    static_cast<Char&>(*ghoul).sprite == nullptr) {
		// TODO(Wave 65 lane B): GameScene::addSprite(Mob) is not declared by
		// this build's GameScene.h (the scene is lane A). GhoulSprite::crumple
		// itself is ported, so once addSprite links the sprite this tail is a
		// direct call.
		unportedMethod("GhoulLifeLink::fx()",
		               "GameScene::addSprite (Ghoul.java:321-325)");
	}
}

// Java: @Override public void detach() (:327-338)
//   super.detach();
//   Ghoul newHost = searchForHost(ghoul);
//   if (newHost != null) { attachTo(newHost); timeToNow(); }
//   else { ghoul.beingLifeLinked = false; ghoul.die(this); }
void Ghoul::GhoulLifeLink::detach() {
	Buff::detach();

	if (ghoul == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"GhoulLifeLink::detach(): ghoul is null (Java NPEs at "
			"searchForHost's argument, Ghoul.java:330)");
	}
	const spd::Ref<Ghoul> newHost = searchForHost(*ghoul);
	if (newHost != nullptr) {
		attachTo(*newHost);
		timeToNow();
	} else {
		ghoul->beingLifeLinked = false;
		ghoul->dieWhileLifeLinked();
	}
}

// Java: @Override public void storeInBundle(Bundle bundle) (:343-348)
void Ghoul::GhoulLifeLink::storeInBundle(spd::Bundle& bundle) const {
	Buff::storeInBundle(bundle);
	// Java: bundle.put(GHOUL, ghoul); bundle.put(LEFT, turnsToRevive);
	// A null ghoul writes nothing, exactly like Java's put(key, null).
	bundle.putBundlable(GHOUL, ghoul.get());
	bundle.putInt(LEFT, turnsToRevive);
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:350-356)
void Ghoul::GhoulLifeLink::restoreFromBundle(spd::Bundle& bundle) {
	Buff::restoreFromBundle(bundle);

	spd::Bundlable* const raw = bundle.get(GHOUL);
	if (raw == nullptr) {
		// Java: ghoul = (Ghoul) bundle.get(GHOUL);
		//       ghoul.beingLifeLinked = true;  <- NPE when the key is absent
		spd::throwJavaException(
			"NullPointerException",
			"GhoulLifeLink::restoreFromBundle(): the \"%s\" member is "
			"missing (Java NPEs at ghoul.beingLifeLinked, Ghoul.java:354)",
			GHOUL);
	}
	if (std::strcmp(raw->javaClassName(), kName) != 0) {
		// Java's blind (Ghoul) cast: a non-Ghoul is a ClassCastException.
		spd::throwJavaException(
			"ClassCastException",
			"GhoulLifeLink::restoreFromBundle(): \"%s\" restored a %s, not "
			"a Ghoul (Java's (Ghoul) cast, Ghoul.java:353)",
			GHOUL, raw->javaClassName());
	}
	ghoul = spd::Ref<Ghoul>(static_cast<Ghoul*>(raw));
	// Java: ghoul.beingLifeLinked = true; (:354)
	ghoul->beingLifeLinked = true;
	turnsToRevive = bundle.getInt(LEFT);
}

// Java: public static Ghoul searchForHost(Ghoul dieing) (:358-375)
spd::Ref<Ghoul> Ghoul::GhoulLifeLink::searchForHost(Ghoul& dieing) {
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"GhoulLifeLink::searchForHost(): Dungeon.level is null (Java "
			"NPEs at Dungeon.level.length, Ghoul.java:366)");
	}
	levels::Level& level = *Dungeon::level;

	for (const spd::Ref<Actor>& a : Actor::chars()) {
		Char* const ch = a->asChar();
		if (ch == nullptr) {
			spd::throwJavaException(
				"IllegalStateException",
				"GhoulLifeLink::searchForHost(): Actor.chars() held a "
				"non-Char");
		}
		// Java: ch != dieing
		if (ch == &dieing) continue;

		// Java: ch instanceof Ghoul. The exact name is the -fno-rtti form;
		// the two unported subclasses are guarded below, after Java's
		// alignment/freeze filters (so a mismatching one is still skipped
		// exactly like Java).
		const char* const name = ch->javaClassName();
		const bool isGhoul = std::strcmp(name, kName) == 0;
		const bool isUnportedGhoul =
			std::strcmp(name, kDKGhoul) == 0 ||
			std::strcmp(name, kVaultGhoul) == 0;
		if (!isGhoul && !isUnportedGhoul) continue;

		// Java: ch.alignment == dieing.alignment
		if (ch->alignment != dieing.alignment) continue;
		// Java: ch.buff(Challenge.SpectatorFreeze.class) == null
		if (ch->buff(kSpectatorFreeze) != nullptr) continue;

		if (isUnportedGhoul) {
			unportedMethod(
				"GhoulLifeLink::searchForHost()",
				"DwarfKing.DKGhoul / VaultGhoul (both extend Ghoul but are "
				"not ported)");
		}

		// Java: if (ch.fieldOfView == null) {
		//           ch.fieldOfView = new boolean[Dungeon.level.length()];
		//           Dungeon.level.updateFieldOfView(ch, ch.fieldOfView);
		//       } (:365-368)
		if (ch->fieldOfView.empty()) {
			ch->fieldOfView.assign(static_cast<std::size_t>(level.length()),
			                       0);
			level.updateFieldOfView(*ch, ch->fieldOfView);
		}

		// Java: if (ch.fieldOfView[dieing.pos]
		//           || Dungeon.level.distance(ch.pos, dieing.pos) < 4)
		//           return (Ghoul) ch; (:369-371)
		if (fieldOfViewAt(*ch, dieing.pos,
		                  "GhoulLifeLink::searchForHost()") ||
		    level.distance(ch->pos, dieing.pos) < 4) {
			return std::static_pointer_cast<Ghoul>(a);
		}
	}
	return nullptr;
}

const char* Ghoul::GhoulLifeLink::javaClassName() const {
	return kLifeLinkName;
}

bool Ghoul::GhoulLifeLink::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kLifeLinkName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Ghoul::GhoulLifeLink::messageClass() const {
	static const messages::MessageClass kChain{
		kLifeLinkName, Buff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// Private helpers.
// ---------------------------------------------------------------------------

// The Ref `this` needs wherever Java passed the Ghoul into the level or the
// scheduler. Mirrors Mob::selfRef (private there).
spd::Ref<Ghoul> Ghoul::selfRef() {
	if (weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Ghoul::selfRef(): this Ghoul has no shared owner; construct it "
			"with spd::makeRef or the class registry");
	}
	return std::static_pointer_cast<Ghoul>(shared_from_this());
}

// Java: (Ghoul) Actor.findById(partnerID) (:201, :218). Java's cast throws on
// a non-Ghoul; the unported subclasses would cast successfully but cannot be
// built, so they refuse loudly.
spd::Ref<Ghoul> Ghoul::findPartner() {
	const spd::Ref<Actor> found = Actor::findById(partnerID);
	if (found == nullptr) return nullptr;

	Char* const ch = found->asChar();
	if (ch == nullptr) {
		spd::throwJavaException(
			"ClassCastException",
			"Ghoul::findPartner(): actor id %d is not a Char (Java's (Ghoul) "
			"cast would throw)", partnerID);
	}

	const char* const name = ch->javaClassName();
	if (std::strcmp(name, kName) == 0) {
		return std::static_pointer_cast<Ghoul>(found);
	}
	if (std::strcmp(name, kDKGhoul) == 0 ||
	    std::strcmp(name, kVaultGhoul) == 0) {
		unportedMethod(
			"Ghoul::findPartner()",
			"DwarfKing.DKGhoul / VaultGhoul (both extend Ghoul but are not "
			"ported)");
	}
	spd::throwJavaException(
		"ClassCastException",
		"Ghoul::findPartner(): partner id %d is a %s, not a Ghoul (Java's "
		"(Ghoul) cast, Ghoul.java:201)", partnerID, name);
}

// Java's `ghoul.die(this)` (:260, :336): the GhoulLifeLink cause makes Ghoul.die
// skip the life-link search and run Mob.die.
void Ghoul::dieWhileLifeLinked() {
	beingLifeLinked = false;
	Mob::die();
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
