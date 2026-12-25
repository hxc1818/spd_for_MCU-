// SPD-MCU -- port of ...actors.mobs.DM300. See DM300.h for the scope, the
// guards and the representation notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DM300.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ToxicGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Charm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Chill.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Frost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Paralysis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Roots.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Sleep.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Slow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Terror.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Vertigo.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Pylon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/SparkParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/MetalShard.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfBlastWave.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/CavesBossLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BossHealthBar.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/DM300Sprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/ConeAOE.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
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

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM300";
const char* const kFallingRockName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM300$"
	"FallingRockBuff";

// The classes DM300 names.
const char* const kDM300 = kName;
const char* const kPylon =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Pylon";
const char* const kCavesBossLevel =
	"com.shatteredpixel.shatteredpixeldungeon.levels.CavesBossLevel";
const char* const kPylonEnergy =
	"com.shatteredpixel.shatteredpixeldungeon.levels.CavesBossLevel$"
	"PylonEnergy";
const char* const kToxicGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas";
const char* const kBarrier =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barrier";
const char* const kLockedFloor =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LockedFloor";
const char* const kParalysis =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";
const char* const kSleep =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Sleep";
const char* const kTerror =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror";
const char* const kCharm =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Charm";
const char* const kVertigo =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Vertigo";
const char* const kCripple =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";
const char* const kChill =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Chill";
const char* const kFrost =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Frost";
const char* const kRoots =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Roots";
const char* const kSlow =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Slow";

// Java's save keys (:123-130), verbatim.
const char* const PYLONS_ACTIVATED = "pylons_activated";
const char* const SUPERCHARGED = "supercharged";
const char* const CHARGE_ANNOUNCED = "charge_announced";
const char* const TURNS_SINCE_LAST_ABILITY = "turns_since_last_ability";
const char* const ABILITY_COOLDOWN = "ability_cooldown";
const char* const LAST_ABILITY = "last_ability";

// DelayedRockFall's save key (:100).
const char* const POSITIONS = "positions";

// Linker anchors (see the static-archive rule). Never called; the volatile
// pointer keeps the lambda -- and so the referenced class's TU -- alive.
spd::Ref<buffs::Sleep> (*volatile const kLinkSleep)() = []() {
	return spd::makeRef<buffs::Sleep>();
};
spd::Ref<buffs::Terror> (*volatile const kLinkTerror)() = []() {
	return spd::makeRef<buffs::Terror>();
};
spd::Ref<buffs::Charm> (*volatile const kLinkCharm)() = []() {
	return spd::makeRef<buffs::Charm>();
};
spd::Ref<buffs::Vertigo> (*volatile const kLinkVertigo)() = []() {
	return spd::makeRef<buffs::Vertigo>();
};
spd::Ref<buffs::Cripple> (*volatile const kLinkCripple)() = []() {
	return spd::makeRef<buffs::Cripple>();
};
spd::Ref<buffs::Chill> (*volatile const kLinkChill)() = []() {
	return spd::makeRef<buffs::Chill>();
};
spd::Ref<buffs::Frost> (*volatile const kLinkFrost)() = []() {
	return spd::makeRef<buffs::Frost>();
};
spd::Ref<buffs::Roots> (*volatile const kLinkRoots)() = []() {
	return spd::makeRef<buffs::Roots>();
};
spd::Ref<buffs::Slow> (*volatile const kLinkSlow)() = []() {
	return spd::makeRef<buffs::Slow>();
};
spd::Ref<buffs::Barrier> (*volatile const kLinkBarrier)() = []() {
	return spd::makeRef<buffs::Barrier>();
};
spd::Ref<buffs::LockedFloor> (*volatile const kLinkLockedFloor)() = []() {
	return spd::makeRef<buffs::LockedFloor>();
};
spd::Ref<buffs::Paralysis> (*volatile const kLinkParalysis)() = []() {
	return spd::makeRef<buffs::Paralysis>();
};
spd::Ref<blobs::ToxicGas> (*volatile const kLinkToxicGas)() = []() {
	return spd::makeRef<blobs::ToxicGas>();
};
spd::Ref<Pylon> (*volatile const kLinkPylon)() = []() {
	return spd::makeRef<Pylon>();
};

// Registered by hand, so the generated registry drops its stub. The literals
// must be spelled here: tools/gen_class_registry.py recognises registrations
// by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM300", DM300);
const bool kRegisteredRock = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM300$"
	"FallingRockBuff",
	DM300::FallingRockBuff);

// Dungeon.level for direct dereferences. Java NPEs when it is null; the port
// refuses loudly instead of touching a null Ref.
levels::Level& levelOrThrow(const char* method) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", method);
	}
	return *Dungeon::level;
}

// Dungeon.hero for the direct dereferences Java does (Hero is a Char here).
Char& heroOrThrow(const char* method) {
	Char* const hero = Dungeon::heroChar();
	if (hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.hero is null", method);
	}
	return *hero;
}

// Java indexes boolean[] fields directly, which AIOOBEs on a stale array. The
// port refuses loudly (Mob::fovAt's policy; not named fovAt because
// Mob::fovAt(int) is private and would hide it).
bool flagAt(const spd::game::com::watabou::utils::BoolArray& array,
            int32_t cell, const char* what) {
	if (cell < 0 || static_cast<size_t>(cell) >= array.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: index %d outside %d", what,
			cell, static_cast<int>(array.size()));
	}
	return array[static_cast<size_t>(cell)] != 0;
}

// Java's fieldOfView[cell] read (null array -> NPE, bad cell -> AIOOBE).
bool fieldOfViewAt(const Char& ch, int32_t cell, const char* where) {
	if (ch.fieldOfView.empty()) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: fieldOfView is null (Java dereferences it)", where);
	}
	return flagAt(ch.fieldOfView, cell, where);
}

bool heroFovAt(const levels::Level& level, int32_t cell, const char* where) {
	return flagAt(level.heroFOV, cell, where);
}

