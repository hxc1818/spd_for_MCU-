// SPD-MCU -- port of ...actors.mobs.Elemental. See Elemental.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Elemental.h"

#include <algorithm>
#include <climits>
#include <cmath>
#include <cstring>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Freezing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Chill.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Frost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Splash.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Lightning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/SparkParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/Embers.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/RatSkull.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/CursedWand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/audio/Music.h"
#include "game/com/watabou/noosa/audio/Sample.h"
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

// The JVM binary names of the nested classes: '$', not '.'.
const char* const kFireElementalName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$"
	"FireElemental";
const char* const kNewbornFireElementalName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$"
	"NewbornFireElemental";
const char* const kAllyNewBornElementalName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$"
	"AllyNewBornElemental";
const char* const kFrostElementalName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$"
	"FrostElemental";
const char* const kShockElementalName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$"
	"ShockElemental";
const char* const kChaosElementalName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$"
	"ChaosElemental";

// The buffs the harmful lists and the proc bodies name. -fno-rtti represents
// Java's Class by its exact dotted Java name (Buff.h's rule).
const char* const kFrostName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Frost";
const char* const kChillName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Chill";
const char* const kBurningName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kBlindnessName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";

// The Fire blob class for Blob::seed (Java: Fire.class).
const char* const kFireBlobName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";

// Java: new Shocking() as a damage source (Elemental.java:530). The
// enchantment is unported; -fno-rtti identifies it by its JVM binary name.
const char* const kShocking =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Shocking";

// Java's loot classes. ScrollOfRecharging and ScrollOfTransmutation are not
// ported yet (there are no C++ classes for them), so a drop would refuse in
// Mob::createLoot with a ClassNotFoundException; the names are kept faithful.
const char* const kPotionOfLiquidFlame =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfLiquidFlame";
const char* const kPotionOfFrost =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfFrost";
const char* const kScrollOfRecharging =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRecharging";
const char* const kScrollOfTransmutation =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
	"ScrollOfTransmutation";

// Save keys, Java's verbatim.
const char* const COOLDOWN = "cooldown";
const char* const SUMMONED_ALLY = "summoned_ally";
const char* const TARGETING_POS = "targeting_pos";

// Linker anchors, not calls. A static library drops a TU that nothing
// references by symbol; these thunks supply one reference each so the
// SPD_REGISTER_CLASS initializers of the named Buff/Blob TUs always run. The
// volatile reads in the bodies below stop the optimiser from discarding the
// thunks (GrippingTrap.cpp's kLinkCripple pattern).
spd::Ref<buffs::Burning> (*volatile const kLinkBurning)() = []() {
	return spd::makeRef<buffs::Burning>();
};
spd::Ref<buffs::Chill> (*volatile const kLinkChill)() = []() {
	return spd::makeRef<buffs::Chill>();
};
spd::Ref<buffs::Frost> (*volatile const kLinkFrost)() = []() {
	return spd::makeRef<buffs::Frost>();
};
spd::Ref<buffs::Blindness> (*volatile const kLinkBlindness)() = []() {
	return spd::makeRef<buffs::Blindness>();
};
spd::Ref<buffs::Invisibility> (*volatile const kLinkInvisibility)() = []() {
	return spd::makeRef<buffs::Invisibility>();
};
spd::Ref<blobs::Fire> (*volatile const kLinkFire)() = []() {
	return spd::makeRef<blobs::Fire>();
};
spd::Ref<blobs::Freezing> (*volatile const kLinkFreezing)() = []() {
	return spd::makeRef<blobs::Freezing>();
};

// Registered by hand, so the generated registry drops their stubs. The
// literals must be spelled here (not through the k*Name constants):
// tools/gen_class_registry.py recognises registrations by their string
// literal.
const bool kFireRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$"
	"FireElemental",
	Elemental::FireElemental);
const bool kNewbornRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$"
	"NewbornFireElemental",
	Elemental::NewbornFireElemental);
const bool kAllyRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$"
	"AllyNewBornElemental",
	Elemental::AllyNewBornElemental);
const bool kFrostRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$"
	"FrostElemental",
	Elemental::FrostElemental);
const bool kShockRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$"
	"ShockElemental",
	Elemental::ShockElemental);
const bool kChaosRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental$"
	"ChaosElemental",
	Elemental::ChaosElemental);

// Buff::affect takes a Ref<Char> because Char is Ref-owned. A null enemy is
// Java's null target (the factory refuses it with a NullPointerException); a
// char without a shared owner cannot yield a Ref, so refuse first -- the
// Shaman.cpp convention.
spd::Ref<Char> refOf(Char* ch) {
	if (ch == nullptr) {
		return spd::Ref<Char>();
	}
	if (ch->weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Elemental: %s has no shared owner, so Buff::affect cannot take "
			"a Ref<Char> (Elemental.java:244/252/373)",
			ch->javaClassName());
	}
	return ch->shared_from_this();
}

// Java's anonymous Callback after Music.fadeOut: replay the level music.
class PlayLevelMusicCallback : public watabou::utils::Callback {
public:
	void call() override {
		if (Dungeon::level != nullptr) {
			Dungeon::level->playLevelMusic();
		}
	}
};

