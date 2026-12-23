// SPD-MCU -- port of ...actors.mobs.Necromancer. See Necromancer.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Necromancer.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Adrenaline.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Beam.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Pushing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHealing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/NecromancerSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

using spd::game::com::watabou::utils::BArray;
using spd::game::com::watabou::utils::BoolArray;
using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Necromancer";
// The JVM binary name of the static nested class: '$', not '.'.
const char* const kNecroSkeletonName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Necromancer$"
	"NecroSkeleton";
const char* const kAdrenaline =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Adrenaline";
const char* const kSummoningBlockDamage =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Necromancer$"
	"SummoningBlockDamage";

// Java: private static final String SUMMONING = "summoning"; (:134)
const char* const SUMMONING = "summoning";
// Java: private static final String FIRST_SUMMON = "first_summon"; (:135)
const char* const FIRST_SUMMON = "first_summon";
// Java: private static final String SUMMONING_POS = "summoning_pos"; (:136)
const char* const SUMMONING_POS = "summoning_pos";
// Java: private static final String MY_SKELETON = "my_skeleton"; (:137)
const char* const MY_SKELETON = "my_skeleton";

// Messages class chain for Messages.get(Char.class, "kill", name())
// (Necromancer.java:236): Char -> Actor -> java.lang.Object.
const messages::MessageClass kMsgObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kMsgActorClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kMsgObjectClass};
const messages::MessageClass kMsgCharClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Char", &kMsgActorClass};

// Adrenaline is named here only as a string (Buff::affect takes the dotted
// name), so this TU would otherwise reference no out-of-line Adrenaline
// symbol. A static library then drops Adrenaline.cpp.obj and its
// SPD_REGISTER_CLASS initializer never runs, which is exactly the
// ClassNotFoundException the registry lookup throws. This never-called thunk
// supplies the missing reference: constructing an Adrenaline names
// Adrenaline::Adrenaline(). The volatile read in onZapComplete() stops the
// optimiser from discarding it (GrippingTrap.cpp's kLinkCripple).
spd::Ref<buffs::Adrenaline> (*volatile const kLinkAdrenaline)() = []() {
	return spd::makeRef<buffs::Adrenaline>();
};

// Same static-archive hazard for the Class-form loot: "loot" holds only the
// dotted PotionOfHealing name, so nothing else in this TU forces the generated
// potion TU (and its registration) into the link. The volatile read in
// createLoot() keeps this anchor alive.
spd::Ref<items::potions::PotionOfHealing> (*volatile const kLinkPotionOfHealing)() =
	[]() { return spd::makeRef<items::potions::PotionOfHealing>(); };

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

// Dungeon.level for direct dereferences. Java throws NullPointerException;
// the port has no null Ref dereference.
levels::Level& levelOrThrow(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java's fieldOfView[cell] read on a Char. A null array is Java's NPE, an
// out-of-range cell its ArrayIndexOutOfBoundsException.
bool fieldOfViewAt(const Char& ch, int32_t cell, const char* where) {
	if (ch.fieldOfView.empty()) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: fieldOfView is null (Java dereferences it)", where);
	}
	if (cell < 0 || static_cast<std::size_t>(cell) >= ch.fieldOfView.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: fieldOfView[%d] outside the %d-cell array", where, cell,
			static_cast<int>(ch.fieldOfView.size()));
	}
	return ch.fieldOfView[static_cast<std::size_t>(cell)] != 0;
}

// Java's Dungeon.level.heroFOV[cell] read, same bounds policy.
bool heroFovAt(const levels::Level& level, int32_t cell, const char* where) {
	if (level.heroFOV.empty()) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: heroFOV is null (Java dereferences it)", where);
	}
	if (cell < 0 || static_cast<std::size_t>(cell) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: heroFOV[%d] outside the %d-cell array", where, cell,
			static_cast<int>(level.heroFOV.size()));
	}
	return level.heroFOV[static_cast<std::size_t>(cell)] != 0;
}