int32_t mapAt(const levels::Level& level, int32_t cell, const char* where) {
	if (level.map.empty()) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level.map is null", where);
	}
	if (cell < 0 || static_cast<size_t>(cell) >= level.map.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: cell %d outside the %d-cell map", where, cell,
			static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<size_t>(cell)];
}

bool solidAt(const levels::Level& level, int32_t cell, const char* where) {
	return flagAt(level.solid, cell, where);
}

bool passableAt(const levels::Level& level, int32_t cell, const char* where) {
	return flagAt(level.passable, cell, where);
}

// Java: sprite != null && (sprite.visible || enemy.sprite.visible). The
// headless world has no sprites; Java would NPE, the port treats a null sprite
// as not visible.
bool spriteBranch(Char& self, const Char* enemy) {
	if (self.sprite == nullptr) {
		return false;
	}
	if (self.sprite->visible) {
		return true;
	}
	return enemy != nullptr && enemy->sprite != nullptr &&
	       enemy->sprite->visible;
}

// Java: CavesBossLevel.PylonEnergy.volumeAt(cell, PylonEnergy.class). Only a
// CavesBossLevel can hold that blob, so the volume is 0 off one (a plain
// Level has no PylonEnergy in its blob map).
int32_t pylonEnergyVolumeAt(const levels::Level& level, int32_t cell,
                            const char* method) {
	if (std::strcmp(level.javaClassName(), kCavesBossLevel) == 0) {
		static const spd::Class* const cls = spd::findClass(kPylonEnergy);
		if (cls == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"%s: CavesBossLevel$PylonEnergy is not registered", method);
		}
		return blobs::Blob::volumeAt(cell, cls);
	}
	return 0;
}

// Java: ((CavesBossLevel)Dungeon.level).activatePylon(). The cast is checked
// by dotted name (-fno-rtti); a plain Level (a test fixture) has no pylon
// sockets, so it is a no-op there exactly as before -- in the game DM300 only
// exists on a CavesBossLevel.
void activatePylonOnLevel(levels::Level& level) {
	if (std::strcmp(level.javaClassName(), kCavesBossLevel) == 0) {
		static_cast<levels::CavesBossLevel&>(level).activatePylon();
	}
}

// Buff::affect/append take a Ref<Char> because Char is Ref-owned. A null
// target is Java's null (the factory refuses with an NPE); a char without a
// shared owner cannot yield a Ref, so refuse first.
spd::Ref<Char> refOf(Char* ch) {
	if (ch == nullptr) {
		return spd::Ref<Char>();
	}
	if (ch->weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s has no shared owner, so Buff cannot take a Ref<Char>",
			ch->javaClassName());
	}
	return ch->shared_from_this();
}

// The exact-class LockedFloor query is guaranteed by Char::buff(name). The
// cast is the port's -fno-rtti stand-in for Java's (LockedFloor) check
// (Goo.cpp precedent).
buffs::LockedFloor* asLockedFloor(const spd::Ref<buffs::Buff>& buff) {
	return static_cast<buffs::LockedFloor*>(buff.get());
}

// Messages.get(this, ...) chain: Object -> Actor -> Char -> Mob -> DM300.
const messages::MessageClass* dm300MessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kActorClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Actor",
		&kObjectClass};
	static const messages::MessageClass kCharClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Char", &kActorClass};
	static const messages::MessageClass kMobClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob",
		&kCharClass};
	static const messages::MessageClass kDM300Class{kName, &kMobClass};
	return &kDM300Class;
}

// Messages.get(GnollGeomancer.class, "rockfall_kill") chain
// (DM300.java:701): Object -> Actor -> Char -> Mob -> GnollGeomancer.
const messages::MessageClass kGnollMsgObjectClass{"java.lang.Object",
                                                  nullptr};
const messages::MessageClass kGnollMsgActorClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor",
	&kGnollMsgObjectClass};
const messages::MessageClass kGnollMsgCharClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Char",
	&kGnollMsgActorClass};
const messages::MessageClass kGnollMsgMobClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob",
	&kGnollMsgCharClass};
const messages::MessageClass kMsgGnollGeomancerClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGeomancer",
	&kGnollMsgMobClass};

// The registry entry for ToxicGas lives in ToxicGas.cpp together with its
// SPD_REGISTER_CLASS. Blob::seed resolves the gas by NAME at runtime, a lookup
// the linker cannot see, so kLinkToxicGas keeps that TU in the link.
const spd::Class* toxicGasClass() {
	static const spd::Class* const cls = spd::findClass(kToxicGas);
	if (cls == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"DM300::ventGas(): ToxicGas is not registered "
			"(Blob.seed would NPE on a null class)");
	}
	return cls;
}

// Java: GameScene.add(gas) (GameScene.java:1147-1152) is
//   Actor.add(gas);
//   if (scene != null) scene.addBlobSprite(gas);
// GameScene::add(Blob) is not in the M1 GameScene port. Actor.add is the
// scheduler half; addBlobSprite is rendering-only and the sprite layer is
// unported, so it has no headless state to update (DM200.cpp precedent).
void addGas(const spd::Ref<blobs::Blob>& gas) {
	Actor::add(gas);
}

