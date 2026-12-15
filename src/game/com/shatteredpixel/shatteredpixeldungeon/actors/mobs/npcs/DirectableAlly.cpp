// SPD-MCU -- port of ...actors.mobs.npcs.DirectableAlly (SPN v4.0.3),
// implementation. DirectableAlly.h owns the scope and the seam notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/DirectableAlly.h"

#include <cstddef>
#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {
namespace npcs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.DirectableAlly";

// Java: private static final String DEFEND_POS = "defend_pos";
// private static final String MOVING_TO_DEFEND = "moving_to_defend"; (:100-101)
const char* const DEFEND_POS = "defend_pos";
const char* const MOVING_TO_DEFEND = "moving_to_defend";

levels::Level& levelOrThrow(const char* method) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", method);
	}
	return *Dungeon::level;
}

bool heroFovAt(levels::Level& level, int cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: heroFOV[%d], length %d",
			where, cell, static_cast<int>(level.heroFOV.size()));
	}
	return level.heroFOV[static_cast<size_t>(cell)] != 0;
}

Char* heroOrThrow(const char* method) {
	Char* const hero = Dungeon::heroChar();
	if (hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.hero is null", method);
	}
	return hero;
}

}  // namespace

// Java's instance initializer (:32-42).
DirectableAlly::DirectableAlly() {
	alignment = Char::Alignment::ALLY;
	intelligentAlly = true;
	WANDERING = spd::makeRef<Wandering>(*this);
	HUNTING = spd::makeRef<Hunting>(*this);
	state = WANDERING;

	// before other mobs
	actPriority_ = MOB_PRIO + 1;
}

// Java: public void defendPos( int cell ) (:49-54).
void DirectableAlly::defendPos(int cell) {
	defendingPos = cell;
	movingToDefendPos = true;
	aggro(nullptr);
	state = WANDERING;
}

// Java: public void clearDefensingPos() (:56-59).
void DirectableAlly::clearDefensingPos() {
	defendingPos = -1;
	movingToDefendPos = false;
}

// Java: public void followHero() (:61-66).
void DirectableAlly::followHero() {
	defendingPos = -1;
	movingToDefendPos = false;
	aggro(nullptr);
	state = WANDERING;
}

// Java: public void targetChar( Char ch ) (:68-73).
void DirectableAlly::targetChar(Char* ch) {
	if (ch == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"DirectableAlly::targetChar(): ch is null (Java NPE'd at ch.pos)");
	}
	defendingPos = -1;
	movingToDefendPos = false;
	aggro(ch);
	target = ch->pos;
}

// Java: @Override public void aggro(Char ch) (:75-81). C++ shadow.
void DirectableAlly::aggro(Char* ch) {
	enemy = ch;
	if (!movingToDefendPos && state != PASSIVE) {
		state = HUNTING;
	}
}

// Java: public void directTocell( int cell ) (:83-98).
void DirectableAlly::directTocell(int cell) {
	levels::Level& level = levelOrThrow("DirectableAlly::directTocell()");

	if (!heroFovAt(level, cell, "DirectableAlly::directTocell()") ||
	    Actor::findChar(cell) == nullptr ||
	    (Actor::findChar(cell) != Dungeon::hero.get() &&
	     Actor::findChar(cell)->alignment != Char::Alignment::ENEMY)) {
		defendPos(cell);
		return;
	}

	if (Actor::findChar(cell) == Dungeon::hero.get()) {
		followHero();
	} else if (Actor::findChar(cell)->alignment == Char::Alignment::ENEMY) {
		targetChar(Actor::findChar(cell));
	}
}

// Java: @Override public void storeInBundle(Bundle bundle) (:103-108).
void DirectableAlly::storeInBundle(spd::Bundle& bundle) const {
	NPC::storeInBundle(bundle);
	bundle.putInt(DEFEND_POS, defendingPos);
	bundle.putBool(MOVING_TO_DEFEND, movingToDefendPos);
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:110-115).
void DirectableAlly::restoreFromBundle(spd::Bundle& bundle) {
	NPC::restoreFromBundle(bundle);
	if (bundle.contains(DEFEND_POS)) defendingPos = bundle.getInt(DEFEND_POS);
	movingToDefendPos = bundle.getBoolean(MOVING_TO_DEFEND);
}

// ---------------------------------------------------------------------------
// Wandering
// ---------------------------------------------------------------------------

DirectableAlly::Wandering::Wandering(DirectableAlly& ally)
	: Mob::Wandering(ally), ally_(ally) {}

// Java: @Override public boolean act( boolean enemyInFOV, boolean justAlerted )
// (:120-155).
bool DirectableAlly::Wandering::act(bool enemyInFOV, bool justAlerted) {
	(void)justAlerted;
	levels::Level& level = levelOrThrow("DirectableAlly$Wandering::act()");

	if (enemyInFOV && ally_.attacksAutomatically &&
	    !ally_.movingToDefendPos &&
	    (ally_.defendingPos == -1 ||
	     !heroFovAt(level, ally_.defendingPos,
	                "DirectableAlly$Wandering::act()") ||
	     ally_.canAttack(ally_.enemy))) {
		ally_.enemySeen = true;

		ally_.notice();
		ally_.alerted = true;
		ally_.state = ally_.HUNTING;
		ally_.target = ally_.enemy->pos;
	} else {
		ally_.enemySeen = false;

		const int oldPos = ally_.pos;
		Char* const hero = heroOrThrow("DirectableAlly$Wandering::act()");
		ally_.target = ally_.defendingPos != -1 ? ally_.defendingPos : hero->pos;
		// always move towards the hero when wandering
		if (ally_.getCloser(ally_.target)) {
			ally_.spend(1.0f / ally_.speed());
			if (ally_.pos == ally_.defendingPos) ally_.movingToDefendPos = false;
			return ally_.moveSprite(oldPos, ally_.pos);
		} else {
			// if it can't move closer to defending pos, then give up and
			// defend current position
			if (ally_.movingToDefendPos) {
				ally_.defendingPos = ally_.pos;
				ally_.movingToDefendPos = false;
			}
			ally_.spend(Actor::TICK);
		}
	}
	return true;
}

// ---------------------------------------------------------------------------
// Hunting
// ---------------------------------------------------------------------------

DirectableAlly::Hunting::Hunting(DirectableAlly& ally)
	: Mob::Hunting(ally), ally_(ally) {}

// Java: @Override public boolean act(boolean enemyInFOV, boolean justAlerted)
// (:162-169).
bool DirectableAlly::Hunting::act(bool enemyInFOV, bool justAlerted) {
	levels::Level& level = levelOrThrow("DirectableAlly$Hunting::act()");
	if (enemyInFOV && ally_.defendingPos != -1 &&
	    heroFovAt(level, ally_.defendingPos, "DirectableAlly$Hunting::act()") &&
	    !ally_.canAttack(ally_.enemy)) {
		ally_.target = ally_.defendingPos;
		ally_.state = ally_.WANDERING;
		return true;
	}
	return Mob::Hunting::act(enemyInFOV, justAlerted);
}

const char* DirectableAlly::javaClassName() const {
	return kName;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs."
	"DirectableAlly",
	DirectableAlly);

}  // namespace

}  // namespace npcs
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