// Java's anonymous Callback after CursedWand.cursedZap: next().
class NextAfterZap : public watabou::utils::Callback {
public:
	explicit NextAfterZap(Char& ch) : ch_(ch) {}
	void call() override { ch_.next(); }

private:
	Char& ch_;
};

// Java dereferences Dungeon.level directly; the port refuses loudly when it
// is null instead of dereferencing a null Ref.
levels::Level& levelOrThrow(const char* what) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", what);
	}
	return *Dungeon::level;
}

// Java indexes the level arrays directly; an out-of-range cell is Java's
// ArrayIndexOutOfBoundsException, not UB.
bool waterAt(const levels::Level& level, int32_t cell, const char* what) {
	if (cell < 0 || cell >= level.length()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: cell %d is outside the map", what, cell);
	}
	return level.water[static_cast<std::size_t>(cell)] != 0;
}

bool heroFovAt(const levels::Level& level, int32_t cell, const char* what) {
	if (cell < 0 || static_cast<std::size_t>(cell) >= level.heroFOV.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: cell %d is outside heroFOV", what, cell);
	}
	return level.heroFOV[static_cast<std::size_t>(cell)] != 0;
}

// Java: Messages.get(Char.class, ...) -- the Char -> Actor -> Object chain.
const messages::MessageClass* charMessageClass() {
	static const messages::MessageClass kObject{"java.lang.Object", nullptr};
	static const messages::MessageClass kActor{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObject};
	static const messages::MessageClass kChar{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Char", &kActor};
	return &kChar;
}

bool solidAt(const levels::Level& level, int32_t cell, const char* what) {
	if (cell < 0 || cell >= level.length()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: cell %d is outside the map", what, cell);
	}
	return level.solid[static_cast<std::size_t>(cell)] != 0;
}

// Java's Class object always exists; a missing registry entry means this
// port's registration was dropped, never a game state.
const spd::Class* classNamed(const char* name, const char* what) {
	const spd::Class* const cls = spd::findClass(name);
	if (cls == nullptr) {
		spd::throwJavaException("IllegalStateException",
		                        "%s: %s is not registered", what, name);
	}
	return cls;
}

// The gameplay half of Shocking.arc (Shocking.java:39-62), reproduced here
// because the enchantment is unported. The two sprite bursts/flash and the
// Lightning.Arc list are purely visual and are skipped headless (a non-null
// sprite is refused by the caller). The spread is exact: a distance map of
// `dist` around the defender, every not-yet-affected char (never the
// attacker), then a recursive arc with one extra step through water for
// non-flying chars.
void shockingArc(Char* attacker, Char* defender, int32_t dist,
                 std::vector<Char*>& affected,
                 std::vector<spd::Ref<effects::Lightning::Arc>>& arcs) {
	levels::Level& level = levelOrThrow("ShockElemental::meleeProc");

	// Java: defender.sprite.centerEmitter().burst(SparkParticle.FACTORY, 3);
	//       defender.sprite.flash();
	// A null sprite is a no-op headless (Java would NPE); a sprite without a
	// live scene has no emitter, also skipped.
	if (defender->sprite != nullptr) {
		if (watabou::noosa::particles::Emitter* const emitter =
			    defender->sprite->centerEmitter()) {
			emitter->burst(effects::particles::SparkParticle::FACTORY, 3);
		}
		defender->sprite->flash();
	}

	// Java: BArray.not( Dungeon.level.solid, null ) -- the passable mask.
	std::vector<uint8_t> passable(level.solid.size());
	for (std::size_t i = 0; i < level.solid.size(); ++i) {
		passable[i] = level.solid[i] ? 0 : 1;
	}
	PathFinder::buildDistanceMap(defender->pos, passable, dist);

	std::vector<Char*> hitThisArc;
	for (std::size_t i = 0; i < PathFinder::distance.size(); ++i) {
		if (PathFinder::distance[i] < INT_MAX) {
			Char* const n = Actor::findChar(static_cast<int32_t>(i));
			if (n != nullptr && n != attacker &&
			    std::find(affected.begin(), affected.end(), n) ==
			        affected.end()) {
				hitThisArc.push_back(n);
			}
		}
	}

	affected.insert(affected.end(), hitThisArc.begin(), hitThisArc.end());
	for (Char* const hit : hitThisArc) {
		// Java: arcs.add(new Lightning.Arc(defender.sprite.center(),
		//                                 hit.sprite.center()));
		// Both sprites are needed for the centres; a null one is Java's NPE
		// and is skipped headless.
		if (defender->sprite != nullptr && hit->sprite != nullptr) {
			arcs.push_back(spd::makeRef<effects::Lightning::Arc>(
				defender->sprite->center(), hit->sprite->center()));
		}
		const int32_t step =
			(waterAt(level, hit->pos, "Shocking.arc") && !hit->flying) ? 2 : 1;
		shockingArc(attacker, hit, step, affected, arcs);
	}
}

}  // namespace

// Java's instance initializer (:70-78), then the rangedCooldown field
// initializer (:115). The draw happens in the base constructor, before any
// subclass initializer, exactly like Java.
Elemental::Elemental() {
	HP = HT = 60;
	defenseSkill_ = 20;

	EXP = 10;
	maxLvl = 20;

	flying = true;

	rangedCooldown = Random::NormalIntRange(3, 5);
}