// Java's anonymous `new Actor()` in ventGas (:381-400). It is scheduled just
// before the target acts and seeds the gas cloud, then removes itself.
class VentGasActor : public Actor,
                     public std::enable_shared_from_this<VentGasActor> {
public:
	VentGasActor(const spd::Ref<Char>& owner,
	             const mechanics::Ballistica& trajectory, int32_t gasMulti)
	    : owner_(owner), trajectory_(trajectory), gasMulti_(gasMulti) {
		// Java's instance initializer: { actPriority = VFX_PRIO; }
		actPriority_ = VFX_PRIO;
	}
	~VentGasActor() override = default;

	// Java's anonymous class binary name is DM300$1 (the first anonymous
	// class in DM300.java). It is never saved as itself, exactly like Java's.
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM300$1";
	}

	bool act() override {
		// Linker anchor, not a call: see kLinkToxicGas.
		(void)kLinkToxicGas;

		if (!trajectory_.collisionPos.has_value()) {
			// The Ballistica constructor always sets it; guard, don't guess.
			spd::throwJavaException(
				"NullPointerException",
				"DM300$VentGasActor::act(): Ballistica.collisionPos is null");
		}

		int32_t gasVented = 0;
		addGas(blobs::Blob::seed(*trajectory_.collisionPos, 100 * gasMulti_,
		                        toxicGasClass()));
		for (const int32_t cell : trajectory_.subPath(0, trajectory_.dist)) {
			addGas(blobs::Blob::seed(cell, 20 * gasMulti_, toxicGasClass()));
			gasVented += 20 * gasMulti_;
		}
		if (gasVented < 250 * gasMulti_) {
			const int32_t toVentAround = static_cast<int32_t>(std::ceil(
				static_cast<float>(250 * gasMulti_ - gasVented) / 8.0f));
			for (const int32_t offset : PathFinder::NEIGHBOURS8) {
				// Java's anonymous actor reads the OUTER DM300's pos when it
				// acts, so the owner Ref is read here, not captured earlier.
				if (!owner_) {
					spd::throwJavaException(
						"NullPointerException",
						"DM300$VentGasActor::act(): the outer DM300 is null "
						"(a restored anonymous actor cannot rebuild it)");
				}
				addGas(blobs::Blob::seed(owner_->pos + offset, toVentAround,
				                        toxicGasClass()));
			}
		}

		Actor::remove(shared_from_this());
		return true;
	}

private:
	spd::Ref<Char> owner_;
	mechanics::Ballistica trajectory_;
	int32_t gasMulti_;
};

}  // namespace

// Java's instance initializer (:81-91), then the field initializers (:108-121)
// in Java's textual order.
DM300::DM300() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.DM300Sprite";

	HP = HT =
		Dungeon::isChallenged(Challenges::STRONGER_BOSSES) ? 400 : 300;
	EXP = 30;
	defenseSkill_ = 15;

	properties_.add(Char::Property::BOSS);
	properties_.add(Char::Property::INORGANIC);
	properties_.add(Char::Property::LARGE);

	// Java: private final int MAX_COOLDOWN =
	//           Dungeon.isChallenged(STRONGER_BOSSES) ? 7 : 9; (:113)
	maxCooldown = Dungeon::isChallenged(Challenges::STRONGER_BOSSES) ? 7 : 9;
	turnsSinceLastAbility = -1;
	abilityCooldown = Random::NormalIntRange(MIN_COOLDOWN, maxCooldown);
	lastAbility = NONE;

	// The final initializer block (:674-685).
	immunities.add(spd::String(kSleep));

	resistances.add(spd::String(kTerror));
	resistances.add(spd::String(kCharm));
	resistances.add(spd::String(kVertigo));
	resistances.add(spd::String(kCripple));
	resistances.add(spd::String(kChill));
	resistances.add(spd::String(kFrost));
	resistances.add(spd::String(kRoots));
	resistances.add(spd::String(kSlow));

	// Linker anchors: these classes are named only as strings above.
	(void)kLinkSleep;
	(void)kLinkTerror;
	(void)kLinkCharm;
	(void)kLinkVertigo;
	(void)kLinkCripple;
	(void)kLinkChill;
	(void)kLinkFrost;
	(void)kLinkRoots;
	(void)kLinkSlow;
}

const char* DM300::javaClassName() const {
	return kName;
}

// Java: return Random.NormalIntRange( 15, 25 ); (:95)
int32_t DM300::damageRoll() {
	return Random::NormalIntRange(15, 25);
}

// Java: return 20; (:100)
int32_t DM300::attackSkill(Char* target) {
	(void)target;
	return 20;
}

// Java: return super.drRoll() + Random.NormalIntRange(0, 10); (:105)
// The two calls are sequenced explicitly: both draw from Random and C++ does
// not order the operands of `+`, while Java evaluates left to right. Mob does
// not override drRoll(), so super.drRoll() is Char's.
int32_t DM300::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 10);
}

