// SPD-MCU -- port of ...actors.mobs.YogFist. See YogFist.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/YogFist.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/StormCloud.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ToxicGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bleeding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Frost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Light.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Ooze.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Roots.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Sleep.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Viscosity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/FistSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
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

using spd::game::com::watabou::utils::BoolArray;
using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Random;

namespace {

// The JVM binary names of the nested classes: '$', not '.'.
const char* const kBurningFistName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$"
	"BurningFist";
const char* const kSoiledFistName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$"
	"SoiledFist";
const char* const kRottingFistName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$"
	"RottingFist";
const char* const kRustedFistName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$"
	"RustedFist";
const char* const kBrightFistName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$"
	"BrightFist";
const char* const kDarkFistName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$"
	"DarkFist";

// The marker damage sources of the two magical fists (Java's nested
// LightBeam/DarkBolt classes).
const char* const kLightBeamName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$"
	"BrightFist$LightBeam";
const char* const kDarkBoltName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$"
	"DarkFist$DarkBolt";

// The buffs and blobs the bodies name. -fno-rtti represents Java's Class by
// its exact dotted Java name (Buff.h's rule).
const char* const kSleepName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Sleep";
const char* const kFrostName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Frost";
const char* const kBurningName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kBleedingName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";
const char* const kRootsName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Roots";
const char* const kCrippleName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";
const char* const kBlindnessName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kOozeName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Ooze";
const char* const kLightName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Light";
const char* const kLockedFloorName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LockedFloor";
const char* const kFireName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kToxicGasName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas";
const char* const kStormCloudName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.StormCloud";
// GeyserTrap IS ported, but the resistance table only stores its name; no
// GeyserTrap member is touched, so the name is a literal (no include).
const char* const kGeyserTrapName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.GeyserTrap";
// Unported classes, named exactly so the branches stay Java-shaped.
const char* const kDeferredDamageName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs."
	"Viscosity$DeferedDamage";
const char* const kHarvestBleedTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"Sickle$HarvestBleedTracker";
const char* const kYogDzewaName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogDzewa";

// Linker anchors, not calls. A static library drops a TU that nothing
// references by symbol; these thunks supply one reference each so the
// SPD_REGISTER_CLASS initializers of the named Buff/Blob TUs always run. The
// volatile reads in the bodies below stop the optimiser from discarding the
// thunks (Elemental.cpp's kLinkBurning pattern).
spd::Ref<buffs::Burning> (*volatile const kLinkBurning)() = []() {
	return spd::makeRef<buffs::Burning>();
};
spd::Ref<buffs::Ooze> (*volatile const kLinkOoze)() = []() {
	return spd::makeRef<buffs::Ooze>();
};
spd::Ref<buffs::Roots> (*volatile const kLinkRoots)() = []() {
	return spd::makeRef<buffs::Roots>();
};
spd::Ref<buffs::Cripple> (*volatile const kLinkCripple)() = []() {
	return spd::makeRef<buffs::Cripple>();
};
spd::Ref<buffs::Blindness> (*volatile const kLinkBlindness)() = []() {
	return spd::makeRef<buffs::Blindness>();
};
spd::Ref<buffs::Invisibility> (*volatile const kLinkInvisibility)() = []() {
	return spd::makeRef<buffs::Invisibility>();
};
spd::Ref<buffs::Light> (*volatile const kLinkLight)() = []() {
	return spd::makeRef<buffs::Light>();
};
spd::Ref<buffs::Sleep> (*volatile const kLinkSleep)() = []() {
	return spd::makeRef<buffs::Sleep>();
};
spd::Ref<buffs::Frost> (*volatile const kLinkFrost)() = []() {
	return spd::makeRef<buffs::Frost>();
};
spd::Ref<blobs::Fire> (*volatile const kLinkFire)() = []() {
	return spd::makeRef<blobs::Fire>();
};
spd::Ref<blobs::ToxicGas> (*volatile const kLinkToxicGas)() = []() {
	return spd::makeRef<blobs::ToxicGas>();
};
spd::Ref<blobs::StormCloud> (*volatile const kLinkStormCloud)() = []() {
	return spd::makeRef<blobs::StormCloud>();
};

// Java dereferences Dungeon.level directly; the port refuses loudly when it
// is null instead of dereferencing a null Ref.
levels::Level& levelOrThrow(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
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

// Java indexes the level arrays unchecked; out of range is
// ArrayIndexOutOfBoundsException, never undefined behaviour (GeyserTrap.cpp's
// boolAt convention).
int32_t mapAt(const levels::Level& level, int32_t cell, const char* where) {
	if (cell < 0 || static_cast<std::size_t>(cell) >= level.map.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: cell %d, map length %d", where, cell,
		                        static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<std::size_t>(cell)];
}

bool boolAt(const BoolArray& array, int32_t cell, const char* where) {
	if (cell < 0 || static_cast<std::size_t>(cell) >= array.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: cell %d, length %d", where, cell,
		                        static_cast<int>(array.size()));
	}
	return array[static_cast<std::size_t>(cell)] != 0;
}

bool waterAt(const levels::Level& level, int32_t cell, const char* where) {
	return boolAt(level.water, cell, where);
}

bool solidAt(const levels::Level& level, int32_t cell, const char* where) {
	return boolAt(level.solid, cell, where);
}

// Buff::affect takes a Ref<Char> because Char is Ref-owned. A null enemy is
// Java's null target (the factory refuses it with a NullPointerException); a
// char without a shared owner cannot yield a Ref, so refuse first -- the
// Elemental.cpp convention.
spd::Ref<Char> refOf(Char* ch) {
	if (ch == nullptr) {
		return spd::Ref<Char>();
	}
	if (ch->weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"YogFist: %s has no shared owner, so Buff::affect cannot take a "
			"Ref<Char>",
			ch->javaClassName());
	}
	return ch->shared_from_this();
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

// GameScene.add(Blob) (GameScene.java:1147-1152): the actor half is real,
// the blob sprite is rendering only.
void addBlob(const spd::Ref<blobs::Blob>& gas) {
	if (!gas) {
		spd::throwJavaException("NullPointerException",
		                        "GameScene.add(Blob): blob is null");
	}
	Actor::add(gas);
	// Java: if (scene != null) scene.addBlobSprite(gas); -- rendering only.
}

// The exact-class LockedFloor query is guaranteed by Char::buff(name). The
// cast is the port's -fno-rtti stand-in for Java's (LockedFloor) check at the
// same site (Goo.cpp precedent).
buffs::LockedFloor* asLockedFloor(const spd::Ref<buffs::Buff>& buff) {
	return static_cast<buffs::LockedFloor*>(buff.get());
}

// Registered by hand, so the generated registry drops their stubs. The
// literals must be spelled here (not through the k*Name constants):
// tools/gen_class_registry.py recognises registrations by their string
// literal. The abstract base is not restorable and is not registered.
const bool kBurningFistRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$"
	"BurningFist",
	YogFist::BurningFist);