// Java: if (!summonedALly) return Random.NormalIntRange(20, 25); else ...
// (:82-90)
int32_t Elemental::damageRoll() {
	if (!summonedALly) {
		return Random::NormalIntRange(20, 25);
	}
	const int32_t regionScale =
		spd::Math::max(2, 1 + Dungeon::scalingDepth() / 5);
	return Random::NormalIntRange(5 * regionScale, 5 + 5 * regionScale);
}

// Java: if (!summonedALly) return 25; else ... (:92-100)
int32_t Elemental::attackSkill(Char* target) {
	(void)target;
	if (!summonedALly) {
		return 25;
	}
	const int32_t regionScale =
		spd::Math::max(2, 1 + Dungeon::scalingDepth() / 5);
	return 5 + 5 * regionScale;
}

// Java: public void setSummonedALly() (:102-108)
void Elemental::setSummonedALly() {
	summonedALly = true;
	// sewers and prison are equivalent, otherwise scales as normal
	// (2/2/3/4/5)
	const int32_t regionScale =
		spd::Math::max(2, 1 + Dungeon::scalingDepth() / 5);
	defenseSkill_ = 5 * regionScale;
	HT = 15 * regionScale;
}

// Java: return super.drRoll() + Random.NormalIntRange(0, 5); (:110-113)
// Sequenced explicitly: both calls draw from Random and C++ does not order
// the operands of `+`, while Java evaluates left to right. Mob does not
// override drRoll(), so super.drRoll() is Char's.
int32_t Elemental::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 5);
}

// Java: @Override protected boolean act() (:117-124)
bool Elemental::act() {
	if (state == HUNTING) {
		--rangedCooldown;
	}
	return Mob::act();
}

// Java: @Override public void die(Object cause) (:126-130)
void Elemental::die() {
	flying = false;
	Mob::die();
}

// Java: @Override protected boolean canAttack( Char enemy ) (:132-139)
bool Elemental::canAttack(Char* enemy) {
	if (Mob::canAttack(enemy)) {
		return true;
	}
	const mechanics::Ballistica bolt(pos, enemy->pos,
	                                 mechanics::Ballistica::MAGIC_BOLT);
	// Java unboxes the nullable Integer collisionPos; the constructor always
	// assigns one, so an empty optional is a port invariant violation.
	if (!bolt.collisionPos.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"Elemental::canAttack(): Ballistica.collisionPos is null "
			"(Elemental.java:137 unboxes it)");
	}
	return *bolt.collisionPos == enemy->pos;
}

// Java: protected boolean doAttack(Char enemy) (:141-159)
bool Elemental::doAttack(Char* enemy) {
	if (enemy == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "Elemental::doAttack(): enemy is null");
	}
	levels::Level& level = levelOrThrow("Elemental::doAttack");

	// Java's || short-circuits: no trajectory is built for an adjacent
	// target or while the cooldown is still positive.
	if (level.adjacent(pos, enemy->pos)) {
		return Mob::doAttack(enemy);
	}
	if (rangedCooldown > 0) {
		return Mob::doAttack(enemy);
	}

	const mechanics::Ballistica bolt(pos, enemy->pos,
	                                 mechanics::Ballistica::MAGIC_BOLT);
	if (!bolt.collisionPos.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"Elemental::doAttack(): Ballistica.collisionPos is null "
			"(Elemental.java:145 unboxes it)");
	}
	if (*bolt.collisionPos != enemy->pos) {
		return Mob::doAttack(enemy);
	}

	// Java (:151-157):
	//   if (sprite != null && (sprite.visible || enemy.sprite.visible)) {
	//       sprite.zap( enemy.pos ); return false;
	//   } else { zap(); return true; }
	if (static_cast<Char&>(*this).sprite != nullptr &&
	    (static_cast<Char&>(*this).sprite->visible ||
	     (enemy->sprite != nullptr && enemy->sprite->visible))) {
		static_cast<Char&>(*this).sprite->zap(enemy->pos);
		return false;
	}
	zap();
	return true;
}

// Java: @Override public int attackProc( Char enemy, int damage )
// (:161-167)
int32_t Elemental::attackProc(Char* enemy, int32_t damage) {
	damage = Mob::attackProc(enemy, damage);
	meleeProc(enemy, damage);
	return damage;
}

// Java: protected void zap() (:169-183)
void Elemental::zap() {
	spend(1.0f);

	buffs::Invisibility::dispel(*this);
	// Linker anchor, not a call: see kLinkInvisibility.
	(void)kLinkInvisibility;

	Char* const foe = enemy;
	if (foe == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "Elemental::zap(): enemy is null");
	}
	if (Char::hit(this, foe, true)) {
		rangedProc(foe);
	} else {
		// Java: enemy.sprite.showStatus( CharSprite.NEUTRAL,
		//                                enemy.defenseVerb() ); (:179)
		if (foe->sprite != nullptr) {
			foe->sprite->showStatus(sprites::CharSprite::NEUTRAL,
			                        foe->defenseVerb());
		}
	}

	rangedCooldown = Random::NormalIntRange(3, 5);
}

// Java: public void onZapComplete() (:185-188)
void Elemental::onZapComplete() {
	zap();
	next();
}

