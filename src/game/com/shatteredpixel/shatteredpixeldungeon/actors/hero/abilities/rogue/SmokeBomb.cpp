// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.rogue.SmokeBomb (SPN v4.0.3), implementation. SmokeBomb.h owns
// the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/rogue/SmokeBomb.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Haste.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace abilities {
namespace rogue {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.rogue."
	"SmokeBomb";
const char* const kNinjaLog =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.rogue."
	"SmokeBomb$NinjaLog";

const char* const kBlindness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kHaste =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Haste";
const char* const kInvisibility =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Invisibility";

// The buff classes NinjaLog is immune to (its second instance initializer).
const char* const kDread =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Dread";
const char* const kTerror =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror";
const char* const kAmok =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Amok";
const char* const kCharm =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Charm";
const char* const kSleep =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Sleep";
const char* const kAllyBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AllyBuff";

spd::Ref<Char> requireCharRef(Char& ch, const char* where) {
	spd::Ref<Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: unmanaged Char (%s); the buff factory needs the shared "
			"reference Java's GC always had",
			where, ch.javaClassName());
	}
	return ref;
}

levels::Level& requireLevel(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

bool flagAt(const watabou::utils::BoolArray& a, int32_t pos,
            const char* where) {
	if (pos < 0 || static_cast<size_t>(pos) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, pos,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(pos)] != 0;
}

int32_t pathDistanceAt(int32_t pos, const char* where) {
	if (pos < 0 ||
	    static_cast<size_t>(pos) >=
		    watabou::utils::PathFinder::distance.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: index %d, length %d",
			where, pos,
			static_cast<int>(watabou::utils::PathFinder::distance.size()));
	}
	return watabou::utils::PathFinder::distance[static_cast<size_t>(pos)];
}

// GameScene.add(Mob) is level.mobs.add + Actor.add + the sprite; the sprite
// half is guarded when a scene exists (Burning.cpp's rule).
void addMob(const spd::Ref<mobs::Mob>& mob) {
	levels::Level& level = requireLevel("SmokeBomb::activate");
	level.mobs.add(mob);
	Actor::add(mob);
	if (scenes::GameScene::scene != nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"SmokeBomb::activate: GameScene::addMobSprite is not ported "
			"(GameScene.java:1133-1138)");
	}
}

}  // namespace

// Java's instance initializers (:167-178 and :190-197).
NinjaLog::NinjaLog() {
	// Java: spriteClass = NinjaLogSprite.class; -- sprites are unported, so
	// the field keeps its null default (Mob.h's spriteClass note).
	defenseSkill_ = 0;
	properties_.add(Char::Property::INORGANIC);  // wood is organic, but this
	                                            // is accurate for game logic
	alignment = Char::Alignment::ALLY;

	HT = 20;
	if (Dungeon::hero != nullptr) {
		HT *= Dungeon::hero->pointsInTalent(Talent::BODY_REPLACEMENT);
	}
	HP = HT;

	immunities.add(spd::String(kDread));
	immunities.add(spd::String(kTerror));
	immunities.add(spd::String(kAmok));
	immunities.add(spd::String(kCharm));
	immunities.add(spd::String(kSleep));
	immunities.add(spd::String(kAllyBuff));
}

// Java (:180-188).
int32_t NinjaLog::drRoll() {
	int32_t dr = mobs::Mob::drRoll();

	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SmokeBomb$NinjaLog::drRoll: Dungeon.hero is null");
	}
	const int32_t points =
		Dungeon::hero->pointsInTalent(Talent::BODY_REPLACEMENT);
	dr += watabou::utils::Random::NormalIntRange(points, 3 * points);

	return dr;
}

const char* NinjaLog::javaClassName() const {
	return kNinjaLog;
}

// Java's instance initializer (:62-64).
SmokeBomb::SmokeBomb() {
	baseChargeUse = 50.0f;
}

// Java (:66-69).
spd::String SmokeBomb::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:71-74).
bool SmokeBomb::useTargeting() {
	return false;
}

// Java (:76-84). Java's Math.pow is double; the compound assignment narrows.
float SmokeBomb::chargeUse(Hero& hero) {
	if (!hero.hasTalent(Talent::SHADOW_STEP) || hero.invisible <= 0) {
		return ArmorAbility::chargeUse(hero);
	}
	// reduced charge use by 16%/30%/41%/50%
	return static_cast<float>(
		static_cast<double>(ArmorAbility::chargeUse(hero)) *
		spd::Math::pow(
			0.84,
			static_cast<double>(hero.pointsInTalent(Talent::SHADOW_STEP))));
}