const bool kSoiledFistRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$"
	"SoiledFist",
	YogFist::SoiledFist);
const bool kRottingFistRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$"
	"RottingFist",
	YogFist::RottingFist);
const bool kRustedFistRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$"
	"RustedFist",
	YogFist::RustedFist);
const bool kBrightFistRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$"
	"BrightFist",
	YogFist::BrightFist);
const bool kDarkFistRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogFist$"
	"DarkFist",
	YogFist::DarkFist);

}  // namespace

// Java's instance initializer (:67-81) and the Sleep immunity initializer
// (:193-195).
YogFist::YogFist() {
	HP = HT = 300;
	defenseSkill_ = 20;

	viewDistance = buffs::Light::DISTANCE;

	// for doomed resistance
	EXP = 25;
	maxLvl = -2;

	state = HUNTING;

	properties_.add(Char::Property::BOSS);
	properties_.add(Char::Property::DEMONIC);

	// Java: immunities.add( Sleep.class ); -- Char::isImmune dedups at query
	// time (Char.h), so a plain add is exact.
	immunities.add(spd::String(kSleepName));
	// Linker anchor, not a call: see kLinkSleep.
	(void)kLinkSleep;
}

// Java: protected void incrementRangedCooldown() (:86-88)
//   rangedCooldown += Random.NormalFloat(8, 12);
void YogFist::incrementRangedCooldown() {
	rangedCooldown += Random::NormalFloat(8.0f, 12.0f);
}

// Java: @Override protected boolean act() (:90-101)
bool YogFist::act() {
	if (paralysed <= 0 && rangedCooldown > 0) {
		rangedCooldown -= 1.0f;  // Java's float rangedCooldown--
	}

	// Java: if (Dungeon.hero.invisible <= 0 && state == WANDERING).
	// A hero-only query: with no hero there is nobody to beckon (the Mob.h
	// policy -- the branch has no subject), so it is skipped.
	if (Char* const hero = Dungeon::heroChar()) {
		if (hero->invisible <= 0 && state == WANDERING) {
			beckon(hero->pos);
			state = HUNTING;
			enemy = hero;
		}
	}

	return Mob::act();
}

// Java: @Override protected boolean canAttack( Char enemy ) (:103-110)
bool YogFist::canAttack(Char* enemy) {
	if (rangedCooldown <= 0) {
		if (enemy == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"YogFist::canAttack(): enemy is null (YogFist.java:106 "
				"reads enemy.pos)");
		}
		const mechanics::Ballistica bolt(
			pos, enemy->pos, mechanics::Ballistica::MAGIC_BOLT);
		// Java unboxes the nullable Integer collisionPos; the constructor
		// always assigns one, so an empty optional is a port invariant
		// violation.
		if (!bolt.collisionPos.has_value()) {
			spd::throwJavaException(
				"NullPointerException",
				"YogFist::canAttack(): Ballistica.collisionPos is null "
				"(YogFist.java:106 unboxes it)");
		}
		return *bolt.collisionPos == enemy->pos;
	}
	return Mob::canAttack(enemy);
}