// Java: @Override public boolean add( Buff buff ) (:190-198)
bool Elemental::add(const spd::Ref<buffs::Buff>& buff) {
	if (buff == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "Elemental::add(): buff is null");
	}
	// Linker anchors, not calls: see kLinkBurning/kLinkChill/kLinkFrost.
	// These are the buffs the harmful lists can name.
	(void)kLinkBurning;
	(void)kLinkChill;
	(void)kLinkFrost;

	for (const char* const harmful : harmfulBuffs) {
		// Java's List.contains compares Class identity, i.e. the EXACT
		// runtime class -- not isAssignableFrom. -fno-rtti's exact name match
		// is the same question.
		if (std::strcmp(buff->javaClassName(), harmful) == 0) {
			damage(Random::NormalIntRange(HT / 2, HT * 3 / 5),
			       Char::DamageSource(*buff));
			return false;
		}
	}
	return Mob::add(buff);
}

// Java: @Override public void storeInBundle( Bundle bundle ) (:208-213)
void Elemental::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putInt(COOLDOWN, rangedCooldown);
	bundle.putBool(SUMMONED_ALLY, summonedALly);
}

// Java: @Override public void restoreFromBundle( Bundle bundle ) (:215-225)
void Elemental::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	if (bundle.contains(COOLDOWN)) {
		rangedCooldown = bundle.getInt(COOLDOWN);
	}
	summonedALly = bundle.getBoolean(SUMMONED_ALLY);
	if (summonedALly) {
		setSummonedALly();
	}
}

// Java: public static Class<? extends Elemental> random() (:604-618)
const spd::Class* Elemental::random() {
	const float altChance =
		1 / 50.0f * items::trinkets::RatSkull::exoticChanceMultiplier();
	if (Random::Float() < altChance) {
		return classNamed(kChaosElementalName, "Elemental::random");
	}

	const float roll = Random::Float();
	if (roll < 0.4f) {
		return classNamed(kFireElementalName, "Elemental::random");
	} else if (roll < 0.8f) {
		return classNamed(kFrostElementalName, "Elemental::random");
	} else {
		return classNamed(kShockElementalName, "Elemental::random");
	}
}

// ---------------------------------------------------------------------------
// Elemental$FireElemental (:227-256).
// ---------------------------------------------------------------------------

// Java's instance initializer (:228-239).
Elemental::FireElemental::FireElemental() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.ElementalSprite$Fire";

	loot = kPotionOfLiquidFlame;
	lootChance_ = 0.125f;  // Java: 1/8f

	properties_.add(Char::Property::FIERY);

	harmfulBuffs.push_back(kFrostName);
	harmfulBuffs.push_back(kChillName);
}

const char* Elemental::FireElemental::javaClassName() const {
	return kFireElementalName;
}

// Java: @Override protected void meleeProc( Char enemy, int damage )
// (:241-247)
void Elemental::FireElemental::meleeProc(Char* enemy, int32_t damage) {
	(void)damage;
	if (enemy == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "FireElemental::meleeProc(): enemy is null");
	}
	// Java's && short-circuits: the level is only read when Int(2) is 0.
	if (Random::Int(2) == 0) {
		levels::Level& level = levelOrThrow("FireElemental::meleeProc");
		if (!waterAt(level, enemy->pos, "FireElemental::meleeProc")) {
			buffs::Buff::affect<buffs::Burning>(refOf(enemy), kBurningName)
				->reignite(*enemy);
			// Linker anchor, not a call: see kLinkBurning.
			(void)kLinkBurning;
			// Java: if (enemy.sprite.visible)
			//     Splash.at( enemy.sprite.center(), sprite.blood(), 5 );
			if (enemy->sprite != nullptr && enemy->sprite->visible &&
			    static_cast<Char&>(*this).sprite != nullptr) {
				effects::Splash::at(enemy->sprite->center(),
				                    static_cast<Char&>(*this).sprite->blood(),
				                    5);
			}
		}
	}
}

// Java: @Override protected void rangedProc( Char enemy ) (:249-255)
void Elemental::FireElemental::rangedProc(Char* enemy) {
	if (enemy == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "FireElemental::rangedProc(): enemy is null");
	}
	levels::Level& level = levelOrThrow("FireElemental::rangedProc");
	if (!waterAt(level, enemy->pos, "FireElemental::rangedProc")) {
		buffs::Buff::affect<buffs::Burning>(refOf(enemy), kBurningName)
			->reignite(*enemy, 4.0f);
		// Linker anchor, not a call: see kLinkBurning.
		(void)kLinkBurning;
	}
	// Java: if (enemy.sprite.visible)
	//     Splash.at( enemy.sprite.center(), sprite.blood(), 5 );
	if (enemy->sprite != nullptr && enemy->sprite->visible &&
	    static_cast<Char&>(*this).sprite != nullptr) {
		effects::Splash::at(enemy->sprite->center(),
		                    static_cast<Char&>(*this).sprite->blood(), 5);
	}
}

// ---------------------------------------------------------------------------
// Elemental$NewbornFireElemental (:258-467).
// ---------------------------------------------------------------------------

// Java's instance initializer (:262-268).
Elemental::NewbornFireElemental::NewbornFireElemental() {
	spriteClass = "com.shatteredpixel.shatteredpixeldungeon.sprites."
	              "ElementalSprite$NewbornFire";

	defenseSkill_ = 12;

	properties_.add(Char::Property::MINIBOSS);
}

