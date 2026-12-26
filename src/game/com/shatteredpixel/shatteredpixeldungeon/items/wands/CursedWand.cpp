// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.wands.
// CursedWand (SPN v4.0.3), implementation. CursedWand.h owns the scope and the
// port-status notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/CursedWand.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <optional>
#include <vector>

#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_map.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ConfusionGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ParalyticGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Regrowth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ToxicGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bless.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Frost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/GravityChaosTracker.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/HeroDisguise.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hex.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invulnerability.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Levitation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Ooze.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Paralysis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Recharging.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/SuperNovaTracker.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/TimeStasis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mimic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/NPC.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Sheep.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/EquipableItem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Bomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfMirrorImage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRecharging.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfChallenge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfMetamorphosis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfSirensSong.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/WondrousResin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/BurningTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/ChillingTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/CursingTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/FlockTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/GeyserTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/PitfallTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/ShockingTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/SummoningTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/ConeAOE.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/ShadowCaster.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndMetamorphChoose.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/Random.h"
#include "game/com/watabou/noosa/audio/Sample.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace wands {

using items::unportedMethod;
using spd::game::com::watabou::utils::BArray;
using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Random;

namespace {

// ---------------------------------------------------------------------------
// Dotted Java class names (the -fno-rtti "Class" values).
// ---------------------------------------------------------------------------
const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.CursedWand";
const char* const kWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kEquipableItem =
	"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem";
const char* const kSeed =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Plant$Seed";

// Piranha has exactly one subclass in the Java tree, PhantomPiranha; Char has
// no -fno-rtti isInstanceOf seam, so `ch instanceof Piranha` is an exact-name
// test over both (FishingSpear's convention).
const char* const kPiranha =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Piranha";
const char* const kPhantomPiranha =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.PhantomPiranha";

// Buff/blob names used by the template factories (Buff::affect<T>) and
// Blob::seed's registry lookup.
const char* const kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kFrost =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Frost";
const char* const kOoze =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Ooze";
const char* const kPoison =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";
const char* const kParalysis =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";
const char* const kRecharging =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Recharging";
const char* const kLevitation =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Levitation";
const char* const kHex =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hex";
const char* const kBless =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bless";
const char* const kInvulnerability =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Invulnerability";
const char* const kTimeStasis =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.TimeStasis";
const char* const kHeroDisguise =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.HeroDisguise";
const char* const kSuperNovaTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.SuperNovaTracker";
const char* const kGravityChaosTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.GravityChaosTracker";
const char* const kChallengeArena =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfChallenge$ChallengeArena";
const char* const kEnthralled =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfSirensSong$Enthralled";
const char* const kDelayedPit =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps."
	"PitfallTrap$DelayedPit";
const char* const kGoldenMimicName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GoldenMimic";

const char* const kConfusionGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ConfusionGas";
const char* const kToxicGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas";
const char* const kParalyticGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ParalyticGas";
const char* const kRegrowth =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Regrowth";
const char* const kFire =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
// Only ever a damage source (`new Electricity()`), never constructed here.
const char* const kElectricity =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Electricity";

// The Messages class chain of this helper class: CursedWand -> Object.
const messages::MessageClass kObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kCursedWandClass{kName, &kObjectClass};

// Java (:164): EFFECT_CAT_CHANCES = {60, 30, 9, 1} -- 60/30/9/1%.
const std::vector<float> kEffectCatChances = {60.0f, 30.0f, 9.0f, 1.0f};

// ---------------------------------------------------------------------------
// Link anchors. Every buff/blob reached here only through Buff::affect<T>'s
// template and dotted class names must stay linked into the static archive
// (the WandOfBlastWave::kLinkParalysis convention). keepEffectClassesLinked()
// is called by every effect-table accessor; its volatile reads stop the
// optimiser discarding the never-invoked thunks.
// ---------------------------------------------------------------------------
spd::Ref<actors::buffs::Burning> (*volatile const kLinkBurning)() = []() {
	return spd::makeRef<actors::buffs::Burning>();
};
spd::Ref<actors::buffs::Frost> (*volatile const kLinkFrost)() = []() {
	return spd::makeRef<actors::buffs::Frost>();
};
spd::Ref<actors::buffs::Ooze> (*volatile const kLinkOoze)() = []() {
	return spd::makeRef<actors::buffs::Ooze>();
};
spd::Ref<actors::buffs::Poison> (*volatile const kLinkPoison)() = []() {
	return spd::makeRef<actors::buffs::Poison>();
};
spd::Ref<actors::buffs::Paralysis> (*volatile const kLinkParalysis)() = []() {
	return spd::makeRef<actors::buffs::Paralysis>();
};
spd::Ref<actors::buffs::Recharging> (*volatile const kLinkRecharging)() = []() {
	return spd::makeRef<actors::buffs::Recharging>();
};
spd::Ref<actors::buffs::Levitation> (*volatile const kLinkLevitation)() = []() {
	return spd::makeRef<actors::buffs::Levitation>();
};
spd::Ref<actors::buffs::Hex> (*volatile const kLinkHex)() = []() {
	return spd::makeRef<actors::buffs::Hex>();
};
spd::Ref<actors::buffs::Bless> (*volatile const kLinkBless)() = []() {
	return spd::makeRef<actors::buffs::Bless>();
};
spd::Ref<actors::buffs::Invulnerability> (*volatile const
	kLinkInvulnerability)() = []() {
	return spd::makeRef<actors::buffs::Invulnerability>();
};
spd::Ref<actors::buffs::TimeStasis> (*volatile const kLinkTimeStasis)() = []() {
	return spd::makeRef<actors::buffs::TimeStasis>();
};
spd::Ref<actors::buffs::HeroDisguise> (*volatile const kLinkHeroDisguise)() =
	[]() { return spd::makeRef<actors::buffs::HeroDisguise>(); };
spd::Ref<actors::buffs::SuperNovaTracker> (*volatile const
	kLinkSuperNovaTracker)() = []() {
	return spd::makeRef<actors::buffs::SuperNovaTracker>();
};
spd::Ref<actors::buffs::GravityChaosTracker> (*volatile const
	kLinkGravityChaosTracker)() = []() {
	return spd::makeRef<actors::buffs::GravityChaosTracker>();
};
spd::Ref<items::scrolls::exotic::ScrollOfChallenge::ChallengeArena> (*volatile
	const kLinkChallengeArena)() = []() {
	return spd::makeRef<
		items::scrolls::exotic::ScrollOfChallenge::ChallengeArena>();
};
spd::Ref<items::scrolls::exotic::ScrollOfSirensSong::Enthralled> (*volatile
	const kLinkEnthralled)() = []() {
	return spd::makeRef<
		items::scrolls::exotic::ScrollOfSirensSong::Enthralled>();
};
spd::Ref<levels::traps::PitfallTrap::DelayedPit> (*volatile const
	kLinkDelayedPit)() = []() {
	return spd::makeRef<levels::traps::PitfallTrap::DelayedPit>();
};
spd::Ref<actors::blobs::ConfusionGas> (*volatile const kLinkConfusionGas)() =
	[]() { return spd::makeRef<actors::blobs::ConfusionGas>(); };
spd::Ref<actors::blobs::ToxicGas> (*volatile const kLinkToxicGas)() = []() {
	return spd::makeRef<actors::blobs::ToxicGas>();
};
spd::Ref<actors::blobs::ParalyticGas> (*volatile const kLinkParalyticGas)() =
	[]() { return spd::makeRef<actors::blobs::ParalyticGas>(); };
spd::Ref<actors::blobs::Regrowth> (*volatile const kLinkRegrowth)() = []() {
	return spd::makeRef<actors::blobs::Regrowth>();
};
spd::Ref<actors::blobs::Fire> (*volatile const kLinkFire)() = []() {
	return spd::makeRef<actors::blobs::Fire>();
};

void keepEffectClassesLinked() {
	// The positive branch of SpawnGoldenMimic names this buff through
	// Buff::affect<T>, so its registration must stay linked.
	(void)kEnthralled;
	(void)kLinkBurning;
	(void)kLinkFrost;
	(void)kLinkOoze;
	(void)kLinkPoison;
	(void)kLinkParalysis;
	(void)kLinkRecharging;
	(void)kLinkLevitation;
	(void)kLinkHex;
	(void)kLinkBless;
	(void)kLinkInvulnerability;
	(void)kLinkTimeStasis;
	(void)kLinkHeroDisguise;
	(void)kLinkSuperNovaTracker;
	(void)kLinkGravityChaosTracker;
	(void)kLinkChallengeArena;
	(void)kLinkEnthralled;
	(void)kLinkDelayedPit;
	(void)kLinkConfusionGas;
	(void)kLinkToxicGas;
	(void)kLinkParalyticGas;
	(void)kLinkRegrowth;
	(void)kLinkFire;
}

// ---------------------------------------------------------------------------
// Small helpers shared by the effects.
// ---------------------------------------------------------------------------

// Dungeon.level for Java's direct dereference (a null level is its NPE).
levels::Level& requireLevel(const char* where) {
	if (!Dungeon::level) {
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
			"ArrayIndexOutOfBoundsException",
			"%s: cell %d outside the level (length %d)", where, cell,
			static_cast<int>(level.map.size()));
	}
}

// Java's `bolt.collisionPos` is an Integer: unboxing null is its NPE.
int collisionPosOf(const mechanics::Ballistica& bolt, const char* where) {
	if (!bolt.collisionPos.has_value()) {
		spd::throwJavaException(
			"NullPointerException", "%s: Ballistica.collisionPos is null",
			where);
	}
	return *bolt.collisionPos;
}

// Java: `ch == Dungeon.hero`. Exact identity, including the both-null case
// (Java's `==` is true when both are null), which is why this is not a
// heroChar() seam lookup: it must not depend on a provider being installed.
bool sameAsHero(const actors::Char* ch) {
	return static_cast<const actors::Char*>(Dungeon::hero.get()) == ch;
}