// Java's PathFinder.distance[cell] read. The array is level-sized; an
// out-of-range read is Java's ArrayIndexOutOfBoundsException.
int32_t pathDistanceAt(int32_t cell, const char* where) {
	if (cell < 0 ||
	    static_cast<std::size_t>(cell) >= PathFinder::distance.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: PathFinder.distance[%d] outside the %d-cell array", where,
			cell, static_cast<int>(PathFinder::distance.size()));
	}
	return PathFinder::distance[static_cast<std::size_t>(cell)];
}

// Java: GameScene.add(Mob mob, float delay) (GameScene.java:1176-1185). The
// M1 GameScene port has no add(Mob), so its level and scheduler halves are
// reproduced here -- the same seam Ghoul.cpp and Swarm.cpp document.
void gameSceneAdd(const spd::Ref<Mob>& mob, float delay) {
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"GameScene::add(): Dungeon.level is null (Java NPEs at "
			"Dungeon.level.mobs, GameScene.java:1177)");
	}
	Dungeon::level->mobs.add(mob);

	// Java: delay = (float)Math.ceil(Actor.now() + delay) - Actor.now();
	delay = static_cast<float>(
	            std::ceil(static_cast<double>(Actor::now() + delay))) -
	        Actor::now();

	if (scenes::GameScene::scene != nullptr) {
		// Java: scene.addMobSprite(mob); -- rendering only (the sprite
		// package is unported); the scheduler half below is what the game
		// logic needs.
		Actor::addDelayed(mob, delay);
		mob->spendToWhole();
	}
}

// Registered by hand, so the generated registry drops their stubs. The
// literals must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Necromancer",
	Necromancer);
const bool kSkeletonRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Necromancer$"
	"NecroSkeleton",
	Necromancer::NecroSkeleton);

}  // namespace

// Test marker definition (see Necromancer.h).
int Necromancer::Hunting::actCalls = 0;

// Java's instance initializer (:52-67).
Necromancer::Necromancer() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.NecromancerSprite";

	HP = HT = 40;
	defenseSkill_ = 14;

	EXP = 7;
	maxLvl = 14;

	// Java: loot = PotionOfHealing.class; lootChance = 0.2f; (:61-62)
	loot =
		"com.shatteredpixel.shatteredpixeldungeon.items.potions."
		"PotionOfHealing";
	lootChance_ = 0.2f;

	properties_.add(Char::Property::UNDEAD);

	// Java: HUNTING = new Hunting(); -- replaces Mob's own Hunting instance.
	HUNTING = spd::makeRef<Hunting>(*this);
}

const char* Necromancer::javaClassName() const {
	return kName;
}

// Java: @Override protected boolean act() (:77-84)
bool Necromancer::act() {
	if (summoning && state != HUNTING) {
		summoning = false;
		// Java: if (sprite instanceof NecromancerSprite)
		//           ((NecromancerSprite)sprite).cancelSummoning();
		// Exact sprite class (-fno-rtti static downcast, the Goo/Pylon
		// convention); a headless null sprite skips it.
		if (static_cast<Char&>(*this).sprite != nullptr) {
			static_cast<sprites::NecromancerSprite*>(
				static_cast<Char&>(*this).sprite)
				->cancelSummoning();
		}
	}
	return Mob::act();
}

// Java: @Override public void aggro(Char ch) (:86-94)
void Necromancer::aggro(Char* ch) {
	Mob::aggro(ch);
	if (mySkeleton != nullptr && mySkeleton->isAlive()) {
		levels::Level& level = levelOrThrow("Necromancer::aggro()");
		if (level.mobs.contains(mySkeleton) &&
		    mySkeleton->alignment == alignment) {
			mySkeleton->aggro(ch);
		}
	}
}

// Java: @Override public int drRoll() (:96-99)
//   return super.drRoll() + Random.NormalIntRange(0, 5);
// The two calls are sequenced explicitly: both draw from Random and C++ does
// not order operands of `+`, while Java evaluates left to right. Mob does not
// override drRoll(), so super.drRoll() is Char's.
int32_t Necromancer::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 5);
}