const char* Elemental::NewbornFireElemental::javaClassName() const {
	return kNewbornFireElementalName;
}

// Java: @Override protected boolean act() (:272-293)
bool Elemental::NewbornFireElemental::act() {
	// fire a charged attack instead of any other action, as long as it is
	// possible to do so
	if (targetingPos != -1 && state == HUNTING) {
		// account for bolt hitting walls, in case position suddenly changed
		const mechanics::Ballistica bolt(
			pos, targetingPos,
			mechanics::Ballistica::STOP_SOLID |
				mechanics::Ballistica::STOP_TARGET);
		if (!bolt.collisionPos.has_value()) {
			spd::throwJavaException(
				"NullPointerException",
				"NewbornFireElemental::act(): Ballistica.collisionPos is null "
				"(Elemental.java:277 unboxes it)");
		}
		targetingPos = *bolt.collisionPos;

		// Java: if (sprite != null && (sprite.visible ||
		//                               Dungeon.level.heroFOV[targetingPos]))
		//           { sprite.zap( targetingPos ); return false; }
		//       else { zap(); return true; }
		if (static_cast<Char&>(*this).sprite != nullptr &&
		    (static_cast<Char&>(*this).sprite->visible ||
		     heroFovAt(levelOrThrow("NewbornFireElemental::act"),
		               targetingPos, "NewbornFireElemental::act"))) {
			static_cast<Char&>(*this).sprite->zap(targetingPos);
			return false;
		}
		zap();
		return true;
	}

	if (state != HUNTING) {
		targetingPos = -1;
	}
	return Elemental::act();
}

// Java: @Override protected boolean canAttack( Char enemy ) (:295-302)
bool Elemental::NewbornFireElemental::canAttack(Char* enemy) {
	if (Elemental::canAttack(enemy)) {
		return true;
	}
	// Java's && short-circuits: no trajectory while the cooldown is not
	// negative.
	if (rangedCooldown >= 0) {
		return false;
	}
	const mechanics::Ballistica bolt(
		pos, enemy->pos,
		mechanics::Ballistica::STOP_SOLID |
			mechanics::Ballistica::STOP_TARGET);
	if (!bolt.collisionPos.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"NewbornFireElemental::canAttack(): Ballistica.collisionPos is "
			"null (Elemental.java:300 unboxes it)");
	}
	return *bolt.collisionPos == enemy->pos;
}

// Java: protected boolean doAttack( Char enemy ) (:304-353)
bool Elemental::NewbornFireElemental::doAttack(Char* enemy) {
	if (enemy == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"NewbornFireElemental::doAttack(): enemy is null");
	}
	levels::Level& level =
		levelOrThrow("NewbornFireElemental::doAttack");

	if (rangedCooldown > 0) {
		return Elemental::doAttack(enemy);
	}

	const mechanics::Ballistica bolt(
		pos, enemy->pos,
		mechanics::Ballistica::STOP_SOLID |
			mechanics::Ballistica::STOP_TARGET);
	if (!bolt.collisionPos.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"NewbornFireElemental::doAttack(): Ballistica.collisionPos is "
			"null (Elemental.java:310 unboxes it)");
	}

	if (*bolt.collisionPos == enemy->pos) {
		// set up an attack for next turn
		std::vector<int32_t> candidates;
		for (const int32_t i : PathFinder::NEIGHBOURS8) {
			const int32_t candidate = enemy->pos + i;
			if (candidate != pos) {
				const mechanics::Ballistica aim(
					pos, candidate,
					mechanics::Ballistica::STOP_SOLID |
						mechanics::Ballistica::STOP_TARGET);
				if (!aim.collisionPos.has_value()) {
					spd::throwJavaException(
						"NullPointerException",
						"NewbornFireElemental::doAttack(): "
						"Ballistica.collisionPos is null "
						"(Elemental.java:316 unboxes it)");
				}
				if (*aim.collisionPos == candidate) {
					candidates.push_back(candidate);
				}
			}
		}

		if (!candidates.empty()) {
			targetingPos = *Random::element(candidates);

			// Java evaluates left to right: attackDelay(), the hero
			// cooldown, then 3*attackDelay(). attackDelay() has no side
			// effects, so one read is exact.
			const float baseDelay = attackDelay();
			if (!Dungeon::hero) {
				spd::throwJavaException(
					"NullPointerException",
					"NewbornFireElemental::doAttack(): Dungeon.hero is null "
					"(Elemental.java:324)");
			}
			const float delay = GameMath::gate(
				baseDelay,
				static_cast<float>(static_cast<int32_t>(std::ceil(
					static_cast<double>(Dungeon::hero->cooldown())))),
				3.0f * baseDelay);

			for (const int32_t i : PathFinder::NEIGHBOURS9) {
				const int32_t cell = targetingPos + i;
				if (solidAt(level, cell,
				            "NewbornFireElemental::doAttack")) {
					continue;
				}
				// Java: GameScene.targetedCell(cell, delay); (:328)
				scenes::GameScene::targetedCell(cell, delay);
			}

			// Java: GLog.n(Messages.get(this, "charging")); -- text only,
			// GLog is unported.

			spend(delay);
			Dungeon::hero->interrupt();
			return true;
		}

		rangedCooldown = 1;
		return Elemental::doAttack(enemy);
	}

	// The bolt does not reach the enemy: the charged zap fires anyway
	// (Java's final else at :342-352).
	if (static_cast<Char&>(*this).sprite != nullptr &&
	    (static_cast<Char&>(*this).sprite->visible ||
	     heroFovAt(level, targetingPos,
	               "NewbornFireElemental::doAttack"))) {
		static_cast<Char&>(*this).sprite->zap(targetingPos);
		return false;
	}
	zap();
	return true;
}