// Dungeon.hero as a non-null Ref (a null hero is Java's NPE at the use site).
const spd::Ref<actors::hero::Hero>& requireHero(const char* where) {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.hero is null", where);
	}
	return Dungeon::hero;
}

// A non-null Char parameter (Java dereferences `user` directly in these
// effects; null is its NPE).
actors::Char* requireUser(actors::Char* user, const char* where) {
	if (user == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: user is null", where);
	}
	return user;
}

// Buff::affect/prolong/append take a Ref<Char> because Char is Ref-owned. A
// null Char is Java's NPE; a Char without a shared owner cannot yield a Ref
// (shared_from_this would hit bad_weak_ptr), so both refuse loudly first --
// the WandOfBlastWave/RockfallTrap convention.
spd::Ref<actors::Char> refOf(actors::Char* ch, const char* where) {
	if (ch == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: the target Char is null (Java NPE'd at Buff.affect)", where);
	}
	spd::Ref<actors::Char> ref = ch->weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner, so Buff cannot take a Ref<Char>",
			where, ch->javaClassName());
	}
	return ref;
}

// Java: `ch instanceof Hero`. Hero has no subclasses in the Java tree, so
// Char::asHero()'s exact-name seam is the faithful answer.
bool isHero(actors::Char* ch) {
	return ch != nullptr && ch->asHero() != nullptr;
}

// Java: `ch instanceof Piranha` -- exact names, see kPiranha.
bool isPiranha(const actors::Char* ch) {
	if (ch == nullptr) {
		return false;  // Java: null instanceof Piranha is false.
	}
	const char* const className = ch->javaClassName();
	return std::strcmp(className, kPiranha) == 0 ||
	       std::strcmp(className, kPhantomPiranha) == 0;
}

// Java: Dungeon.fail(cause) -- the cause's Class token. The object exists, so
// its class is normally registered; a class with no entry still carries its
// name (Dungeon::fail only reads it), exactly like Chasm's kChasmClass.
void dungeonFail(const char* javaClassName) {
	const spd::Class* const cls = spd::findClass(javaClassName);
	if (cls != nullptr) {
		Dungeon::fail(cls);
		return;
	}
	const spd::Class local{javaClassName, nullptr};
	Dungeon::fail(&local);
}

// Java: GameScene.add(Blob.seed(...)) -- Blob.seed's registry lookup plus
// GameScene.add's real scheduler half (Actor.add). The blob sprite is VFX.
void seedBlobAt(int cell, int amount, const char* className,
                const char* where) {
	const spd::Class* const cls = spd::findClass(className);
	if (cls == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"%s: no C++ class is registered under \"%s\"", where, className);
	}
	const spd::Ref<actors::blobs::Blob> blob =
		actors::blobs::Blob::seed(cell, amount, cls);
	if (!blob) {
		// Java's GameScene.add(null) NPE'd at Actor.add(actor.id()).
		spd::throwJavaException("NullPointerException",
		                        "%s: Blob.seed returned null", where);
	}
	scenes::GameScene::add(blob);
}

// Java: GameScene.add(Mob) (GameScene.java:1176-1185) -- the scheduler half
// reproduced exactly as FlockTrap.cpp does; the sprite half is VFX.
void addMobToScene(const spd::Ref<actors::mobs::Mob>& mob, const char* where) {
	(void)requireLevel(where);
	scenes::GameScene::add(mob);
}

// Java's callback.call() with the null check Java's NPE would provide.
void invokeCallback(const spd::Ref<com::watabou::utils::Callback>& callback,
                    const char* where) {
	if (callback == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: callback is null", where);
	}
	callback->call();
}

// Java's `wand = (Wand) Generator.randomUsingDefaults(WAND)`.
spd::Ref<Wand> randomWand(const char* where) {
	const spd::Ref<items::Item> item =
		items::Generator::randomUsingDefaults(items::Generator::Category::WAND);
	if (item == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Generator returned null", where);
	}
	if (!item->isInstanceOf(kWand)) {
		// Java's unchecked (Wand) cast on a non-Wand.
		spd::throwJavaException(
			"ClassCastException",
			"%s: Generated item %s is not a Wand", where,
			item->javaClassName());
	}
	return std::static_pointer_cast<Wand>(item);
}

// Java: `Dungeon.level.mobs.remove(ch)` -- HashSet identity removal. The set
// stores Refs, so find the matching Ref first (never erase while iterating).
void removeMobFromLevel(actors::Char& ch, const char* where) {
	levels::Level& level = requireLevel(where);
	spd::Ref<actors::mobs::Mob> match;
	for (const spd::Ref<actors::mobs::Mob>& mob : level.mobs.vec()) {
		if (mob.get() == &ch) {
			match = mob;
			break;
		}
	}
	if (match != nullptr) {
		level.mobs.remove(match);
	}
}

}  // namespace

// ---------------------------------------------------------------------------
// CursedEffect base (:144-161)
// ---------------------------------------------------------------------------

// Java: public boolean valid(Item origin, Char user, Ballistica bolt,
// boolean positiveOnly) { return true; } (:146-148)
bool CursedWand::CursedEffect::valid(items::Item*, actors::Char*,
                                     const mechanics::Ballistica&, bool) {
	return true;
}

// Java (:150-157). MagicMissile.boltFromChar(...) and the ZAP sound are
// visual/audio only; the callback is what drives the effect, so it runs now.
void CursedWand::CursedEffect::FX(
	items::Item*, actors::Char*, const mechanics::Ballistica&,
	const spd::Ref<com::watabou::utils::Callback>& callback) {
	invokeCallback(callback, "CursedWand$CursedEffect::FX");
}

// ---------------------------------------------------------------------------
// tryForWandProc (:136-140)
// ---------------------------------------------------------------------------

void CursedWand::tryForWandProc(actors::Char* target, items::Item* origin) {
	if (target != nullptr && !sameAsHero(target) && origin != nullptr &&
	    origin->isInstanceOf(kWand)) {
		// Java: Wand.wandProc(target, origin.buffedLvl(), 1);
		Wand::wandProc(*target, origin->buffedLvl(), 1);
	}
}

// ===========================================================================
// The 32 nested effect classes. Each one is Java's class, ported statement by
// statement; the per-class notes give the Java lines and every refusal.
// ===========================================================================

// ---------------------------------------------------------------------------
// Common effects (:220-408)
// ---------------------------------------------------------------------------

// Java (:220-235).
class CursedWand::BurnAndFreeze : public CursedWand::CursedEffect {
public:
	bool effect(items::Item* origin, actors::Char* user,
	             const mechanics::Ballistica& bolt, bool positiveOnly) override {
		const int cell = collisionPosOf(bolt, "CursedWand$BurnAndFreeze");
		actors::Char* const target = actors::Actor::findChar(cell);
		if (Random::Int(2) == 0) {
			if (target != nullptr) {
				actors::buffs::Buff::affect<actors::buffs::Burning>(
					refOf(target, "CursedWand$BurnAndFreeze"), kBurning)
					->reignite(*target);
			}
			if (!positiveOnly) {
				actors::buffs::Buff::affect<actors::buffs::Frost>(
					refOf(user, "CursedWand$BurnAndFreeze"), kFrost,
					actors::buffs::Frost::DURATION);
			}
		} else {
			if (!positiveOnly) {
				actors::buffs::Buff::affect<actors::buffs::Burning>(
					refOf(user, "CursedWand$BurnAndFreeze"), kBurning)
					->reignite(*user);
			}
			if (target != nullptr) {
				actors::buffs::Buff::affect<actors::buffs::Frost>(
					refOf(target, "CursedWand$BurnAndFreeze"), kFrost,
					actors::buffs::Frost::DURATION);
			}
		}
		tryForWandProc(target, origin);
		return true;
	}
};

// Java (:237-247).
class CursedWand::SpawnRegrowth : public CursedWand::CursedEffect {
public:
	bool effect(items::Item* origin, actors::Char* user,
	             const mechanics::Ballistica& bolt, bool) override {
		(void)user;
		const int cell = collisionPosOf(bolt, "CursedWand$SpawnRegrowth");
		levels::Level& level = requireLevel("CursedWand$SpawnRegrowth");
		actors::Char* const target = actors::Actor::findChar(cell);
		if (target == nullptr) {
			level.pressCell(cell);
		}
		seedBlobAt(cell, 30, kRegrowth, "CursedWand$SpawnRegrowth");
		tryForWandProc(target, origin);
		return true;
	}
};

// Java (:249-278).
class CursedWand::RandomTeleport : public CursedWand::CursedEffect {
public:
	bool valid(items::Item*, actors::Char*, const mechanics::Ballistica& bolt,
	            bool positiveOnly) override {
		actors::Char* const target = actors::Actor::findChar(
			collisionPosOf(bolt, "CursedWand$RandomTeleport::valid"));
		if (positiveOnly &&
		    (target == nullptr ||
		     actors::Char::hasProp(target, actors::Char::Property::IMMOVABLE))) {
			return false;
		}
		return true;
	}

	bool effect(items::Item* origin, actors::Char* user,
	             const mechanics::Ballistica& bolt, bool positiveOnly) override {
		actors::Char* const target = actors::Actor::findChar(
			collisionPosOf(bolt, "CursedWand$RandomTeleport"));
		// Java's `positiveOnly || Random.Int(2) == 0` short-circuits: a
		// positive-only cast draws no RNG here.
		if (target != nullptr && !actors::Char::hasProp(
				target, actors::Char::Property::IMMOVABLE) &&
		    (positiveOnly || Random::Int(2) == 0)) {
			items::scrolls::ScrollOfTeleportation::teleportChar(*target);
			tryForWandProc(target, origin);
			return true;
		}
		if (positiveOnly || user == nullptr ||
		    actors::Char::hasProp(user, actors::Char::Property::IMMOVABLE)) {
			return false;
		}
		items::scrolls::ScrollOfTeleportation::teleportChar(*user);
		return true;
	}
};

