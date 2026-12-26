// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.wands.
// WandOfBlastWave (SPN v4.0.3), implementation. WandOfBlastWave.h owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfBlastWave.h"

#include <algorithm>
#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Paralysis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/MagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/Door.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace wands {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfBlastWave";
const char* const kTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfBlastWave$BWaveOnHitTracker";
const char* const kKnockbackName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfBlastWave$Knockback";
const char* const kParalysisName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";
const char* const kTenguDartTrapName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.TenguDartTrap";

// Never-invoked linker anchors: Paralysis and BWaveOnHitTracker are reached
// here only through Buff::prolong's template and the dotted class names, so
// their TUs must stay linked into the static archive. The volatile reads in
// throwChar()/onHit() stop the optimiser from discarding them (a plain
// `(void)` is dropped at -O2).
spd::Ref<actors::buffs::Paralysis> (*volatile const kLinkParalysis)() = []() {
	return spd::makeRef<actors::buffs::Paralysis>();
};
spd::Ref<WandOfBlastWave::BWaveOnHitTracker> (*volatile const
	kLinkBWaveOnHitTracker)() = []() {
	return spd::makeRef<WandOfBlastWave::BWaveOnHitTracker>();
};

// Java dereferences Dungeon.level directly: a null level is its
// NullPointerException.
levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes the level's arrays unchecked; out of range is
// ArrayIndexOutOfBoundsException, never undefined behaviour.
void requireCell(const levels::Level& level, int cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: cell %d outside the level "
			"(length %d)", where, cell,
			static_cast<int>(level.map.size()));
	}
}

// Java: `ch == Dungeon.hero`. asHero() is the -fno-rtti identity question, but
// Dungeon::heroChar() is the installed seam and a null hero never matches.
bool isDungeonHero(actors::Char& ch) {
	actors::Char* const hero = Dungeon::heroChar();
	return hero != nullptr && hero == &ch;
}

// Buff::prolong takes a Ref<Char> because Char is Ref-owned. A Char without a
// shared owner cannot yield one (shared_from_this would hit bad_weak_ptr and
// terminate), so refuse first -- the RockfallTrap convention.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"WandOfBlastWave::throwChar: %s has no shared owner, so Buff "
			"cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

// Java: `Dungeon.level.traps.get(cell) instanceof TenguDartTrap`. The trap
// class is ported, so the type test is the -fno-rtti isInstanceOf chain.
bool isTenguDartTrap(levels::Level& level, int cell) {
	requireCell(level, cell, "WandOfBlastWave::onZap");
	const spd::Ref<levels::traps::Trap> trap = level.traps.get(cell);
	return trap != nullptr && trap->isInstanceOf(kTenguDartTrapName);
}

}  // namespace

// Java's instance initializer (:58-62). image is an unported asset id; the
// collision property is real.
WandOfBlastWave::WandOfBlastWave() {
	image_ = sprites::ItemSpriteSheet::WAND_BLAST_WAVE;
	collisionProperties_ = mechanics::Ballistica::PROJECTILE;
}

// Java (:64-66).
int WandOfBlastWave::min(int32_t lvl) {
	return 1 + lvl;
}

// Java (:68-70).
int WandOfBlastWave::max(int32_t lvl) {
	return 3 + 3 * lvl;
}