// Java: protected boolean isNearYog() (:114-117)
//   int yogPos = Dungeon.level.exit() + 3*Dungeon.level.width();
//   return Dungeon.level.distance(pos, yogPos) <= 4;
bool YogFist::isNearYog() {
	levels::Level& level = levelOrThrow("YogFist::isNearYog()");
	const int yogPos = level.exit() + 3 * level.width();
	return level.distance(pos, yogPos) <= 4;
}

// Java: @Override public boolean isInvulnerable(Class effect) (:119-126)
bool YogFist::isInvulnerable(const char* effect) {
	const bool near = isNearYog();
	if (near && !invulnWarned) {
		invulnWarned = true;
		// Java: GLog.w(Messages.get(this, "invuln_warn"))
		utils::GLog::w(
			messages::Messages::get(messageClass(), "invuln_warn"));
	}
	if (near) {
		return true;  // Java's || short-circuits the super call.
	}
	return Char::isInvulnerable(effect);
}

// Java: @Override protected boolean doAttack( Char enemy ) (:128-146)
bool YogFist::doAttack(Char* enemy) {
	if (enemy == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "YogFist::doAttack(): enemy is null");
	}
	levels::Level& level = levelOrThrow("YogFist::doAttack()");

	if (level.adjacent(pos, enemy->pos) &&
	    (!canRangedInMelee || rangedCooldown > 0)) {
		return Mob::doAttack(enemy);
	}

	incrementRangedCooldown();
	// Java: if (sprite != null && (sprite.visible || enemy.sprite.visible))
	//           { sprite.zap(enemy.pos); return false; }
	// else { zap(); return true; }
	if (static_cast<Char&>(*this).sprite != nullptr &&
	    (static_cast<Char&>(*this).sprite->visible ||
	     (enemy->sprite != nullptr && enemy->sprite->visible))) {
		static_cast<sprites::FistSprite*>(static_cast<Char&>(*this).sprite)
			->zap(enemy->pos);
		return false;
	}
	zap();
	return true;
}

// Java: @Override public void damage(int dmg, Object src) (:148-159)
void YogFist::damage(int32_t dmg, const Char::DamageSource& src) {
	const int32_t preHP = HP;
	Mob::damage(dmg, src);
	const int32_t dmgTaken = preHP - HP;

	// Java: LockedFloor lock = Dungeon.hero.buff(LockedFloor.class);
	// A hero-owned buff query: with no hero Java has nothing to query (the
	// Mob.h policy), so the credit is skipped.
	if (Char* const hero = Dungeon::heroChar()) {
		const spd::Ref<buffs::Buff> lock = hero->buff(kLockedFloorName);
		if (dmgTaken > 0 && lock != nullptr) {
			// Java evaluates the immunity checks only inside the non-null
			// lock branch, in this order.
			if (!isImmune(src) && !isInvulnerable(src.className)) {
				if (Dungeon::isChallenged(Challenges::STRONGER_BOSSES)) {
					asLockedFloor(lock)->addTime(
						static_cast<float>(dmgTaken) / 4.0f);
				} else {
					asLockedFloor(lock)->addTime(
						static_cast<float>(dmgTaken) / 2.0f);
				}
			}
		}
	}
}

// Java: @Override public void die(Object cause) (:161-169)
void YogFist::die() {
	Mob::die();
	// Java: for ( Char c : Actor.chars() )
	//           if (c instanceof YogDzewa)
	//               ((YogDzewa) c).processFistDeath();
	// YogDzewa is not ported in this worktree, so no char can be one and the
	// loop has no subject. The sibling sw-w26-yog-dzewa branch owns the class
	// and wires this callback at integration.
	(void)kYogDzewaName;
}

// Java: public void onZapComplete() (:173-176)
void YogFist::onZapComplete() {
	zap();
	next();
}

// Java: @Override public int attackSkill( Char target ) (:178-181)
int32_t YogFist::attackSkill(Char* target) {
	(void)target;
	return 36;
}

// Java: @Override public int damageRoll() (:183-186)
int32_t YogFist::damageRoll() {
	return Random::NormalIntRange(18, 36);
}

// Java: @Override public int drRoll() (:188-191)
//   return super.drRoll() + Random.NormalIntRange(0, 15);
// Sequenced explicitly: both calls draw from Random and C++ does not order
// the operands of `+`, while Java evaluates left to right. Mob does not
// override drRoll(), so super is Char's.
int32_t YogFist::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 15);
}

// Java: @Override public String description() (:197-200)
//   Messages.get(YogFist.class, "desc") + "\n\n" + Messages.get(this, "desc");
// The mob message-class chain is not part of the port's Mob yet (Mob.h
// documents the refusal), so both lookups are unreachable here; the
// documented refusal is delegated unchanged, like Elemental's Newborn.
spd::String YogFist::description() {
	return Mob::description();
}

// Java: @Override public void storeInBundle( Bundle bundle ) (:204-208)
void YogFist::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putFloat(RANGED_COOLDOWN, rangedCooldown);
}