// Java: @Override protected boolean act() (:160-302)
bool DM300::act() {
	if (paralysed > 0) {
		return Mob::act();
	}

	// ability logic only triggers if DM is not supercharged
	if (!supercharged) {
		if (turnsSinceLastAbility >= 0) turnsSinceLastAbility++;

		levels::Level& level = levelOrThrow("DM300::act()");

		// in case DM-300 hasn't been able to act yet
		if (fieldOfView.empty() ||
		    fieldOfView.size() != static_cast<size_t>(level.length())) {
			fieldOfView.assign(static_cast<size_t>(level.length()), 0);
			level.updateFieldOfView(*this, fieldOfView);
		}

		// determine if DM can reach its enemy
		bool canReach;
		if (enemy == nullptr || !enemy->isAlive()) {
			Char& hero = heroOrThrow("DM300::act()");
			if (level.adjacent(pos, hero.pos)) {
				canReach = true;
			} else {
				canReach = Dungeon::findStep(*this, hero.pos, level.openSpace,
				                             fieldOfView, true) != -1;
			}
		} else {
			if (level.adjacent(pos, enemy->pos)) {
				canReach = true;
			} else {
				canReach = Dungeon::findStep(*this, enemy->pos,
				                             level.openSpace, fieldOfView,
				                             true) != -1;
			}
		}

		if (state != HUNTING) {
			Char& hero = heroOrThrow("DM300::act()");
			if (hero.invisible <= 0 && canReach) {
				beckon(hero.pos);
			}
		} else {
			if (enemy == nullptr || !enemy->isAlive()) {
				Char& hero = heroOrThrow("DM300::act()");
				if (hero.invisible <= 0) {
					enemy = &hero;
				}
			}

			// more aggressive ability usage when DM can't reach its target
			if (enemy != nullptr && enemy->isAlive() && !canReach) {
				// try to fire gas at an enemy we can't reach
				if (turnsSinceLastAbility >= MIN_COOLDOWN) {
					// use a coneAOE to try and account for trickshotting
					// angles
					mechanics::ConeAOE aim(
						mechanics::Ballistica(pos, enemy->pos,
						                      mechanics::Ballistica::WONT_STOP),
						std::numeric_limits<float>::infinity(), 30.0f,
						mechanics::Ballistica::STOP_SOLID);
					if (aim.cells.contains(enemy->pos) &&
					    !Char::hasProp(enemy, Char::Property::INORGANIC)) {
						lastAbility = GAS;
						turnsSinceLastAbility = 0;

						// Java: if (sprite != null && (sprite.visible ||
						//       enemy.sprite.visible)) { sprite.zap(enemy.pos);
						//       return false; } else { ventGas(enemy);
						//       Sample...GAS; return true; } (:213-220)
						if (spriteBranch(*this, enemy)) {
							static_cast<sprites::DM300Sprite*>(
								static_cast<Char&>(*this).sprite)
								->zap(enemy->pos);
							return false;
						}
						ventGas(enemy);
						watabou::noosa::Sample::instance().play(
							Assets::Sounds::GAS);
						return true;
					} else if (enemy->paralysed <= 0) {
						// if we can't gas, or if target is inorganic then
						// drop rocks unless enemy is already stunned, we
						// don't want to stunlock them
						lastAbility = ROCKS;
						turnsSinceLastAbility = 0;
						// Java: (:226-233) -- same either/or as above.
						if (spriteBranch(*this, enemy)) {
							static_cast<sprites::DM300Sprite*>(
								static_cast<Char&>(*this).sprite)
								->slam(enemy->pos);
							return false;
						}
						dropRocks(enemy);
						watabou::noosa::Sample::instance().play(
							Assets::Sounds::ROCKS);
						return true;
					}
				}
			} else if (enemy != nullptr && enemy->isAlive() &&
			           fieldOfViewAt(*this, enemy->pos, "DM300::act()")) {
				if (turnsSinceLastAbility > abilityCooldown) {
					if (lastAbility == NONE) {
						// 50/50 either ability
						lastAbility =
							Random::Int(2) == 0 ? GAS : ROCKS;
					} else if (lastAbility == GAS) {
						// more likely to use rocks
						lastAbility =
							Random::Int(4) == 0 ? GAS : ROCKS;
					} else {
						// more likely to use gas
						lastAbility =
							Random::Int(4) != 0 ? GAS : ROCKS;
					}

					if (Char::hasProp(enemy, Char::Property::INORGANIC)) {
						lastAbility = ROCKS;
					}

					// doesn't spend a turn if enemy is at a distance
					if (level.adjacent(pos, enemy->pos)) {
						spend(TICK);
					}

					turnsSinceLastAbility = 0;
					abilityCooldown =
						Random::NormalIntRange(MIN_COOLDOWN, maxCooldown);

					if (lastAbility == GAS) {
						// Java: (:264-272) -- sprite branch first.
						if (spriteBranch(*this, enemy)) {
							static_cast<sprites::DM300Sprite*>(
								static_cast<Char&>(*this).sprite)
								->zap(enemy->pos);
							return false;
						}
						ventGas(enemy);
						watabou::noosa::Sample::instance().play(
							Assets::Sounds::GAS);
						return true;
					}
					// Java: (:273-281) -- same either/or for the rocks.
					if (spriteBranch(*this, enemy)) {
						static_cast<sprites::DM300Sprite*>(
							static_cast<Char&>(*this).sprite)
							->slam(enemy->pos);
						return false;
					}
					dropRocks(enemy);
					watabou::noosa::Sample::instance().play(
						Assets::Sounds::ROCKS);
					return true;
				}
			}
		}
	} else {
		if (!chargeAnnounced) {
			// Java: yell(Messages.get(this, "supercharged")); -- GLog is
			// unported UI; the flag is the gameplay state.
			chargeAnnounced = true;
		}

		Char& hero = heroOrThrow("DM300::act()");
		if (hero.invisible <= 0) {
			beckon(hero.pos);
			state = HUNTING;
			enemy = &hero;
		}
	}

	return Mob::act();
}

// Java: @Override public boolean attack(Char enemy, float dmgMulti,
// float dmgBonus, float accMulti) (:305-310)
bool DM300::attack(Char* enemy, float dmgMulti, float dmgBonus,
                   float accMulti) {
	if (enemy == Dungeon::heroChar() && supercharged) {
		Statistics::qualifiedForBossChallengeBadge = false;
	}
	return Char::attack(enemy, dmgMulti, dmgBonus, accMulti);
}

// Java: @Override protected Char chooseEnemy() (:313-319)
Char* DM300::chooseEnemy() {
	Char* chosen = Mob::chooseEnemy();
	if (supercharged && chosen == nullptr) {
		// Java: enemy = Dungeon.hero; -- Dungeon.hero is a field there, so a
		// missing hero would simply leave null here too (and NPE later).
		chosen = Dungeon::heroChar();
	}
	return chosen;
}