// Java (:280-300).
class CursedWand::RandomGas : public CursedWand::CursedEffect {
public:
	bool effect(items::Item* origin, actors::Char* user,
	             const mechanics::Ballistica& bolt, bool) override {
		(void)user;
		const int cell = collisionPosOf(bolt, "CursedWand$RandomGas");
		levels::Level& level = requireLevel("CursedWand$RandomGas");
		// Java: Sample.INSTANCE.play( Assets.Sounds.GAS ); -- audio only.
		actors::Char* const target = actors::Actor::findChar(cell);
		tryForWandProc(target, origin);
		if (target == nullptr) {
			level.pressCell(cell);
		}
		switch (Random::Int(3)) {
		case 0:
		default:
			seedBlobAt(cell, 800, kConfusionGas, "CursedWand$RandomGas");
			return true;
		case 1:
			seedBlobAt(cell, 500, kToxicGas, "CursedWand$RandomGas");
			return true;
		case 2:
			seedBlobAt(cell, 200, kParalyticGas, "CursedWand$RandomGas");
			return true;
		}
	}
};

// Java (:302-321).
class CursedWand::RandomAreaEffect : public CursedWand::CursedEffect {
public:
	bool effect(items::Item* origin, actors::Char* user,
	             const mechanics::Ballistica& bolt, bool) override {
		(void)user;
		const int cell = collisionPosOf(bolt, "CursedWand$RandomAreaEffect");
		levels::Level& level = requireLevel("CursedWand$RandomAreaEffect");
		actors::Char* const target = actors::Actor::findChar(cell);
		tryForWandProc(target, origin);
		if (target == nullptr) {
			level.pressCell(cell);
		}
		switch (Random::Int(3)) {
		case 0:
		default: {
			// Java: new BurningTrap().set(bolt.collisionPos).activate();
			levels::traps::BurningTrap trap;
			trap.set(cell);
			trap.activate();
			return true;
		}
		case 1: {
			levels::traps::ChillingTrap trap;
			trap.set(cell);
			trap.activate();
			return true;
		}
		case 2: {
			levels::traps::ShockingTrap trap;
			trap.set(cell);
			trap.activate();
			return true;
		}
		}
	}
};

// Java (:323-348).
class CursedWand::Bubbles : public CursedWand::CursedEffect {
public:
	// Java (:325-333): MagicMissile with the bubble speck + ZAP sound --
	// visual/audio only, so the callback runs synchronously.
	void FX(items::Item* origin, actors::Char* user,
	        const mechanics::Ballistica& bolt,
	        const spd::Ref<com::watabou::utils::Callback>& callback) override {
		(void)origin;
		(void)user;
		(void)bolt;
		invokeCallback(callback, "CursedWand$Bubbles::FX");
	}

	bool effect(items::Item* origin, actors::Char* user,
	             const mechanics::Ballistica& bolt, bool) override {
		(void)user;
		const int cell = collisionPosOf(bolt, "CursedWand$Bubbles");
		levels::Level& level = requireLevel("CursedWand$Bubbles");
		actors::Char* const target = actors::Actor::findChar(cell);
		if (target == nullptr) {
			level.pressCell(cell);
		}
		tryForWandProc(target, origin);
		// Java: for (int i : PathFinder.NEIGHBOURS9)
		//           if (!Dungeon.level.solid[bolt.collisionPos+i])
		//               CellEmitter.get(...).start(...); (:341-345)
		// The solid[] read is kept (its out-of-range exception is Java's);
		// the emitter start is pure VFX.
		for (const int32_t offset : PathFinder::NEIGHBOURS9) {
			requireCell(level, cell + offset, "CursedWand$Bubbles");
			(void)level.solid[static_cast<size_t>(cell + offset)];
		}
		return true;
	}
};

// Java (:350-383).
class CursedWand::RandomWand : public CursedWand::CursedEffect {
public:
	bool valid(items::Item* origin, actors::Char* user,
	            const mechanics::Ballistica& bolt,
	            bool positiveOnly) override {
		// Java: super.valid(...) && origin instanceof Wand
		return CursedEffect::valid(origin, user, bolt, positiveOnly) &&
		       origin != nullptr && origin->isInstanceOf(kWand);
	}

	void FX(items::Item* origin, actors::Char* user,
	        const mechanics::Ballistica& bolt,
	        const spd::Ref<com::watabou::utils::Callback>& callback) override {
		(void)origin;
		(void)user;
		(void)bolt;
		if (wand_ == nullptr) {
			wand_ = randomWand("CursedWand$RandomWand::FX");
		}
		// Java: wand.fx(bolt, callback);
		wand_->fx(bolt, callback);
	}

	bool effect(items::Item* origin, actors::Char* user,
	             const mechanics::Ballistica& bolt, bool) override {
		(void)user;
		(void)bolt;
		if (wand_ == nullptr) {
			wand_ = randomWand("CursedWand$RandomWand");
		}
		// Wand::upgrade() hides Item::upgrade(int); Java's final upgrade(int)
		// lives on Item, so call it through the base.
		if (origin != nullptr && origin->isInstanceOf(kWand)) {
			static_cast<items::Item&>(*wand_).upgrade(origin->level());
		} else {
			static_cast<items::Item&>(*wand_).upgrade(
				Dungeon::scalingDepth() / 5);
		}
		wand_->levelKnown = false;
		// Java: wand.onZap(bolt);
		wand_->onZap(bolt);
		wand_ = nullptr;
		return true;
	}

private:
	// Java: private Wand wand; (:352) -- shared between casts because the
	// effect table holds one singleton instance, exactly like Java.
	spd::Ref<Wand> wand_;
};

// Java (:385-408).
class CursedWand::SelfOoze : public CursedWand::CursedEffect {
public:
	// Java (:387-390): callback.call(); // no fx
	void FX(items::Item* origin, actors::Char* user,
	        const mechanics::Ballistica& bolt,
	        const spd::Ref<com::watabou::utils::Callback>& callback) override {
		(void)origin;
		(void)user;
		(void)bolt;
		invokeCallback(callback, "CursedWand$SelfOoze::FX");
	}

	bool effect(items::Item*, actors::Char* user,
	             const mechanics::Ballistica& bolt, bool positiveOnly) override {
		(void)bolt;
		const int userPos = requireUser(user, "CursedWand$SelfOoze")->pos;
		levels::Level& level = requireLevel("CursedWand$SelfOoze");
		PathFinder::buildDistanceMap(userPos, BArray::not_(level.solid), 2);
		for (int i = 0; i < static_cast<int>(PathFinder::distance.size());
		     i++) {
			if (PathFinder::distance[static_cast<size_t>(i)] < INT32_MAX) {
				// Java: Splash.at( i, 0x000000, 5); -- pure VFX.
				actors::Char* const ch = actors::Actor::findChar(i);
				// Java does not harm the hero or allies when positive only
				// (the code only excludes ALLY alignment).
				if (ch != nullptr &&
				    (!positiveOnly ||
				     ch->alignment != actors::Char::Alignment::ALLY)) {
					actors::buffs::Buff::affect<actors::buffs::Ooze>(
						refOf(ch, "CursedWand$SelfOoze"), kOoze)
						->set(actors::buffs::Ooze::DURATION);
				}
			}
		}
		// Java: Sample.INSTANCE.play(Assets.Sounds.SHATTER); -- audio only.
		return true;
	}
};

// ---------------------------------------------------------------------------
// Uncommon effects (:438-659)
// ---------------------------------------------------------------------------

// Java (:438-464).
class CursedWand::RandomPlant : public CursedWand::CursedEffect {
public:
	bool valid(items::Item*, actors::Char*, const mechanics::Ballistica& bolt,
	            bool) override {
		const int pos = collisionPosOf(bolt, "CursedWand$RandomPlant::valid");
		levels::Level& level = requireLevel("CursedWand$RandomPlant::valid");
		requireCell(level, pos, "CursedWand$RandomPlant::valid");
		return level.map[static_cast<size_t>(pos)] != levels::Terrain::ALCHEMY &&
		       level.pit[static_cast<size_t>(pos)] == 0 &&
		       level.traps.get(pos) == nullptr &&
		       !Dungeon::isChallenged(Challenges::NO_HERBALISM);
	}

	bool effect(items::Item* origin, actors::Char* user,
	             const mechanics::Ballistica& bolt, bool positiveOnly) override {
		if (!valid(origin, user, bolt, positiveOnly)) {
			return false;
		}
		const int pos = collisionPosOf(bolt, "CursedWand$RandomPlant");
		tryForWandProc(actors::Actor::findChar(pos), origin);
		// Java: Dungeon.level.plant(
		//     (Plant.Seed) Generator.randomUsingDefaults(SEED),
		//     bolt.collisionPos); -- the argument is evaluated first, so the
		// seed draw MUST happen before the refusal.
		const spd::Ref<items::Item> item =
			items::Generator::randomUsingDefaults(
				items::Generator::Category::SEED);
		if (item == nullptr) {
			spd::throwJavaException("NullPointerException",
			                        "CursedWand$RandomPlant: Generator "
			                        "returned null");
		}
		if (!item->isInstanceOf(kSeed)) {
			spd::throwJavaException(
				"ClassCastException",
				"CursedWand$RandomPlant: %s is not a Plant.Seed",
				item->javaClassName());
		}
		const spd::Ref<plants::Plant::Seed> seed =
			std::static_pointer_cast<plants::Plant::Seed>(item);
		levels::Level& level = requireLevel("CursedWand$RandomPlant");
		level.plant(*seed, pos);
		return true;
	}
};

// Java (:466-516).
class CursedWand::HealthTransfer : public CursedWand::CursedEffect {
public:
	bool valid(items::Item*, actors::Char*, const mechanics::Ballistica& bolt,
	            bool) override {
		return actors::Actor::findChar(
			       collisionPosOf(bolt, "CursedWand$HealthTransfer::valid")) !=
		       nullptr;
	}