// Java: @Override public float lootChance() (:101-104)
//   return super.lootChance()
//       * ((6f - Dungeon.LimitedDrops.NECRO_HP.count) / 6f);
float Necromancer::lootChance() {
	return Mob::lootChance() *
	       ((6.0f - static_cast<float>(Dungeon::LimitedDrops::NECRO_HP.count)) /
	        6.0f);
}

// Java: @Override public Item createLoot() (:106-110)
spd::Ref<items::Item> Necromancer::createLoot() {
	// Java: Dungeon.LimitedDrops.NECRO_HP.count++; (:108)
	Dungeon::LimitedDrops::NECRO_HP.count++;
	// Linker anchor, not a call: see kLinkPotionOfHealing.
	(void)kLinkPotionOfHealing;
	// Java: return super.createLoot(); (:109)
	return Mob::createLoot();
}

// Java: @Override public void die(Object cause) (:112-127)
void Necromancer::die() {
	if (storedSkeletonID != -1) {
		// Java: Actor ch = Actor.findById(storedSkeletonID);
		//       storedSkeletonID = -1;
		//       if (ch instanceof NecroSkeleton) mySkeleton = (NecroSkeleton) ch;
		const spd::Ref<Actor> ch = Actor::findById(storedSkeletonID);
		storedSkeletonID = -1;
		if (ch != nullptr) {
			Char* const c = ch->asChar();
			if (c != nullptr &&
			    std::strcmp(c->javaClassName(), kNecroSkeletonName) == 0) {
				mySkeleton = std::static_pointer_cast<NecroSkeleton>(ch);
			}
		}
	}

	// Java: if (mySkeleton != null && mySkeleton.isAlive()
	//           && mySkeleton.alignment == alignment) mySkeleton.die(null);
	if (mySkeleton != nullptr && mySkeleton->isAlive() &&
	    mySkeleton->alignment == alignment) {
		mySkeleton->die();
	}

	// Java: super.die(cause); (:126)
	Mob::die();
}

// Java: @Override protected boolean canAttack(Char enemy) (:129-132)
bool Necromancer::canAttack(Char* enemy) {
	(void)enemy;
	return false;
}

// Java: @Override public void storeInBundle(Bundle bundle) (:139-152)
void Necromancer::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putBool(SUMMONING, summoning);
	bundle.putBool(FIRST_SUMMON, firstSummon);
	if (summoning) {
		bundle.putInt(SUMMONING_POS, summoningPos);
	}
	if (mySkeleton != nullptr) {
		bundle.putInt(MY_SKELETON, mySkeleton->id());
	} else if (storedSkeletonID != -1) {
		bundle.putInt(MY_SKELETON, storedSkeletonID);
	}
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:154-165)
// Java's JSONObject.getBoolean/getInt throw when a key is missing; the port's
// Bundle follows org.json's opt-style fallback (false/0). Since storeInBundle
// always writes the keys it should, a game save round-trips exactly.
void Necromancer::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	summoning = bundle.getBoolean(SUMMONING);
	if (bundle.contains(FIRST_SUMMON)) {
		firstSummon = bundle.getBoolean(FIRST_SUMMON);
	}
	if (summoning) {
		summoningPos = bundle.getInt(SUMMONING_POS);
	}
	if (bundle.contains(MY_SKELETON)) {
		storedSkeletonID = bundle.getInt(MY_SKELETON);
	}
}