// Java: @Override public void move(int step, boolean travelling) (:322-346)
void DM300::move(int step, bool travelling) {
	Mob::move(step, travelling);

	if (travelling) scenes::PixelScene::shake(supercharged ? 3.0f : 1.0f, 0.25f);

	levels::Level& level = levelOrThrow("DM300::move()");
	if (!flying && mapAt(level, pos, "DM300::move()") ==
	                   levels::Terrain::INACTIVE_TRAP &&
	    state == HUNTING) {

		// don't gain energy from cells that are energized
		if (pylonEnergyVolumeAt(level, pos, "DM300::move()") > 0) {
			return;
		}

		if (heroFovAt(level, pos, "DM300::move()")) {
			if (this->buff(kBarrier) == nullptr) {
				// Java: GLog.w(Messages.get(this, "shield"));
				utils::GLog::w(
					messages::Messages::get(dm300MessageClass(), "shield"));
			}
			// Java: Sample.INSTANCE.play(Assets.Sounds.LIGHTNING);
			watabou::noosa::Sample::instance().play(Assets::Sounds::LIGHTNING);
			// Java: sprite.emitter().start(SparkParticle.STATIC, 0.05f, 20);
			//       sprite.showStatusWithIcon(CharSprite.POSITIVE,
			//           Integer.toString(30 + (HT - HP)/10),
			//           FloatingText.SHIELDING);
			if (static_cast<Char&>(*this).sprite != nullptr) {
				watabou::noosa::particles::Emitter* const emitter =
					static_cast<Char&>(*this).sprite->emitter();
				if (emitter != nullptr) {
					emitter->start(
						effects::particles::SparkParticle::STATIC, 0.05f, 20);
				}
				static_cast<Char&>(*this).sprite->showStatusWithIcon(
					sprites::CharSprite::POSITIVE,
					spd::String(std::to_string(30 + (HT - HP) / 10)),
					effects::FloatingText::SHIELDING);
			}
		}

		buffs::Buff::affect<buffs::Barrier>(refOf(this), kBarrier)
			->setShield(30 + (HT - HP) / 10);
		// Linker anchor, not a call: see kLinkBarrier.
		(void)kLinkBarrier;
	}
}

// Java: @Override public float speed() (:349-351)
float DM300::speed() {
	return Mob::speed() * (supercharged ? 2.0f : 1.0f);
}

// Java: @Override public void notice() (:354-366)
void DM300::notice() {
	Mob::notice();

	if (!bossBarAssigned) {
		bossBarAssigned = true;
		if (!weak_from_this().expired()) {
			ui::BossHealthBar::assignBoss(
				std::static_pointer_cast<Mob>(shared_from_this()));
		}
		turnsSinceLastAbility = 0;
		// Java: yell(Messages.get(this, "notice")); -- GLog is unported UI.
		// Java: for (Char ch : Actor.chars())
		//           if (ch instanceof DriedRose.GhostHero)
		//               ((DriedRose.GhostHero) ch).sayBoss();
		// DriedRose is unported and no GhostHero can exist in this build.
	}
}

// Java: public void onZapComplete() (:368-371)
void DM300::onZapComplete() {
	ventGas(enemy);
	next();
}

// Java: public void ventGas( Char target ) (:373-402)
void DM300::ventGas(Char* target) {
	// Java: Dungeon.hero.interrupt(); -- a hero-owned effect. With no Hero
	// instance the headless policy skips it (Java would NPE); when one exists
	// the ported Hero::interrupt runs.
	if (Dungeon::hero) {
		Dungeon::hero->interrupt();
	}

	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"DM300::ventGas(): target is null (DM300.java:376)");
	}

	const mechanics::Ballistica trajectory(pos, target->pos,
	                                       mechanics::Ballistica::STOP_TARGET);

	const int32_t gasMulti =
		Dungeon::isChallenged(Challenges::STRONGER_BOSSES) ? 2 : 1;

	// we delay the gas generation to just before the target acts, to prevent
	// cases where partial turns can result in instant gas damage
	Actor::addDelayed(
		spd::makeRef<VentGasActor>(refOf(this), trajectory, gasMulti),
		target->cooldown());
}

// Java: public void onSlamComplete() (:404-407)
void DM300::onSlamComplete() {
	dropRocks(enemy);
	next();
}

// Java: public void dropRocks( Char target ) (:409-471)
void DM300::dropRocks(Char* target) {
	// Java: Dungeon.hero.interrupt(); -- see ventGas().
	if (Dungeon::hero) {
		Dungeon::hero->interrupt();
	}

	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"DM300::dropRocks(): target is null (DM300.java:415)");
	}

	levels::Level& level = levelOrThrow("DM300::dropRocks()");
	int32_t rockCenter;

	// knock back 2 tiles if adjacent
	if (level.adjacent(pos, target->pos)) {
		const int32_t oppositeAdjacent =
			target->pos + (target->pos - pos);
		const mechanics::Ballistica trajectory(
			target->pos, oppositeAdjacent,
			mechanics::Ballistica::MAGIC_BOLT);
		items::wands::WandOfBlastWave::throwChar(*target, trajectory, 2, false, false,
		                           this);
		if (target == Dungeon::heroChar()) {
			// Java: Dungeon.hero.interrupt(); -- see ventGas().
			if (Dungeon::hero) Dungeon::hero->interrupt();
		}
		rockCenter = trajectory.path.get(std::min(trajectory.dist, 2));

		// knock back 1 tile if there's 1 tile of space
	} else if (fieldOfViewAt(*this, target->pos, "DM300::dropRocks()") &&
	           level.distance(pos, target->pos) == 2) {
		const int32_t oppositeAdjacent =
			target->pos + (target->pos - pos);
		const mechanics::Ballistica trajectory(
			target->pos, oppositeAdjacent,
			mechanics::Ballistica::MAGIC_BOLT);
		items::wands::WandOfBlastWave::throwChar(*target, trajectory, 1, false, false,
		                           this);
		if (target == Dungeon::heroChar()) {
			if (Dungeon::hero) Dungeon::hero->interrupt();
		}
		rockCenter = trajectory.path.get(std::min(trajectory.dist, 1));

		// otherwise no knockback
	} else {
		rockCenter = target->pos;
	}

	int32_t safeCell;
	do {
		safeCell =
			rockCenter +
			PathFinder::NEIGHBOURS8[static_cast<size_t>(Random::Int(8))];
	} while (safeCell == pos ||
	         (solidAt(level, safeCell, "DM300::dropRocks()") &&
	          Random::Int(2) == 0) ||
	         (pylonEnergyVolumeAt(level, safeCell, "DM300::dropRocks()") > 0 &&
	          Random::Int(2) == 0));

	std::vector<int32_t> rockCells;

	const int32_t start = rockCenter - level.width() * 3 - 3;
	for (int y = 0; y < 7; y++) {
		int32_t cell = start + level.width() * y;
		for (int x = 0; x < 7; x++) {
			if (!level.insideMap(cell)) {
				cell++;
				continue;
			}
			// add rock cell to pos, if it is not solid, and isn't the
			// safecell
			if (!solidAt(level, cell, "DM300::dropRocks()") &&
			    cell != safeCell &&
			    Random::Int(level.distance(rockCenter, cell)) == 0) {
				rockCells.push_back(cell);
			}
			cell++;
		}
	}

	const float delay = GameMath::gate(
		Actor::TICK,
		static_cast<float>(static_cast<int32_t>(
			std::ceil(static_cast<double>(target->cooldown())))),
		3.0f * Actor::TICK);
	for (const int32_t cell : rockCells) {
		// Java: GameScene.targetedCell(i, delay); (:465-467)
		scenes::GameScene::targetedCell(cell, delay);
	}
	// don't want to overly punish players with slow move or attack speed
	buffs::Buff::append<FallingRockBuff>(refOf(this), kFallingRockName, delay)
		->setRockPositions(rockCells);
}