// Java: @Override public void restoreFromBundle( Bundle bundle ) (:210-214)
void YogFist::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	// Java reads the key unconditionally: a missing float is org.json's 0.
	rangedCooldown = bundle.getFloat(RANGED_COOLDOWN);
}

// ---------------------------------------------------------------------------
// YogFist$BurningFist (:216-287).
// ---------------------------------------------------------------------------

// Java's instance initializer (:218-222) and the immunity/resistance table
// (:280-285).
YogFist::BurningFist::BurningFist() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.FistSprite$Burning";

	properties_.add(Char::Property::FIERY);

	immunities.add(spd::String(kFrostName));
	resistances.add(spd::String(kStormCloudName));
	resistances.add(spd::String(kGeyserTrapName));
	// Linker anchors, not calls: see kLinkFrost/kLinkStormCloud.
	(void)kLinkFrost;
	(void)kLinkStormCloud;
}

const char* YogFist::BurningFist::javaClassName() const {
	return kBurningFistName;
}

// Java: @Override public boolean act() (:224-255)
bool YogFist::BurningFist::act() {
	const bool result = YogFist::act();

	levels::Level& level = levelOrThrow("BurningFist::act()");
	if (mapAt(level, pos, "BurningFist::act()") == levels::Terrain::WATER) {
		levels::Level::set(pos, levels::Terrain::EMPTY);
		scenes::GameScene::updateMap(pos);
		// Java: CellEmitter.get(pos).burst(Speck.factory(Speck.STEAM), 10)
		// -- particles, unported.
	}

	// 1.67 evaporated tiles on average
	const float weights[] = {0.0f, 1.0f, 2.0f};
	const int evaporatedTiles = Random::chances(weights, 3);
	for (int i = 0; i < evaporatedTiles; ++i) {
		const int32_t cell =
			pos + PathFinder::NEIGHBOURS8[static_cast<std::size_t>(
				Random::Int(8))];
		if (mapAt(level, cell, "BurningFist::act()") ==
		    levels::Terrain::WATER) {
			levels::Level::set(cell, levels::Terrain::EMPTY);
			scenes::GameScene::updateMap(cell);
			// CellEmitter burst -- particles, unported.
		}
	}

	const spd::Class* const fireClass =
		classNamed(kFireName, "BurningFist::act()");
	for (const int32_t i : PathFinder::NEIGHBOURS9) {
		const int32_t cell = pos + i;
		const int32_t vol = blobs::Blob::volumeAt(cell, fireClass);
		if (vol < 4 && !waterAt(level, cell, "BurningFist::act()") &&
		    !solidAt(level, cell, "BurningFist::act()")) {
			addBlob(blobs::Blob::seed(cell, 4 - vol, fireClass));
			// Linker anchor, not a call: see kLinkFire.
			(void)kLinkFire;
		}
	}

	return result;
}

// Java: @Override protected void zap() (:257-278)
void YogFist::BurningFist::zap() {
	spend(1.0f);

	Char* const foe = enemy;
	if (foe == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "BurningFist::zap(): enemy is null");
	}
	levels::Level& level = levelOrThrow("BurningFist::zap()");
	if (mapAt(level, foe->pos, "BurningFist::zap()") ==
	    levels::Terrain::WATER) {
		levels::Level::set(foe->pos, levels::Terrain::EMPTY);
		scenes::GameScene::updateMap(foe->pos);
		// CellEmitter burst -- particles, unported.
	} else {
		buffs::Buff::affect<buffs::Burning>(refOf(foe), kBurningName)
			->reignite(*foe);
		// Linker anchor, not a call: see kLinkBurning.
		(void)kLinkBurning;
	}

	const spd::Class* const fireClass =
		classNamed(kFireName, "BurningFist::zap()");
	for (const int32_t i : PathFinder::NEIGHBOURS9) {
		const int32_t cell = foe->pos + i;
		if (!waterAt(level, cell, "BurningFist::zap()") &&
		    !solidAt(level, cell, "BurningFist::zap()")) {
			const int32_t vol = blobs::Blob::volumeAt(cell, fireClass);
			if (vol < 4) {
				addBlob(blobs::Blob::seed(cell, 4 - vol, fireClass));
				// Linker anchor, not a call: see kLinkFire.
				(void)kLinkFire;
			}
		}
	}
}

// ---------------------------------------------------------------------------
// YogFist$SoiledFist (:289-397).
// ---------------------------------------------------------------------------

// Java's instance initializer (:291-293).
YogFist::SoiledFist::SoiledFist() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.FistSprite$Soiled";
}

const char* YogFist::SoiledFist::javaClassName() const {
	return kSoiledFistName;
}

