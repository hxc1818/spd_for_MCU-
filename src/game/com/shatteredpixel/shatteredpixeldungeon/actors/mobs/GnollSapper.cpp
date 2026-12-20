// SPD-MCU -- port of ...actors.mobs.GnollSapper. See GnollSapper.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/GnollSapper.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <optional>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/GnollGeomancer.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/GnollGuard.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/watabou/utils/GameMath.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

using spd::game::com::watabou::utils::GameMath;
using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollSapper";
const char* const kGnollGuard =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGuard";
const char* const kGnollGeomancer =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGeomancer";

// Java's save keys (:237-244).
const char* const SPAWN_POS = "spawn_pos";
const char* const PARTNER_ID = "partner_id";
const char* const ABILITY_COOLDOWN = "ability_cooldown";
const char* const LAST_ABILITY_WAS_ROCKFALL = "last_ability_was_rockfall";
const char* const ROCK_FROM_POS = "rock_from_pos";
const char* const ROCK_TO_POS = "rock_to_pos";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollSapper",
	GnollSapper);

levels::Level& levelOrThrow(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

bool isA(const Char* ch, const char* name) {
	return ch != nullptr && std::strcmp(ch->javaClassName(), name) == 0;
}

}  // namespace

// Java's instance initializer (:39-56), then the abilityCooldown field
// initializer (:61).
GnollSapper::GnollSapper() {
	// always acts after guards, makes it easier to kite them into attacks
	actPriority_ = Actor::MOB_PRIO - 1;

	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.GnollSapperSprite";

	HP = HT = 45;
	defenseSkill_ = 15;

	EXP = 10;
	maxLvl = -2;

	properties_.add(Char::Property::MINIBOSS);

	HUNTING = spd::makeRef<Hunting>(*this);
	WANDERING = spd::makeRef<Wandering>(*this);
	state = SLEEPING;

	abilityCooldown = Random::NormalIntRange(4, 6);
}

const char* GnollSapper::javaClassName() const {
	return kName;
}

// Java: public void linkPartner(Char c) (:67-75)
void GnollSapper::linkPartner(Char* c) {
	losePartner();
	if (c == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"GnollSapper::linkPartner(): c is null (Java NPEs at c.id, "
			"GnollSapper.java:69)");
	}
	partnerID = c->id();
	if (isA(c, kGnollGuard)) {
		static_cast<GnollGuard&>(*c).linkSapper(this);
	} else if (isA(c, kGnollGeomancer)) {
		static_cast<GnollGeomancer&>(*c).linkSapper(this);
	}
}

// Java: public void losePartner() (:77-86)
void GnollSapper::losePartner() {
	if (partnerID != -1) {
		const spd::Ref<Actor> actor = Actor::findById(partnerID);
		if (actor) {
			Char* const ch = actor->asChar();
			if (isA(ch, kGnollGuard)) {
				static_cast<GnollGuard&>(*ch).loseSapper();
			} else if (isA(ch, kGnollGeomancer)) {
				static_cast<GnollGeomancer&>(*ch).loseSapper();
			}
		}
		partnerID = -1;
	}
}

// Java: public Actor getPartner() (:88-90)
spd::Ref<Actor> GnollSapper::getPartner() {
	return Actor::findById(partnerID);
}

// Java: @Override public void die(Object cause) (:92-96)
void GnollSapper::die() {
	Mob::die();
	losePartner();
}

// Java: return Random.NormalIntRange( 1, 6 ); (:100)
int32_t GnollSapper::damageRoll() {
	return Random::NormalIntRange(1, 6);
}

// Java: return 18; (:105)
int32_t GnollSapper::attackSkill(Char* target) {
	(void)target;
	return 18;
}

// Java: @Override public void damage(int dmg, Object src) (:108-112)
void GnollSapper::damage(int32_t dmg, const Char::DamageSource& src) {
	Mob::damage(dmg, src);
	// Java: abilityCooldown -= dmg/10f; -- int compound assignment truncates.
	abilityCooldown = static_cast<int32_t>(
		static_cast<float>(abilityCooldown) -
		static_cast<float>(dmg) / 10.0f);
}

