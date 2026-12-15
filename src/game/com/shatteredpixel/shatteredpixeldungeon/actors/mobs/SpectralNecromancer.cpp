// SPD-MCU -- port of ...actors.mobs.SpectralNecromancer. See
// SpectralNecromancer.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/SpectralNecromancer.h"

#include <cstddef>
#include <cstring>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Wraith.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRemoveCurse.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	"SpectralNecromancer";
const char* const kWraithName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Wraith";
const char* const kTormentedSpiritName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.TormentedSpirit";

// Java: private static final String WRAITH_IDS = "wraith_ids"; (:84)
const char* const WRAITH_IDS = "wraith_ids";

// Loud refusal for a dependency that has no port yet. Same policy as the
// registry's unportedClass(): a silent skip would drop gameplay state.
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Java indexes boolean[] unchecked and throws when the cell is outside the
// level; the port's BoolArray is a std::vector, so reproduce Java's throw.
void requireCell(const levels::Level& level, int32_t cell, const char* where) {
	if (cell < 0 ||
	    static_cast<std::size_t>(cell) >=
	        static_cast<std::size_t>(level.length())) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: cell %d outside the %d-cell level", where, cell,
			level.length());
	}
}

levels::Level& levelOrThrow(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	"SpectralNecromancer",
	SpectralNecromancer);

}  // namespace

// Java's instance initializer (:42-44).
SpectralNecromancer::SpectralNecromancer() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites."
		"SpectralNecromancerSprite";
}

const char* SpectralNecromancer::javaClassName() const {
	return kName;
}

// Java: @Override protected boolean act() (:48-57)
bool SpectralNecromancer::act() {
	if (summoning && state != HUNTING) {
		summoning = false;
		// Java: if (sprite instanceof SpectralNecromancerSprite)
		//           ((SpectralNecromancerSprite)sprite).cancelSummoning();
		// -fno-rtti cannot ask the sprite's type; a real sprite refuses
		// rather than guessing whether it is a SpectralNecromancerSprite.
		if (static_cast<Char&>(*this).sprite != nullptr) {
			unportedMethod(
				"SpectralNecromancer::act()",
				"SpectralNecromancerSprite::cancelSummoning "
				"(SpectralNecromancer.java:52-54)");
		}
	}
	return Necromancer::act();
}

// Java: @Override public void rollToDropLoot() (:59-70)
void SpectralNecromancer::rollToDropLoot() {
	if (!Dungeon::hero) {
		spd::throwJavaException(
			"NullPointerException",
			"SpectralNecromancer::rollToDropLoot(): Dungeon.hero is null "
			"(Java NPEs at Dungeon.hero.lvl, SpectralNecromancer.java:61)");
	}
	if (Dungeon::hero->lvl > maxLvl + 2) {
		return;
	}

	// Java: super.rollToDropLoot(); (:63). Necromancer does not override it,
	// so the qualified call reaches Mob's body exactly like Java.
	Mob::rollToDropLoot();

	levels::Level& level = levelOrThrow(
		"SpectralNecromancer::rollToDropLoot()");

	int ofs;
	do {
		// Java: ofs = PathFinder.NEIGHBOURS8[Random.Int(8)]; (:66-68)
		ofs = PathFinder::NEIGHBOURS8[static_cast<std::size_t>(Random::Int(8))];
		requireCell(level, pos + ofs,
		            "SpectralNecromancer::rollToDropLoot()");
	} while (level.solid[static_cast<std::size_t>(pos + ofs)] &&
	         !level.passable[static_cast<std::size_t>(pos + ofs)]);

	// Java: Dungeon.level.drop( new ScrollOfRemoveCurse(), pos + ofs )
	//           .sprite.drop( pos ); (:69)
	level.drop(spd::makeRef<items::scrolls::ScrollOfRemoveCurse>(),
	           pos + ofs);
	// Heap and its sprite are unported; if drop() ever returns, the visual
	// tail still cannot run.
	unportedMethod(
		"SpectralNecromancer::rollToDropLoot()",
		"Heap::sprite.drop (SpectralNecromancer.java:69)");
}

// Java: @Override public void die(Object cause) (:72-82)
void SpectralNecromancer::die() {
	for (const int32_t ID : wraithIDs) {
		// Java: Actor a = Actor.findById(ID);
		//       if (a instanceof Wraith && ((Wraith)a).alignment == alignment)
		//           ((Wraith)a).die(null);
		const spd::Ref<Actor> a = Actor::findById(ID);
		if (a == nullptr) {
			continue;
		}
		Char* const c = a->asChar();
		if (c == nullptr) {
			continue;
		}
		const char* const name = c->javaClassName();
		if (std::strcmp(name, kWraithName) == 0) {
			if (c->alignment == alignment) {
				std::static_pointer_cast<Wraith>(a)->die();
			}
		} else if (std::strcmp(name, kTormentedSpiritName) == 0) {
			// Java's `instanceof Wraith` also matches the unported subclass.
			if (c->alignment == alignment) {
				unportedMethod(
					"SpectralNecromancer::die()",
					"TormentedSpirit (extends Wraith but is not ported, "
					"SpectralNecromancer.java:76)");
			}
		}
	}

	// Java: super.die(cause); (:81)
	Necromancer::die();
}