// Java: @Override public boolean act() (:295-323)
bool YogFist::SoiledFist::act() {
	const bool result = YogFist::act();

	levels::Level& level = levelOrThrow("SoiledFist::act()");

	// 1.33 grass tiles on average
	const float weights[] = {0.0f, 2.0f, 1.0f};
	const int furrowedTiles = Random::chances(weights, 3);
	for (int i = 0; i < furrowedTiles; ++i) {
		const int32_t cell =
			pos + PathFinder::NEIGHBOURS9[static_cast<std::size_t>(
				Random::Int(9))];
		if (mapAt(level, cell, "SoiledFist::act()") ==
		    levels::Terrain::GRASS) {
			levels::Level::set(cell, levels::Terrain::FURROWED_GRASS);
			scenes::GameScene::updateMap(cell);
			// Java: CellEmitter.get(cell).burst(LeafParticle.GENERAL, 10)
			// -- particles, unported.
		}
	}

	Dungeon::observe();

	for (const int32_t i : PathFinder::NEIGHBOURS9) {
		const int32_t cell = pos + i;
		if (canSpreadGrass(cell)) {
			levels::Level::set(pos + i, levels::Terrain::GRASS);
			scenes::GameScene::updateMap(pos + i);
		}
	}

	return result;
}

// Java: @Override public void damage(int dmg, Object src) (:325-342)
void YogFist::SoiledFist::damage(int32_t dmg, const Char::DamageSource& src) {
	levels::Level& level = levelOrThrow("SoiledFist::damage()");
	int grassCells = 0;
	for (const int32_t i : PathFinder::NEIGHBOURS9) {
		const int32_t cell = pos + i;
		const int32_t terrain = mapAt(level, cell, "SoiledFist::damage()");
		if (terrain == levels::Terrain::FURROWED_GRASS ||
		    terrain == levels::Terrain::HIGH_GRASS) {
			++grassCells;
		}
	}
	if (grassCells > 0) {
		// Java: dmg = Math.round(dmg * (6-grassCells)/6f); -- the int
		// product wraps at 32 bits in Java; the int64 intermediate reproduces
		// that wrap without C++ signed-overflow UB.
		const int32_t product = static_cast<int32_t>(
			static_cast<int64_t>(dmg) * (6 - grassCells));
		dmg = spd::Math::round(static_cast<float>(product) / 6.0f);
	}

	// can be ignited, but takes no damage from burning
	// Java: if (src.getClass() == Burning.class) return; -- exact class.
	if (std::strcmp(src.className, kBurningName) == 0) {
		// Linker anchor, not a call: see kLinkBurning.
		(void)kLinkBurning;
		return;
	}

	YogFist::damage(dmg, src);
}

// Java: @Override public int incomingDOT() (:344-357)
int32_t YogFist::SoiledFist::incomingDOT() {
	if (!needsIncomingDOTUpdate) {
		return cachedIncomingDOT;
	}
	int32_t total = Char::incomingDOT();
	// we have special immunity rules to burning, so account for that here
	const spd::Ref<buffs::Buff> burning = buff(kBurningName);
	if (burning != nullptr) {
		// Char::buff is an exact-class match, so the cast is Java's
		// unchecked (Burning) at the same site.
		total -= static_cast<buffs::Burning*>(burning.get())
		             ->totalIncomingDMG();
		// Linker anchor, not a call: see kLinkBurning.
		(void)kLinkBurning;
	}
	cachedIncomingDOT = total;
	return total;
}

// Java: @Override protected void zap() (:359-389)
void YogFist::SoiledFist::zap() {
	spend(1.0f);

	buffs::Invisibility::dispel(*this);
	// Linker anchor, not a call: see kLinkInvisibility.
	(void)kLinkInvisibility;

	Char* const foe = enemy;
	if (foe == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "SoiledFist::zap(): enemy is null");
	}
	if (Char::hit(this, foe, true)) {
		buffs::Buff::affect<buffs::Roots>(refOf(foe), kRootsName, 3.0f);
		// Linker anchor, not a call: see kLinkRoots.
		(void)kLinkRoots;
	} else {
		// Java: enemy.sprite.showStatus(CharSprite.NEUTRAL,
		//                               enemy.defenseVerb());
		if (foe->sprite != nullptr) {
			foe->sprite->showStatus(sprites::CharSprite::NEUTRAL,
			                        foe->defenseVerb());
		}
	}

	for (const int32_t i : PathFinder::NEIGHBOURS9) {
		const int32_t cell = foe->pos + i;
		if (canSpreadGrass(cell)) {
			if (Random::Int(5) == 0) {
				levels::Level::set(cell, levels::Terrain::FURROWED_GRASS);
				scenes::GameScene::updateMap(cell);
			} else {
				levels::Level::set(cell, levels::Terrain::GRASS);
				scenes::GameScene::updateMap(cell);
			}
			// CellEmitter burst -- particles, unported.
		}
	}
	Dungeon::observe();
}

// Java: private boolean canSpreadGrass(int cell) (:391-395)
bool YogFist::SoiledFist::canSpreadGrass(int32_t cell) {
	levels::Level& level = levelOrThrow("SoiledFist::canSpreadGrass()");
	const int yogPos = level.exit() + level.width() * 3;
	const int32_t terrain = mapAt(level, cell, "SoiledFist::canSpreadGrass()");
	return level.distance(cell, yogPos) > 4 &&
	       !solidAt(level, cell, "SoiledFist::canSpreadGrass()") &&
	       !(terrain == levels::Terrain::FURROWED_GRASS ||
	         terrain == levels::Terrain::HIGH_GRASS);
}

