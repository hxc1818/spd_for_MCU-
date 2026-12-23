// SPD-MCU -- port of ...actors.mobs.Spinner. See Spinner.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Spinner.h"

#include <cstdint>
#include <cstring>

#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AscensionChallenge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Spinner";

// Java: private static final String WEB_COOLDOWN = "web_cooldown"; (:77)
const char* const WEB_COOLDOWN = "web_cooldown";
// Java: private static final String LAST_ENEMY_POS = "last_enemy_pos"; (:78)
const char* const LAST_ENEMY_POS = "last_enemy_pos";

// -fno-rtti: exact dotted names stand in for Java's class literals.
const char* const kPoison =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";
const char* const kWeb =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Web";
const char* const kTerror =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror";
const char* const kDread =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Dread";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Spinner", Spinner);

// Java dereferences Dungeon.level directly (NPE when null).
levels::Level& currentLevel(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes boolean[] unchecked and throws on a bad cell; BoolArray is a
// std::vector, so reproduce Java's throw instead of reading out of bounds.
bool passableAt(levels::Level& level, int32_t cell) {
	const watabou::utils::BoolArray& a = level.passable;
	if (cell < 0 || static_cast<size_t>(cell) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "Spinner: passable[%d], length %d", cell,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(cell)] != 0;
}

bool heroFovAt(levels::Level& level, int32_t cell) {
	const watabou::utils::BoolArray& a = level.heroFOV;
	if (cell < 0 || static_cast<size_t>(cell) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "Spinner: heroFOV[%d], length %d", cell,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(cell)] != 0;
}

// Java's PathFinder.CIRCLE8[i] throws at i >= 8; shootWeb() relies on that
// when the web cell is not an 8-neighbour of the enemy.
int32_t circle8At(int32_t index) {
	if (index < 0 ||
	    static_cast<size_t>(index) >= PathFinder::CIRCLE8.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Spinner: PathFinder.CIRCLE8[%d], length %d", index,
			static_cast<int>(PathFinder::CIRCLE8.size()));
	}
	return PathFinder::CIRCLE8[static_cast<size_t>(index)];
}

}  // namespace

// Java's instance initializer (:43-57) plus the later resistances/immunities
// blocks (:220-226).
Spinner::Spinner() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.SpinnerSprite";

	HP = HT = 50;
	defenseSkill_ = 17;

	EXP = 9;
	maxLvl = 17;

	loot = "com.shatteredpixel.shatteredpixeldungeon.items.food.MysteryMeat";
	lootChance_ = 0.125f;

	HUNTING = spd::makeRef<Hunting>(*this);
	FLEEING = spd::makeRef<Fleeing>(*this);

	// Java: { resistances.add(Poison.class); } (:220-222)
	resistances.add(spd::String(kPoison));
	// Java: { immunities.add(Web.class); } (:224-226)
	immunities.add(spd::String(kWeb));
}

// Java: WANDERING = ... is not overridden; HUNTING/FLEEING = new ...();
// Out-of-line so the Spinner-to-Mob reference conversion sees a complete
// Spinner (Thief does the same).
Spinner::Hunting::Hunting(Spinner& s) : Mob::Hunting(s), spinner_(s) {}

Spinner::Fleeing::Fleeing(Spinner& s) : Mob::Fleeing(s), spinner_(s) {}

const char* Spinner::javaClassName() const {
	return kName;
}

// Java: return Random.NormalIntRange(10, 20); (:61)
int32_t Spinner::damageRoll() {
	return Random::NormalIntRange(10, 20);
}

// Java: return 22; (:66)
int32_t Spinner::attackSkill(Char* target) {
	(void)target;
	return 22;
}

// Java: return super.drRoll() + Random.NormalIntRange(0, 6); (:71)
// Sequenced explicitly: both calls draw from Random and C++ does not order the
// operands of `+`, while Java evaluates left to right.
int32_t Spinner::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 6);
}

// Java: @Override protected boolean act() (:94-117).
bool Spinner::act() {
	if (state == HUNTING || state == FLEEING) {
		webCoolDown--;
	}

	const spd::Ref<AiState> lastState = state;
	const bool result = Mob::act();

	// We only want to update target position once per turn, so if switched
	// from wandering, wait for a moment. Also avoid updating when we visually
	// shot a web this turn (don't want to change the position).
	if (!(lastState == WANDERING && state == HUNTING)) {
		if (!shotWebVisually) {
			if (enemy != nullptr && enemySeen) {
				lastEnemyPos = enemy->pos;
			} else {
				// Java: lastEnemyPos = Dungeon.hero.pos;
				Char* const hero = Dungeon::heroChar();
				if (hero == nullptr) {
					spd::throwJavaException(
						"NullPointerException",
						"Spinner::act(): Dungeon.hero is null (Spinner.java:110)");
				}
				lastEnemyPos = hero->pos;
			}
		}
		shotWebVisually = false;
	}

	return result;
}