// Java: @Override public void damage(int dmg, Object src) (:476-508)
void DM300::damage(int32_t dmg, const Char::DamageSource& src) {
	if (!bossBarAssigned) {
		notice();
	}

	const int32_t preHP = HP;
	Mob::damage(dmg, src);
	if (isInvulnerable(src.className)) {
		return;
	}

	const int32_t dmgTaken = preHP - HP;
	if (dmgTaken > 0) {
		// Java: LockedFloor lock = Dungeon.hero.buff(LockedFloor.class);
		// A hero-owned buff query: with no hero Java has nothing to query
		// (the Mob.h policy -- a query that only gates a hero-owned effect
		// takes Java's "hero has nothing" value).
		if (Char* const hero = Dungeon::heroChar()) {
			if (const spd::Ref<buffs::Buff> lock = hero->buff(kLockedFloor)) {
				if (!isImmune(src) && !isInvulnerable(src.className)) {
					if (Dungeon::isChallenged(Challenges::STRONGER_BOSSES)) {
						asLockedFloor(lock)->addTime(
							static_cast<float>(dmgTaken) / 2.0f);
					} else {
						asLockedFloor(lock)->addTime(
							static_cast<float>(dmgTaken));
					}
				}
				// Linker anchor, not a call: see kLinkLockedFloor.
				(void)kLinkLockedFloor;
			}
		}
	}

	int32_t threshold;
	if (Dungeon::isChallenged(Challenges::STRONGER_BOSSES)) {
		threshold = HT / 4 * (3 - pylonsActivated);
	} else {
		threshold = HT / 3 * (2 - pylonsActivated);
	}

	if (HP <= threshold && threshold > 0) {
		HP = threshold;
		supercharge();
	}
}

// Java: public int totalPylonsToActivate() (:510-512)
int32_t DM300::totalPylonsToActivate() const {
	return Dungeon::isChallenged(Challenges::STRONGER_BOSSES) ? 3 : 2;
}

// Java: @Override public boolean isInvulnerable(Class effect) (:515-521)
bool DM300::isInvulnerable(const char* effect) {
	if (supercharged && !invulnWarned) {
		invulnWarned = true;
		// Java: GLog.w(Messages.get(this, "charging_hint")); -- unported UI.
	}
	return supercharged || Mob::isInvulnerable(effect);
}

// Java: public void supercharge() (:523-535)
void DM300::supercharge() {
	supercharged = true;
	activatePylonOnLevel(levelOrThrow("DM300::supercharge()"));
	pylonsActivated++;

	spend(Dungeon::isChallenged(Challenges::STRONGER_BOSSES) ? 2.0f : 3.0f);
	// Java: yell(Messages.get(this, "charging"));
	yell(messages::Messages::get(dm300MessageClass(), "charging"));
	// Java: sprite.showStatus(CharSprite.POSITIVE,
	//       Messages.get(this, "invulnerable"));
	//       ((DM300Sprite)sprite).updateChargeState(true);
	//       ((DM300Sprite)sprite).charge();
	if (static_cast<Char&>(*this).sprite != nullptr) {
		static_cast<Char&>(*this).sprite->showStatus(
			sprites::CharSprite::POSITIVE,
			messages::Messages::get(dm300MessageClass(), "invulnerable"));
		sprites::DM300Sprite* const dmSprite =
			static_cast<sprites::DM300Sprite*>(static_cast<Char&>(*this).sprite);
		dmSprite->updateChargeState(true);
		dmSprite->charge();
	}
	chargeAnnounced = false;
}

// Java: public boolean isSupercharged() (:537-539)
bool DM300::isSupercharged() {
	return supercharged;
}

// Java: public void loseSupercharge() (:541-565)
void DM300::loseSupercharge() {
	supercharged = false;
	if (static_cast<Char&>(*this).sprite != nullptr) {
		// Java: ((DM300Sprite)sprite).updateChargeState(false);
		static_cast<sprites::DM300Sprite*>(static_cast<Char&>(*this).sprite)
			->updateChargeState(false);
	}

	// adjust turns since last ability to prevent DM immediately using an
	// ability when charge ends
	turnsSinceLastAbility =
		std::min(turnsSinceLastAbility, MIN_COOLDOWN - 3);

	if (pylonsActivated < totalPylonsToActivate()) {
		// Java: yell(Messages.get(this, "charge_lost"));
		yell(messages::Messages::get(dm300MessageClass(), "charge_lost"));
	} else {
		// Java: yell(Messages.get(this, "pylons_destroyed"));
		yell(messages::Messages::get(dm300MessageClass(), "pylons_destroyed"));
		ui::BossHealthBar::bleed(true);
		// Java: Music fade/CAVES_BOSS_FINALE -- unported audio.
	}
}

