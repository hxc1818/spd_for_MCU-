// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.wands.
// CursedWand (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/wands/
//   CursedWand.java (1293 lines): the helper class holding every cursed-wand
//   zapping effect.
//
// WHAT THIS IS
//   * cursedZap() (:122-134): the positive-only roll
//     (user == Dungeon.hero && Random.Float() < WondrousResin chance, with
//     Java's exact short-circuit -- when user and hero are both null the draw
//     DOES happen), the random valid effect selection, then FX -> effect ->
//     afterZap. The port runs the callback synchronously: every FX here is
//     either visual-only or (ConeOfColors) pure computation, so Java's
//     animation delay has no game state behind it.
//   * tryForWandProc() (:136-140): the target != hero + origin-is-Wand gate
//     around Wand.wandProc (which is itself still a loud stub in this build).
//   * CursedEffect (:144-161): valid() defaults true, FX() defaults to the
//     magic-missile visual, effect() is abstract.
//   * the four category tables and their 60/30/9/1 chances (:164-190),
//     COMMON/UNCOMMON/RARE/VERY_RARE (:196-218, :414-436, :665-687,
//     :1001-1023) and every random/randomValid helper. The tables keep
//     Java's shared singleton instances (RandomWand.wand and
//     ConeOfColors.cone are mutable state that persists between casts,
//     exactly as in Java).
//   * all 32 nested effect classes (:220-1291), each with its exact RNG
//     draw order.
//
// PORTED IN FULL (only visual/audio statements omitted):
//   BurnAndFreeze, SpawnRegrowth, RandomTeleport, RandomGas,
//   RandomAreaEffect, Bubbles, SelfOoze, Explosion, Geyser, SummonSheep,
//   Levitate, Alarm, CurseEquipment, SummonMonsters, FireBall, MassInvuln,
//   Petrify, ForestFire, HeroShapeShift, SuperNova, SinkHole, GravityChaos.
//
// PORTED UP TO A LOUD REFUSAL (the refusal names the missing piece):
//   * RandomWand -- the generator draw, the upgrade and levelKnown
//     bookkeeping are real, and onZap(bolt) now reaches the chosen wand's own
//     effect (each wand documents its remaining stubs).
//   * RandomPlant -- Level::plant() is not ported (Level.h); the seed is
//     drawn from the Generator FIRST (Java evaluates the argument before the
//     call), then the refusal.
//   * HealthTransfer / LightningBolt / ConeOfColors -- the hero-death tail
//     calls Dungeon.fail(), which has no port; Badges is ported and runs.
//   * InterFloorTeleport -- the weighted depth draw is real, then
//     Level::beforeTransition() (a loud stub) refuses; the InterlevelScene
//     switch is UI.
//   * SpawnGoldenMimic -- the mimic candidate scan (including its
//     Random.element draw) is real, then Mimic.spawnAt(pos, Class, boolean,
//     Item...) refuses: that exact overload is PRIVATE in Mimic.h, and the
//     public overloads all pass useDecks=true, a different RNG stream.
//   * AbortRetryFail -- Dungeon::saveAll() is a loud stub; the language check
//     and the self-destruct window are unreachable.
//   * RandomTransmogrify -- the positive-only branch shows the unported
//     WndMetamorphChoose; the other branch transmogrifies for real up to
//     Dungeon.level.drop() (a loud stub in Level).
//
// UI/FX: MagicMissile, Lightning, CellEmitter/Speck bursts, Splash,
// SpellSprite.show, Flare, GameScene windows and Sample audio are skipped as
// documented no-ops (no RNG, no game state) except the windows, which refuse
// loudly. CharSprite calls are refused only when a sprite actually exists
// (the headless sprite is null).
//
// -fno-rtti SEAMS (see Item.h / Char.h): `origin instanceof Wand` is
// Item::isInstanceOf(Wand's name); `ch instanceof Hero` is Char::asHero();
// `ch instanceof Piranha` is an exact-name test over Piranha and its only
// subclass PhantomPiranha (FishingSpear's convention). `ch instanceof NPC`
// has no seam at all (Char declares no isInstanceOf and NPC subclasses do not
// chain their Messages classes into it), so SheepPolymorph refuses loudly for
// any NEUTRAL char -- the only case where NPC-ness changes Java's answer --
// instead of guessing (HANDOVER's known hazard #2).
//
// NOT A BUNDLABLE: CursedWand and its nested effects are plain helper
// classes, so this file has no SPD_REGISTER_CLASS and no save keys.
#pragma once