// Java (:72-118).
void WandOfBlastWave::onZap(const mechanics::Ballistica& bolt) {
	levels::Level& level = requireLevel("WandOfBlastWave::onZap");

	// Java: Sample.INSTANCE.play(Assets.Sounds.BLAST); -- audio only.
	if (!bolt.collisionPos.has_value()) {
		// Java unboxes the Integer collisionPos: null is its NPE.
		spd::throwJavaException(
			"NullPointerException",
			"WandOfBlastWave::onZap: Ballistica.collisionPos is null");
	}
	const int collisionPos = *bolt.collisionPos;

	// Java: BlastWave.blast(bolt.collisionPos); -- the ripple sprite is
	// visual-only and unported (see the header).

	// Presses all tiles in the AOE first, with the exception of tengu dart
	// traps.
	for (const int32_t i : com::watabou::utils::PathFinder::NEIGHBOURS9) {
		if (!isTenguDartTrap(level, collisionPos + i)) {
			level.pressCell(collisionPos + i);
		}
	}

	// Throws other chars around the center.
	for (const int32_t i : com::watabou::utils::PathFinder::NEIGHBOURS8) {
		actors::Char* const ch = actors::Actor::findChar(collisionPos + i);
		if (ch == nullptr) {
			continue;
		}
		// Wand::wandProc: the shared base is still a loud stub.
		wandProc(*ch, chargesPerCast());
		if (ch->alignment != actors::Char::Alignment::ALLY) {
			// Java: ch.damage(damageRoll(), this); -- DamageWand's roll is a
			// loud stub.
			ch->damage(damageRoll(),
			           actors::Char::DamageSource(javaClassName()));
		}
		// Do not push chars that are dying over a pit, or that move due to
		// the damage.
		requireCell(level, ch->pos, "WandOfBlastWave::onZap(push)");
		if ((ch->isAlive() || ch->flying || level.pit[static_cast<size_t>(
				ch->pos)] == 0) &&
		    ch->pos == collisionPos + i) {
			const mechanics::Ballistica trajectory(
				ch->pos, ch->pos + i, mechanics::Ballistica::MAGIC_BOLT);
			const int strength = Math::round(
				1.5f + static_cast<float>(buffedLvl()) / 2.0f);
			throwChar(*ch, trajectory, strength, false, true, this,
			          spd::findClass(javaClassName()), true);
		}
	}

	// Throws the char at the center of the blast.
	actors::Char* const ch = actors::Actor::findChar(collisionPos);
	if (ch != nullptr) {
		wandProc(*ch, chargesPerCast());
		ch->damage(damageRoll(), actors::Char::DamageSource(javaClassName()));

		requireCell(level, ch->pos, "WandOfBlastWave::onZap(center push)");
		if ((ch->isAlive() || ch->flying || level.pit[static_cast<size_t>(
				ch->pos)] == 0) &&
		    static_cast<int>(bolt.path.size()) > bolt.dist + 1 &&
		    ch->pos == collisionPos) {
			const mechanics::Ballistica trajectory(
				ch->pos, bolt.path.get(bolt.dist + 1),
				mechanics::Ballistica::MAGIC_BOLT);
			const int strength = buffedLvl() + 3;
			throwChar(*ch, trajectory, strength, false, true, this,
			          spd::findClass(javaClassName()), true);
		}
	}
}

// Java (:120-193).
void WandOfBlastWave::throwChar(actors::Char& ch,
                                const mechanics::Ballistica& trajectory,
                                int32_t power, bool closeDoors,
                                bool collideDmg, const void* cause,
                                const spd::Class* causeClass,
                                bool friendlyMagic) {
	levels::Level& level = requireLevel("WandOfBlastWave::throwChar");
	(void)cause;

	// Java: if (ch.properties().contains(Char.Property.BOSS))
	//           power = (power+1)/2;
	if (ch.properties().contains(actors::Char::Property::BOSS)) {
		power = (power + 1) / 2;
	}

	int dist = std::min(trajectory.dist, power);
	bool collided = dist == trajectory.dist;

	if (dist <= 0 || ch.rooted ||
	    ch.properties().contains(actors::Char::Property::IMMOVABLE)) {
		return;
	}

	// Large characters cannot be moved into non-open space.
	if (actors::Char::hasProp(&ch, actors::Char::Property::LARGE)) {
		for (int i = 1; i <= dist; i++) {
			const int cell = trajectory.path.get(i);
			requireCell(level, cell, "WandOfBlastWave::throwChar(LARGE)");
			if (level.openSpace[static_cast<size_t>(cell)] == 0) {
				dist = i - 1;
				collided = true;
				break;
			}
		}
	}

	if (actors::Actor::findChar(trajectory.path.get(dist)) != nullptr) {
		dist--;
		collided = true;
	}

	if (dist < 0) {
		return;
	}

	const int newPos = trajectory.path.get(dist);

	if (newPos == ch.pos) {
		return;
	}

	const int finalDist = dist;
	const bool finalCollided = collided && collideDmg;
	const int initialpos = ch.pos;

	// Java: Actor.add(new Pushing(ch, ch.pos, newPos, new Callback() {
	//           public void call() { ... } })); (:160-192)
	// Pushing is a visual-only actor (it moves the sprite, then runs the
	// callback); with the headless null sprite the port runs the callback body
	// inline, the RipperDemon/Ghoul convention.
	if (initialpos != ch.pos || actors::Actor::findChar(newPos) != nullptr) {
		// Something caused movement or added chars before pushing resolved,
		// cancel to be safe.
		if (ch.sprite != nullptr) {
			ch.sprite->place(ch.pos);
		}
		return;
	}
	const int oldPos = ch.pos;
	ch.pos = newPos;
	if (finalCollided && ch.isActive()) {
		ch.damage(com::watabou::utils::Random::NormalIntRange(finalDist, 2 * finalDist),
		          actors::Char::DamageSource(kKnockbackName));
		if (ch.isActive()) {
			// Java: Paralysis.prolong(ch, Paralysis.class, 1 + finalDist/2f);
			actors::buffs::Buff::prolong<actors::buffs::Paralysis>(
				refOf(ch), kParalysisName,
				1.0f + static_cast<float>(finalDist) / 2.0f);
			(void)kLinkParalysis;
		} else if (isDungeonHero(ch)) {
			// Java: if (cause instanceof Wand
			//             || cause instanceof Weapon.Enchantment)
			//           Badges.validateDeathFromFriendlyMagic();
			//       GLog.n(Messages.get(WandOfBlastWave.class,
			//                           "knockback_ondeath"));
			//       Dungeon.fail(cause); (:173-179)
			if (causeClass == nullptr) {
				// No RTTI on the const void* cause: a caller that cannot name
				// its class keeps the refusal.
				unportedMethod(
					"WandOfBlastWave::throwChar",
					"the cause's runtime class (the cause is a const void*)");
			}
			if (friendlyMagic) {
				Badges::validateDeathFromFriendlyMagic();
			}
			utils::GLog::n(messages::Messages::get(
				WandOfBlastWave::staticMessageClass(), "knockback_ondeath"));
			Dungeon::fail(causeClass);
		}
	}
	if (closeDoors &&
	    level.map[static_cast<size_t>(oldPos)] == levels::Terrain::OPEN_DOOR) {
		levels::features::Door::leave(oldPos);
	}
	level.occupyCell(ch);
	if (isDungeonHero(ch)) {
		Dungeon::observe();
		scenes::GameScene::updateFog();
	} else {
		requireCell(level, initialpos, "WandOfBlastWave::throwChar(FOV)");
		requireCell(level, newPos, "WandOfBlastWave::throwChar(FOV)");
		if (level.heroFOV[static_cast<size_t>(initialpos)] !=
		    level.heroFOV[static_cast<size_t>(newPos)]) {
			Dungeon::observe();
		}
	}
}