// Java: @Override public void storeInBundle(Bundle bundle) (:86-92)
void SpectralNecromancer::storeInBundle(spd::Bundle& bundle) const {
	Necromancer::storeInBundle(bundle);

	// Java: int[] wraithIDArr = new int[wraithIDs.size()]; ...
	//       bundle.put(WRAITH_IDS, wraithIDArr);
	std::vector<int> wraithIDArr;
	wraithIDArr.reserve(static_cast<std::size_t>(wraithIDs.size()));
	for (const int32_t wraithId : wraithIDs) {
		wraithIDArr.push_back(wraithId);
	}
	bundle.putIntArray(WRAITH_IDS, wraithIDArr);
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:94-101)
// Java's getIntArray throws when the key is missing; the port's Bundle follows
// org.json's opt-style fallback and returns an empty array. A game save always
// writes the key, so it round-trips exactly.
void SpectralNecromancer::restoreFromBundle(spd::Bundle& bundle) {
	Necromancer::restoreFromBundle(bundle);
	wraithIDs.clear();
	for (const int savedId : bundle.getIntArray(WRAITH_IDS)) {
		wraithIDs.add(savedId);
	}
}

// Java: @Override public void summonMinion() (:103-164)
void SpectralNecromancer::summonMinion() {
	levels::Level& level =
		levelOrThrow("SpectralNecromancer::summonMinion()");

	if (Actor::findChar(summoningPos) != nullptr) {
		int pushPos = pos;
		for (const int32_t c : PathFinder::NEIGHBOURS8) {
			const int32_t cell = summoningPos + c;
			requireCell(level, cell,
			            "SpectralNecromancer::summonMinion()");
			if (Actor::findChar(cell) == nullptr &&
			    level.passable[static_cast<std::size_t>(cell)] &&
			    (level.openSpace[static_cast<std::size_t>(cell)] ||
			     !Char::hasProp(Actor::findChar(summoningPos),
			                    Char::Property::LARGE)) &&
			    level.trueDistance(pos, cell) >
			        level.trueDistance(pos, pushPos)) {
				pushPos = cell;
			}
		}

		// no push if char is immovable
		if (Char::hasProp(Actor::findChar(summoningPos),
		                  Char::Property::IMMOVABLE)) {
			pushPos = pos;
		}

		// push enemy, or wait a turn if there is no valid pushing position
		if (pushPos != pos) {
			Char* const ch = Actor::findChar(summoningPos);
			if (ch == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"SpectralNecromancer::summonMinion(): the char at the "
					"summoning cell vanished (SpectralNecromancer.java:125)");
			}
			// Java: Actor.add( new Pushing( ch, ch.pos, pushPos ) );
			// Pushing is a purely visual actor; the sprite package is
			// unported, so the animation is skipped while the position change
			// below is kept. A real sprite refuses, like Ghoul.
			if (static_cast<Char&>(*ch).sprite != nullptr) {
				unportedMethod(
					"SpectralNecromancer::summonMinion()",
					"Pushing (SpectralNecromancer.java:125)");
			}

			// Java: ch.pos = pushPos; Dungeon.level.occupyCell( ch );
			ch->pos = pushPos;
			level.occupyCell(*ch);

		} else {
			Char* const blocker = Actor::findChar(summoningPos);
			if (blocker == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"SpectralNecromancer::summonMinion(): blocker is null "
					"(Java NPEs at blocker.alignment, "
					"SpectralNecromancer.java:133)");
			}
			if (blocker->alignment != alignment) {
				// Java: blocker.damage( Random.NormalIntRange(2, 10),
				//                       new SummoningBlockDamage() );
				blocker->damage(
					Random::NormalIntRange(2, 10),
					Char::DamageSource(
						"com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
						"Necromancer$SummoningBlockDamage"));
				if (blocker == Dungeon::heroChar() && !blocker->isAlive()) {
					// Java: Badges.validateDeathFromEnemyMagic();
					//       Dungeon.fail(this); GLog.n(...);
					unportedMethod(
						"SpectralNecromancer::summonMinion()",
						"Badges::validateDeathFromEnemyMagic, Dungeon::fail "
						"and GLog (SpectralNecromancer.java:136-138)");
				}
			}

			// Java: spend(TICK); return; (:142-143)
			spend(Actor::TICK);
			return;
		}
	}

	// Java: summoning = firstSummon = false; (:147)
	summoning = false;
	firstSummon = false;

	// Java: Wraith wraith = Wraith.spawnAt(summoningPos, Wraith.class); (:149)
	const spd::Ref<Wraith> wraith = Wraith::spawnAt(summoningPos, kWraithName);
	if (wraith == nullptr) {
		// Java: spend(TICK); return; (:150-153)
		spend(Actor::TICK);
		return;
	}
	// Java: wraith.adjustStats(4);
	//       Dungeon.level.occupyCell( wraith ); (:154-155)
	wraith->adjustStats(4);
	level.occupyCell(*wraith);

	// Java: ((SpectralNecromancerSprite)sprite).finishSummoning(); (:156)
	if (static_cast<Char&>(*this).sprite != nullptr) {
		unportedMethod(
			"SpectralNecromancer::summonMinion()",
			"SpectralNecromancerSprite::finishSummoning "
			"(SpectralNecromancer.java:156)");
	}

	// Java: for (Buff b : buffs())
	//           if (b.revivePersists)
	//               Buff.affect(wraith, b.getClass()); (:158-162)
	for (const spd::Ref<buffs::Buff>& b : buffs()) {
		if (b->revivePersists) {
			buffs::Buff::affect<buffs::Buff>(wraith, b->javaClassName());
		}
	}

	// Java: wraithIDs.add(wraith.id()); (:163)
	wraithIDs.add(wraith->id());
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