	bool effect(items::Item* origin, actors::Char* user,
	             const mechanics::Ballistica& bolt, bool positiveOnly) override {
		actors::Char* const target = actors::Actor::findChar(
			collisionPosOf(bolt, "CursedWand$HealthTransfer"));
		if (target == nullptr) {
			return false;
		}
		const int damage = Dungeon::scalingDepth() * 2;
		actors::Char* toHeal;
		actors::Char* toDamage;
		// Java's `positiveOnly || Random.Int(2) == 0` short-circuits.
		if (positiveOnly || Random::Int(2) == 0) {
			toHeal = user;
			toDamage = target;
		} else {
			toHeal = target;
			toDamage = user;
		}
		actors::Char* const healer =
			requireUser(toHeal, "CursedWand$HealthTransfer");
		actors::Char* const damager =
			requireUser(toDamage, "CursedWand$HealthTransfer");
		healer->HP = std::min(healer->HT, healer->HP + damage / 2);
		// Java: the healing speck burst and the FloatingText status -- VFX.
		damager->damage(damage, actors::Char::DamageSource(kName));
		// Java: the shadow-particle burst -- VFX.
		if (sameAsHero(damager)) {
			// Java: Sample.INSTANCE.play(Assets.Sounds.CURSED); -- audio only.
			if (!damager->isAlive()) {
				if (sameAsHero(user) && origin != nullptr) {
					Badges::validateDeathFromFriendlyMagic();
					dungeonFail(origin->javaClassName());
					utils::GLog::n(messages::Messages::get(
						&kCursedWandClass, "ondeath", origin->name()));
				} else {
					Badges::validateDeathFromEnemyMagic();
					dungeonFail(toHeal->javaClassName());
				}
			}
		}
		// Java: else Sample.INSTANCE.play(Assets.Sounds.BURNING); -- audio.
		tryForWandProc(target, origin);
		return true;
	}
};

// Java (:518-525).
class CursedWand::Explosion : public CursedWand::CursedEffect {
public:
	bool effect(items::Item* origin, actors::Char* user,
	             const mechanics::Ballistica& bolt, bool) override {
		(void)user;
		const int cell = collisionPosOf(bolt, "CursedWand$Explosion");
		// Java: new Bomb.ConjuredBomb().explode(bolt.collisionPos);
		spd::makeRef<items::bombs::Bomb::ConjuredBomb>()->explode(cell);
		tryForWandProc(actors::Actor::findChar(cell), origin);
		return true;
	}
};

// Java (:527-596).
class CursedWand::LightningBolt : public CursedWand::CursedEffect {
public:
	// Java (:529-539): the Lightning sprite between user and target plus the
	// LIGHTNING sound -- visual/audio only.
	void FX(items::Item* origin, actors::Char* user,
	        const mechanics::Ballistica& bolt,
	        const spd::Ref<com::watabou::utils::Callback>& callback) override {
		(void)origin;
		(void)user;
		(void)bolt;
		invokeCallback(callback, "CursedWand$LightningBolt::FX");
	}

	bool effect(items::Item* origin, actors::Char* user,
	             const mechanics::Ballistica& bolt, bool positiveOnly) override {
		actors::Char* const caster =
			requireUser(user, "CursedWand$LightningBolt");

		spd::ArrayList<actors::Char*> affected;

		// Java: four Lightning sprites around the user -- VFX.
		for (const int32_t offset : PathFinder::NEIGHBOURS9) {
			actors::Char* const ch = actors::Actor::findChar(caster->pos + offset);
			if (ch != nullptr) {
				affected.add(ch);
			}
		}

		const int pos = collisionPosOf(bolt, "CursedWand$LightningBolt");
		// Java: four more Lightning sprites around the target -- VFX.
		for (const int32_t offset : PathFinder::NEIGHBOURS9) {
			actors::Char* const ch = actors::Actor::findChar(pos + offset);
			if (ch != nullptr && !affected.contains(ch)) {
				affected.add(ch);
			}
		}

		tryForWandProc(actors::Actor::findChar(pos), origin);

		for (actors::Char* const ch : affected) {
			if (isHero(ch)) {
				actors::buffs::Buff::prolong<actors::buffs::Recharging>(
					refOf(ch, "CursedWand$LightningBolt"), kRecharging,
					actors::buffs::Recharging::DURATION / 3.0f);
				items::scrolls::ScrollOfRecharging::charge(*ch);
				// Java: SpellSprite.show(ch, SpellSprite.CHARGE); -- VFX.
			}
			// Java does not harm allies when positive only.
			if (ch->alignment != actors::Char::Alignment::ALLY ||
			    !positiveOnly) {
				// Shocking-dart damage and a little stun.
				ch->damage(
					Random::NormalIntRange(
						5 + Dungeon::scalingDepth() / 4,
						10 + Dungeon::scalingDepth() / 4),
					actors::Char::DamageSource(kElectricity));
				if (ch->isAlive()) {
					actors::buffs::Buff::affect<actors::buffs::Paralysis>(
						refOf(ch, "CursedWand$LightningBolt"), kParalysis,
						actors::buffs::Paralysis::DURATION / 2.0f);
				} else if (sameAsHero(ch)) {
					if (sameAsHero(user) && origin != nullptr) {
						Badges::validateDeathFromFriendlyMagic();
						dungeonFail(origin->javaClassName());
						utils::GLog::n(messages::Messages::get(
							&kCursedWandClass, "ondeath", origin->name()));
					} else {
						Badges::validateDeathFromEnemyMagic();
						dungeonFail(user->javaClassName());
					}
				}
			}
		}

		return true;
	}
};

// Java (:598-608).
class CursedWand::Geyser : public CursedWand::CursedEffect {
public:
	bool effect(items::Item* origin, actors::Char* user,
	             const mechanics::Ballistica& bolt, bool) override {
		const int cell = collisionPosOf(bolt, "CursedWand$Geyser");
		tryForWandProc(actors::Actor::findChar(cell), origin);
		levels::traps::GeyserTrap geyser;
		geyser.pos = cell;
		// Java: geyser.source = origin == null ? user : origin;
		geyser.source = origin != nullptr
			? static_cast<const void*>(origin)
			: static_cast<const void*>(user);
		geyser.activate();
		return true;
	}
};

// Java (:610-617).
class CursedWand::SummonSheep : public CursedWand::CursedEffect {
public:
	bool effect(items::Item* origin, actors::Char* user,
	             const mechanics::Ballistica& bolt, bool) override {
		(void)user;
		const int cell = collisionPosOf(bolt, "CursedWand$SummonSheep");
		tryForWandProc(actors::Actor::findChar(cell), origin);
		levels::traps::FlockTrap trap;
		trap.set(cell);
		trap.activate();
		return true;
	}
};

// Java (:619-636).
class CursedWand::Levitate : public CursedWand::CursedEffect {
public:
	bool valid(items::Item*, actors::Char*, const mechanics::Ballistica& bolt,
	            bool positiveOnly) override {
		return positiveOnly ||
		       actors::Actor::findChar(
			       collisionPosOf(bolt, "CursedWand$Levitate::valid")) !=
			       nullptr;
	}

	bool effect(items::Item*, actors::Char* user,
	             const mechanics::Ballistica& bolt, bool positiveOnly) override {
		actors::Char* const ch = actors::Actor::findChar(
			collisionPosOf(bolt, "CursedWand$Levitate"));
		if ((!positiveOnly || isPiranha(ch)) && ch != nullptr && !ch->flying &&
		    !actors::Char::hasProp(ch, actors::Char::Property::IMMOVABLE)) {
			actors::buffs::Buff::affect<actors::buffs::Levitation>(
				refOf(ch, "CursedWand$Levitate"), kLevitation,
				actors::buffs::Levitation::DURATION);
		} else {
			actors::buffs::Buff::affect<actors::buffs::Levitation>(
				refOf(user, "CursedWand$Levitate"), kLevitation,
				actors::buffs::Levitation::DURATION);
		}
		return true;
	}
};

// Java (:638-659).
class CursedWand::Alarm : public CursedWand::CursedEffect {
public:
	// Java (:641-643): callback.call(); // no vfx
	void FX(items::Item* origin, actors::Char* user,
	        const mechanics::Ballistica& bolt,
	        const spd::Ref<com::watabou::utils::Callback>& callback) override {
		(void)origin;
		(void)user;
		(void)bolt;
		invokeCallback(callback, "CursedWand$Alarm::FX");
	}

	bool effect(items::Item*, actors::Char* user, const mechanics::Ballistica&,
	            bool positiveOnly) override {
		levels::Level& level = requireLevel("CursedWand$Alarm");
		actors::Char* const caster = requireUser(user, "CursedWand$Alarm");
		for (const spd::Ref<actors::mobs::Mob>& mob : level.mobs) {
			mob->beckon(caster->pos);
		}
		// Java: user.sprite.centerEmitter().start(...) -- VFX.
		if (positiveOnly) {
			actors::buffs::Buff::affect<
				items::scrolls::exotic::ScrollOfChallenge::ChallengeArena>(
				refOf(caster, "CursedWand$Alarm"), kChallengeArena)
				->setup(caster->pos);
			// Java: Sample.INSTANCE.play(Assets.Sounds.CHALLENGE); -- audio.
		}
		// Java: else Sample.INSTANCE.play(Assets.Sounds.ALERT); -- audio.
		return true;
	}
};

// ---------------------------------------------------------------------------
// Rare effects (:689-995)
// ---------------------------------------------------------------------------