// Java: public void onZapComplete() (:167-197)
//
// Java returns immediately when mySkeleton.sprite is null. DOCUMENTED
// DIVERGENCE: the port keeps the heal/Adrenaline gameplay effect with a null
// sprite (so headless tests can reach it) and skips only the visual calls
// (Beam.HealthRay, Sample, showStatusWithIcon), each guarded by the sprite it
// needs.
void Necromancer::onZapComplete() {
	if (mySkeleton == nullptr || !mySkeleton->isAlive()) {
		return;
	}

	Char& skeleton = static_cast<Char&>(*mySkeleton);
	// Java returns when the skeleton has no sprite. The port keeps the
	// gameplay effect headless (documented divergence) and performs each
	// visual call only when the sprite it needs exists.
	const bool skeletonVisible =
		skeleton.sprite != nullptr && skeleton.sprite->visible;
	Char& self = static_cast<Char&>(*this);
	const bool necroVisible = self.sprite != nullptr && self.sprite->visible;

	// Java's shared visual tail of both branches:
	//   sprite.parent.add(new Beam.HealthRay(sprite.center(),
	//                                        mySkeleton.sprite.center()));
	//   Sample.INSTANCE.play( Assets.Sounds.RAY );
	const auto drawHealthRay = [&]() {
		if (self.sprite != nullptr && self.sprite->parent != nullptr &&
		    skeleton.sprite != nullptr) {
			self.sprite->parent->add(spd::makeRef<effects::Beam::HealthRay>(
				self.sprite->center(), skeleton.sprite->center()));
		}
		watabou::noosa::Sample::instance().play(Assets::Sounds::RAY);
	};

	// heal skeleton first
	if (mySkeleton->HP < mySkeleton->HT) {
		if (necroVisible || skeletonVisible) {
			drawHealthRay();
		}
		// Java: mySkeleton.HP = Math.min(mySkeleton.HP + mySkeleton.HT/5,
		//                              mySkeleton.HT); (:180)
		mySkeleton->HP =
			std::min(mySkeleton->HP + mySkeleton->HT / 5, mySkeleton->HT);
		if (skeletonVisible) {
			// Java: mySkeleton.sprite.showStatusWithIcon( CharSprite.POSITIVE,
			//     Integer.toString( mySkeleton.HT/5 ), FloatingText.HEALING );
			skeleton.sprite->showStatusWithIcon(
				sprites::CharSprite::POSITIVE,
				spd::String(std::to_string(mySkeleton->HT / 5)),
				effects::FloatingText::HEALING);
		}
		// otherwise give it adrenaline
	} else if (mySkeleton->buff(kAdrenaline) == nullptr) {
		if (necroVisible || skeletonVisible) {
			drawHealthRay();
		}
		// Java: Buff.affect(mySkeleton, Adrenaline.class, 3f); (:193)
		buffs::Buff::affect<buffs::Adrenaline>(mySkeleton, kAdrenaline, 3.0f);
		// Linker anchor, not a call: see kLinkAdrenaline.
		(void)kLinkAdrenaline;
	}

	// Java: next(); (:196)
	next();
}