// Java: @Override public boolean isAlive() (:568-570)
bool DM300::isAlive() const {
	return Mob::isAlive() || pylonsActivated < totalPylonsToActivate();
}

// Java: @Override public void die( Object cause ) (:573-602)
void DM300::die() {
	Mob::die();

	levels::Level& level = levelOrThrow("DM300::die()");
	// Java: GameScene.bossSlain(); -- the boss-slain banner and music, UI
	// only (GameScene has no bossSlain in the port).
	level.unseal();

	// 60% chance of 2 shards, 30% chance of 3, 10% chance for 4. Average 2.5
	const float shardWeights[5] = {0.0f, 0.0f, 6.0f, 3.0f, 1.0f};
	const int shards = Random::chances(shardWeights, 5);
	for (int i = 0; i < shards; i++) {
		int32_t ofs;
		do {
			ofs = PathFinder::NEIGHBOURS8[
				static_cast<size_t>(Random::Int(8))];
		} while (!passableAt(level, pos + ofs, "DM300::die()"));

		// Java: Dungeon.level.drop( new MetalShard(), pos + ofs )
		//           .sprite.drop( pos );
		const spd::Ref<items::Heap> heap = level.drop(
			spd::makeRef<items::quest::MetalShard>(), pos + ofs);
		if (heap != nullptr && heap->sprite != nullptr) {
			heap->sprite->drop(pos);
		}
	}

	// Java: Badges.validateBossSlain(); -- Badges is unported UI.
	if (Statistics::qualifiedForBossChallengeBadge) {
		// Java: Badges.validateBossChallengeCompleted(); -- unported UI.
	}
	if (static_cast<int>(Statistics::bossScores.size()) <= 2) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "DM300::die(): bossScores length %d",
		                        static_cast<int>(Statistics::bossScores.size()));
	}
	Statistics::bossScores[2] += 3000;

	// Java: LloydsBeacon beacon = Dungeon.hero.belongings.getItem(...);
	//       if (beacon != null) beacon.upgrade();
	// LloydsBeacon is unported and no artifact instance can exist here.
	//
	// Java: yell(Messages.get(this, "defeated")); -- GLog is unported UI.
}

// Java: @Override protected boolean getCloser(int target) (:605-663)
bool DM300::getCloser(int target) {
	if (Mob::getCloser(target)) {
		return true;
	}

	if (!supercharged || state != HUNTING || rooted || target == pos ||
	    levelOrThrow("DM300::getCloser()").adjacent(pos, target)) {
		return false;
	}

	levels::Level& level = levelOrThrow("DM300::getCloser()");
	int32_t bestpos = pos;
	for (const int32_t offset : PathFinder::NEIGHBOURS8) {
		if (Actor::findChar(pos + offset) == nullptr &&
		    level.trueDistance(bestpos, target) >
		        level.trueDistance(pos + offset, target)) {
			bestpos = pos + offset;
		}
	}
	if (bestpos != pos) {
		// Java: Sample.INSTANCE.play(Assets.Sounds.ROCKS);
		watabou::noosa::Sample::instance().play(Assets::Sounds::ROCKS);

		for (const int32_t offset : PathFinder::NEIGHBOURS9) {
			const int32_t cell = pos + offset;
			const int32_t terrain = mapAt(level, cell, "DM300::getCloser()");
			if (terrain == levels::Terrain::WALL ||
			    terrain == levels::Terrain::WALL_DECO) {
				// Java: Point p = Dungeon.level.cellToPoint(pos+i);
				//       if (p.y < gate.bottom && p.x >= gate.left-2
				//               && p.x < gate.right+2) continue;
				//       if (!CavesBossLevel.diggableArea.inside(p)) continue;
				//       Level.set(pos+i, Terrain.EMPTY_DECO);
				//       GameScene.updateMap(pos+i);
				const watabou::utils::Point p = level.cellToPoint(cell);
				const watabou::utils::Rect& gate =
					levels::CavesBossLevel::gate;
				if (p.y < gate.bottom && p.x >= gate.left - 2 &&
				    p.x < gate.right + 2) {
					continue;  // don't break the gate or its walls
				}
				if (!levels::CavesBossLevel::diggableArea.inside(p)) {
					continue;  // don't break walls out of the boss arena
				}
				levels::Level::set(cell, levels::Terrain::EMPTY_DECO);
				scenes::GameScene::updateMap(cell);
			}
			// Java: if (Dungeon.level.blobs.get(WallOfLight.LightWall.class)
			//           != null) ...clear(pos+i);
			// WallOfLight is unported; no LightWall blob can exist here.
		}

		level.cleanWalls();
		Dungeon::observe();
		spend(Dungeon::isChallenged(Challenges::STRONGER_BOSSES) ? 2.0f : 3.0f);

		bestpos = pos;
		for (const int32_t offset : PathFinder::NEIGHBOURS8) {
			if (Actor::findChar(pos + offset) == nullptr &&
			    flagAt(level.openSpace, pos + offset,
			           "DM300::getCloser()") &&
			    level.trueDistance(bestpos, target) >
			        level.trueDistance(pos + offset, target)) {
				bestpos = pos + offset;
			}
		}

		if (bestpos != pos) {
			// Java: move(bestpos) -- the final one-arg Char.move delegates
			// to move(step, true); DM300 overrides the two-arg form.
			move(bestpos, true);
		}
		scenes::PixelScene::shake(5.0f, 1.0f);

		return true;
	}

	return false;
}