// ---------------------------------------------------------------------------
// YogFist$RottingFist (:399-464).
// ---------------------------------------------------------------------------

// Java's instance initializer (:401-405) and ToxicGas immunity (:460-462).
YogFist::RottingFist::RottingFist() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.FistSprite$Rotting";

	properties_.add(Char::Property::ACIDIC);

	immunities.add(spd::String(kToxicGasName));
	// Linker anchor, not a call: see kLinkToxicGas.
	(void)kLinkToxicGas;
}

const char* YogFist::RottingFist::javaClassName() const {
	return kRottingFistName;
}

// Java: @Override protected boolean act() (:407-418)
bool YogFist::RottingFist::act() {
	// ensures toxic gas acts at the appropriate time when added
	const spd::Class* const toxicGasClass =
		classNamed(kToxicGasName, "RottingFist::act()");
	addBlob(blobs::Blob::seed(pos, 0, toxicGasClass));
	// Linker anchor, not a call: see kLinkToxicGas.
	(void)kLinkToxicGas;

	levels::Level& level = levelOrThrow("RottingFist::act()");
	if (waterAt(level, pos, "RottingFist::act()") && HP < HT) {
		// Java: sprite.showStatusWithIcon(POSITIVE, Integer.toString(HT/50),
		//                                FloatingText.HEALING);
		if (static_cast<Char&>(*this).sprite != nullptr) {
			static_cast<Char&>(*this).sprite->showStatusWithIcon(
				sprites::CharSprite::POSITIVE,
				spd::String(std::to_string(HT / 50)),
				effects::FloatingText::HEALING);
		}
		HP = spd::Math::min(HT, HP + HT / 50);
	}

	return YogFist::act();
}

// Java: @Override public void damage(int dmg, Object src) (:420-440)
void YogFist::RottingFist::damage(int32_t dmg, const Char::DamageSource& src) {
	if (!isInvulnerable(src.className) &&
	    !src.isInstanceOf(kBleedingName) &&
	    buff(kHarvestBleedTrackerName) == nullptr) {
		dmg = spd::Math::round(static_cast<float>(dmg) * resist(src));
		if (dmg < 0) {
			return;
		}
		// Java: Bleeding b = buff(Bleeding.class);
		//       if (b == null) b = new Bleeding();
		//       b.announced = false; b.attachTo(this); b.set(dmg*.6f);
		//       sprite.showStatus(WARNING, ...);
		spd::Ref<buffs::Buff> existing = buff(kBleedingName);
		spd::Ref<buffs::Bleeding> bleeding;
		if (existing != nullptr) {
			bleeding = std::static_pointer_cast<buffs::Bleeding>(existing);
		} else {
			bleeding = spd::makeRef<buffs::Bleeding>();
		}
		bleeding->announced = false;
		bleeding->attachTo(*this);
		bleeding->set(static_cast<float>(dmg) * 0.6f);
		// Java: sprite.showStatus(CharSprite.WARNING,
		//     Messages.titleCase(b.name()) + " " + (int)b.level()); (:436)
		if (static_cast<Char&>(*this).sprite != nullptr) {
			static_cast<Char&>(*this).sprite->showStatus(
				sprites::CharSprite::WARNING,
				messages::Messages::titleCase(bleeding->name()) + " " +
					spd::String(std::to_string(
						static_cast<int32_t>(bleeding->level()))));
		}
	} else {
		YogFist::damage(dmg, src);
	}
}

// Java: @Override protected void zap() (:442-446)
void YogFist::RottingFist::zap() {
	spend(1.0f);
	Char* const foe = enemy;
	if (foe == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "RottingFist::zap(): enemy is null");
	}
	const spd::Class* const toxicGasClass =
		classNamed(kToxicGasName, "RottingFist::zap()");
	addBlob(blobs::Blob::seed(foe->pos, 100, toxicGasClass));
	// Linker anchor, not a call: see kLinkToxicGas.
	(void)kLinkToxicGas;
}

// Java: @Override public int attackProc( Char enemy, int damage )
// (:448-458)
int32_t YogFist::RottingFist::attackProc(Char* enemy, int32_t damage) {
	damage = Mob::attackProc(enemy, damage);

	if (Random::Int(2) == 0) {
		if (enemy == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"RottingFist::attackProc(): enemy is null");
		}
		buffs::Buff::affect<buffs::Ooze>(refOf(enemy), kOozeName)
			->set(buffs::Ooze::DURATION);
		// Linker anchor, not a call: see kLinkOoze.
		(void)kLinkOoze;
		// Java: enemy.sprite.burst( 0xFF000000, 5 );
		if (enemy->sprite != nullptr) {
			enemy->sprite->burst(0xFF000000, 5);
		}
	}

	return damage;
}

// ---------------------------------------------------------------------------
// YogFist$RustedFist (:466-499).
// ---------------------------------------------------------------------------