// Java (:86-153).
//
// ORDER NOTE: Java charges the armor before the smoke effects.
// ClassArmor is unported, so the refusal is deferred to the end of the method
// so the representable hero-side effects still run (SmokeBomb.h).
void SmokeBomb::activate(items::armor::ClassArmor& armor, Hero& hero,
                         int32_t target) {
	(void)armor;  // only the loud refusal below would touch it.

	// Java's `Integer target` is null or a cell; negative is the port's null.
	if (target >= 0) {
		if (target != hero.pos && hero.rooted) {
			scenes::PixelScene::shake(1, 1.0f);
			return;
		}

		levels::Level& level = requireLevel("SmokeBomb::activate");
		watabou::utils::PathFinder::buildDistanceMap(
			hero.pos,
			watabou::utils::BArray::or_(level.passable, level.avoid, nullptr),
			6);

		if (pathDistanceAt(target, "SmokeBomb::activate(distance)") ==
			    INT32_MAX ||
		    !flagAt(level.heroFOV, target, "SmokeBomb::activate(heroFOV)") ||
		    (target != hero.pos && Actor::findChar(target) != nullptr)) {
			// Java: GLog.w(Messages.get(this, "fov")); -- unported log.
			return;
		}

		items::Item::updateQuickslot();

		const bool shadowStepping =
			hero.invisible > 0 && hero.hasTalent(Talent::SHADOW_STEP);

		if (!shadowStepping) {
			// Java iterates level.mobs.toArray(new Mob[0]); nothing below
			// changes level.mobs, so the live set is equivalent.
			for (const spd::Ref<mobs::Mob>& mob : level.mobs) {
				if (level.adjacent(mob->pos, hero.pos) &&
				    mob->alignment != Char::Alignment::ALLY) {
					buffs::Buff::prolong<buffs::Blindness>(
						mob, kBlindness,
						buffs::Blindness::DURATION / 2.0f);
					if (mob->state == mob->HUNTING) {
						mob->state = mob->WANDERING;
					}
					// mob.sprite.emitter().burst(Speck.LIGHT, 4) -- skipped.
				}
			}

			if (hero.hasTalent(Talent::BODY_REPLACEMENT)) {
				for (const spd::Ref<Actor>& actor : Actor::chars()) {
					Char* const c = actor->asChar();
					if (c != nullptr &&
					    std::strcmp(c->javaClassName(), kNinjaLog) == 0) {
						// Java: ch.die(null); -- the cause is gone with
						// Char's parameterless die().
						actor->asChar()->die();
					}
				}

				const spd::Ref<NinjaLog> n = spd::makeRef<NinjaLog>();
				n->pos = hero.pos;
				addMob(n);
				level.occupyCell(*n);
			}

			if (hero.hasTalent(Talent::HASTY_RETREAT)) {
				// effectively 1/2/3/4 turns
				const float duration =
					0.67f + hero.pointsInTalent(Talent::HASTY_RETREAT);
				const spd::Ref<Char> heroRef =
					requireCharRef(hero, "SmokeBomb::activate");
				buffs::Buff::affect<buffs::Haste>(heroRef, kHaste, duration);
				buffs::Buff::affect<buffs::Invisibility>(heroRef, kInvisibility,
				                                        duration);
			}
		}

		// Java: CellEmitter.get(hero.pos).burst(Speck.WOOL, 10); -- skipped.
		items::scrolls::ScrollOfTeleportation::appear(hero, target);
		// Java: Sample.INSTANCE.play(Assets.Sounds.PUFF); -- skipped.
		level.occupyCell(hero);
		Dungeon::observe();
		// Java: GameScene.updateFog(); -- rendering only, skipped.

		if (!shadowStepping) {
			hero.spendAndNext(Actor::TICK);
		} else {
			hero.next();
		}

		// LOUD STUB: armor.charge -= chargeUse(hero);
		items::unportedMethod("SmokeBomb::activate(armor)",
		                      "ClassArmor::charge");
	}
}

// Java (:160-163).
std::vector<Talent> SmokeBomb::talents() {
	return {Talent::HASTY_RETREAT, Talent::BODY_REPLACEMENT,
	        Talent::SHADOW_STEP, Talent::HEROIC_ENERGY};
}

const char* SmokeBomb::javaClassName() const {
	return kName;
}

const messages::MessageClass* SmokeBomb::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            ArmorAbility::messageClass()};
	return &kChain;
}

namespace {

const bool kRegisteredSmokeBomb = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.rogue."
	"SmokeBomb",
	SmokeBomb);
const bool kRegisteredNinjaLog = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.rogue."
	"SmokeBomb$NinjaLog",
	NinjaLog);

}  // namespace

}  // namespace rogue
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