// Java: return super.drRoll() + Random.NormalIntRange(0, 6); (:116)
int32_t GnollSapper::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 6);
}

// Java: @Override public boolean reset() (:119-122) -- return true.
bool GnollSapper::reset() {
	return true;
}

// Java: @Override public float spawningWeight() (:124-127) -- return 0.
float GnollSapper::spawningWeight() {
	return 0.0f;
}

// Java: @Override protected boolean act() (:129-148)
bool GnollSapper::act() {
	if (throwingRockFromPos != -1) {
		levels::Level& level = levelOrThrow("GnollSapper::act()");
		if (throwingRockFromPos < 0 ||
		    static_cast<std::size_t>(throwingRockFromPos) >=
		        level.map.size()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"GnollSapper::act(): map[%d] outside the %d-cell level "
				"(GnollSapper.java:133)",
				throwingRockFromPos, static_cast<int>(level.map.size()));
		}
		const bool attacked =
			level.map[static_cast<std::size_t>(throwingRockFromPos)] ==
			levels::Terrain::MINE_BOULDER;

		if (attacked) {
			GnollGeomancer::doRockThrowAttack(this, throwingRockFromPos,
			                                  throwingRockToPos);
		}

		throwingRockFromPos = -1;
		throwingRockToPos = -1;

		spend(Actor::TICK);
		return !attacked;
	}
	return Mob::act();
}

// Java: @Override public void storeInBundle(Bundle bundle) (:246-257)
void GnollSapper::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putInt(PARTNER_ID, partnerID);
	bundle.putInt(SPAWN_POS, spawnPos);

	bundle.putInt(ABILITY_COOLDOWN, abilityCooldown);
	bundle.putBool(LAST_ABILITY_WAS_ROCKFALL, lastAbilityWasRockfall);

	bundle.putInt(ROCK_FROM_POS, throwingRockFromPos);
	bundle.putInt(ROCK_TO_POS, throwingRockToPos);
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:259-270)
void GnollSapper::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	partnerID = bundle.getInt(PARTNER_ID);
	spawnPos = bundle.getInt(SPAWN_POS);

	abilityCooldown = bundle.getInt(ABILITY_COOLDOWN);
	lastAbilityWasRockfall = bundle.getBoolean(LAST_ABILITY_WAS_ROCKFALL);

	throwingRockFromPos = bundle.getInt(ROCK_FROM_POS);
	throwingRockToPos = bundle.getInt(ROCK_TO_POS);
}