// Java: @Override protected void zap() (:355-385)
void Elemental::NewbornFireElemental::zap() {
	if (targetingPos != -1) {
		spend(1.0f);

		buffs::Invisibility::dispel(*this);
		// Linker anchor, not a call: see kLinkInvisibility.
		(void)kLinkInvisibility;

		levels::Level& level =
			levelOrThrow("NewbornFireElemental::zap");
		const spd::Class* const fireClass =
			classNamed(kFireBlobName, "NewbornFireElemental::zap");

		for (const int32_t i : PathFinder::NEIGHBOURS9) {
			const int32_t cell = targetingPos + i;
			if (solidAt(level, cell, "NewbornFireElemental::zap")) {
				continue;
			}

			// Java: CellEmitter.get(cell).burst(ElmoParticle.FACTORY, 5)
			// -- purely visual, CellEmitter/particles are unported.

			const int32_t amount =
				waterAt(level, cell, "NewbornFireElemental::zap") ? 2 : 8;
			// Java: GameScene.add(Blob.seed(cell, amount, Fire.class)).
			const spd::Ref<blobs::Blob> gas =
				blobs::Blob::seed(cell, amount, fireClass);
			if (!gas) {
				spd::throwJavaException(
					"NullPointerException",
					"NewbornFireElemental::zap(): Blob.seed returned null "
					"(Elemental.java:366)");
			}
			// GameScene::add schedules the blob and adds its sprite when a
			// scene exists (the headless build has none).
			scenes::GameScene::add(gas);
			// Linker anchor, not a call: see kLinkFire.
			(void)kLinkFire;

			Char* const victim = Actor::findChar(cell);
			if (victim != nullptr && victim != this) {
				buffs::Buff::affect<buffs::Burning>(refOf(victim),
				                                   kBurningName)
					->reignite(*victim);
				if (victim == Dungeon::heroChar()) {
					if (Statistics::questScores.size() <= 1) {
						spd::throwJavaException(
							"ArrayIndexOutOfBoundsException",
							"NewbornFireElemental::zap(): questScores has "
							"no index 1 (Elemental.java:375)");
					}
					Statistics::questScores[1] -= 200;
				}
			}
		}

		// Java: Sample.INSTANCE.play(Assets.Sounds.BURNING) -- audio only.
	}

	targetingPos = -1;
	rangedCooldown = Random::NormalIntRange(3, 5);
}

// Java: @Override public int attackSkill(Char target) (:387-394)
int32_t Elemental::NewbornFireElemental::attackSkill(Char* target) {
	if (!summonedALly) {
		return 15;
	}
	return Elemental::attackSkill(target);
}

// Java: @Override public int damageRoll() (:396-403)
int32_t Elemental::NewbornFireElemental::damageRoll() {
	if (!summonedALly) {
		return Random::NormalIntRange(10, 12);
	}
	return Elemental::damageRoll();
}

// Java: @Override protected void meleeProc(Char enemy, int damage)
// (:405-411) -- no fiery on-hit unless it is an ally summon.
void Elemental::NewbornFireElemental::meleeProc(Char* enemy, int32_t damage) {
	if (summonedALly) {
		FireElemental::meleeProc(enemy, damage);
	}
}

// Java: @Override public void die(Object cause) (:413-434)
void Elemental::NewbornFireElemental::die() {
	Elemental::die();
	if (alignment == Char::Alignment::ENEMY) {
		// Java: Dungeon.level.drop( new Embers(), pos ).sprite.drop();
		levels::Level& level = levelOrThrow("NewbornFireElemental::die");
		const spd::Ref<items::Heap> heap =
			level.drop(spd::makeRef<items::quest::Embers>(), pos);
		if (heap != nullptr && heap->sprite != nullptr) {
			heap->sprite->drop();
		}
		// assign score here as player may choose to keep the embers
		if (Statistics::questScores.size() <= 1) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"NewbornFireElemental::die(): questScores has no index 1 "
				"(Elemental.java:419)");
		}
		Statistics::questScores[1] += 2000;
		// Java posts the fade to the render thread; the port is
		// single-threaded, so it runs inline.
		watabou::noosa::Music::instance().fadeOut(
			1.0f, spd::makeRef<PlayLevelMusicCallback>());
	}
}

// Java: @Override public boolean reset() (:436-439)
bool Elemental::NewbornFireElemental::reset() {
	return !summonedALly;
}

// Java: @Override public String description() (:441-452)
spd::String Elemental::NewbornFireElemental::description() {
	spd::String desc = Mob::description();
	if (summonedALly) {
		desc = desc + " " + messages::Messages::get(messageClass(), "desc_ally");
	} else {
		desc = desc + " " + messages::Messages::get(messageClass(), "desc_boss");
	}
	return desc;
}