// Java (:689-726).
class CursedWand::SheepPolymorph : public CursedWand::CursedEffect {
public:
	static bool isNpcChar(const actors::Char* ch) {
		if (ch == nullptr) {
			return false;
		}
		const char* const cls = ch->javaClassName();
		if (std::strncmp(
		        cls,
		        "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.",
		        58) == 0) {
			return true;
		}
		static const char* const kNestedNpcs[] = {
			"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
			"DriedRose$GhostHero",
			"com.shatteredpixel.shatteredpixeldungeon.items.wands."
			"WandOfWarding$Ward",
			"com.shatteredpixel.shatteredpixeldungeon.items.wands."
			"WandOfRegrowth$Lotus",
			"com.shatteredpixel.shatteredpixeldungeon.items.wands."
			"WandOfLivingEarth$EarthGuardian",
			"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
			"rogue.SmokeBomb$NinjaLog",
			"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
			"rogue.ShadowClone$ShadowAlly",
		};
		for (const char* const name : kNestedNpcs) {
			if (std::strcmp(cls, name) == 0) {
				return true;
			}
		}
		return false;
	}

	bool valid(items::Item*, actors::Char*, const mechanics::Ballistica& bolt,
	            bool) override {
		actors::Char* const ch = actors::Actor::findChar(
			collisionPosOf(bolt, "CursedWand$SheepPolymorph::valid"));
		if (ch == nullptr || isHero(ch)) {
			return false;
		}
		// Java: ignores bosses, questgivers, rat king, etc.
		if (ch->properties().contains(actors::Char::Property::BOSS) ||
		    ch->properties().contains(actors::Char::Property::MINIBOSS)) {
			return false;
		}
		// Java: !(ch instanceof NPC && ch.alignment == NEUTRAL).
		if (ch->alignment == actors::Char::Alignment::NEUTRAL &&
		    isNpcChar(ch)) {
			return false;
		}
		return true;
	}

	bool effect(items::Item* origin, actors::Char* user,
	             const mechanics::Ballistica& bolt, bool positiveOnly) override {
		if (!valid(origin, user, bolt, positiveOnly)) {
			return false;
		}
		actors::Char* const ch = actors::Actor::findChar(
			collisionPosOf(bolt, "CursedWand$SheepPolymorph"));
		// Java's local `ch` is a strong reference; hold the shared owner (when
		// there is one) across destroy() so the raw pointer cannot dangle.
		const spd::Ref<actors::Char> chPin = ch->weak_from_this().lock();
		const spd::Ref<actors::mobs::npcs::Sheep> sheep =
			spd::makeRef<actors::mobs::npcs::Sheep>();
		sheep->initialize(10);
		sheep->pos = ch->pos;
		ch->destroy();
		// Java: ch.sprite.killAndErase();
		if (ch->sprite != nullptr) {
			ch->sprite->killAndErase();
		}
		removeMobFromLevel(*ch, "CursedWand$SheepPolymorph");
		// Java: TargetHealthIndicator.instance.target(null); -- UI only.
		addMobToScene(sheep, "CursedWand$SheepPolymorph");
		// Java: CellEmitter.get(sheep.pos).burst(...) -- VFX.
		// Java: Sample.INSTANCE.play(Assets.Sounds.PUFF/SHEEP); -- audio.
		requireLevel("CursedWand$SheepPolymorph").occupyCell(*sheep);
		return true;
	}
};

// Java (:728-744).
class CursedWand::CurseEquipment : public CursedWand::CursedEffect {
public:
	bool effect(items::Item*, actors::Char* user, const mechanics::Ballistica& bolt,
	             bool positiveOnly) override {
		// Hexes the target if positive only or the user is not the hero.
		if (positiveOnly || !isHero(user)) {
			actors::Char* const ch = actors::Actor::findChar(
				collisionPosOf(bolt, "CursedWand$CurseEquipment"));
			if (ch != nullptr) {
				actors::buffs::Buff::affect<actors::buffs::Hex>(
					refOf(ch, "CursedWand$CurseEquipment"), kHex,
					actors::buffs::Hex::DURATION);
			}
			return true;
		}
		levels::traps::CursingTrap::curse(*user->asHero());
		return true;
	}
};

// Java (:746-779).
class CursedWand::InterFloorTeleport : public CursedWand::CursedEffect {
public:
	// Java (:748-751): callback.call(); // no vfx
	void FX(items::Item* origin, actors::Char* user,
	        const mechanics::Ballistica& bolt,
	        const spd::Ref<com::watabou::utils::Callback>& callback) override {
		(void)origin;
		(void)user;
		(void)bolt;
		invokeCallback(callback, "CursedWand$InterFloorTeleport::FX");
	}

	bool effect(items::Item*, actors::Char* user,
	             const mechanics::Ballistica&, bool positiveOnly) override {
		if (!positiveOnly && Dungeon::depth > 1 &&
		    Dungeon::interfloorTeleportAllowed() && sameAsHero(user)) {
			// Starting from 10 floors up (or floor 1), each floor has 1 more
			// weight.
			std::vector<float> depths(
				static_cast<size_t>(Dungeon::depth - 1), 0.0f);
			const int start = std::max<int32_t>(1, Dungeon::depth - 10);
			for (int i = start; i < Dungeon::depth; i++) {
				depths[static_cast<size_t>(i - 1)] =
					static_cast<float>(i - start + 1);
			}
			const int depth = 1 + Random::chances(depths);
			(void)depth;
			// Java: Level.beforeTransition(); InterlevelScene.mode = RETURN;
			// ... Game.switchScene(...) -- beforeTransition is a loud stub
			// and InterlevelScene is unported UI.
			levels::Level::beforeTransition();
		} else {
			// Java: ScrollOfTeleportation.teleportChar(user);
			items::scrolls::ScrollOfTeleportation::teleportChar(
				*requireUser(user, "CursedWand$InterFloorTeleport"));
		}
		return true;
	}
};

// Java (:781-793).
class CursedWand::SummonMonsters : public CursedWand::CursedEffect {
public:
	bool effect(items::Item*, actors::Char* user,
	             const mechanics::Ballistica& bolt, bool positiveOnly) override {
		const int cell = collisionPosOf(bolt, "CursedWand$SummonMonsters");
		// Mirror images if positive only and the user is the hero.
		if (positiveOnly && sameAsHero(user)) {
			items::scrolls::ScrollOfMirrorImage::spawnImages(
				requireHero("CursedWand$SummonMonsters").get(), cell, 2);
		} else {
			levels::traps::SummoningTrap trap;
			trap.set(cell);
			trap.activate();
		}
		return true;
	}
};

// Java (:795-833).
class CursedWand::FireBall : public CursedWand::CursedEffect {
public:
	bool effect(items::Item* origin, actors::Char*,
	             const mechanics::Ballistica& bolt, bool positiveOnly) override {
		levels::Level& level = requireLevel("CursedWand$FireBall");
		const int cell = collisionPosOf(bolt, "CursedWand$FireBall");
		const com::watabou::utils::Point c = level.cellToPoint(cell);
		spd::game::com::watabou::utils::BoolArray fieldOfView(
			static_cast<size_t>(level.length()), 0);
		mechanics::ShadowCaster::castShadow(c.x, c.y, level.width(),
		                                   fieldOfView, level.solid, 3);

		tryForWandProc(actors::Actor::findChar(cell), origin);

		for (int i = 0; i < level.length(); i++) {
			if (fieldOfView[static_cast<size_t>(i)] &&
			    !level.solid[static_cast<size_t>(i)]) {
				// Does not directly harm allies.
				actors::Char* const at = actors::Actor::findChar(i);
				if (positiveOnly && at != nullptr &&
				    at->alignment == actors::Char::Alignment::ALLY) {
					continue;
				}
				// Java: CellEmitter.get(i).burst(FlameParticle...); -- VFX.
				if (at != nullptr) {
					const spd::Ref<actors::buffs::Burning> burning =
						actors::buffs::Buff::affect<actors::buffs::Burning>(
							refOf(at, "CursedWand$FireBall"), kBurning);
					burning->reignite(*at);
					const int dmg = Random::NormalIntRange(
						5 + Dungeon::scalingDepth(),
						10 + Dungeon::scalingDepth() * 2);
					at->damage(dmg, *burning);
				}
				if (level.flamable[static_cast<size_t>(i)] != 0) {
					seedBlobAt(i, 4, kFire, "CursedWand$FireBall");
				}
			}
		}
		// Java: WandOfBlastWave.BlastWave.blast(bolt.collisionPos, 6); -- VFX.
		// Java: Sample.INSTANCE.play(Assets.Sounds.BLAST/BURNING); -- audio.
		return false;
	}
};

// Java (:835-945).
class CursedWand::ConeOfColors : public CursedWand::CursedEffect {
public:
	// Java (:837): private ConeAOE cone = null; -- std::nullopt is Java's null.
	std::optional<mechanics::ConeAOE> cone_;

	// Java (:839-870). The cone construction is real; the MagicMissile
	// animation is visual only, so the callback runs synchronously.
	void FX(items::Item* origin, actors::Char* user,
	        const mechanics::Ballistica& bolt,
	        const spd::Ref<com::watabou::utils::Callback>& callback) override {
		(void)origin;
		(void)user;
		if (!bolt.sourcePos.has_value() || !bolt.collisionPos.has_value()) {
			spd::throwJavaException(
				"NullPointerException",
				"CursedWand$ConeOfColors::FX: Ballistica sourcePos/"
				"collisionPos is null");
		}
		// Need to re-do bolt as it should go through chars.
		const mechanics::Ballistica coneBolt(*bolt.sourcePos, *bolt.collisionPos,
		                                     mechanics::Ballistica::STOP_SOLID);
		cone_.emplace(coneBolt, 8.0f, 90.0f, mechanics::Ballistica::STOP_SOLID);

		std::optional<mechanics::Ballistica> longestRay;
		for (const mechanics::Ballistica& ray : cone_->outerRays) {
			if (!longestRay.has_value() || ray.dist > longestRay->dist) {
				longestRay = ray;
			}
			// Java: MagicMissile RAINBOW_CONE recycle/reset(...) -- VFX.
		}
		// Java: the final MagicMissile.boltFromChar to
		// longestRay.path.get(longestRay.dist/2) -- VFX (the path index is
		// in range: path holds at least dist+1 cells).
		invokeCallback(callback, "CursedWand$ConeOfColors::FX");
	}