// Java (:197-210).
void WandOfBlastWave::onHit(actors::Char* attacker,
                            actors::Char* defender, int32_t damage) {
	(void)damage;
	if (defender == nullptr) {
		// Java NPEs at defender.buff; callers (MagesStaff) never pass null.
		spd::throwJavaException(
			"NullPointerException",
			"WandOfBlastWave::onHit: defender is null (Java NPE'd at "
			"WandOfBlastWave.java:200)");
	}
	if (defender->buff(kParalysisName) != nullptr &&
	    defender->buff(kTrackerName) == nullptr) {
		defender->buff(kParalysisName)->detach();
		const int dmg = actors::hero::Hero::heroDamageIntRange(
			8 + 2 * buffedLvl(), 12 + 3 * buffedLvl());
		defender->damage(
			spd::Math::round(procChanceMultiplier(*attacker) *
			                 static_cast<float>(dmg)),
			actors::Char::DamageSource(javaClassName()));
		// Java: BlastWave.blast(defender.pos); -- a visual-only Image effect
		// that is not ported (see onZap).
		watabou::noosa::Sample::instance().play(Assets::Sounds::BLAST);

		// brief immunity, to prevent stacking absurd damage with it with
		// things like para gas
		actors::buffs::Buff::prolong<BWaveOnHitTracker>(
			refOf(*defender), kTrackerName, 3.0f);
		(void)kLinkBWaveOnHitTracker;
	}
}

// Java (:214-217).
spd::String WandOfBlastWave::upgradeStat2(int32_t level) {
	return spd::String(std::to_string(3 + level));
}

// Java (:219-227).
void WandOfBlastWave::fx(
	const mechanics::Ballistica& bolt,
	const spd::Ref<com::watabou::utils::Callback>& callback) {
	fxBolt(effects::MagicMissile::FORCE, bolt, callback, Assets::Sounds::ZAP);
}

// Java (:229-236).
void WandOfBlastWave::staffFx(
	weapon::melee::MagesStaff::StaffParticle& particle) {
	particle.color(0x664422);
	particle.am = 0.6f;
	particle.setLifespan(3.0f);
	particle.speed.polar(
		watabou::utils::Random::Float(watabou::utils::PointF::PI2), 0.3f);
	particle.setSize(1.0f, 2.0f);
	particle.radiateXY(2.5f);
}

// ---------------------------------------------------------------------------
// BWaveOnHitTracker (:212)
// ---------------------------------------------------------------------------

const char* WandOfBlastWave::BWaveOnHitTracker::javaClassName() const {
	return kTrackerName;
}

bool WandOfBlastWave::BWaveOnHitTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kTrackerName) == 0 ||
	       actors::buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass*
WandOfBlastWave::BWaveOnHitTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kTrackerName, actors::buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* WandOfBlastWave::javaClassName() const {
	return kName;
}

const messages::MessageClass* WandOfBlastWave::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, DamageWand::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* WandOfBlastWave::messageClass() const {
	return staticMessageClass();
}

bool WandOfBlastWave::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       DamageWand::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredWandOfBlastWave = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfBlastWave",
	WandOfBlastWave);
const bool kRegisteredBWaveOnHitTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfBlastWave$BWaveOnHitTracker",
	WandOfBlastWave::BWaveOnHitTracker);

}  // namespace

}  // namespace wands
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