// Java's instance initializer (:468-473).
YogFist::RustedFist::RustedFist() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.FistSprite$Rusted";

	properties_.add(Char::Property::LARGE);
	properties_.add(Char::Property::INORGANIC);
}

const char* YogFist::RustedFist::javaClassName() const {
	return kRustedFistName;
}

// Java: @Override public int damageRoll() (:475-478)
int32_t YogFist::RustedFist::damageRoll() {
	return Random::NormalIntRange(22, 44);
}

// Java: @Override public void damage(int dmg, Object src) (:480-491)
void YogFist::RustedFist::damage(int32_t dmg,
                                const Char::DamageSource& src) {
	if (!isInvulnerable(src.className) &&
	    !src.isInstanceOf(kDeferredDamageName)) {
		dmg = spd::Math::round(static_cast<float>(dmg) * resist(src));
		if (dmg >= 0) {
			// Java: Buff.affect(this, Viscosity.DeferedDamage.class)
			//           .extend(dmg);
			buffs::Buff::affect<
				items::armor::glyphs::Viscosity::DeferedDamage>(
				refOf(this), kDeferredDamageName)
				->extend(static_cast<float>(dmg));
			// Java: sprite.showStatus(WARNING, ...) is the status line; the
			// deferred-damage pool above is the game state.
		}
	} else {
		YogFist::damage(dmg, src);
	}
}

// Java: @Override protected void zap() (:493-497)
void YogFist::RustedFist::zap() {
	spend(1.0f);
	Char* const foe = enemy;
	if (foe == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "RustedFist::zap(): enemy is null");
	}
	buffs::Buff::affect<buffs::Cripple>(refOf(foe), kCrippleName, 4.0f);
	// Linker anchor, not a call: see kLinkCripple.
	(void)kLinkCripple;
}

// ---------------------------------------------------------------------------
// YogFist$BrightFist (:501-567).
// ---------------------------------------------------------------------------

// Java's instance initializer (:503-509).
YogFist::BrightFist::BrightFist() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.FistSprite$Bright";

	properties_.add(Char::Property::ELECTRIC);

	canRangedInMelee = false;
}

const char* YogFist::BrightFist::javaClassName() const {
	return kBrightFistName;
}

// Java: @Override protected void incrementRangedCooldown() (:511-514)
// ranged attack has no cooldown
void YogFist::BrightFist::incrementRangedCooldown() {}

// Java: @Override protected void zap() (:519-541)
void YogFist::BrightFist::zap() {
	spend(1.0f);

	buffs::Invisibility::dispel(*this);
	// Linker anchor, not a call: see kLinkInvisibility.
	(void)kLinkInvisibility;

	Char* const foe = enemy;
	if (foe == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "BrightFist::zap(): enemy is null");
	}
	if (Char::hit(this, foe, true)) {
		foe->damage(Random::NormalIntRange(10, 20),
		            Char::DamageSource(kLightBeamName));
		buffs::Buff::prolong<buffs::Blindness>(
			refOf(foe), kBlindnessName, buffs::Blindness::DURATION / 2.0f);
		// Linker anchor, not a call: see kLinkBlindness.
		(void)kLinkBlindness;

		if (!foe->isAlive() && foe == Dungeon::heroChar()) {
			Badges::validateDeathFromEnemyMagic();
			Dungeon::fail(spd::findClass(javaClassName()));
			utils::GLog::n(messages::Messages::get(
				charMessageClass(), "kill", name()));
		}
	} else {
		// Java: enemy.sprite.showStatus(CharSprite.NEUTRAL,
		//                               enemy.defenseVerb());
		if (foe->sprite != nullptr) {
			foe->sprite->showStatus(sprites::CharSprite::NEUTRAL,
			                        foe->defenseVerb());
		}
	}
}

// Java: @Override public void damage(int dmg, Object src) (:543-565)
void YogFist::BrightFist::damage(int32_t dmg,
                                const Char::DamageSource& src) {
	const int32_t beforeHP = HP;
	YogFist::damage(dmg, src);
	if (isAlive() && beforeHP > HT / 2 && HP <= HT / 2) {
		HP = HT / 2;
		// Java: Buff.prolong(Dungeon.hero, Blindness.class,
		//                    Blindness.DURATION*1.5f);
		// A hero-only effect: with no hero the branch has no subject (the
		// Ooze.h policy), so it is skipped.
		if (Char* const hero = Dungeon::heroChar()) {
			buffs::Buff::prolong<buffs::Blindness>(
				refOf(hero), kBlindnessName,
				buffs::Blindness::DURATION * 1.5f);
			// Linker anchor, not a call: see kLinkBlindness.
			(void)kLinkBlindness;
		}

		levels::Level& level = levelOrThrow("BrightFist::damage()");
		int32_t i;
		do {
			i = Random::Int(level.length());
		} while (boolAt(level.heroFOV, i, "BrightFist::damage()") ||
		         solidAt(level, i, "BrightFist::damage()") ||
		         Actor::findChar(i) != nullptr ||
		         PathFinder::getStep(i, level.exit(), level.passable) == -1);

		items::scrolls::ScrollOfTeleportation::appear(*this, i);
		state = WANDERING;
		// Java: GameScene.flash(0x80FFFFFF); -- the int literal is negative;
		// the unsigned cast preserves its bits.
		scenes::GameScene::flash(static_cast<int>(0x80FFFFFFu));
		// Java: GLog.w(Messages.get(this, "teleport")); -- message log,
		// unported (pure presentation).
	} else if (!isAlive()) {
		// Java: Buff.prolong(Dungeon.hero, Blindness.class,
		//                    Blindness.DURATION*3f);
		if (Char* const hero = Dungeon::heroChar()) {
			buffs::Buff::prolong<buffs::Blindness>(
				refOf(hero), kBlindnessName,
				buffs::Blindness::DURATION * 3.0f);
			// Linker anchor, not a call: see kLinkBlindness.
			(void)kLinkBlindness;
		}
		scenes::GameScene::flash(static_cast<int>(0x80FFFFFFu));
	}
}