	bool effect(items::Item* origin, actors::Char* user,
	             const mechanics::Ballistica& bolt, bool positiveOnly) override {
		spd::ArrayList<actors::Char*> affectedChars;
		if (!cone_.has_value()) {
			actors::Char* const at = actors::Actor::findChar(
				collisionPosOf(bolt, "CursedWand$ConeOfColors"));
			if (at != nullptr) {
				// The cone may be null in cases like chaos elemental melee.
				affectedChars.add(at);
			} else {
				// Java dereferences the null cone here.
				spd::throwJavaException(
					"NullPointerException",
					"CursedWand$ConeOfColors::effect: cone is null and no "
					"char is at the collision cell");
			}
		} else {
			actors::Char* const caster =
				requireUser(user, "CursedWand$ConeOfColors");
			// Java iterates a HashSet (hash order, never reproducible across
			// JVMs); the compat HashSet is insertion-ordered and deterministic
			// (java_map.h's pinned decision), so the per-char RNG draws below
			// follow that order.
			for (const int32_t cell : cone_->cells) {
				if (cell == caster->pos) {
					continue;
				}
				actors::Char* const at = actors::Actor::findChar(cell);
				if (at != nullptr) {
					affectedChars.add(at);
				}
			}
		}

		tryForWandProc(actors::Actor::findChar(
			               collisionPosOf(bolt, "CursedWand$ConeOfColors")),
		               origin);

		for (actors::Char* const ch : affectedChars) {
			// Positive only does not harm allies.
			if (positiveOnly &&
			    ch->alignment == actors::Char::Alignment::ALLY) {
				continue;
			}
			const int dmg = Random::NormalIntRange(
				5 + Dungeon::scalingDepth(), 10 + Dungeon::scalingDepth() * 2);
			switch (Random::Int(5)) {
			case 0:
			default: {
				const spd::Ref<actors::buffs::Burning> burning =
					actors::buffs::Buff::affect<actors::buffs::Burning>(
						refOf(ch, "CursedWand$ConeOfColors"), kBurning);
				burning->reignite(*ch);
				ch->damage(dmg, *burning);
				// Java: ch.sprite.emitter().burst(...); -- VFX.
				break;
			}
			case 1:
				ch->damage(dmg, actors::Char::DamageSource(kFrost));
				if (ch->isAlive()) {
					actors::buffs::Buff::affect<actors::buffs::Frost>(
						refOf(ch, "CursedWand$ConeOfColors"), kFrost,
						actors::buffs::Frost::DURATION);
				}
				// Java: Splash.at(ch.sprite.center(), ...); -- VFX.
				break;
			case 2: {
				const spd::Ref<actors::buffs::Poison> poison =
					actors::buffs::Buff::affect<actors::buffs::Poison>(
						refOf(ch, "CursedWand$ConeOfColors"), kPoison);
				// Java: poison.set(4 + Dungeon.scalingDepth() / 2) --
				// INTEGER division, then widened to float.
				poison->set(static_cast<float>(
					4 + Dungeon::scalingDepth() / 2));
				ch->damage(dmg, *poison);
				// Java: ch.sprite.emitter().burst(...); -- VFX.
				break;
			}
			case 3: {
				const spd::Ref<actors::buffs::Ooze> ooze =
					actors::buffs::Buff::affect<actors::buffs::Ooze>(
						refOf(ch, "CursedWand$ConeOfColors"), kOoze);
				ooze->set(actors::buffs::Ooze::DURATION);
				ch->damage(dmg, *ooze);
				// Java: Splash.at(ch.sprite.center(), ...); -- VFX.
				break;
			}
			case 4:
				ch->damage(dmg, actors::Char::DamageSource(kElectricity));
				if (ch->isAlive()) {
					actors::buffs::Buff::affect<actors::buffs::Paralysis>(
						refOf(ch, "CursedWand$ConeOfColors"), kParalysis,
						actors::buffs::Paralysis::DURATION);
				}
				// Java: ch.sprite.emitter().burst(...); -- VFX.
				break;
			}

			if (sameAsHero(ch) && !ch->isAlive()) {
				if (sameAsHero(user) && origin != nullptr) {
					Badges::validateDeathFromFriendlyMagic();
					dungeonFail(origin->javaClassName());
					utils::GLog::n(messages::Messages::get(
						&kCursedWandClass, "ondeath", origin->name()));
				} else {
					Badges::validateDeathFromEnemyMagic();
					dungeonFail(user->javaClassName());
				}
			}
		}
		return true;
	}
};

// Java (:947-970).
class CursedWand::MassInvuln : public CursedWand::CursedEffect {
public:
	// Java (:950-952): callback.call(); // no vfx
	void FX(items::Item* origin, actors::Char* user,
	        const mechanics::Ballistica& bolt,
	        const spd::Ref<com::watabou::utils::Callback>& callback) override {
		(void)origin;
		(void)user;
		(void)bolt;
		invokeCallback(callback, "CursedWand$MassInvuln::FX");
	}

	bool effect(items::Item* origin, actors::Char* user,
	             const mechanics::Ballistica&, bool) override {
		(void)origin;
		(void)user;  // Only the Flare visual reads user.sprite in Java.
		// Java iterates a HashSet (unstable order); the port's compat set is
		// insertion-ordered and deterministic (Actor.h's documented pin).
		for (const spd::Ref<actors::Actor>& actor :
		     actors::Actor::chars()) {
			actors::Char* const ch = actor->asChar();
			if (ch == nullptr) {
				continue;  // Java's chars() only holds Chars.
			}
			actors::buffs::Buff::affect<actors::buffs::Invulnerability>(
				refOf(ch, "CursedWand$MassInvuln"), kInvulnerability, 10.0f);
			actors::buffs::Buff::affect<actors::buffs::Bless>(
				refOf(ch, "CursedWand$MassInvuln"), kBless,
				actors::buffs::Bless::DURATION);
		}
		// Java: new Flare(...).show(user.sprite, 3f); -- VFX.
		scenes::GameScene::flash(static_cast<int>(0x80FFFF40u));
		// Java: Sample.INSTANCE.play(Assets.Sounds.TELEPORT); -- audio.
		utils::GLog::p(
			messages::Messages::get(&kCursedWandClass, "mass_invuln"));
		return true;
	}
};

// Java (:972-995).
class CursedWand::Petrify : public CursedWand::CursedEffect {
public:
	bool valid(items::Item*, actors::Char* user, const mechanics::Ballistica&,
	            bool) override {
		return sameAsHero(user);
	}

	// Java (:979-982): callback.call(); // no vfx
	void FX(items::Item* origin, actors::Char* user,
	        const mechanics::Ballistica& bolt,
	        const spd::Ref<com::watabou::utils::Callback>& callback) override {
		(void)origin;
		(void)user;
		(void)bolt;
		invokeCallback(callback, "CursedWand$Petrify::FX");
	}

	bool effect(items::Item*, actors::Char* user,
	             const mechanics::Ballistica&, bool) override {
		actors::buffs::Buff::affect<actors::buffs::TimeStasis>(
			refOf(user, "CursedWand$Petrify"), kTimeStasis, 100.0f);
		// Java: Sample.INSTANCE.play(Assets.Sounds.TELEPORT); -- audio.
		// Java: user.sprite.emitter().burst(...); -- VFX.
		utils::GLog::w(messages::Messages::get(&kCursedWandClass, "petrify"));
		return true;
	}
};

// ---------------------------------------------------------------------------
// Very rare effects (:1025-1291)
// ---------------------------------------------------------------------------

// Java (:1025-1044).
class CursedWand::ForestFire : public CursedWand::CursedEffect {
public:
	bool effect(items::Item*, actors::Char*, const mechanics::Ballistica&,
	             bool positiveOnly) override {
		levels::Level& level = requireLevel("CursedWand$ForestFire");
		for (int i = 0; i < level.length(); i++) {
			seedBlobAt(i, 15, kRegrowth, "CursedWand$ForestFire");
		}
		// Java: new Flare(8, 32)...show(user.sprite, 2f); -- VFX.
		// Java: Sample.INSTANCE.play(Assets.Sounds.TELEPORT); -- audio.
		utils::GLog::p(messages::Messages::get(&kCursedWandClass, "grass"));
		// Only grass, no fire, if positive only.
		if (!positiveOnly) {
			utils::GLog::w(
				messages::Messages::get(&kCursedWandClass, "fire"));
			do {
				seedBlobAt(level.randomDestination(nullptr), 10, kFire,
				           "CursedWand$ForestFire");
			} while (Random::Int(5) != 0);
		}
		return true;
	}
};