// Java: @Override public int attackProc(Char enemy, int damage) (:119-133).
int32_t Spinner::attackProc(Char* enemy, int32_t damage) {
	damage = Char::attackProc(enemy, damage);
	if (Random::Int(2) == 0) {
		// 15 or 18 total dmg
		const int32_t baseDuration = Random::IntRange(8, 9);

		// we only use half the ascension modifier here as total poison dmg
		// doesn't scale linearly
		// duration = Math.round(duration *
		//                       (AscensionChallenge.statModifier(this)/2f +
		//                        0.5f));
		const int32_t duration = spd::Math::round(
			static_cast<float>(baseDuration) *
			(buffs::AscensionChallenge::statModifier(*this) / 2.0f + 0.5f));

		// Java: Buff.affect(enemy, Poison.class).set(duration);
		if (enemy == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Spinner::attackProc(): enemy is null (Java NPE'd in "
				"Buff.affect, Spinner.java:127)");
		}
		if (enemy->weak_from_this().expired()) {
			spd::throwJavaException(
				"IllegalStateException",
				"Spinner::attackProc(): %s has no shared owner, so "
				"Buff::affect cannot take a Ref<Char> (Spinner.java:127)",
				enemy->javaClassName());
		}
		buffs::Buff::affect<buffs::Poison>(enemy->shared_from_this(), kPoison)
			->set(static_cast<float>(duration));

		webCoolDown = 0;
		state = FLEEING;
	}

	return damage;
}

// Java: public int webPos() (:137-179).
int32_t Spinner::webPos() {
	Char* const enemy = this->enemy;
	if (enemy == nullptr) return -1;

	// don't web a non-moving enemy that we're going to attack
	if (state != FLEEING && enemy->pos == lastEnemyPos && canAttack(enemy)) {
		return -1;
	}

	// Java:
	//   if (lastEnemyPos == enemy.pos)
	//       b = new Ballistica( enemy.pos, pos, Ballistica.WONT_STOP );
	//   else
	//       b = new Ballistica( lastEnemyPos, enemy.pos, Ballistica.WONT_STOP );
	// i.e. aim back at self when the enemy has not moved, otherwise in the
	// direction the enemy is moving.
	const bool enemyStatic = lastEnemyPos == enemy->pos;
	mechanics::Ballistica b(
		enemyStatic ? enemy->pos : lastEnemyPos,
		enemyStatic ? pos : enemy->pos,
		mechanics::Ballistica::WONT_STOP);

	int32_t collisionIndex = 0;
	for (int32_t i = 0; i < b.path.size(); i++) {
		if (b.path.get(i) == enemy->pos) {
			collisionIndex = i;
			break;
		}
	}

	// in case target is at the edge of the map and there are no more cells in
	// the path
	if (b.path.size() <= collisionIndex + 1) {
		return -1;
	}

	const int32_t webPosCell = b.path.get(collisionIndex + 1);

	// ensure we aren't shooting the web through walls
	const mechanics::Ballistica projectile(
		pos, webPosCell,
		mechanics::Ballistica::STOP_TARGET |
			mechanics::Ballistica::STOP_SOLID);
	// Java: int projectilePos = ...collisionPos; -- unboxing a null Integer
	// is an NPE.
	if (!projectile.collisionPos.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"Spinner::webPos(): Ballistica.collisionPos is null");
	}
	const int32_t projectilePos = *projectile.collisionPos;

	levels::Level& level = currentLevel("Spinner::webPos");
	if (webPosCell != enemy->pos && projectilePos == webPosCell &&
	    passableAt(level, webPosCell)) {
		return webPosCell;
	}
	return -1;
}

// Java: public void shootWeb() (:181-206).
void Spinner::shootWeb() {
	const int32_t webPosCell = webPos();
	if (webPosCell != -1) {
		if (enemy == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Spinner::shootWeb(): enemy is null (Spinner.java:186)");
		}

		int32_t i;
		for (i = 0; i < static_cast<int32_t>(PathFinder::CIRCLE8.size());
		     i++) {
			if ((enemy->pos + PathFinder::CIRCLE8[static_cast<size_t>(i)]) ==
			    webPosCell) {
				break;
			}
		}

		// spread to the tile hero was moving towards and the two adjacent ones
		const int32_t leftPos = enemy->pos + circle8At(left(i));
		const int32_t rightPos = enemy->pos + circle8At(right(i));

		levels::Level& level = currentLevel("Spinner::shootWeb");
		if (passableAt(level, leftPos)) applyWebToCell(leftPos);
		if (passableAt(level, webPosCell)) applyWebToCell(webPosCell);
		if (passableAt(level, rightPos)) applyWebToCell(rightPos);

		webCoolDown = 10;

		if (heroFovAt(level, enemy->pos)) {
			if (!Dungeon::hero) {
				spd::throwJavaException(
					"NullPointerException",
					"Spinner::shootWeb(): Dungeon.hero is null "
					"(Spinner.java:202)");
			}
			Dungeon::hero->interrupt();
		}
	}
	next();
}