// Java: public class Hunting extends Mob.Hunting (:150-228)
bool GnollSapper::Hunting::act(bool enemyInFOV, bool justAlerted) {
	GnollSapper& self = sapper_;
	levels::Level& level = levelOrThrow("GnollSapper$Hunting::act()");

	if (!enemyInFOV) {
		if (level.distance(self.spawnPos, self.target) > 3) {
			// don't chase something more than a few tiles out of spawning
			// position
			self.target = self.pos;
		}
		return Mob::Hunting::act(enemyInFOV, justAlerted);
	}

	self.enemySeen = true;
	Char* const enemy = self.enemy;
	if (enemy == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"GnollSapper$Hunting::act(): enemy is null "
			"(GnollSapper.java:169)");
	}

	// Java: getPartner() instanceof Mob && ((Mob) getPartner()).alignment
	//         != alignment.
	// -fno-rtti cannot test `instanceof Mob`; asChar() rejects the non-Char
	// actors (buffs), and every linkPartner() caller in the tree links a Mob,
	// so reading Char::alignment is exact for every representable partner.
	const spd::Ref<Actor> partnerActor = self.getPartner();
	if (partnerActor && partnerActor->asChar() != nullptr &&
	    partnerActor->asChar()->alignment != self.alignment) {
		self.losePartner();
	}

	if (Actor::findById(self.partnerID) != nullptr &&
	    level.distance(self.pos, enemy->pos) <= 3) {
		const spd::Ref<Actor> actor = Actor::findById(self.partnerID);
		Char* const partnerChar = actor ? actor->asChar() : nullptr;
		if (partnerChar == nullptr) {
			// Java: (Mob) Actor.findById(partnerID) -- a ClassCastException
			// for a non-Mob actor. Every linkPartner caller in the tree links
			// a Mob, so this only fires on impossible state.
			spd::throwJavaException(
				"ClassCastException",
				"GnollSapper$Hunting::act(): partner is not a Mob "
				"(GnollSapper.java:170)");
		}
		Mob& partner = static_cast<Mob&>(*partnerChar);
		if (partner.state == partner.SLEEPING) {
			partner.notice();
		}
		if (enemy != &partner) {
			partner.target = enemy->pos;
			partner.aggro(enemy);
		}
	}

	// Java's post-decrement: the field is decremented even when the branch is
	// not taken.
	const bool abilityReady = self.abilityCooldown-- <= 0;
	if (abilityReady) {
		bool targetNextToBarricade = false;
		for (const int32_t i : PathFinder::NEIGHBOURS8) {
			const int32_t cell = enemy->pos + i;
			if (cell < 0 ||
			    static_cast<std::size_t>(cell) >= level.map.size()) {
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"GnollSapper$Hunting::act(): map[%d] outside the "
					"%d-cell level (GnollSapper.java:183)",
					cell, static_cast<int>(level.map.size()));
			}
			const int32_t terrain = level.map[static_cast<std::size_t>(cell)];
			if (terrain == levels::Terrain::BARRICADE ||
			    terrain == levels::Terrain::ENTRANCE) {
				targetNextToBarricade = true;
				break;
			}
		}

		// 50/50 to either throw a rock or do rockfall, but never do rockfall
		// twice unless target is next to a barricade, then always try to
		// throw unless nothing to throw, then always rockfall
		std::optional<mechanics::Ballistica> aim =
			GnollGeomancer::prepRockThrowAttack(enemy, &self);
		if (aim.has_value() &&
		    (targetNextToBarricade || self.lastAbilityWasRockfall ||
		     Random::Int(2) == 0)) {
			self.lastAbilityWasRockfall = false;
			if (!aim->sourcePos.has_value() ||
			    !aim->collisionPos.has_value()) {
				spd::throwJavaException(
					"NullPointerException",
					"GnollSapper$Hunting::act(): sourcePos/collisionPos is "
					"null (GnollSapper.java:197-198)");
			}
			self.throwingRockFromPos = *aim->sourcePos;
			self.throwingRockToPos = *aim->collisionPos;

			const float delay = GameMath::gate(
				Actor::TICK,
				static_cast<float>(static_cast<int32_t>(
					std::ceil(static_cast<double>(enemy->cooldown())))),
				3.0f * Actor::TICK);
			// Java (:201-204): the warn path from the rock's source to its
			// collision cell, one reticle per cell.
			const mechanics::Ballistica warnPath(
				*aim->sourcePos, *aim->collisionPos,
				mechanics::Ballistica::STOP_SOLID);
			for (const int32_t i : warnPath.subPath(0, warnPath.dist)) {
				scenes::GameScene::targetedCell(i, delay);
			}

			if (Dungeon::hero) Dungeon::hero->interrupt();
			self.abilityCooldown = Random::NormalIntRange(4, 6);
			self.spend(delay);
			return true;
		}
		if (GnollGeomancer::prepRockFallAttack(enemy, &self, 2, true)) {
			self.lastAbilityWasRockfall = true;
			if (Dungeon::hero) Dungeon::hero->interrupt();
			self.spend(GameMath::gate(
				Actor::TICK,
				static_cast<float>(static_cast<int32_t>(
					std::ceil(static_cast<double>(enemy->cooldown())))),
				3.0f * Actor::TICK));
			self.abilityCooldown = Random::NormalIntRange(4, 6);
			return true;
		}
	}

	// does not approach an enemy it can see, but does melee if in range
	if (self.canAttack(enemy)) {
		return Mob::Hunting::act(enemyInFOV, justAlerted);
	}
	self.spend(Actor::TICK);
	return true;
}

// Java: public class Wandering extends Mob.Wandering (:230-235)
int32_t GnollSapper::Wandering::randomDestination() {
	return sapper_.spawnPos;
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