#include <cstdint>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/watabou/utils/Callback.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {
class Char;
}  // namespace actors

namespace items {

class Item;

namespace wands {

// Java: public class CursedWand (:120). Not a Bundlable, not an Item: a
// container for statics and nested effect classes.
class CursedWand {
public:
	// Java (:144-161): public static abstract class CursedEffect.
	class CursedEffect;

	// The 32 nested effect classes, declaration order per category. They are
	// defined out of line in CursedWand.cpp (a nested class may be completed
	// there; docs/HANDOVER.md's nested-class rule).
	//
	// Common (:220-408).
	class BurnAndFreeze;
	class SpawnRegrowth;
	class RandomTeleport;
	class RandomGas;
	class RandomAreaEffect;
	class Bubbles;
	class RandomWand;
	class SelfOoze;
	// Uncommon (:438-659).
	class RandomPlant;
	class HealthTransfer;
	class Explosion;
	class LightningBolt;
	class Geyser;
	class SummonSheep;
	class Levitate;
	class Alarm;
	// Rare (:689-995).
	class SheepPolymorph;
	class CurseEquipment;
	class InterFloorTeleport;
	class SummonMonsters;
	class FireBall;
	class ConeOfColors;
	class MassInvuln;
	class Petrify;
	// Very rare (:1025-1291).
	class ForestFire;
	class SpawnGoldenMimic;
	class AbortRetryFail;
	class RandomTransmogrify;
	class HeroShapeShift;
	class SuperNova;
	class SinkHole;
	class GravityChaos;

	// Java (:122-134). origin and user are nullable in Java, exactly as here.
	static void cursedZap(
		items::Item* origin, actors::Char* user,
		const mechanics::Ballistica& bolt,
		const spd::Ref<com::watabou::utils::Callback>& afterZap);

	// Java (:136-140).
	static void tryForWandProc(actors::Char* target, items::Item* origin);

	// Java (:166-190).
	static CursedEffect& randomEffect();
	static CursedEffect& randomValidEffect(
		items::Item* origin, actors::Char* user,
		const mechanics::Ballistica& bolt, bool positiveOnly);

	// Java (:208-218).
	static CursedEffect& randomCommonEffect();
	static CursedEffect& randomValidCommonEffect(
		items::Item* origin, actors::Char* user,
		const mechanics::Ballistica& bolt, bool positiveOnly);

	// Java (:426-436).
	static CursedEffect& randomUncommonEffect();
	static CursedEffect& randomValidUncommonEffect(
		items::Item* origin, actors::Char* user,
		const mechanics::Ballistica& bolt, bool positiveOnly);

	// Java (:677-687).
	static CursedEffect& randomRareEffect();
	static CursedEffect& randomValidRareEffect(
		items::Item* origin, actors::Char* user,
		const mechanics::Ballistica& bolt, bool positiveOnly);

	// Java (:1013-1023).
	static CursedEffect& randomVeryRareEffect();
	static CursedEffect& randomValidVeryRareEffect(
		items::Item* origin, actors::Char* user,
		const mechanics::Ballistica& bolt, bool positiveOnly);

	// Java (:144-161). The base effect.
	class CursedEffect {
	public:
		virtual ~CursedEffect() = default;

		// Java: public boolean valid(Item origin, Char user, Ballistica bolt,
		// boolean positiveOnly) -- true by default.
		virtual bool valid(items::Item* origin, actors::Char* user,
		                   const mechanics::Ballistica& bolt,
		                   bool positiveOnly);

		// Java: public void FX(...). The magic-missile visual is unported;
		// the callback (which runs effect() then afterZap) is invoked
		// synchronously.
		virtual void FX(
			items::Item* origin, actors::Char* user,
			const mechanics::Ballistica& bolt,
			const spd::Ref<com::watabou::utils::Callback>& callback);

		// Java: public abstract boolean effect(...)
		virtual bool effect(items::Item* origin, actors::Char* user,
		                    const mechanics::Ballistica& bolt,
		                    bool positiveOnly) = 0;
	};
};

}  // namespace wands
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