// Java: protected void applyWebToCell(int cell) (:208-210).
//   GameScene.add( Blob.seed(cell, 20, Web.class) );
void Spinner::applyWebToCell(int cell) {
	const spd::Class* const webType = spd::findClass(kWeb);
	if (webType == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"Spinner::applyWebToCell(): Web is not registered");
	}

	// Blob.seed() then Web::seed() -> Level::updateCellFlags(), which
	// dispatches to the installed blobs (Blob::onUpdateCellFlags).
	const spd::Ref<blobs::Blob> web = blobs::Blob::seed(cell, 20, webType);
	if (!web) {
		// Java's GameScene.add(null) would NPE at Actor.add; Blob.seed only
		// returns null for a null type, which the check above rules out.
		spd::throwJavaException(
			"NullPointerException",
			"Spinner::applyWebToCell(): Blob.seed returned null");
	}

	// Java: GameScene.add(Blob) (GameScene.java:1147-1152):
	//   Actor.add(gas);
	//   if (scene != null) scene.addBlobSprite(gas);
	Actor::add(web);
	if (scenes::GameScene::scene != nullptr) {
		// Java: scene.addBlobSprite(gas) -- rendering only; the sprite and
		// BlobEmitter are unported. The scheduler half above is the gameplay.
	}
}

// Java: private int left(int direction) (:212-214).
int32_t Spinner::left(int32_t direction) {
	return direction == 0 ? 7 : direction - 1;
}

// Java: private int right(int direction) (:216-218).
int32_t Spinner::right(int32_t direction) {
	return direction == 7 ? 0 : direction + 1;
}

// Java: @Override public void storeInBundle(Bundle bundle) (:80-85).
void Spinner::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putInt(WEB_COOLDOWN, webCoolDown);
	bundle.putInt(LAST_ENEMY_POS, lastEnemyPos);
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:87-92).
void Spinner::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	webCoolDown = bundle.getInt(WEB_COOLDOWN);
	lastEnemyPos = bundle.getInt(LAST_ENEMY_POS);
}

// Java: private class Hunting extends Mob.Hunting (:228-247).
bool Spinner::Hunting::act(bool enemyInFOV, bool justAlerted) {
	if (enemyInFOV && spinner_.webCoolDown <= 0 &&
	    spinner_.lastEnemyPos != -1) {
		if (spinner_.webPos() != -1) {
			// Java: if (sprite != null &&
			//           (sprite.visible || enemy.sprite.visible))
			sprites::CharSprite* const selfSprite =
				static_cast<Char&>(spinner_).sprite;
			if (selfSprite != nullptr) {
				bool visible = selfSprite->visible;
				if (!visible) {
					if (spinner_.enemy == nullptr ||
					    spinner_.enemy->sprite == nullptr) {
						spd::throwJavaException(
							"NullPointerException",
							"Spinner::Hunting::act(): enemy sprite is null "
							"(Java NPEs at enemy.sprite.visible, "
							"Spinner.java:234)");
					}
					visible = spinner_.enemy->sprite->visible;
				}
				if (visible) {
					selfSprite->zap(spinner_.webPos());
					spinner_.shotWebVisually = true;
					return false;
				}
			}
			spinner_.shootWeb();
			return true;
		}
	}

	return Mob::Hunting::act(enemyInFOV, justAlerted);
}

// Java: private class Fleeing extends Mob.Fleeing (:249-274).
bool Spinner::Fleeing::act(bool enemyInFOV, bool justAlerted) {
	// Java: if (buff(Terror.class) == null && buff(Dread.class) == null &&
	//           enemyInFOV && enemy.buff(Poison.class) == null)
	// The && is kept in Java's order; enemy is only touched once enemyInFOV
	// is known true, exactly like the Java expression.
	if (spinner_.buff(kTerror) == nullptr &&
	    spinner_.buff(kDread) == nullptr && enemyInFOV) {
		if (spinner_.enemy == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Spinner::Fleeing::act(): enemy is null "
				"(Java NPE'd at enemy.buff, Spinner.java:254)");
		}
		if (spinner_.enemy->buff(kPoison) == nullptr) {
			spinner_.state = spinner_.HUNTING;
			return true;
		}
	}

	if (enemyInFOV && spinner_.webCoolDown <= 0 &&
	    spinner_.lastEnemyPos != -1) {
		if (spinner_.webPos() != -1) {
			// Java: if (sprite != null &&
			//           (sprite.visible || enemy.sprite.visible))
			sprites::CharSprite* const selfSprite =
				static_cast<Char&>(spinner_).sprite;
			if (selfSprite != nullptr) {
				bool visible = selfSprite->visible;
				if (!visible) {
					if (spinner_.enemy == nullptr ||
					    spinner_.enemy->sprite == nullptr) {
						spd::throwJavaException(
							"NullPointerException",
							"Spinner::Fleeing::act(): enemy sprite is null "
							"(Java NPEs at enemy.sprite.visible, "
							"Spinner.java:261)");
					}
					visible = spinner_.enemy->sprite->visible;
				}
				if (visible) {
					selfSprite->zap(spinner_.webPos());
					spinner_.shotWebVisually = true;
					return false;
				}
			}
			spinner_.shootWeb();
			return true;
		}
	}

	return Mob::Fleeing::act(enemyInFOV, justAlerted);
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