// Java: @Override public String description() (:666-672)
spd::String DM300::description() {
	spd::String desc = messages::Messages::get(dm300MessageClass(), "desc");
	if (supercharged) {
		desc = desc + "\n\n" +
		       messages::Messages::get(dm300MessageClass(),
		                               "desc_supercharged");
	}
	return desc;
}

// Java: @Override public void storeInBundle(Bundle bundle) (:133-141)
void DM300::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putInt(PYLONS_ACTIVATED, pylonsActivated);
	bundle.putBool(SUPERCHARGED, supercharged);
	bundle.putBool(CHARGE_ANNOUNCED, chargeAnnounced);
	bundle.putInt(TURNS_SINCE_LAST_ABILITY, turnsSinceLastAbility);
	bundle.putInt(ABILITY_COOLDOWN, abilityCooldown);
	bundle.putInt(LAST_ABILITY, lastAbility);
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:144-157)
void DM300::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	pylonsActivated = bundle.getInt(PYLONS_ACTIVATED);
	supercharged = bundle.getBoolean(SUPERCHARGED);
	chargeAnnounced = bundle.getBoolean(CHARGE_ANNOUNCED);
	turnsSinceLastAbility = bundle.getInt(TURNS_SINCE_LAST_ABILITY);
	abilityCooldown = bundle.getInt(ABILITY_COOLDOWN);
	lastAbility = bundle.getInt(LAST_ABILITY);

	if (turnsSinceLastAbility != -1) {
		bossBarAssigned = true;
		if (!weak_from_this().expired()) {
			ui::BossHealthBar::assignBoss(
				std::static_pointer_cast<Mob>(shared_from_this()));
		}
		if (!supercharged && pylonsActivated == totalPylonsToActivate()) {
			ui::BossHealthBar::bleed(true);
		}
	}
}

// ---------------------------------------------------------------------------
// FallingRockBuff (Java DM300.java:687-706, on DelayedRockFall)
// ---------------------------------------------------------------------------

const char* DM300::FallingRockBuff::javaClassName() const {
	return kFallingRockName;
}

bool DM300::FallingRockBuff::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kFallingRockName) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

// Java: DelayedRockFall::setRockPositions(List<Integer>) (:46-53).
void DM300::FallingRockBuff::setRockPositions(
	const std::vector<int32_t>& positions) {
	rockPositions = positions;
	// Java: fx(true); -- CellEmitter/EarthParticle visuals, unported.
}

// Java: DelayedRockFall::act() (:55-73)
bool DM300::FallingRockBuff::act() {
	if (!rockPositions.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"DM300$FallingRockBuff::act(): rockPositions is null "
			"(DelayedRockFall.java:57 dereferences it)");
	}
	for (const int32_t cell : *rockPositions) {
		// Java: CellEmitter.get(i).start(Speck.factory(Speck.ROCK), ...);
		// -- VFX.
		Char* const ch = Actor::findChar(cell);
		if (ch != nullptr) {
			affectChar(ch);
		} else {
			affectCell(cell);
		}
	}

	// Java: PixelScene.shake(3, 0.7f); Sample.INSTANCE.play(...ROCKS);
	scenes::PixelScene::shake(3.0f, 0.7f);

	detach();
	return buffs::FlavourBuff::act();
}

// Java: DelayedRockFall::affectCell(int) (:79-81) -- nothing by default.
void DM300::FallingRockBuff::affectCell(int32_t cell) {
	(void)cell;
}

// Java: DM300.FallingRockBuff::affectChar(Char) (:689-704)
void DM300::FallingRockBuff::affectChar(Char* ch) {
	// Linker anchor, not a call: see kLinkPylon.
	(void)kLinkPylon;
	// Java: !(ch instanceof DM300 || ch instanceof Pylon). Both are exact
	// final classes here, so the dotted name is the -fno-rtti identity.
	const char* const name = ch->javaClassName();
	if (std::strcmp(name, kDM300) == 0 || std::strcmp(name, kPylon) == 0) {
		return;
	}

	if (Dungeon::isChallenged(Challenges::STRONGER_BOSSES)) {
		ch->damage(Random::NormalIntRange(10, 20), Char::DamageSource(*this));
	} else {
		ch->damage(Random::NormalIntRange(6, 12), Char::DamageSource(*this));
	}
	if (ch->isAlive()) {
		buffs::Buff::prolong<buffs::Paralysis>(
			refOf(ch), kParalysis,
			Dungeon::isChallenged(Challenges::STRONGER_BOSSES) ? 5.0f : 3.0f);
		// Linker anchor, not a call: see kLinkParalysis.
		(void)kLinkParalysis;
	} else if (ch == Dungeon::heroChar()) {
		// Java: Dungeon.fail( target );
		//       GLog.n( Messages.get( GnollGeomancer.class, "rockfall_kill" ) );
		if (target == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"DM300$FallingRockBuff::affectChar(): target is null "
				"(DM300.java:700 passes it to Dungeon.fail)");
		}
		Dungeon::fail(spd::findClass(target->javaClassName()));
		utils::GLog::n(messages::Messages::get(&kMsgGnollGeomancerClass,
		                                      "rockfall_kill"));
	}
}

// Java: DelayedRockFall's "positions" key (:100-112).
void DM300::FallingRockBuff::storeInBundle(spd::Bundle& bundle) const {
	buffs::FlavourBuff::storeInBundle(bundle);
	if (rockPositions.has_value()) {
		const std::vector<int> cells(rockPositions->begin(),
		                             rockPositions->end());
		bundle.putIntArray(POSITIONS, cells);
	}
}

void DM300::FallingRockBuff::restoreFromBundle(spd::Bundle& bundle) {
	buffs::FlavourBuff::restoreFromBundle(bundle);
	if (bundle.contains(POSITIONS)) {
		const std::vector<int> restored = bundle.getIntArray(POSITIONS);
		rockPositions = std::vector<int32_t>(restored.begin(),
		                                     restored.end());
	} else {
		rockPositions.reset();
	}
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