// Java (:1046-1091).
class CursedWand::SpawnGoldenMimic : public CursedWand::CursedEffect {
public:
	bool effect(items::Item*, actors::Char*,
	             const mechanics::Ballistica& bolt, bool positiveOnly) override {
		levels::Level& level = requireLevel("CursedWand$SpawnGoldenMimic");
		const int cell = collisionPosOf(bolt, "CursedWand$SpawnGoldenMimic");
		actors::Char* const ch = actors::Actor::findChar(cell);
		int spawnCell = cell;
		if (ch != nullptr) {
			spd::ArrayList<int32_t> candidates;
			for (const int32_t offset : PathFinder::NEIGHBOURS8) {
				const int candidate = cell + offset;
				requireCell(level, candidate, "CursedWand$SpawnGoldenMimic");
				if (level.passable[static_cast<size_t>(candidate)] != 0 &&
				    actors::Actor::findChar(candidate) == nullptr) {
					candidates.add(candidate);
				}
			}
			if (!candidates.isEmpty()) {
				spawnCell = *Random::element(candidates.vec());
			} else {
				return false;
			}
		}

		// Java: Mimic mimic = Mimic.spawnAt(spawnCell, GoldenMimic.class,
		//                                  false);
		const spd::Ref<actors::mobs::Mimic> mimic =
			actors::mobs::Mimic::spawnAt(spawnCell, kGoldenMimicName, false,
			                            {});
		mimic->stopHiding();
		mimic->alignment = actors::Char::Alignment::ENEMY;
		// play vfx/sfx manually as mimic isn't in the scene yet
		watabou::noosa::Sample::instance().play(Assets::Sounds::MIMIC, 1.0f,
		                                       0.85f);
		watabou::noosa::particles::Emitter* const emitter =
			effects::CellEmitter::get(mimic->pos);
		if (emitter != nullptr) {
			emitter->burst(effects::Speck::factory(effects::Speck::STAR), 10);
		}
		if (mimic->items_.has_value()) {
			mimic->items_->clear();
		}
		addMobToScene(mimic, "CursedWand$SpawnGoldenMimic");

		// mimic is enthralled, but also contains no extra reward, if
		// positive only
		if (positiveOnly) {
			actors::buffs::Buff::affect<
				items::scrolls::exotic::ScrollOfSirensSong::Enthralled>(
				mimic, kEnthralled);
		} else {
			spd::Ref<items::Item> reward;
			items::Generator::Category const categories[4] = {
				items::Generator::Category::WEAPON,
				items::Generator::Category::ARMOR,
				items::Generator::Category::RING,
				items::Generator::Category::WAND,
			};
			do {
				reward = items::Generator::randomUsingDefaults(
					Random::oneOf(categories, static_cast<size_t>(4)));
			} while (reward->level() < 1);
			if (mimic->items_.has_value()) {
				mimic->items_->add(reward);
			}
		}

		level.occupyCell(*mimic);

		return true;
	}
};

// Java (:1093-1139).
class CursedWand::AbortRetryFail : public CursedWand::CursedEffect {
public:
	bool effect(items::Item*, actors::Char*, const mechanics::Ballistica&,
	             bool) override {
		// Java: try { Dungeon.saveAll(); ... } catch (IOException e) { ... }
		// Dungeon::saveAll is a loud stub, so the language check and the
		// self-destruct WndOptions are unreachable.
		Dungeon::saveAll();
		// Unreachable: saveAll() refuses. Java returns false after showing
		// the window (or on a failed save).
		return false;
	}
};

// Java (:1141-1187).
class CursedWand::RandomTransmogrify : public CursedWand::CursedEffect {
public:
	bool valid(items::Item* origin, actors::Char* user,
	            const mechanics::Ballistica&, bool positiveOnly) override {
		if (positiveOnly) {
			return true;
		}
		if (origin == nullptr || origin->unique || !sameAsHero(user)) {
			return false;
		}
		// Java: Dungeon.hero.belongings.contains(origin) -- a null hero is
		// its NPE.
		return requireHero("CursedWand$RandomTransmogrify")
			->belongings.contains(origin);
	}

	bool effect(items::Item* origin, actors::Char* user,
	             const mechanics::Ballistica&, bool positiveOnly) override {
		// Triggers the metamorph effect if positive only.
		if (positiveOnly) {
			scenes::GameScene::show(
				spd::makeRef<windows::WndMetamorphChoose>());
			return true;
		}

		if (origin == nullptr || !sameAsHero(user)) {
			return false;
		}
		const spd::Ref<actors::hero::Hero>& hero =
			requireHero("CursedWand$RandomTransmogrify");
		if (!hero->belongings.contains(origin)) {
			return false;
		}
		// Java's local `origin` is a strong reference; hold the shared owner
		// (when there is one) so the unequip/detach below cannot leave the raw
		// pointer dangling for the later `origin instanceof Wand`.
		const spd::Ref<items::Item> originPin =
			origin->weak_from_this().lock();
		if (origin->isEquipped(hero.get()) &&
		    origin->isInstanceOf(kEquipableItem)) {
			origin->cursed = false;
			static_cast<items::EquipableItem*>(origin)->doUnequip(hero.get(),
			                                                      false);
		} else {
			origin->detach(&hero->belongings.backpack);
		}
		const Generator::Category choices[] = {
			Generator::Category::WEAPON, Generator::Category::ARMOR,
			Generator::Category::RING, Generator::Category::ARTIFACT};
		// Java: Item result; do { result = Generator.randomUsingDefaults(
		//     Random.oneOf(...)); } while (result.cursed);
		spd::Ref<items::Item> transmuted;
		do {
			transmuted =
				Generator::randomUsingDefaults(Random::oneOf(choices, 4));
			if (transmuted == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"CursedWand$RandomTransmogrify: Generator returned null");
			}
		} while (transmuted->cursed);
		if (transmuted->isUpgradable()) {
			transmuted->upgrade();
		}
		transmuted->cursed = transmuted->cursedKnown = true;
		if (origin->isInstanceOf(kWand)) {
			utils::GLog::w(messages::Messages::get(&kCursedWandClass,
			                                     "transmogrify_wand"));
		} else {
			utils::GLog::w(messages::Messages::get(&kCursedWandClass,
			                                     "transmogrify_other"));
		}
		// Java: Dungeon.level.drop(result, user.pos).sprite.drop();
		levels::Level& level = requireLevel("CursedWand$RandomTransmogrify");
		actors::Char* const caster =
			requireUser(user, "CursedWand$RandomTransmogrify");
		const spd::Ref<items::Heap> heap =
			level.drop(transmuted, caster->pos);
		if (heap != nullptr && heap->sprite != nullptr) {
			heap->sprite->drop();
		}
		return true;
	}
};

// Java (:1189-1209).
class CursedWand::HeroShapeShift : public CursedWand::CursedEffect {
public:
	bool valid(items::Item*, actors::Char* user,
	            const mechanics::Ballistica& bolt, bool) override {
		return isHero(user) ||
		       isHero(actors::Actor::findChar(
			       collisionPosOf(bolt, "CursedWand$HeroShapeShift::valid")));
	}

	bool effect(items::Item*, actors::Char* user,
	             const mechanics::Ballistica& bolt, bool) override {
		if (isHero(user)) {
			actors::buffs::Buff::affect<actors::buffs::HeroDisguise>(
				refOf(user, "CursedWand$HeroShapeShift"), kHeroDisguise,
				actors::buffs::HeroDisguise::DURATION);
			utils::GLog::w(
				messages::Messages::get(&kCursedWandClass, "disguise"));
			return true;
		}
		actors::Char* const ch = actors::Actor::findChar(
			collisionPosOf(bolt, "CursedWand$HeroShapeShift"));
		if (isHero(ch)) {
			actors::buffs::Buff::affect<actors::buffs::HeroDisguise>(
				refOf(ch, "CursedWand$HeroShapeShift"), kHeroDisguise,
				actors::buffs::HeroDisguise::DURATION);
			utils::GLog::w(
				messages::Messages::get(&kCursedWandClass, "disguise"));
			return true;
		}
		return false;
	}
};

// Java (:1211-1225).
class CursedWand::SuperNova : public CursedWand::CursedEffect {
public:
	bool effect(items::Item*, actors::Char*,
	             const mechanics::Ballistica& bolt, bool positiveOnly) override {
		const spd::Ref<actors::buffs::SuperNovaTracker> nova =
			actors::buffs::Buff::append<actors::buffs::SuperNovaTracker>(
				requireHero("CursedWand$SuperNova"), kSuperNovaTracker);
		nova->pos = collisionPosOf(bolt, "CursedWand$SuperNova");
		nova->harmsAllies = !positiveOnly;
		if (positiveOnly) {
			utils::GLog::p(
				messages::Messages::get(&kCursedWandClass, "supernova_positive"));
		} else {
			utils::GLog::w(
				messages::Messages::get(&kCursedWandClass, "supernova"));
		}
		return true;
	}
};

// Java (:1227-1271).
class CursedWand::SinkHole : public CursedWand::CursedEffect {
public:
	bool valid(items::Item*, actors::Char*, const mechanics::Ballistica&,
	            bool) override {
		// Cannot happen on floors where chasms aren't allowed.
		if (Dungeon::bossLevel() || Dungeon::depth > 25 || Dungeon::branch != 0) {
			return false;
		}
		return true;
	}

	// Java (:1239-1241): callback.call(); // no vfx
	void FX(items::Item* origin, actors::Char* user,
	        const mechanics::Ballistica& bolt,
	        const spd::Ref<com::watabou::utils::Callback>& callback) override {
		(void)origin;
		(void)user;
		(void)bolt;
		invokeCallback(callback, "CursedWand$SinkHole::FX");
	}

	bool effect(items::Item*, actors::Char* user,
	             const mechanics::Ballistica&, bool positiveOnly) override {
		levels::Level& level = requireLevel("CursedWand$SinkHole");
		actors::Char* const caster = requireUser(user, "CursedWand$SinkHole");
		spd::game::com::watabou::utils::BoolArray passable =
			BArray::not_(level.solid);
		BArray::or_(passable, level.passable, passable);
		PathFinder::buildDistanceMap(caster->pos, passable, 5);
		spd::ArrayList<int32_t> positions;
		for (int i = 0; i < static_cast<int>(PathFinder::distance.size());
		     i++) {
			if (PathFinder::distance[static_cast<size_t>(i)] < INT32_MAX) {
				requireCell(level, i, "CursedWand$SinkHole");
				if (level.solid[static_cast<size_t>(i)] == 0 ||
				    level.passable[static_cast<size_t>(i)] != 0) {
					// Java: CellEmitter.floor(i).burst(...); -- VFX.
					positions.add(i);
				}
			}
		}
		const spd::Ref<levels::traps::PitfallTrap::DelayedPit> pit =
			actors::buffs::Buff::append<levels::traps::PitfallTrap::DelayedPit>(
				requireHero("CursedWand$SinkHole"), kDelayedPit, 1.0f);
		pit->depth = Dungeon::depth;
		pit->branch = Dungeon::branch;
		pit->setPositions(positions);

		// The effect does not harm the hero/allies if positive only.
		if (positiveOnly) {
			pit->ignoreAllies = true;
			utils::GLog::p(
				messages::Messages::get(&kCursedWandClass, "sinkhole_positive"));
		} else {
			utils::GLog::w(
				messages::Messages::get(&kCursedWandClass, "sinkhole"));
		}
		return true;
	}
};