// Java: public void summonMinion() (:199-262)
void Necromancer::summonMinion() {
	levels::Level& level = levelOrThrow("Necromancer::summonMinion()");

	// Java: Char existing = Actor.findChar(summoningPos);
	//       if ((existing != null && existing != mySkeleton)
	//               || !Dungeon.level.passable[summoningPos]) {
	Char* const existing = Actor::findChar(summoningPos);
	requireCell(level, summoningPos, "Necromancer::summonMinion()");
	if ((existing != nullptr && existing != mySkeleton.get()) ||
	    !level.passable[static_cast<std::size_t>(summoningPos)]) {
		int pushPos = pos;
		for (const int32_t c : PathFinder::NEIGHBOURS8) {
			const int32_t cell = summoningPos + c;
			requireCell(level, cell, "Necromancer::summonMinion()");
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

		// push enemy, or wait a turn if there is no valid pushing position
		if (pushPos != pos) {
			Char* const ch = Actor::findChar(summoningPos);
			// no push if char is immovable, move our skeleton instead
			if (ch == nullptr || Char::hasProp(ch, Char::Property::IMMOVABLE)) {
				summoningPos = pushPos;
			} else {
				// Java: Actor.add(new Pushing(ch, ch.pos, pushPos));
				// Pushing is a visual-only actor; scheduled only with a
				// sprite (the Ghoul convention, Ghoul.cpp:226-234).
				if (static_cast<Char&>(*ch).sprite != nullptr) {
					Actor::add(spd::makeRef<effects::Pushing>(
						ch->shared_from_this(), ch->pos, pushPos));
				}

				// Java: ch.pos = pushPos;
				//       Dungeon.level.occupyCell(ch);
				ch->pos = pushPos;
				level.occupyCell(*ch);
			}

		} else {
			// attempt to damage the blocker in addition to waiting
			Char* const blocker = Actor::findChar(summoningPos);
			if (blocker != nullptr && blocker->alignment != alignment) {
				// Java: blocker.damage( Random.NormalIntRange(2, 10),
				//                       new SummoningBlockDamage() );
				blocker->damage(Random::NormalIntRange(2, 10),
				                Char::DamageSource(kSummoningBlockDamage));
				if (blocker == Dungeon::heroChar() && !blocker->isAlive()) {
					// Java: Badges.validateDeathFromEnemyMagic();
					//       Dungeon.fail(this);
					//       GLog.n(Messages.capitalize(
					//           Messages.get(Char.class, "kill", name())));
					Badges::validateDeathFromEnemyMagic();
					Dungeon::fail(spd::findClass(kName));
					utils::GLog::n(messages::Messages::capitalize(
						messages::Messages::get(&kMsgCharClass, "kill",
						                        name())));
				}
			}

			// Java: spend(TICK); return; (:240-241)
			spend(Actor::TICK);
			return;
		}
	}

	// Java: summoning = firstSummon = false; (:245)
	summoning = false;
	firstSummon = false;

	if (mySkeleton == nullptr || !mySkeleton->isActive()) {
		// Java: mySkeleton = new NecroSkeleton();
		//       mySkeleton.pos = summoningPos;
		//       GameScene.add(mySkeleton);
		//       Dungeon.level.occupyCell(mySkeleton); (:247-251)
		mySkeleton = spd::makeRef<NecroSkeleton>();
		mySkeleton->pos = summoningPos;
		gameSceneAdd(mySkeleton, 0.0f);
		level.occupyCell(*mySkeleton);

		// Java: for (Buff b : buffs())
		//           if (b.revivePersists)
		//               Buff.affect(mySkeleton, b.getClass()); (:253-257)
		for (const spd::Ref<buffs::Buff>& b : buffs()) {
			if (b->revivePersists) {
				buffs::Buff::affect<buffs::Buff>(mySkeleton,
				                                 b->javaClassName());
			}
		}
	} else {
		// Java: ScrollOfTeleportation.appear(mySkeleton, summoningPos);
		// (:259)
		items::scrolls::ScrollOfTeleportation::appear(*mySkeleton, summoningPos);
	}

	// Java: ((NecromancerSprite)sprite).finishSummoning(); (:261)
	if (static_cast<Char&>(*this).sprite != nullptr) {
		static_cast<sprites::NecromancerSprite*>(
			static_cast<Char&>(*this).sprite)
			->finishSummoning();
	}
}

// Java: private class Hunting extends Mob.Hunting (:266-407)
bool Necromancer::Hunting::act(bool enemyInFOV, bool justAlerted) {
	++actCalls;

	Necromancer& necro = necro_;
	necro.enemySeen = enemyInFOV;

	if (enemyInFOV) {
		if (necro.enemy == nullptr) {
			// Java NPEs at enemy.pos; refuse instead of dereferencing.
			spd::throwJavaException(
				"NullPointerException",
				"Necromancer::Hunting::act(): enemy is null ");
		}
		necro.target = necro.enemy->pos;
	}

	if (necro.storedSkeletonID != -1) {
		// Java: Actor ch = Actor.findById(storedSkeletonID);
		//       storedSkeletonID = -1;
		//       if (ch instanceof NecroSkeleton) mySkeleton = (NecroSkeleton) ch;
		const spd::Ref<Actor> ch = Actor::findById(necro.storedSkeletonID);
		necro.storedSkeletonID = -1;
		if (ch != nullptr) {
			Char* const c = ch->asChar();
			if (c != nullptr &&
			    std::strcmp(c->javaClassName(), kNecroSkeletonName) == 0) {
				necro.mySkeleton =
					std::static_pointer_cast<NecroSkeleton>(ch);
			}
		}
	}

	if (necro.summoning) {
		// Java: summonMinion(); return true; (:284-287)
		necro.summonMinion();
		return true;
	}

	// Java's || short-circuits: Dungeon.level is read only while the
	// skeleton is alive.
	if (necro.mySkeleton != nullptr) {
		if (!necro.mySkeleton->isAlive()) {
			necro.mySkeleton = nullptr;
		} else {
			levels::Level& level =
				levelOrThrow("Necromancer::Hunting::act()");
			if (!level.mobs.contains(necro.mySkeleton) ||
			    necro.mySkeleton->alignment != necro.alignment) {
				necro.mySkeleton = nullptr;
			}
		}
	}

	if (enemyInFOV) {
		levels::Level& level = levelOrThrow("Necromancer::Hunting::act()");

		// if enemy is seen, within range, and we have no skeleton, summon one
		if (level.distance(necro.pos, necro.enemy->pos) <= 4 &&
		    necro.mySkeleton == nullptr) {
			necro.summoningPos = -1;

			// we can summon around blocking terrain, but not through it,
			// except unlocked doors
			BoolArray passable = BArray::not_(level.solid, nullptr);
			BArray::or_(level.passable, passable, passable);
			PathFinder::buildDistanceMap(
				necro.pos, passable,
				level.distance(necro.pos, necro.enemy->pos) + 3);

			for (const int32_t c : PathFinder::NEIGHBOURS8) {
				const int32_t cell = necro.enemy->pos + c;
				requireCell(level, cell, "Necromancer::Hunting::act()");
				if (Actor::findChar(cell) == nullptr &&
				    pathDistanceAt(cell, "Necromancer::Hunting::act()") !=
				        INT32_MAX &&
				    level.passable[static_cast<std::size_t>(cell)] &&
				    (!Char::hasProp(&necro, Char::Property::LARGE) ||
				     level.openSpace[static_cast<std::size_t>(cell)]) &&
				    fieldOfViewAt(necro, cell,
				                  "Necromancer::Hunting::act()") &&
				    level.trueDistance(necro.pos, cell) <
				        level.trueDistance(necro.pos,
				                           necro.summoningPos)) {
					necro.summoningPos = cell;
				}
			}

			if (necro.summoningPos != -1) {
				necro.summoning = true;

				// Java: sprite.zap( summoningPos ); (:320)
				if (static_cast<Char&>(necro).sprite != nullptr) {
					static_cast<sprites::NecromancerSprite*>(
						static_cast<Char&>(necro).sprite)
						->zap(necro.summoningPos);
				}

				if (heroFovAt(level, necro.pos,
				              "Necromancer::Hunting::act()") ||
				    heroFovAt(level, necro.summoningPos,
				              "Necromancer::Hunting::act()")) {
					// Java: Dungeon.hero.interrupt(); (:323)
					if (!Dungeon::hero) {
						spd::throwJavaException(
							"NullPointerException",
							"Necromancer::Hunting::act(): Dungeon.hero is "
							"null (Java NPEs at interrupt)");
					}
					Dungeon::hero->interrupt();
				}

				// Java: spend( firstSummon ? TICK : 2*TICK ); (:326)
				necro.spend(necro.firstSummon ? Actor::TICK
				                             : 2 * Actor::TICK);
			} else {
				// Java: spend(TICK); (:329)
				necro.spend(Actor::TICK);
			}

			return true;

			// otherwise, if enemy is seen and we have a skeleton...
		} else if (necro.mySkeleton != nullptr) {
			// Java: spend(TICK); (:336)
			necro.spend(Actor::TICK);

			bool teleporting = false;
			// teleport our skeleton to the enemy if..
			// we can't see it
			if (!fieldOfViewAt(necro, necro.mySkeleton->pos,
			                   "Necromancer::Hunting::act()")) {
				teleporting = true;

				// it has a relatively long path to reach the hero
				// (e.g. it's blocked in a tunnelway)
			} else if (!necro.mySkeleton->canAttack(necro.enemy)) {
				const auto skelePath = Dungeon::findPath(
					*necro.mySkeleton, necro.enemy->pos, level.passable,
					necro.fieldOfView, true);

				if (!skelePath.has_value() ||
				    (skelePath->size() >
				         2 * level.distance(necro.pos, necro.enemy->pos) &&
				     skelePath->size() >= 4)) {
					teleporting = true;
				}
			}

			if (teleporting) {
				// teleport them to the closest spot next to the enemy that
				// can be seen
				if (!level.adjacent(necro.mySkeleton->pos, necro.enemy->pos)) {
					int telePos = -1;
					for (const int32_t c : PathFinder::NEIGHBOURS8) {
						const int32_t cell = necro.enemy->pos + c;
						requireCell(level, cell,
						            "Necromancer::Hunting::act()");
						if (Actor::findChar(cell) == nullptr &&
						    level.passable[static_cast<std::size_t>(cell)] &&
						    fieldOfViewAt(necro, cell,
						                  "Necromancer::Hunting::act()") &&
						    (level.openSpace[static_cast<std::size_t>(
						         cell)] ||
						     !Char::hasProp(necro.mySkeleton.get(),
						                    Char::Property::LARGE)) &&
						    level.trueDistance(necro.pos, cell) <
						        level.trueDistance(necro.pos, telePos)) {
							telePos = cell;
						}
					}

					if (telePos != -1) {
						// Java: if (sprite != null && sprite.visible) {
						//     summoning = true; summoningPos = telePos;
						//     sprite.zap(telePos); ... interrupt ...
						//     spend(TICK); } (:372-380)
						if (static_cast<Char&>(necro).sprite != nullptr &&
						    static_cast<Char&>(necro).sprite->visible) {
							necro.summoning = true;
							necro.summoningPos = telePos;
							static_cast<sprites::NecromancerSprite*>(
								static_cast<Char&>(necro).sprite)
								->zap(telePos);
							if (heroFovAt(level, necro.pos,
							              "Necromancer::Hunting::act()") ||
							    heroFovAt(level, necro.summoningPos,
							              "Necromancer::Hunting::act()")) {
								if (!Dungeon::hero) {
									spd::throwJavaException(
										"NullPointerException",
										"Necromancer::Hunting::act(): "
										"Dungeon.hero is null (Java NPEs at "
										"interrupt)");
								}
								Dungeon::hero->interrupt();
							}
							// 2 ticks total, it can't be the first summon
							necro.spend(Actor::TICK);
						}
					}
				}

				return true;

			} else {
				// zap skeleton
				if (necro.mySkeleton->HP < necro.mySkeleton->HT ||
				    necro.mySkeleton->buff(kAdrenaline) == nullptr) {
					// Java: if (sprite != null && sprite.visible) {
					//           sprite.zap(mySkeleton.pos); return false;
					//       } else { onZapComplete(); } (:390-395)
					if (static_cast<Char&>(necro).sprite != nullptr &&
					    static_cast<Char&>(necro).sprite->visible) {
						static_cast<sprites::NecromancerSprite*>(
							static_cast<Char&>(necro).sprite)
							->zap(necro.mySkeleton->pos);
						return false;
					} else {
						necro.onZapComplete();
					}
				}
			}

			return true;
		}
	}

	// otherwise, default to regular hunting behaviour
	return Mob::Hunting::act(enemyInFOV, justAlerted);
}

// Java: public static class NecroSkeleton extends Skeleton (:409-421)
Necromancer::NecroSkeleton::NecroSkeleton() {
	state = WANDERING;

	// Java's NecroSkeletonSprite is nested inside NecroSkeleton, so its JVM
	// binary name stays in the mobs package with two '$' separators.
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Necromancer$"
		"NecroSkeleton$NecroSkeletonSprite";

	// no loot or exp
	maxLvl = -5;

	// 20/25 health to start
	HP = 20;
}

const char* Necromancer::NecroSkeleton::javaClassName() const {
	return kNecroSkeletonName;
}

// Java: @Override public float spawningWeight() (:423-426)
float Necromancer::NecroSkeleton::spawningWeight() {
	return 0.0f;
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