// Java: @Override public void storeInBundle(Bundle bundle) (:456-460)
void Elemental::NewbornFireElemental::storeInBundle(
	spd::Bundle& bundle) const {
	Elemental::storeInBundle(bundle);
	bundle.putInt(TARGETING_POS, targetingPos);
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:462-466).
// Java reads the key unconditionally: a missing key is org.json's 0.
void Elemental::NewbornFireElemental::restoreFromBundle(spd::Bundle& bundle) {
	Elemental::restoreFromBundle(bundle);
	targetingPos = bundle.getInt(TARGETING_POS);
}

// ---------------------------------------------------------------------------
// Elemental$AllyNewBornElemental (:469-478).
// ---------------------------------------------------------------------------

Elemental::AllyNewBornElemental::AllyNewBornElemental() {
	rangedCooldown = INT_MAX;  // Java: Integer.MAX_VALUE

	properties_.remove(Char::Property::MINIBOSS);
}

const char* Elemental::AllyNewBornElemental::javaClassName() const {
	return kAllyNewBornElementalName;
}

// ---------------------------------------------------------------------------
// Elemental$FrostElemental (:480-506).
// ---------------------------------------------------------------------------

// Java's instance initializer (:481-491).
Elemental::FrostElemental::FrostElemental() {
	spriteClass = "com.shatteredpixel.shatteredpixeldungeon.sprites."
	              "ElementalSprite$Frost";

	loot = kPotionOfFrost;
	lootChance_ = 0.125f;  // Java: 1/8f

	properties_.add(Char::Property::ICY);

	harmfulBuffs.push_back(kBurningName);
}

const char* Elemental::FrostElemental::javaClassName() const {
	return kFrostElementalName;
}

// Java: @Override protected void meleeProc( Char enemy, int damage )
// (:493-499)
void Elemental::FrostElemental::meleeProc(Char* enemy, int32_t damage) {
	(void)damage;
	if (enemy == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "FrostElemental::meleeProc(): enemy is null");
	}
	// Java's || short-circuits: the level is only read when Int(3) != 0.
	bool shouldFreeze = Random::Int(3) == 0;
	if (!shouldFreeze) {
		levels::Level& level = levelOrThrow("FrostElemental::meleeProc");
		shouldFreeze =
			waterAt(level, enemy->pos, "FrostElemental::meleeProc");
	}
	if (shouldFreeze) {
		blobs::Freezing::freeze(enemy->pos);
		// Linker anchor, not a call: see kLinkFreezing.
		(void)kLinkFreezing;
		// Java: if (enemy.sprite.visible)
		//     Splash.at( enemy.sprite.center(), sprite.blood(), 5 );
		if (enemy->sprite != nullptr && enemy->sprite->visible &&
		    static_cast<Char&>(*this).sprite != nullptr) {
			effects::Splash::at(enemy->sprite->center(),
			                    static_cast<Char&>(*this).sprite->blood(), 5);
		}
	}
}

// Java: @Override protected void rangedProc( Char enemy ) (:501-505)
void Elemental::FrostElemental::rangedProc(Char* enemy) {
	if (enemy == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "FrostElemental::rangedProc(): enemy is null");
	}
	blobs::Freezing::freeze(enemy->pos);
	// Linker anchor, not a call: see kLinkFreezing.
	(void)kLinkFreezing;
	// Java: if (enemy.sprite.visible)
	//     Splash.at( enemy.sprite.center(), sprite.blood(), 5 );
	if (enemy->sprite != nullptr && enemy->sprite->visible &&
	    static_cast<Char&>(*this).sprite != nullptr) {
		effects::Splash::at(enemy->sprite->center(),
		                    static_cast<Char&>(*this).sprite->blood(), 5);
	}
}

// ---------------------------------------------------------------------------
// Elemental$ShockElemental (:508-556).
// ---------------------------------------------------------------------------

// Java's instance initializer (:510-517).
Elemental::ShockElemental::ShockElemental() {
	spriteClass = "com.shatteredpixel.shatteredpixeldungeon.sprites."
	              "ElementalSprite$Shock";

	// TODO(ScrollOfRecharging): the item class is not ported. The dotted name
	// is Java's, so a rolled drop refuses loudly in Mob::createLoot instead
	// of silently disappearing.
	loot = kScrollOfRecharging;
	lootChance_ = 0.25f;  // Java: 1/4f

	properties_.add(Char::Property::ELECTRIC);
}

const char* Elemental::ShockElemental::javaClassName() const {
	return kShockElementalName;
}