// Java (:1273-1291).
class CursedWand::GravityChaos : public CursedWand::CursedEffect {
public:
	// Java (:1276-1278): callback.call(); // no vfx
	void FX(items::Item* origin, actors::Char* user,
	        const mechanics::Ballistica& bolt,
	        const spd::Ref<com::watabou::utils::Callback>& callback) override {
		(void)origin;
		(void)user;
		(void)bolt;
		invokeCallback(callback, "CursedWand$GravityChaos::FX");
	}

	bool effect(items::Item*, actors::Char* user,
	             const mechanics::Ballistica&, bool positiveOnly) override {
		actors::buffs::Buff::append<actors::buffs::GravityChaosTracker>(
			refOf(user, "CursedWand$GravityChaos"), kGravityChaosTracker)
			->positiveOnly = positiveOnly;
		// Java: Sample.INSTANCE.play(Assets.Sounds.TELEPORT); -- audio.
		if (positiveOnly) {
			utils::GLog::p(
				messages::Messages::get(&kCursedWandClass, "gravity_positive"));
		} else {
			utils::GLog::w(
				messages::Messages::get(&kCursedWandClass, "gravity"));
		}
		return true;
	}
};

// ---------------------------------------------------------------------------
// The effect tables and the random/randomValid helpers (:164-190, :196-218,
// :414-436, :665-687, :1001-1023)
// ---------------------------------------------------------------------------

namespace {

std::vector<spd::Ref<CursedWand::CursedEffect>>& commonEffects() {
	keepEffectClassesLinked();
	// Java's static block order (:197-206).
	static std::vector<spd::Ref<CursedWand::CursedEffect>> list = {
		spd::makeRef<CursedWand::BurnAndFreeze>(),
		spd::makeRef<CursedWand::SpawnRegrowth>(),
		spd::makeRef<CursedWand::RandomTeleport>(),
		spd::makeRef<CursedWand::RandomGas>(),
		spd::makeRef<CursedWand::RandomAreaEffect>(),
		spd::makeRef<CursedWand::Bubbles>(),
		spd::makeRef<CursedWand::RandomWand>(),
		spd::makeRef<CursedWand::SelfOoze>(),
	};
	return list;
}

std::vector<spd::Ref<CursedWand::CursedEffect>>& uncommonEffects() {
	keepEffectClassesLinked();
	static std::vector<spd::Ref<CursedWand::CursedEffect>> list = {
		spd::makeRef<CursedWand::RandomPlant>(),
		spd::makeRef<CursedWand::HealthTransfer>(),
		spd::makeRef<CursedWand::Explosion>(),
		spd::makeRef<CursedWand::LightningBolt>(),
		spd::makeRef<CursedWand::Geyser>(),
		spd::makeRef<CursedWand::SummonSheep>(),
		spd::makeRef<CursedWand::Levitate>(),
		spd::makeRef<CursedWand::Alarm>(),
	};
	return list;
}

std::vector<spd::Ref<CursedWand::CursedEffect>>& rareEffects() {
	keepEffectClassesLinked();
	static std::vector<spd::Ref<CursedWand::CursedEffect>> list = {
		spd::makeRef<CursedWand::SheepPolymorph>(),
		spd::makeRef<CursedWand::CurseEquipment>(),
		spd::makeRef<CursedWand::InterFloorTeleport>(),
		spd::makeRef<CursedWand::SummonMonsters>(),
		spd::makeRef<CursedWand::FireBall>(),
		spd::makeRef<CursedWand::ConeOfColors>(),
		spd::makeRef<CursedWand::MassInvuln>(),
		spd::makeRef<CursedWand::Petrify>(),
	};
	return list;
}

std::vector<spd::Ref<CursedWand::CursedEffect>>& veryRareEffects() {
	keepEffectClassesLinked();
	static std::vector<spd::Ref<CursedWand::CursedEffect>> list = {
		spd::makeRef<CursedWand::ForestFire>(),
		spd::makeRef<CursedWand::SpawnGoldenMimic>(),
		spd::makeRef<CursedWand::AbortRetryFail>(),
		spd::makeRef<CursedWand::RandomTransmogrify>(),
		spd::makeRef<CursedWand::HeroShapeShift>(),
		spd::makeRef<CursedWand::SuperNova>(),
		spd::makeRef<CursedWand::SinkHole>(),
		spd::makeRef<CursedWand::GravityChaos>(),
	};
	return list;
}

// Java's int category switch shared by randomEffect()/randomValidEffect().
int rollCategory() {
	return Random::chances(kEffectCatChances);
}

}  // namespace

// Java (:208-210).
CursedWand::CursedEffect& CursedWand::randomCommonEffect() {
	return **Random::element(commonEffects());
}

// Java (:212-218).
CursedWand::CursedEffect& CursedWand::randomValidCommonEffect(
	items::Item* origin, actors::Char* user, const mechanics::Ballistica& bolt,
	bool positiveOnly) {
	CursedWand::CursedEffect* effect = nullptr;
	do {
		effect = &**Random::element(commonEffects());
	} while (!effect->valid(origin, user, bolt, positiveOnly));
	return *effect;
}

// Java (:426-428).
CursedWand::CursedEffect& CursedWand::randomUncommonEffect() {
	return **Random::element(uncommonEffects());
}

// Java (:430-436).
CursedWand::CursedEffect& CursedWand::randomValidUncommonEffect(
	items::Item* origin, actors::Char* user, const mechanics::Ballistica& bolt,
	bool positiveOnly) {
	CursedWand::CursedEffect* effect = nullptr;
	do {
		effect = &**Random::element(uncommonEffects());
	} while (!effect->valid(origin, user, bolt, positiveOnly));
	return *effect;
}

// Java (:677-679).
CursedWand::CursedEffect& CursedWand::randomRareEffect() {
	return **Random::element(rareEffects());
}

// Java (:681-687).
CursedWand::CursedEffect& CursedWand::randomValidRareEffect(
	items::Item* origin, actors::Char* user, const mechanics::Ballistica& bolt,
	bool positiveOnly) {
	CursedWand::CursedEffect* effect = nullptr;
	do {
		effect = &**Random::element(rareEffects());
	} while (!effect->valid(origin, user, bolt, positiveOnly));
	return *effect;
}

// Java (:1013-1015).
CursedWand::CursedEffect& CursedWand::randomVeryRareEffect() {
	return **Random::element(veryRareEffects());
}

// Java (:1017-1023).
CursedWand::CursedEffect& CursedWand::randomValidVeryRareEffect(
	items::Item* origin, actors::Char* user, const mechanics::Ballistica& bolt,
	bool positiveOnly) {
	CursedWand::CursedEffect* effect = nullptr;
	do {
		effect = &**Random::element(veryRareEffects());
	} while (!effect->valid(origin, user, bolt, positiveOnly));
	return *effect;
}

// Java (:166-177).
CursedWand::CursedEffect& CursedWand::randomEffect() {
	switch (rollCategory()) {
	case 0:
	default:
		return randomCommonEffect();
	case 1:
		return randomUncommonEffect();
	case 2:
		return randomRareEffect();
	case 3:
		return randomVeryRareEffect();
	}
}

// Java (:179-190).
CursedWand::CursedEffect& CursedWand::randomValidEffect(
	items::Item* origin, actors::Char* user, const mechanics::Ballistica& bolt,
	bool positiveOnly) {
	switch (rollCategory()) {
	case 0:
	default:
		return randomValidCommonEffect(origin, user, bolt, positiveOnly);
	case 1:
		return randomValidUncommonEffect(origin, user, bolt, positiveOnly);
	case 2:
		return randomValidRareEffect(origin, user, bolt, positiveOnly);
	case 3:
		return randomValidVeryRareEffect(origin, user, bolt, positiveOnly);
	}
}

// ---------------------------------------------------------------------------
// cursedZap (:122-134)
// ---------------------------------------------------------------------------

void CursedWand::cursedZap(
	items::Item* origin, actors::Char* user, const mechanics::Ballistica& bolt,
	const spd::Ref<com::watabou::utils::Callback>& afterZap) {
	// Java's `user == Dungeon.hero && Random.Float() < chance` short-circuits:
	// when the user is not the hero no draw happens (and both-null counts as
	// equal, like Java).
	const bool positiveOnly =
		sameAsHero(user) &&
		Random::Float() < trinkets::WondrousResin::positiveCurseEffectChance();

	CursedEffect& effect = randomValidEffect(origin, user, bolt, positiveOnly);

	// Java's anonymous Callback: effect.effect(...) then afterZap.call().
	class ZapCallback : public com::watabou::utils::Callback {
	public:
		ZapCallback(CursedEffect& effect, items::Item* origin,
		            actors::Char* user, const mechanics::Ballistica& bolt,
		            bool positiveOnly,
		            const spd::Ref<com::watabou::utils::Callback>& afterZap)
			: effect_(effect),
			  origin_(origin),
			  user_(user),
			  bolt_(bolt),
			  positiveOnly_(positiveOnly),
			  afterZap_(afterZap) {}

		void call() override {
			effect_.effect(origin_, user_, bolt_, positiveOnly_);
			invokeCallback(afterZap_, "CursedWand::cursedZap");
		}

	private:
		CursedEffect& effect_;
		items::Item* origin_;
		actors::Char* user_;
		mechanics::Ballistica bolt_;
		bool positiveOnly_;
		spd::Ref<com::watabou::utils::Callback> afterZap_;
	};

	effect.FX(origin, user, bolt,
	          spd::makeRef<ZapCallback>(effect, origin, user, bolt,
	                                    positiveOnly, afterZap));
}

}  // namespace wands
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