// ---------------------------------------------------------------------------
// YogFist$DarkFist (:569-643).
// ---------------------------------------------------------------------------

// Java's instance initializer (:571-575).
YogFist::DarkFist::DarkFist() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.FistSprite$Dark";

	canRangedInMelee = false;
}

const char* YogFist::DarkFist::javaClassName() const {
	return kDarkFistName;
}

// Java: @Override protected void incrementRangedCooldown() (:577-580)
// ranged attack has no cooldown
void YogFist::DarkFist::incrementRangedCooldown() {}

// Java: @Override protected void zap() (:585-611)
void YogFist::DarkFist::zap() {
	spend(1.0f);

	buffs::Invisibility::dispel(*this);
	// Linker anchor, not a call: see kLinkInvisibility.
	(void)kLinkInvisibility;

	Char* const foe = enemy;
	if (foe == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "DarkFist::zap(): enemy is null");
	}
	if (Char::hit(this, foe, true)) {
		foe->damage(Random::NormalIntRange(10, 20),
		            Char::DamageSource(kDarkBoltName));

		const spd::Ref<buffs::Buff> light = foe->buff(kLightName);
		if (light != nullptr) {
			// Char::buff is an exact-class match: Java's (Light) cast.
			static_cast<buffs::Light*>(light.get())->weaken(50);
			// Linker anchor, not a call: see kLinkLight.
			(void)kLinkLight;
		}

		if (!foe->isAlive() && foe == Dungeon::heroChar()) {
			Badges::validateDeathFromEnemyMagic();
			Dungeon::fail(spd::findClass(javaClassName()));
			utils::GLog::n(messages::Messages::get(
				charMessageClass(), "kill", name()));
		}
	} else {
		// Java: enemy.sprite.showStatus(CharSprite.NEUTRAL,
		//                               enemy.defenseVerb());
		if (foe->sprite != nullptr) {
			foe->sprite->showStatus(sprites::CharSprite::NEUTRAL,
			                        foe->defenseVerb());
		}
	}
}

// Java: @Override public void damage(int dmg, Object src) (:613-641)
void YogFist::DarkFist::damage(int32_t dmg, const Char::DamageSource& src) {
	const int32_t beforeHP = HP;
	YogFist::damage(dmg, src);
	if (isAlive() && beforeHP > HT / 2 && HP <= HT / 2) {
		HP = HT / 2;
		// Java: Light l = Dungeon.hero.buff(Light.class);
		//       if (l != null) l.detach();
		// A hero-owned buff query: with no hero there is nothing to detach.
		if (Char* const hero = Dungeon::heroChar()) {
			const spd::Ref<buffs::Buff> light = hero->buff(kLightName);
			if (light != nullptr) {
				static_cast<buffs::Light*>(light.get())->detach();
				// Linker anchor, not a call: see kLinkLight.
				(void)kLinkLight;
			}
		}

		levels::Level& level = levelOrThrow("DarkFist::damage()");
		int32_t i;
		do {
			i = Random::Int(level.length());
		} while (boolAt(level.heroFOV, i, "DarkFist::damage()") ||
		         solidAt(level, i, "DarkFist::damage()") ||
		         Actor::findChar(i) != nullptr ||
		         PathFinder::getStep(i, level.exit(), level.passable) == -1);

		items::scrolls::ScrollOfTeleportation::appear(*this, i);
		state = WANDERING;
		// Java: GameScene.flash(0, false) -- the boolean overload is a
		// fade-vs-flash rendering choice, no gameplay state; the port has
		// the single-argument form.
		scenes::GameScene::flash(0);
		// Java: GLog.w(Messages.get(this, "teleport")); -- message log.
	} else if (!isAlive()) {
		if (Char* const hero = Dungeon::heroChar()) {
			const spd::Ref<buffs::Buff> light = hero->buff(kLightName);
			if (light != nullptr) {
				static_cast<buffs::Light*>(light.get())->detach();
				// Linker anchor, not a call: see kLinkLight.
				(void)kLinkLight;
			}
		}
		scenes::GameScene::flash(0);
	}
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