// Java: @Override protected void meleeProc( Char enemy, int damage )
// (:519-547)
void Elemental::ShockElemental::meleeProc(Char* enemy, int32_t damage) {
	if (enemy == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "ShockElemental::meleeProc(): enemy is null");
	}

	std::vector<Char*> affected;
	std::vector<spd::Ref<effects::Lightning::Arc>> arcs;
	shockingArc(this, enemy, 2, affected, arcs);

	levels::Level& level = levelOrThrow("ShockElemental::meleeProc");
	if (!waterAt(level, enemy->pos, "ShockElemental::meleeProc")) {
		affected.erase(std::remove(affected.begin(), affected.end(), enemy),
		               affected.end());
	}

	for (Char* const ch : affected) {
		ch->damage(spd::Math::round(static_cast<float>(damage) * 0.4f),
		           Char::DamageSource(kShocking));
		if (ch == Dungeon::heroChar() && !ch->isAlive()) {
			Badges::validateDeathFromEnemyMagic();
			Dungeon::fail(spd::findClass(javaClassName()));
			utils::GLog::n(messages::Messages::capitalize(
				messages::Messages::get(charMessageClass(), "kill",
				                        name())));
		}
	}

	// Java (:538-546):
	//   boolean visible = sprite.visible || enemy.sprite.visible;
	//   for (Char ch : affected) if (ch.sprite.visible) visible = true;
	//   if (visible) { sprite.parent.addToFront(new Lightning(arcs, null));
	//                  Sample.INSTANCE.play(Assets.Sounds.LIGHTNING); }
	// shockingArc() does not collect the Lightning.Arc list, so the purely
	// visual arc drawing stays refused; the visible test itself is real.
	bool visible = (static_cast<Char&>(*this).sprite != nullptr &&
	                static_cast<Char&>(*this).sprite->visible) ||
	               (enemy->sprite != nullptr && enemy->sprite->visible);
	for (Char* const ch : affected) {
		if (ch->sprite != nullptr && ch->sprite->visible) {
			visible = true;
		}
	}
	if (visible) {
		// Java: sprite.parent.addToFront(new Lightning(arcs, null));
		//       Sample.INSTANCE.play(Assets.Sounds.LIGHTNING);
		// A null sprite/parent is Java's NPE and is skipped headless.
		if (static_cast<Char&>(*this).sprite != nullptr &&
		    static_cast<Char&>(*this).sprite->parent != nullptr) {
			static_cast<Char&>(*this).sprite->parent->addToFront(
				spd::makeRef<effects::Lightning>(arcs, nullptr));
		}
		watabou::noosa::Sample::instance().play(Assets::Sounds::LIGHTNING);
	}
}

// Java: @Override protected void rangedProc( Char enemy ) (:549-555)
void Elemental::ShockElemental::rangedProc(Char* enemy) {
	if (enemy == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "ShockElemental::rangedProc(): enemy is null");
	}
	buffs::Buff::affect<buffs::Blindness>(refOf(enemy), kBlindnessName,
	                                     buffs::Blindness::DURATION / 2.0f);
	// Linker anchor, not a call: see kLinkBlindness.
	(void)kLinkBlindness;
	if (enemy == Dungeon::heroChar()) {
		// Java: GameScene.flash(0x80FFFFFF); -- the ported M1 visual seam.
		scenes::GameScene::flash(static_cast<int>(0x80FFFFFFu));
	}
}

// ---------------------------------------------------------------------------
// Elemental$ChaosElemental (:558-602).
// ---------------------------------------------------------------------------

// Java's instance initializer (:560-565).
Elemental::ChaosElemental::ChaosElemental() {
	spriteClass = "com.shatteredpixel.shatteredpixeldungeon.sprites."
	              "ElementalSprite$Chaos";

	// TODO(ScrollOfTransmutation): the item class is not ported. The dotted
	// name is Java's, so a rolled drop refuses loudly in Mob::createLoot
	// instead of silently disappearing.
	loot = kScrollOfTransmutation;
	lootChance_ = 1.0f;
}

const char* Elemental::ChaosElemental::javaClassName() const {
	return kChaosElementalName;
}

// Java: @Override protected void meleeProc( Char enemy, int damage )
// (:567-573)
void Elemental::ChaosElemental::meleeProc(Char* enemy, int32_t damage) {
	(void)damage;
	if (enemy == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "ChaosElemental::meleeProc(): enemy is null");
	}
	// Java builds the aim first, then asks CursedWand for a random valid
	// effect and runs it synchronously.
	const mechanics::Ballistica aim(pos, enemy->pos,
	                                mechanics::Ballistica::STOP_TARGET);
	items::wands::CursedWand::randomValidEffect(nullptr, this, aim, false)
		.effect(nullptr, this, aim, false);
}

// Java: @Override protected void zap() (:575-585) -- skips the accuracy
// check, always hits.
void Elemental::ChaosElemental::zap() {
	spend(1.0f);

	buffs::Invisibility::dispel(*this);
	// Linker anchor, not a call: see kLinkInvisibility.
	(void)kLinkInvisibility;

	Char* const foe = enemy;
	// Java: rangedProc( enemy ); -- currently a loud refusal (CursedWand).
	rangedProc(foe);
	rangedCooldown = Random::NormalIntRange(3, 5);
}

// Java: @Override public void onZapComplete() (:587-591) -- next() triggers
// after the wand effect's callback, not here.
void Elemental::ChaosElemental::onZapComplete() {
	zap();
}

// Java: @Override protected void rangedProc( Char enemy ) (:593-601)
void Elemental::ChaosElemental::rangedProc(Char* enemy) {
	if (enemy == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "ChaosElemental::rangedProc(): enemy is null");
	}
	const mechanics::Ballistica aim(pos, enemy->pos,
	                                mechanics::Ballistica::STOP_TARGET);
	// Java: CursedWand.cursedZap(null, this, aim, new Callback() {
	//           public void call(){ next(); } });
	items::wands::CursedWand::cursedZap(
		nullptr, this, aim, spd::makeRef<NextAfterZap>(*this));
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
