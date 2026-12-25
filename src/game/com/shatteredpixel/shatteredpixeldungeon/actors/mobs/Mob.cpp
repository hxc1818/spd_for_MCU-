// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob
// (SPN v4.0.3). See Mob.h for the scope, the seams and the stub policy.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"

#include <algorithm>
#include <cfloat>
#include <climits>
#include <cmath>
#include <cstring>
#include <limits>
#include <map>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AscensionChallenge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ChampionEnemy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Corruption.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/GreaterHaste.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hunger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MonkEnergy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Preparation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/SwarmIntelTracker.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/cleric/PowerOfMany.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Stasis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Wraith.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/DirectableAlly.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Surprise.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Wound.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ShadowParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindofMisc.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/MasterThievesArmband.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/TalismanOfForesight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/ExoticPotion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfWealth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ExoticScroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/ExoticCrystals.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/ShardOfOblivion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Lucky.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Bestiary.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/AcidicSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/AfterImageSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/AlbinoSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/BanditSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/BatSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/BeeSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/BlacksmithSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/BruteSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CausticSlimeSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CrabSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CrystalGuardianSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CrystalSpireSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CrystalWispSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/DM100Sprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/DM200Sprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/DM201Sprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/DM300Sprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/EarthGuardianSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ElementalSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/EyeSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/FetidRatSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/FistSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/FungalCoreSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/FungalSentrySprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/FungalSpinnerSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GhostSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GhoulSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GnollExileSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GnollGeomancerSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GnollGuardSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GnollSapperSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GnollSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GnollTricksterSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GolemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GooSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GreatCrabSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GuardSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GuardianSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/HermitCrabSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ImpSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/KingSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/LarvaSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/LotusSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MimicSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MirrorSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MonkSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/NecroSkeletonSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/NecromancerSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/PhantomPiranhaSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/PiranhaSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/PrismaticSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/PylonSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/RatKingSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/RatSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/RipperSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/RotHeartSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/RotLasherSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ScorpioSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SeniorSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SentrySprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ShamanSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SheepSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ShieldedSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ShopkeeperSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SkeletonSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SlimeSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SnakeSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpawnerSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpectralNecromancerSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpinnerSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/StatueSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SuccubusSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SwarmSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/TenguSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ThiefSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/TormentedSpiritSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/VaultBossElementalSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/VaultMirrorSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/VaultTokenDoorSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/WandmakerSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/WardSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/WarlockSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/WraithSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/YogSprite.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/noosa/tweeners/AlphaTweener.h"
#include "game/com/watabou/utils/GameMath.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/PointF.h"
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
using spd::game::com::watabou::utils::PointF;
using spd::game::com::watabou::utils::Random;

namespace {

// ---------------------------------------------------------------------------
// Save keys (:154-167), verbatim.
// ---------------------------------------------------------------------------
const char* const STATE = "state";
const char* const SEEN = "seen";
const char* const TARGET = "target";
const char* const MAX_LVL = "max_lvl";
const char* const ENEMY_ID = "enemy_id";
const char* const SWARM_TIME = "swarm_time";
const char* const USING_STEALTH = "using_stealth";
const char* const INVEST_TURNS = "invest_turns";
const char* const WANDER_POSITIONS = "wander_positions";
const char* const WANDER_POS_IDX = "wander_pos_idx";

// ---------------------------------------------------------------------------
// Dotted Java class names. -fno-rtti has no typeid/instanceof: a class test
// is the exact dotted name (Buff.h's rule). EXACT matching means a subclass
// answers only if it is ported with its own name check -- every class named
// here is unported, so no instance can exist at all today, and a future port
// must revisit the check it satisfies (see each use).
// ---------------------------------------------------------------------------
const char* const kAmok =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Amok";
const char* const kAllyBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AllyBuff";
const char* const kCharm =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Charm";
const char* const kDread =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Dread";
const char* const kTerror =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror";
const char* const kSleep =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Sleep";
const char* const kSoulMark =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.SoulMark";
// The two weapons defenseProc() plays HIT_STRONG late for (Mob.java:856-857).
const char* const kSpiritArrow =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon."
	"SpiritBow$SpiritArrow";
const char* const kDart =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
	"Dart";
const char* const kAdrenaline =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Adrenaline";
const char* const kAggression =
	"com.shatteredpixel.shatteredpixeldungeon.items.stones."
	"StoneOfAggression$Aggression";
const char* const kFeintConfusion =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist."
	"Feint$AfterImage$FeintConfusion";
const char* const kPowerBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"PowerOfMany$PowerBuff";
const char* const kIlluminated =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"GuidingLight$Illuminated";
const char* const kAscensionChallenge =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AscensionChallenge";
const char* const kMindVision =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MindVision";
const char* const kTimeFreeze =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TimekeepersHourglass$timeFreeze";
const char* const kTimeBubble =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle$TimeBubble";
const char* const kShadowAlly =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.rogue."
	"ShadowClone$ShadowAlly";
const char* const kDirectableAlly =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.DirectableAlly";

// --- the death/loot batch's class names -------------------------------------
const char* const kWraith =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Wraith";
// The Chasm.class token: die() halves EXP for a chasm death (Mob.java:1025).
const char* const kChasm =
	"com.shatteredpixel.shatteredpixeldungeon.levels.features.Chasm";
const char* const kTrapHazardAssistTracker =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.Trap$"
	"HazardAssistTracker";
const char* const kMasterThievesArmbandStolenTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"MasterThievesArmband$StolenTracker";
const char* const kLuckyLuckProc =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Lucky$LuckProc";
const char* const kLethalHasteCooldown =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"LethalHasteCooldown";
const char* const kLethalMomentumTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"LethalMomentumTracker";
const char* const kGreaterHaste =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.GreaterHaste";
const char* const kCorruptionName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Corruption";
const char* const kWealth =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfWealth$Wealth";
const char* const kBountyHunterTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"BountyHunterTracker";
const char* const kPreparation =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Preparation";
// destroy()'s hero tail: the vault level's manual ring IDing (:1004) and the
// Monk energy gain (:1015-1017).
const char* const kVaultLevel =
	"com.shatteredpixel.shatteredpixeldungeon.levels.VaultLevel";
const char* const kRingName =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring";
const char* const kMonkEnergyName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy";

// Java: Sleep.SWS = 1.5f (Sleep.java:31) -- a plain constant, so the Sleep
// branch of add() is exact even though Sleep itself is unported.
constexpr float kSleepSWS = 1.5f;

// ---------------------------------------------------------------------------
// Loud refusal for a dependency that has no port yet (same policy as the
// registry's unportedClass()).
// ---------------------------------------------------------------------------
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Messages.get(this, ...) resolves through the runtime class chain. The
// fixed Object -> Actor -> Char -> Mob chain is the shared tail for every Mob:
// Mob::description() prepends javaClassName(), and "died"/"rage" are defined
// only on actors.mobs.mob (no mob subclass overrides them), so the fixed chain
// is exact for those keys. TalismanOfForesight.CharAwareness.class, the stealth
// notice marker (Mob.java:1662, :1714).
const char* const kCharAwarenessName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TalismanOfForesight$CharAwareness";

const messages::MessageClass* mobMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                 nullptr};
	static const messages::MessageClass kActorClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObjectClass};
	static const messages::MessageClass kCharClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Char", &kActorClass};
	static const messages::MessageClass kMobClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob", &kCharClass};
	return &kMobClass;
}

// Java: Actor.chars().contains(ch) -- object identity, over the scheduler's
// Char set. charPos() is irrelevant here, so compare the asChar() identity.
bool charsContains(Char* ch) {
	if (ch == nullptr) return false;
	for (const spd::Ref<Actor>& a : Actor::chars()) {
		if (a->asChar() == ch) return true;
	}
	return false;
}

// Resolve an actor id to a Char exactly like Java's `(Char)Actor.findById(id)`:
// a missing actor is null, a non-Char actor is a ClassCastException, which the
// port refuses loudly.
Char* charById(int32_t id) {
	const spd::Ref<Actor> a = Actor::findById(id);
	if (a == nullptr) return nullptr;
	Char* const c = a->asChar();
	if (c == nullptr) {
		spd::throwJavaException(
			"ClassCastException",
			"actor id %d is not a Char (Java's (Char) cast would throw)", id);
	}
	return c;
}

// PathFinder.distance[n] with the port's documented out-of-range policy
// (PathFinder.h's distAt): Java indexes unchecked and throws beyond the map;
// the port reads "no such cell" as Integer.MAX_VALUE.
int32_t pathDistanceAt(int32_t n) {
	if (n < 0 || static_cast<size_t>(n) >= PathFinder::distance.size()) {
		return INT_MAX;
	}
	return PathFinder::distance[static_cast<size_t>(n)];
}

// spd::Math::round is floor(x+0.5) like Java, but casting NaN/Infinity to int
// is UB in C++; Java returns 0 / MIN / MAX. Mob.onAdd can feed it NaN when HT
// is 0 (0/0 float division), so handle that exactly.
int32_t javaRoundFloat(float v) {
	if (std::isnan(v)) return 0;
	if (v >= 2147483647.0f) return INT_MAX;
	if (v <= -2147483648.0f) return INT_MIN;
	return spd::Math::round(v);
}

}  // namespace

// Java: private static ArrayList<Mob> heldAllies = new ArrayList<>(); (:1732)
spd::ArrayList<spd::Ref<Mob>> Mob::heldAllies;

// ---------------------------------------------------------------------------
// Construction (:113-143).
// ---------------------------------------------------------------------------

Mob::Mob() : timeSeenAt(FLT_MAX) {
	// Java's instance initializer: { actPriority = MOB_PRIO;
	//                                alignment = Alignment.ENEMY; }
	actPriority_ = MOB_PRIO;
	alignment = Alignment::ENEMY;

	// The per-instance AiState objects (Java inner classes capture `this`).
	SLEEPING = spd::makeRef<Sleeping>(*this);
	HUNTING = spd::makeRef<Hunting>(*this);
	INVESTIGATING = spd::makeRef<Investigating>(*this);
	WANDERING = spd::makeRef<Wandering>(*this);
	FLEEING = spd::makeRef<Fleeing>(*this);
	PASSIVE = spd::makeRef<Passive>(*this);
	state = SLEEPING;
}

// The Mob-typed Ref the level containers need. Java's GC always had one; the
// port's ownership contract (construct through spd::makeRef/the registry)
// guarantees it, and an unmanaged instance refuses loudly.
spd::Ref<Mob> Mob::selfRef() {
	if (weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Mob::selfRef(): this Mob (%s) has no shared owner; construct it "
			"with spd::makeRef or the class registry",
			javaClassName());
	}
	return std::static_pointer_cast<Mob>(shared_from_this());
}

// Java's `sprite` field, base-qualified: Mob::sprite() hides it.
actors::sprites::CharSprite* Mob::spriteField() const {
	return static_cast<const Char&>(*this).sprite;
}

// ---------------------------------------------------------------------------
// onAdd (:144-152).
// ---------------------------------------------------------------------------

// Java:
//   if (firstAdded) {
//       float percent = HP / (float) HT;
//       HT = Math.round(HT * AscensionChallenge.statModifier(this));
//       HP = Math.round(HT * percent);
//       firstAdded = false;
//   }
//
// AscensionChallenge::statModifier is the real port: 1 when there is no hero
// or the hero does not carry AscensionChallenge (AscensionChallenge.java:
// 105-108), otherwise the modifiers-map value (which has its own loud
// Ratmogrify seam).
void Mob::onAdd() {
	if (!firstAdded) return;

	const float percent = static_cast<float>(HP) / static_cast<float>(HT);
	HT = javaRoundFloat(static_cast<float>(HT) *
	                    buffs::AscensionChallenge::statModifier(*this));
	HP = javaRoundFloat(static_cast<float>(HT) * percent);
	firstAdded = false;
}

// ---------------------------------------------------------------------------
// Save (:154-256).
// ---------------------------------------------------------------------------

// Java: storeInBundle (:169-205), Java's keys verbatim.
void Mob::storeInBundle(spd::Bundle& bundle) const {
	Char::storeInBundle(bundle);

	if (state == SLEEPING) {
		bundle.putString(STATE, Sleeping::TAG);
	} else if (state == WANDERING) {
		bundle.putString(STATE, Wandering::TAG);
	} else if (state == INVESTIGATING) {
		bundle.putString(STATE, Investigating::TAG);
	} else if (state == HUNTING) {
		bundle.putString(STATE, Hunting::TAG);
	} else if (state == FLEEING) {
		bundle.putString(STATE, Fleeing::TAG);
	} else if (state == PASSIVE) {
		bundle.putString(STATE, Passive::TAG);
	}
	bundle.putBool(SEEN, enemySeen);
	bundle.putInt(TARGET, target);
	bundle.putInt(MAX_LVL, maxLvl);

	if (enemy != nullptr) {
		bundle.putInt(ENEMY_ID, enemy->id());
	}

	bundle.putFloat(SWARM_TIME, timeSeenAt);

	bundle.putBool(USING_STEALTH, usingStealthGamePlay);
	if (usingStealthGamePlay) {
		bundle.putInt(INVEST_TURNS, investigatingTurns);
		if (wanderPositions.has_value()) {
			// Bundle's int[] adapter is std::vector<int>; int32_t may differ
			// from int on some targets, so convert element-wise.
			const std::vector<int> cells(wanderPositions->begin(),
			                             wanderPositions->end());
			bundle.putIntArray(WANDER_POSITIONS, cells);
			bundle.putInt(WANDER_POS_IDX, wanderPosIdx);
		}
	}
}

// Java: restoreFromBundle (:207-251), in Java's exact order -- the stealth
// restore happens BEFORE the state tag, because activateSteathGameplayBehaviour
// swaps the state objects and then the tag picks the (possibly new) one.
void Mob::restoreFromBundle(spd::Bundle& bundle) {
	Char::restoreFromBundle(bundle);

	if (bundle.getBoolean(USING_STEALTH)) {
		activateSteathGameplayBehaviour();

		investigatingTurns = bundle.getInt(INVEST_TURNS);
		if (bundle.contains(WANDER_POSITIONS)) {
			const std::vector<int> cells = bundle.getIntArray(WANDER_POSITIONS);
			wanderPositions =
				std::vector<int32_t>(cells.begin(), cells.end());
			wanderPosIdx = bundle.getInt(WANDER_POS_IDX);
		}
	}

	const std::string stateTag = bundle.getString(STATE);
	if (stateTag == Sleeping::TAG) {
		state = SLEEPING;
	} else if (stateTag == Wandering::TAG) {
		state = WANDERING;
	} else if (stateTag == Investigating::TAG) {
		state = INVESTIGATING;
	} else if (stateTag == Hunting::TAG) {
		state = HUNTING;
	} else if (stateTag == Fleeing::TAG) {
		state = FLEEING;
	} else if (stateTag == Passive::TAG) {
		state = PASSIVE;
	}

	enemySeen = bundle.getBoolean(SEEN);
	target = bundle.getInt(TARGET);
	maxLvl = bundle.getInt(MAX_LVL);
	if (bundle.contains(ENEMY_ID)) {
		enemyID = bundle.getInt(ENEMY_ID);
	}
	timeSeenAt = bundle.getFloat(SWARM_TIME);

	// no need to actually save this, must be false
	firstAdded = false;
}

// Java: public void restoreEnemy() (:253-256)
void Mob::restoreEnemy() {
	if (enemyID != -1 && enemy == nullptr) {
		enemy = charById(enemyID);
	}
}

// ---------------------------------------------------------------------------
// Sprite (:258-260).
// ---------------------------------------------------------------------------

namespace {

// Java's Reflection.newInstance( spriteClass ) needs the Class object; the
// C++ port has no RTTI, so the exact dotted binary name carried by
// Mob::spriteClass is matched against a registry of the ported sprite
// classes. The simple name (after the last '.') is unique because every
// entry lives in one Java package.
const char* simpleClassName(const char* dottedName) {
	if (dottedName == nullptr) return "";
	const char* simple = dottedName;
	for (const char* p = dottedName; *p != '\0'; ++p) {
		if (*p == '.') simple = p + 1;
	}
	return simple;
}

using SpriteFactory = spd::Ref<actors::sprites::CharSprite> (*)();

template <class T>
spd::Ref<actors::sprites::CharSprite> createSprite() {
	return spd::makeRef<T>();
}

struct SpriteEntry {
	const char* simpleName;
	SpriteFactory create;
};

// One entry per C++ sprite class a mob's spriteClass can name (the Java
// nested classes keep their '$' spelling). The abstract Java bases
// (CrystalGuardianSprite/CrystalSpireSprite/CrystalWispSprite) stay out: their
// spriteClass value is only a pre-changeForm placeholder, so sprite() keeps
// the loud refusal for them - exactly Reflection.newInstance's outcome.
const SpriteEntry kSpriteRegistry[] = {
	{"AcidicSprite", &createSprite<actors::sprites::AcidicSprite>},
	{"AlbinoSprite", &createSprite<actors::sprites::AlbinoSprite>},
	{"BanditSprite", &createSprite<actors::sprites::BanditSprite>},
	{"BatSprite", &createSprite<actors::sprites::BatSprite>},
	{"BeeSprite", &createSprite<actors::sprites::BeeSprite>},
	{"BlacksmithSprite", &createSprite<actors::sprites::BlacksmithSprite>},
	{"BruteSprite", &createSprite<actors::sprites::BruteSprite>},
	{"CausticSlimeSprite",
	 &createSprite<actors::sprites::CausticSlimeSprite>},
	{"CrabSprite", &createSprite<actors::sprites::CrabSprite>},
	// CrystalGuardianSprite itself is abstract (pure texOffset()), like Java;
	// only the nested variants can be instantiated.
	{"CrystalGuardianSprite$Blue",
	 &createSprite<actors::sprites::CrystalGuardianSprite::Blue>},
	{"CrystalGuardianSprite$Green",
	 &createSprite<actors::sprites::CrystalGuardianSprite::Green>},
	{"CrystalGuardianSprite$Red",
	 &createSprite<actors::sprites::CrystalGuardianSprite::Red>},
	{"CrystalSpireSprite$Blue",
	 &createSprite<actors::sprites::CrystalSpireSprite::Blue>},
	{"CrystalSpireSprite$Green",
	 &createSprite<actors::sprites::CrystalSpireSprite::Green>},
	{"CrystalSpireSprite$Red",
	 &createSprite<actors::sprites::CrystalSpireSprite::Red>},
	{"CrystalWispSprite$Blue",
	 &createSprite<actors::sprites::CrystalWispSprite::Blue>},
	{"CrystalWispSprite$Green",
	 &createSprite<actors::sprites::CrystalWispSprite::Green>},
	{"CrystalWispSprite$Red",
	 &createSprite<actors::sprites::CrystalWispSprite::Red>},
	{"DM100Sprite", &createSprite<actors::sprites::DM100Sprite>},
	{"DM100Sprite$Vault", &createSprite<actors::sprites::DM100Sprite::Vault>},
	{"DM200Sprite", &createSprite<actors::sprites::DM200Sprite>},
	{"DM200Sprite$Vault", &createSprite<actors::sprites::DM200Sprite::Vault>},
	{"DM201Sprite", &createSprite<actors::sprites::DM201Sprite>},
	{"DM300Sprite", &createSprite<actors::sprites::DM300Sprite>},
	{"EarthGuardianSprite",
	 &createSprite<actors::sprites::EarthGuardianSprite>},
	{"ElementalSprite$Fire",
	 &createSprite<actors::sprites::ElementalSprite::Fire>},
	{"ElementalSprite$NewbornFire",
	 &createSprite<actors::sprites::ElementalSprite::NewbornFire>},
	{"ElementalSprite$Frost",
	 &createSprite<actors::sprites::ElementalSprite::Frost>},
	{"ElementalSprite$Shock",
	 &createSprite<actors::sprites::ElementalSprite::Shock>},
	{"ElementalSprite$Chaos",
	 &createSprite<actors::sprites::ElementalSprite::Chaos>},
	{"EyeSprite", &createSprite<actors::sprites::EyeSprite>},
	{"Feint$AfterImage$AfterImageSprite",
	 &createSprite<actors::sprites::AfterImageSprite>},
	{"FetidRatSprite", &createSprite<actors::sprites::FetidRatSprite>},
	{"FistSprite$Burning", &createSprite<actors::sprites::FistSprite::Burning>},
	{"FistSprite$Soiled", &createSprite<actors::sprites::FistSprite::Soiled>},
	{"FistSprite$Rotting", &createSprite<actors::sprites::FistSprite::Rotting>},
	{"FistSprite$Rusted", &createSprite<actors::sprites::FistSprite::Rusted>},
	{"FistSprite$Bright", &createSprite<actors::sprites::FistSprite::Bright>},
	{"FistSprite$Dark", &createSprite<actors::sprites::FistSprite::Dark>},
	{"FungalCoreSprite", &createSprite<actors::sprites::FungalCoreSprite>},
	{"FungalSentrySprite", &createSprite<actors::sprites::FungalSentrySprite>},
	{"FungalSpinnerSprite",
	 &createSprite<actors::sprites::FungalSpinnerSprite>},
	{"GhostSprite", &createSprite<actors::sprites::GhostSprite>},
	{"GhoulSprite", &createSprite<actors::sprites::GhoulSprite>},
	{"GnollExileSprite", &createSprite<actors::sprites::GnollExileSprite>},
	{"GnollGeomancerSprite",
	 &createSprite<actors::sprites::GnollGeomancerSprite>},
	{"GnollGuardSprite", &createSprite<actors::sprites::GnollGuardSprite>},
	{"GnollSapperSprite", &createSprite<actors::sprites::GnollSapperSprite>},
	{"GnollSprite", &createSprite<actors::sprites::GnollSprite>},
	{"GnollTricksterSprite",
	 &createSprite<actors::sprites::GnollTricksterSprite>},
	{"GolemSprite", &createSprite<actors::sprites::GolemSprite>},
	{"GooSprite", &createSprite<actors::sprites::GooSprite>},
	{"GreatCrabSprite", &createSprite<actors::sprites::GreatCrabSprite>},
	{"GuardSprite", &createSprite<actors::sprites::GuardSprite>},
	{"GuardianSprite", &createSprite<actors::sprites::GuardianSprite>},
	{"HermitCrabSprite", &createSprite<actors::sprites::HermitCrabSprite>},
	{"ImpSprite", &createSprite<actors::sprites::ImpSprite>},
	{"KingSprite", &createSprite<actors::sprites::KingSprite>},
	{"LarvaSprite", &createSprite<actors::sprites::LarvaSprite>},
	{"LotusSprite", &createSprite<actors::sprites::LotusSprite>},
	{"MimicSprite", &createSprite<actors::sprites::MimicSprite>},
	{"MimicSprite$Golden", &createSprite<actors::sprites::MimicSprite::Golden>},
	{"MimicSprite$Crystal", &createSprite<actors::sprites::MimicSprite::Crystal>},
	{"MimicSprite$Ebony", &createSprite<actors::sprites::MimicSprite::Ebony>},
	{"MirrorSprite", &createSprite<actors::sprites::MirrorSprite>},
	{"MonkSprite", &createSprite<actors::sprites::MonkSprite>},
	{"Necromancer$NecroSkeleton$NecroSkeletonSprite",
	 &createSprite<actors::sprites::NecroSkeletonSprite>},
	{"NecromancerSprite", &createSprite<actors::sprites::NecromancerSprite>},
	{"PhantomPiranhaSprite",
	 &createSprite<actors::sprites::PhantomPiranhaSprite>},
	{"PiranhaSprite", &createSprite<actors::sprites::PiranhaSprite>},
	{"PrismaticSprite", &createSprite<actors::sprites::PrismaticSprite>},
	{"PylonSprite", &createSprite<actors::sprites::PylonSprite>},
	{"RatKingSprite", &createSprite<actors::sprites::RatKingSprite>},
	{"RatSprite", &createSprite<actors::sprites::RatSprite>},
	{"RipperSprite", &createSprite<actors::sprites::RipperSprite>},
	{"RotHeartSprite", &createSprite<actors::sprites::RotHeartSprite>},
	{"RotLasherSprite", &createSprite<actors::sprites::RotLasherSprite>},
	{"ScorpioSprite", &createSprite<actors::sprites::ScorpioSprite>},
	{"SeniorSprite", &createSprite<actors::sprites::SeniorSprite>},
	{"SentrySprite$Red", &createSprite<actors::sprites::SentrySprite::Red>},
	{"SentrySprite$VaultScan",
	 &createSprite<actors::sprites::SentrySprite::VaultScan>},
	{"SentrySprite$VaultLaser",
	 &createSprite<actors::sprites::SentrySprite::VaultLaser>},
	{"ShamanSprite$Red", &createSprite<actors::sprites::ShamanSprite::Red>},
	{"ShamanSprite$Blue", &createSprite<actors::sprites::ShamanSprite::Blue>},
	{"ShamanSprite$Purple",
	 &createSprite<actors::sprites::ShamanSprite::Purple>},
	{"ShamanSprite$Vault", &createSprite<actors::sprites::ShamanSprite::Vault>},
	{"SheepSprite", &createSprite<actors::sprites::SheepSprite>},
	{"ShieldedSprite", &createSprite<actors::sprites::ShieldedSprite>},
	{"ShopkeeperSprite", &createSprite<actors::sprites::ShopkeeperSprite>},
	{"SkeletonSprite", &createSprite<actors::sprites::SkeletonSprite>},
	{"SkeletonSprite$Vault",
	 &createSprite<actors::sprites::SkeletonSprite::Vault>},
	{"SlimeSprite", &createSprite<actors::sprites::SlimeSprite>},
	{"SnakeSprite", &createSprite<actors::sprites::SnakeSprite>},
	{"SpawnerSprite", &createSprite<actors::sprites::SpawnerSprite>},
	{"SpectralNecromancerSprite",
	 &createSprite<actors::sprites::SpectralNecromancerSprite>},
	{"SpinnerSprite", &createSprite<actors::sprites::SpinnerSprite>},
	{"StatueSprite", &createSprite<actors::sprites::StatueSprite>},
	{"SuccubusSprite", &createSprite<actors::sprites::SuccubusSprite>},
	{"SwarmSprite", &createSprite<actors::sprites::SwarmSprite>},
	{"TenguSprite", &createSprite<actors::sprites::TenguSprite>},
	{"ThiefSprite", &createSprite<actors::sprites::ThiefSprite>},
	{"TormentedSpiritSprite",
	 &createSprite<actors::sprites::TormentedSpiritSprite>},
	{"VaultBossElementalSprite",
	 &createSprite<actors::sprites::VaultBossElementalSprite>},
	{"VaultMirrorSprite", &createSprite<actors::sprites::VaultMirrorSprite>},
	{"VaultTokenDoorSprite",
	 &createSprite<actors::sprites::VaultTokenDoorSprite>},
	{"WandmakerSprite", &createSprite<actors::sprites::WandmakerSprite>},
	{"WardSprite", &createSprite<actors::sprites::WardSprite>},
	{"WarlockSprite", &createSprite<actors::sprites::WarlockSprite>},
	{"WraithSprite", &createSprite<actors::sprites::WraithSprite>},
	{"YogSprite", &createSprite<actors::sprites::YogSprite>},
};

// Sprite ownership seam. Java's GameScene.addMobSprite() puts the instance in
// the `mobs` group, which owns it. The C++ GameScene owns its mob sprites
// itself (GameScene::mobSprites_) and links them visually, so Char::sprite
// stays null there. Callers outside the scene still need an instance behind a
// raw CharSprite*; this pool keeps one per mob for the mob's lifetime, keyed by
// the mob object so repeated sprite() calls return the same instance. The Mob
// destructor erases the entry (and clears the sprite's back-pointer), so the
// pool never holds a sprite whose mob is gone.
//
// The map is deliberately never destroyed: a Mob can be destroyed during
// static teardown (Dungeon::level and Actor's static sets still hold Refs), and
// a function-local static would already be gone by then. The allocation is
// process-lifetime and reachable from this static pointer, so it is not a leak
// report. The process reclaims it at exit.
std::map<const Mob*, spd::Ref<actors::sprites::CharSprite>>& spritePool() {
	static std::map<const Mob*, spd::Ref<actors::sprites::CharSprite>>* pool =
	    new std::map<const Mob*, spd::Ref<actors::sprites::CharSprite>>();
	return *pool;
}

// Java: CharSprite movementShadow; AlphaTweener shadowFade; (Mob.java:729-730)
// -- package-private fields of the Mob. The port keeps them in a side table
// keyed by the mob instead of data members: adding members would change Mob's
// layout, which every mob subclass TU is compiled against. ~Mob() erases the
// entry (and detaches the fade from its group), so no entry outlives its mob.
// The table itself is process-lifetime and leaked, like spritePool().
struct StealthShadow {
	spd::Ref<actors::sprites::CharSprite> shadow;
	spd::Ref<watabou::noosa::tweeners::AlphaTweener> fade;
};

std::map<const Mob*, StealthShadow>& stealthShadowState() {
	static std::map<const Mob*, StealthShadow>* table =
	    new std::map<const Mob*, StealthShadow>();
	return *table;
}

}  // namespace

// Releases this mob's pooled sprite: see spritePool(). A sprite handed out
// earlier can still be owned by a caller (BossHealthBar, a scene); clearing its
// Char back-pointer keeps it usable without pointing at the destroyed mob.
Mob::~Mob() {
	// Java's GC kept the shadow fade alive together with the Mob it captured;
	// the port erases it from its group first so its non-owning Mob* can never
	// be read after this destructor (see ShadowFadeTweener in this file), then
	// releases the side-table entry (stealthShadowState()).
	std::map<const Mob*, StealthShadow>& shadows = stealthShadowState();
	const auto shadow = shadows.find(this);
	if (shadow != shadows.end()) {
		if (shadow->second.fade != nullptr &&
		    shadow->second.fade->parent != nullptr) {
			shadow->second.fade->parent->erase(shadow->second.fade.get());
		}
		shadows.erase(shadow);
	}

	std::map<const Mob*, spd::Ref<actors::sprites::CharSprite>>& pool =
	    spritePool();
	const auto entry = pool.find(this);
	if (entry == pool.end()) {
		return;
	}
	// The pooled sprite is alive here (the pool owns it): if it was linked to
	// this mob, cut the raw back-pointer before the mob goes away.
	if (entry->second != nullptr && entry->second->ch == this) {
		entry->second->ch = nullptr;
	}
	pool.erase(entry);
}

// Java: public CharSprite sprite() { return Reflection.newInstance(
//     spriteClass); } (Mob.java:258-260).
actors::sprites::CharSprite* Mob::sprite() {
	// Java has ONE sprite field. When the scene linked this mob's sprite, return
	// it instead of creating a second instance (Char::sprite is that field).
	if (spriteField() != nullptr) {
		return spriteField();
	}

	std::map<const Mob*, spd::Ref<actors::sprites::CharSprite>>& pool =
	    spritePool();
	const auto existing = pool.find(this);
	if (existing != pool.end()) {
		return existing->second.get();
	}

	spd::Ref<actors::sprites::CharSprite> created = newSprite();
	if (created != nullptr) {
		pool.emplace(this, created);
		return created.get();
	}

	const char* const name = simpleClassName(spriteClass);
	unportedMethod("Mob::sprite()", name[0] != '\0'
	                                    ? spriteClass
	                                    : "(spriteClass is null)");
}

// Port-only: the live session sprites, one per mob that called sprite().
int Mob::sessionSpriteCount() {
	return static_cast<int>(spritePool().size());
}

// Port-only: the factory half of sprite(), shared with callers that own their
// instance. Returns null when the dotted spriteClass has no C++ sprite.
spd::Ref<actors::sprites::CharSprite> Mob::newSprite() {
	const char* const name = simpleClassName(spriteClass);
	for (const SpriteEntry& entry : kSpriteRegistry) {
		if (std::strcmp(entry.simpleName, name) == 0) {
			return entry.create();
		}
	}
	return nullptr;
}

// ---------------------------------------------------------------------------
// FOV access.
// ---------------------------------------------------------------------------

// Java indexes fieldOfView directly in the AI, which NPEs/AIOOBEs on a null or
// stale array. The port refuses loudly instead of reading out of bounds.
bool Mob::fovAt(int pos) const {
	if (!Dungeon::level ||
	    fieldOfView.size() != static_cast<size_t>(Dungeon::level->length())) {
		spd::throwJavaException(
			"NullPointerException",
			"fieldOfView is null or stale for %s (Java NPE'd/AIOOBE'd)",
			javaClassName());
	}
	if (pos < 0 || static_cast<size_t>(pos) >= fieldOfView.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"fieldOfView[%d] outside the %d-cell level", pos,
			static_cast<int>(fieldOfView.size()));
	}
	return fieldOfView[static_cast<size_t>(pos)] != 0;
}

// Dungeon.level for direct dereferences. Java throws NullPointerException; the
// port has no null Ref dereference.
levels::Level& Mob::requireLevel() {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "Mob: Dungeon.level is null");
	}
	return *Dungeon::level;
}

// ---------------------------------------------------------------------------
// The turn (:262-344).
// ---------------------------------------------------------------------------

// Java: protected boolean act() (:262-313).
bool Mob::act() {
	Char::act();

	bool justAlerted = alerted;
	alerted = false;

	if (justAlerted) {
		if (spriteField() != nullptr) {
			// Java: sprite.showAlert(); (Mob.java:271)
			spriteField()->showAlert();
		}
	} else {
		if (spriteField() != nullptr) {
			// Java: sprite.hideAlert(); sprite.hideLost();
			//       sprite.hideInvestigate(); (Mob.java:273-275)
			spriteField()->hideAlert();
			spriteField()->hideLost();
			spriteField()->hideInvestigate();
		}
	}

	if (paralysed > 0) {
		enemySeen = false;
		processSwarmIntel(false);
		spend(TICK);
		return true;
	}

	if (buff(kTerror) != nullptr || buff(kDread) != nullptr) {
		state = FLEEING;
	}

	enemy = chooseEnemy();

	const bool enemyInFOV = enemy != nullptr && enemy->isAlive() &&
	                        fovAt(enemy->pos) && enemy->invisible <= 0;

	// prevents action, but still updates enemy seen status
	if (buff(kFeintConfusion) != nullptr) {
		enemySeen = enemyInFOV;
		spend(TICK);
		return true;
	}

	const spd::Ref<AiState> curState = state;
	if (state == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "Mob::act(): state is null");
	}
	const bool result = state->act(enemyInFOV, justAlerted);

	// if we just swapped into hunting, this gets processed again
	processSwarmIntel(enemyInFOV && state == curState);

	// for updating hero FOV
	if (buff(kPowerBuff) != nullptr) {
		// Java (:307-310):
		//   Dungeon.level.updateFieldOfView( this, fieldOfView );
		//   GameScene.updateFog(pos, viewDistance+(int)Math.ceil(speed()));
		requireLevel().updateFieldOfView(*this, fieldOfView);
		scenes::GameScene::updateFog(
			pos, viewDistance + static_cast<int>(std::ceil(speed())));
	}

	return result;
}

// Java: protected void processSwarmIntel(boolean enemyInFOV) (:317-339).
void Mob::processSwarmIntel(bool enemyInFOV) {
	if (alignment == Alignment::ENEMY && state == HUNTING &&
	    Dungeon::isChallenged(Challenges::SWARM_INTELLIGENCE) &&
	    enemyInFOV && enemy != nullptr &&
	    enemy->alignment == Alignment::ALLY) {

		if (timeSeenAt >= Actor::now()) {
			timeSeenAt = Actor::now() - 1.0f;  // starts at 2
		}

		const int range = swarmAlertRange();
		if (!Dungeon::level) {
			spd::throwJavaException("NullPointerException",
				"Mob::processSwarmIntel(): Dungeon.level is null");
		}
		for (const spd::Ref<Mob>& mob : Dungeon::level->mobs) {
			if (mob->alignment == Alignment::ENEMY && mob->paralysed <= 0 &&
			    Dungeon::level->distance(pos, mob->pos) <= range &&
			    mob->state != mob->HUNTING) {
				mob->beckon(enemy->pos);
			}
		}
		// Java: Buff.affect( Dungeon.hero, SwarmIntelTracker.class );
		// A null Dungeon.hero is Java's NPE at Buff.affect; the port's
		// Buff::affect throws the same NullPointerException.
		buffs::Buff::affect<buffs::SwarmIntelTracker>(
			Dungeon::hero,
			"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
			"SwarmIntelTracker");
	} else {
		timeSeenAt = FLT_MAX;
	}
}

// Java: public int swarmAlertRange() (:341-344)
//   int range = 2*(int)Math.max(now() - timeSeenAt, 0);
//   return (int)GameMath.gate(0, range, 12);
int Mob::swarmAlertRange() {
	const float elapsed = Actor::now() - timeSeenAt;
	const int32_t cast = spd::Math::toInt(spd::Math::max(elapsed, 0.0f));
	// Java int arithmetic wraps; C++ signed overflow is UB.
	const int32_t range =
		static_cast<int32_t>(static_cast<uint32_t>(2) *
		                     static_cast<uint32_t>(cast));
	return spd::Math::toInt(GameMath::gate(0.0f, static_cast<float>(range),
	                                      12.0f));
}

// Java: @Override public void fixTime(float decrement) (:346-352).
// C++ SHADOW of the non-virtual Actor::fixTime(float) -- see Mob.h.
void Mob::fixTime(float decrement) {
	if (swarmAlertRange() > 0) {
		timeSeenAt -= decrement;
	}
	Actor::fixTime(decrement);
}

// ---------------------------------------------------------------------------
// Targeting (:357-524).
// ---------------------------------------------------------------------------

// Java: protected Char chooseEnemy() (:357-524).
//
// DEVIATION (documented, same class as Actor.h's HashSet note): Java collects
// candidates in a HashSet<Char> and iterates it in identity-hash order. The
// compat HashSet iterates in INSERTION order, so the port is deterministic
// where Java was not; ties in the selection loop are resolved by that order.
// The selection rules themselves (including Java's `&&`/`||` precedence bug in
// the last else-if, reproduced with explicit parentheses) are verbatim.
Char* Mob::chooseEnemy() {
	// Dread/Terror force the source as the enemy.
	if (const spd::Ref<buffs::Buff> dread = buff(kDread); dread != nullptr) {
		Char* const source = charById(dread->buffObject());
		if (source != nullptr) return source;
	}
	if (const spd::Ref<buffs::Buff> terror = buff(kTerror); terror != nullptr) {
		Char* const source = charById(terror->buffObject());
		if (source != nullptr) return source;
	}

	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
			"Mob::chooseEnemy(): Dungeon.level is null");
	}
	levels::Level& level = *Dungeon::level;

	// if we are an alert enemy, auto-hunt a target that is affected by
	// aggression, even another enemy
	if ((alignment == Alignment::ENEMY || buff(kAmok) != nullptr) &&
	    state != PASSIVE && state != SLEEPING) {
		if (enemy != nullptr && enemy->buff(kAggression) != nullptr) {
			state = HUNTING;
			return enemy;
		}
		for (const spd::Ref<Actor>& a : Actor::chars()) {
			Char* const ch = a->asChar();
			SPD_ASSERT(ch != nullptr, "Mob::chooseEnemy: chars() held a non-Char");
			if (ch != this && fovAt(ch->pos) &&
			    ch->buff(kAggression) != nullptr) {
				state = HUNTING;
				return ch;
			}
		}
	}

	// find a new enemy if..
	bool newEnemy = false;
	// we have no enemy, or the current one is dead/missing
	if (enemy == nullptr || !enemy->isAlive() || !charsContains(enemy) ||
	    state == WANDERING) {
		newEnemy = true;
		// We are amoked and current enemy is the hero
	} else if (buff(kAmok) != nullptr && enemy == Dungeon::heroChar()) {
		newEnemy = true;
		// We are charmed and current enemy is what charmed us
	} else if (const spd::Ref<buffs::Buff> charm = buff(kCharm);
	           charm != nullptr && charm->buffObject() == enemy->id()) {
		newEnemy = true;
	}

	// additionally, if we are an ally, find a new enemy if...
	if (!newEnemy && alignment == Alignment::ALLY) {
		// current enemy is also an ally
		if (enemy->alignment == Alignment::ALLY) {
			newEnemy = true;
			// current enemy is invulnerable
		} else if (enemy->isInvulnerable(javaClassName())) {
			newEnemy = true;
		}
	}

	if (!newEnemy) {
		return enemy;
	}

	spd::HashSet<Char*> enemies;

	// if we are amoked...
	const spd::Ref<buffs::Buff> amok = buff(kAmok);
	if (amok != nullptr) {
		// try to find an enemy mob to attack first.
		for (const spd::Ref<Mob>& mob : level.mobs) {
			if (mob->alignment == Alignment::ENEMY && mob.get() != this &&
			    fovAt(mob->pos) && mob->invisible <= 0) {
				enemies.add(mob.get());
			}
		}
		if (enemies.isEmpty()) {
			// try to find ally mobs to attack second.
			for (const spd::Ref<Mob>& mob : level.mobs) {
				if (mob->alignment == Alignment::ALLY && mob.get() != this &&
				    fovAt(mob->pos) && mob->invisible <= 0) {
					enemies.add(mob.get());
				}
			}
			if (enemies.isEmpty()) {
				// try to find the hero third
				Char* const hero = Dungeon::heroChar();
				// Headless: no hero -> no candidate (Java would NPE here).
				if (hero != nullptr && fovAt(hero->pos) &&
				    hero->invisible <= 0) {
					enemies.add(hero);
				}
			}
		}

		// if we are an ally...
	} else if (alignment == Alignment::ALLY) {
		// look for hostile mobs to attack
		for (const spd::Ref<Mob>& mob : level.mobs) {
			if (mob->alignment == Alignment::ENEMY && fovAt(mob->pos) &&
			    mob->invisible <= 0 &&
			    !mob->isInvulnerable(javaClassName())) {
				// do not target passive mobs
				// intelligent allies also don't target mobs which are
				// wandering or asleep
				if (mob->state != mob->PASSIVE &&
				    (!intelligentAlly ||
				     (mob->state != mob->SLEEPING &&
				      mob->state != mob->WANDERING))) {
					enemies.add(mob.get());
				}
			}
		}

		// if we are an enemy...
	} else if (alignment == Alignment::ENEMY) {
		// look for ally mobs to attack
		for (const spd::Ref<Mob>& mob : level.mobs) {
			if (mob->alignment == Alignment::ALLY && fovAt(mob->pos) &&
			    mob->invisible <= 0) {
				enemies.add(mob.get());
			}
		}

		// and look for the hero -- headless: absent when there is no hero.
		Char* const hero = Dungeon::heroChar();
		if (hero != nullptr && fovAt(hero->pos) && hero->invisible <= 0) {
			enemies.add(hero);
		}
	}

	// do not target anything that's charming us
	if (const spd::Ref<buffs::Buff> charm = buff(kCharm); charm != nullptr) {
		Char* const source = charById(charm->buffObject());
		if (source != nullptr && enemies.contains(source) &&
		    enemies.size() > 1) {
			enemies.remove(source);
		}
	}

	// neutral characters in particular do not choose enemies.
	if (enemies.isEmpty()) {
		return nullptr;
	}

	// go after the closest potential enemy, preferring enemies that can be
	// reached/attacked, and the hero if two are equidistant
	PathFinder::buildDistanceMap(
		pos, Dungeon::findPassable(*this, level.passable, fieldOfView, true));
	Char* closest = nullptr;
	int closestDist = INT_MAX;

	for (Char* curr : enemies) {
		int currDist = INT_MAX;
		// we aren't trying to move into the target, just toward them
		for (int i : PathFinder::NEIGHBOURS8) {
			const int32_t d = pathDistanceAt(curr->pos + i);
			if (d < currDist) currDist = d;
		}
		if (closest == nullptr) {
			closest = curr;
			closestDist = currDist;
		} else if (canAttack(closest) && !canAttack(curr)) {
			continue;
		} else if ((canAttack(curr) && !canAttack(closest)) ||
		           (currDist < closestDist)) {
			closest = curr;
		} else if ((curr == Dungeon::heroChar() &&
		            currDist == closestDist) ||
		           (canAttack(curr) && canAttack(closest))) {
			// Java's precedence: (curr == hero && equal dist) || (both
			// attackable), reproduced exactly.
			closest = curr;
		}
	}
	// if we were going to target the hero, but an afterimage exists, target
	// that instead. Feint.AfterImage is unported, so no instance can exist;
	// a future port must restore this loop.

	return closest;
}

// Java: @Override public boolean add(Buff buff) (:526-540)
bool Mob::add(const spd::Ref<buffs::Buff>& buff) {
	if (Char::add(buff)) {
		if (buff->isInstanceOf(kAmok) || buff->isInstanceOf(kAllyBuff)) {
			state = HUNTING;
		} else if (buff->isInstanceOf(kTerror) ||
		           buff->isInstanceOf(kDread)) {
			state = FLEEING;
		} else if (buff->isInstanceOf(kSleep)) {
			state = SLEEPING;
			postpone(kSleepSWS);
		}
		return true;
	}
	return false;
}

// Java: @Override public boolean remove(Buff buff) (:542-557)
bool Mob::remove(const spd::Ref<buffs::Buff>& buff) {
	if (Char::remove(buff)) {
		if (state == FLEEING &&
		    ((buff->isInstanceOf(kTerror) && this->buff(kDread) == nullptr) ||
		     (buff->isInstanceOf(kDread) && this->buff(kTerror) == nullptr))) {
			if (enemySeen) {
				if (spriteField() != nullptr) {
					// Java: sprite.showStatus(CharSprite.WARNING,
					//     Messages.get(this, "rage")); (Mob.java:548)
					spriteField()->showStatus(
						sprites::CharSprite::WARNING,
						messages::Messages::get(mobMessageClass(),
						                        "rage"));
				}
				state = HUNTING;
			} else {
				state = WANDERING;
			}
		}
		return true;
	}
	return false;
}

// Java: protected boolean canAttack(Char enemy) (:559-569)
bool Mob::canAttack(Char* enemy) {
	if (enemy == nullptr) {
		// Java NPEs at enemy.pos; refuse instead of UB.
		spd::throwJavaException("NullPointerException",
			"Mob::canAttack(): enemy is null");
	}
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
			"Mob::canAttack(): Dungeon.level is null");
	}
	if (Dungeon::level->adjacent(pos, enemy->pos)) {
		return true;
	}
	// Java: for (ChampionEnemy buff : buffs(ChampionEnemy.class))
	//           if (buff.canAttackWithExtraReach(enemy)) return true;
	for (const spd::Ref<buffs::Buff>& b :
	     buffs("com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	           "ChampionEnemy")) {
		if (static_cast<buffs::ChampionEnemy*>(b.get())
		        ->canAttackWithExtraReach(*enemy)) {
			return true;
		}
	}
	return false;
}

// ---------------------------------------------------------------------------
// Movement (:571-727).
// ---------------------------------------------------------------------------

// Java: private boolean cellIsPathable(int cell) (:571-589)
bool Mob::cellIsPathable(int cell) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
			"Mob::cellIsPathable(): Dungeon.level is null");
	}
	levels::Level& level = *Dungeon::level;
	if (cell < 0 || cell >= level.length()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
			"Mob::cellIsPathable(%d): outside the level", cell);
	}
	const size_t at = static_cast<size_t>(cell);

	if (!level.passable[at]) {
		if (flying || buff(kAmok) != nullptr) {
			if (!level.avoid[at]) {
				return false;
			}
		} else {
			return false;
		}
	}
	if (Char::hasProp(this, Property::LARGE) && !level.openSpace[at]) {
		return false;
	}
	if (Actor::findChar(cell) != nullptr) {
		return false;
	}
	return true;
}

// Java: protected boolean getCloser(int target) (:591-713).
// The path bookkeeping is verbatim; Java's `path = null` is the port's empty
// path (every read checks null or emptiness first).
bool Mob::getCloser(int target) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
			"Mob::getCloser(): Dungeon.level is null");
	}
	levels::Level& level = *Dungeon::level;

	if (rooted || target == pos || !level.insideMap(target)) {
		return false;
	}

	int step = -1;

	if (level.adjacent(pos, target)) {
		path.clear();  // Java: path = null

		if (cellIsPathable(target)) {
			step = target;
		}
	} else {
		bool newPath = false;
		const float longFactor = state == WANDERING ? 2.0f : 1.33f;
		// scrap the current path if it's empty, no longer connects to the
		// current location, or if it's quite inefficient and checking again
		// may result in a much better path (mobs are much more tolerant of
		// inefficient paths if wandering)
		if (path.isEmpty() || !level.adjacent(pos, path.getFirst()) ||
		    static_cast<float>(path.size()) >
		        longFactor * static_cast<float>(level.distance(pos, target))) {
			newPath = true;
		} else if (path.getLast() != target) {
			// if the new target is adjacent to the end of the path, adjust for
			// that rather than scrapping the whole path.
			if (level.adjacent(target, path.getLast())) {
				const int last = path.removeLast();

				if (path.isEmpty()) {
					// shorten for a closer one
					if (level.adjacent(target, pos)) {
						path.add(target);
						// extend the path for a further target
					} else {
						path.add(last);
						path.add(target);
					}
				} else {
					// if the new target is simply 1 earlier in the path
					// shorten the path
					if (path.getLast() == target) {
						// (empty branch in Java too)
						// if the new target is closer/same, need to modify
						// end of path
					} else if (level.adjacent(target, path.getLast())) {
						path.add(target);
						// if the new target is further away, need to extend
						// the path
					} else {
						path.add(last);
						path.add(target);
					}
				}
			} else {
				newPath = true;
			}
		}

		// checks if the next cell along the current path can be stepped into
		if (!newPath) {
			const int nextCell = path.removeFirst();
			if (!cellIsPathable(nextCell)) {
				newPath = true;
				// If the next cell on the path can't be moved into, see if
				// there is another cell that could replace it
				if (!path.isEmpty()) {
					for (int i : PathFinder::NEIGHBOURS8) {
						if (level.adjacent(pos, nextCell + i) &&
						    level.adjacent(nextCell + i, path.getFirst())) {
							if (cellIsPathable(nextCell + i)) {
								path.addFirst(nextCell + i);
								newPath = false;
								break;
							}
						}
					}
				}
			} else {
				path.addFirst(nextCell);
			}
		}

		// generate a new path
		if (newPath) {
			// If we aren't hunting, always take a full path
			const std::optional<PathFinder::Path> full = Dungeon::findPath(
				*this, target, level.passable, fieldOfView, true);
			if (state != HUNTING && state != INVESTIGATING) {
				path = full.value_or(PathFinder::Path());
			} else {
				// otherwise, check if other characters are forcing us to take
				// a very slow route and don't try to go around them yet in
				// response, basically assume their blockage is temporary
				const std::optional<PathFinder::Path> ignoreChars =
					Dungeon::findPath(*this, target, level.passable,
					                  fieldOfView, false);
				if (ignoreChars.has_value() &&
				    (!full.has_value() ||
				     full->size() > 2 * ignoreChars->size())) {
					// check if first cell of shorter path is valid. If it is,
					// use new shorter path. Otherwise do nothing and wait.
					path = *ignoreChars;
					if (!cellIsPathable(ignoreChars->getFirst())) {
						return false;
					}
				} else {
					path = full.value_or(PathFinder::Path());
				}
			}
		}

		if (!path.isEmpty()) {
			step = path.removeFirst();
		} else {
			return false;
		}
	}
	if (step != -1) {
		Char::move(step);
		return true;
	}
	return false;
}

// Java: protected boolean getFurther(int target) (:715-727)
bool Mob::getFurther(int target) {
	if (rooted || target == pos) {
		return false;
	}
	const int step = Dungeon::flee(*this, target, requireLevel().passable,
	                               fieldOfView, true);
	if (step != -1) {
		Char::move(step);
		return true;
	}
	return false;
}

namespace {

// Java: new AlphaTweener( movementShadow, 0, 1 ) { ... } (Mob.java:760-774).
// The anonymous inner class captured Mob.this; the port keeps a non-owning
// Mob* and reads the public Char::sprite field exactly like Java reads the
// outer `sprite` field. ~Mob() erases this tweener from its group before the
// pointer can dangle, so updateValues() only ever sees a live Mob.
class ShadowFadeTweener : public watabou::noosa::tweeners::AlphaTweener {
public:
	ShadowFadeTweener(Mob* mob, watabou::noosa::Visual* shadow)
	    : AlphaTweener(shadow, 0, 1), mob_(mob) {}

protected:
	void updateValues(float progress) override {
		sprites::CharSprite* const mobSprite =
			mob_ != nullptr ? static_cast<Char*>(mob_)->sprite : nullptr;
		// Java: if (sprite.visible) elapsed = progress = 1;
		// A dropped sprite also completes: there is nothing left to reveal.
		if (mobSprite == nullptr || mobSprite->visible) {
			elapsed = 1;
			progress = 1;
		}
		// Java: progress = (float)Math.pow(progress, 2); -- alpha fades
		// slowly then quickly.
		progress = std::pow(progress, 2.0f);
		AlphaTweener::updateValues(progress);
	}

private:
	Mob* mob_;
};

}  // namespace

// Java: @Override public void move(int step, boolean travelling) (:732-780).
//
// The super move runs first (so `sprite.visible` is already the new cell's
// FOV value), then the stealth branch draws the movement shadow: reveal the
// destination in the fog of war when it is within a 6-tile path of the hero,
// position a second sprite of this mob's class at the old cell, play its move
// animation and fade it out. Headless divergences, each where Java would NPE:
// no hero or no parent sprite skips the visual, and a spriteClass with no C++
// sprite skips it like Mob::sprite()'s content seam.
void Mob::move(int step, bool travelling) {
	const int from = pos;
	Char::move(step, travelling);

	if (!usingStealthGamePlay || !travelling) {
		return;
	}

	sprites::CharSprite* const mobSprite = spriteField();
	if (mobSprite == nullptr || mobSprite->visible) {
		return;
	}

	Char* const hero = Dungeon::heroChar();
	if (hero == nullptr) {
		// Java NPEs at Dungeon.hero.pos; headless there is no hero to reveal.
		return;
	}

	if (mobSprite->parent == nullptr) {
		// Java NPEs at sprite.parent.add.
		return;
	}

	levels::Level& level = requireLevel();
	if (level.distance(pos, hero->pos) > 6) {
		return;
	}

	if (!level.visited[static_cast<size_t>(pos)] &&
	    !level.mapped[static_cast<size_t>(pos)]) {
		// also reveal this cell in the fog of war if it's within a 6 tile path
		PathFinder::buildDistanceMap(hero->pos, level.passable, 6);
		if (pathDistanceAt(pos) != INT_MAX) {
			level.visited[static_cast<size_t>(pos)] = true;
			scenes::GameScene::updateFog(pos, 1);
		}
	}

	StealthShadow& visuals = stealthShadowState()[this];

	if (visuals.shadow == nullptr || visuals.shadow->parent == nullptr) {
		spd::Ref<sprites::CharSprite> created = newSprite();
		if (created == nullptr) {
			return;
		}
		visuals.shadow = created;
		mobSprite->parent->add(visuals.shadow);
	}

	PointF fromWorld = tiles::DungeonTilemap::raisedTileCenterToWorld(from);
	visuals.shadow->point(fromWorld);
	visuals.shadow->x -= visuals.shadow->widthScaled() / 2.0f;
	visuals.shadow->y -= visuals.shadow->heightScaled() / 2.0f;
	visuals.shadow->move(from, pos);
	visuals.shadow->alpha(mobSprite->alpha());

	if (visuals.fade == nullptr || !visuals.fade->exists) {
		// Java nulls shadowFade in the tweener's onComplete; the port checks
		// the killed tweener instead, which is the same state one frame later
		// without a back-pointer into this Mob.
		visuals.fade = spd::makeRef<ShadowFadeTweener>(this, visuals.shadow.get());
		mobSprite->parent->add(visuals.fade);
	} else {
		visuals.fade->elapsed = 0;
	}
}

// Port-only: see Mob.h. The side table is read without creating an entry.
sprites::CharSprite* Mob::movementShadow() const {
	const std::map<const Mob*, StealthShadow>& shadows = stealthShadowState();
	const auto found = shadows.find(this);
	return found == shadows.end() ? nullptr : found->second.shadow.get();
}

watabou::noosa::tweeners::AlphaTweener* Mob::shadowFade() const {
	const std::map<const Mob*, StealthShadow>& shadows = stealthShadowState();
	const auto found = shadows.find(this);
	return found == shadows.end() ? nullptr : found->second.fade.get();
}

// Java: @Override public void updateSpriteState() (:782-788)
void Mob::updateSpriteState() {
	Char::updateSpriteState();
	Char* const hero = Dungeon::heroChar();
	if (hero == nullptr) {
		// Headless: no hero, so no hero-owned freeze/bubble buff can exist
		// (Java would NPE here).
		return;
	}
	if (hero->buff(kTimeFreeze) != nullptr ||
	    hero->buff(kTimeBubble) != nullptr) {
		if (spriteField() != nullptr) {
			// Java: sprite.add( CharSprite.State.PARALYSED ); (:787)
			spriteField()->add(sprites::CharSprite::State::PARALYSED);
		}
	}
}

// Java: public float attackDelay() (:790-794)
float Mob::attackDelay() {
	float delay = 1.0f;
	if (buff(kAdrenaline) != nullptr) delay /= 1.5f;
	return delay;
}

// Java: protected boolean doAttack(Char enemy) (:796-808).
// With a linked sprite and either side visible, the sprite plays its attack
// animation and the action returns false -- it completes later through
// onAttackComplete(). Otherwise (Java's else, including the headless null
// sprite) the attack resolves immediately. A null enemy sprite reads as "not
// visible" instead of Java's NPE.
bool Mob::doAttack(Char* enemy) {
	if (enemy == nullptr) {
		spd::throwJavaException("NullPointerException",
			"Mob::doAttack(): enemy is null");
	}
	sprites::CharSprite* const mobSprite = spriteField();
	sprites::CharSprite* const enemySprite = enemy->sprite;
	if (mobSprite != nullptr &&
	    (mobSprite->visible ||
	     (enemySprite != nullptr && enemySprite->visible))) {
		mobSprite->attack(enemy->pos);
		return false;
	}
	attack(enemy);
	buffs::Invisibility::dispel(*this);
	spend(attackDelay());
	return true;
}

// Java: @Override public void onAttackComplete() (:810-816).
void Mob::onAttackComplete() {
	attack(enemy);
	buffs::Invisibility::dispel(*this);
	spend(attackDelay());
	Char::onAttackComplete();
}

// Java: @Override public int defenseSkill(Char enemy) (:818-840)
int32_t Mob::defenseSkill(Char* enemy) {
	if (buff(kIlluminated) != nullptr) {
		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Mob::defenseSkill(): Dungeon.hero is null (Java NPEs at "
				"Dungeon.hero.heroClass, Mob.java:820)");
		}
		if (Dungeon::hero->heroClass == hero::HeroClass::CLERIC) {
			// if the attacker is the cleric, they must be using a weapon they
			// have the str for
			hero::Hero* const h = enemy != nullptr ? enemy->asHero() : nullptr;
			if (h != nullptr) {
				const spd::Ref<items::KindOfWeapon> attacking =
					h->belongings.attackingWeapon();
				if (attacking == nullptr ||
				    !attacking->isInstanceOf(
				        "com.shatteredpixel.shatteredpixeldungeon.items."
				        "weapon.Weapon") ||
				    static_cast<items::weapon::Weapon*>(attacking.get())
					        ->STRReq() <= h->STR()) {
					return 0;
				}
			} else {
				return 0;
			}
		}
	}

	if (!surprisedBy(enemy) && paralysed == 0 &&
	    !(alignment == Alignment::ALLY && enemy == Dungeon::heroChar())) {
		return defenseSkill_;
	}
	return 0;
}

// Java: @Override public int defenseProc(Char enemy, int damage) (:842-900).
//
// PORTED: the target-switch prelude (:869-879), the surprise block (:851-867:
// Statistics++, Badges.validateRogueUnlock, the HIT_STRONG sample with its
// delayed SpiritArrow/Dart variant, Wound when the attacker has Preparation,
// Surprise otherwise), the hero missile-weapon Statistics++/Badges tail
// (:845-849), the SoulMark restoration (:881-897) and the super call.
int32_t Mob::defenseProc(Char* enemy, int32_t damage) {
	if (enemy == nullptr) {
		spd::throwJavaException("NullPointerException",
			"Mob::defenseProc(): enemy is null");
	}

	if (hero::Hero* const h = enemy->asHero()) {
		if (h->belongings.attackingWeapon() != nullptr &&
		    h->belongings.attackingWeapon()->isInstanceOf(
			    "com.shatteredpixel.shatteredpixeldungeon.items.weapon."
			    "missiles.MissileWeapon")) {
			Statistics::thrownAttacks++;
			Badges::validateHuntressUnlock();
		}
	}

	if (surprisedBy(enemy)) {
		Statistics::sneakAttacks++;
		Badges::validateRogueUnlock();
		// Java (:854-861): a SpiritArrow or Dart hit plays HIT_STRONG 0.125s
		// late; every other weapon plays it immediately. Java reads
		// Dungeon.hero.belongings.attackingWeapon(); when no hero object exists
		// (headless tests) there is no attacking weapon, which is Java's null
		// weapon -- the immediate branch.
		items::KindOfWeapon* attacking = nullptr;
		if (Dungeon::hero != nullptr) {
			attacking = Dungeon::hero->belongings.attackingWeapon().get();
		}
		if (attacking != nullptr &&
		    (attacking->isInstanceOf(kSpiritArrow) ||
		     attacking->isInstanceOf(kDart))) {
			watabou::noosa::Sample::instance().playDelayed(
				watabou::noosa::Sample::idFor(Assets::Sounds::HIT_STRONG),
				0.125f);
		} else {
			watabou::noosa::Sample::instance().play(
				Assets::Sounds::HIT_STRONG);
		}
		if (enemy->buff(kPreparation) != nullptr) {
			// Java: Wound.hit(this); (:863)
			effects::Wound::hit(*this);
		} else {
			// Java: Surprise.hit(this); (:865)
			effects::Surprise::hit(*this);
		}
	}

	// if attacked by something else than current target, and that thing is
	// closer, switch targets -- or if attacked by target, update position
	if (state != FLEEING) {
		if (state != HUNTING) {
			alerted = true;
			aggro(enemy);
			target = enemy->pos;
		} else {
			recentlyAttackedBy.add(enemy);
		}
	}

	if (buff("com.shatteredpixel.shatteredpixeldungeon.actors.buffs.SoulMark") !=
	    nullptr) {
		int32_t restoration = spd::Math::min(damage, HP + shielding());

		// physical damage that doesn't come from the hero is less effective
		if (enemy != Dungeon::heroChar()) {
			if (!Dungeon::hero) {
				spd::throwJavaException(
					"NullPointerException",
					"Mob::defenseProc(): Dungeon.hero is null (Java NPEs at "
					"Dungeon.hero.pointsInTalent, Mob.java:886)");
			}
			restoration = javaRoundFloat(
				static_cast<float>(restoration) * 0.4f *
				static_cast<float>(Dungeon::hero->pointsInTalent(
					hero::Talent::SOUL_SIPHON)) /
				3.0f);
		}
		if (restoration > 0) {
			if (!Dungeon::hero) {
				spd::throwJavaException(
					"NullPointerException",
					"Mob::defenseProc(): Dungeon.hero is null (Java NPEs at "
					"Buff.affect(Dungeon.hero, ...), Mob.java:889)");
			}
			buffs::Buff::affect<buffs::Hunger>(
				Dungeon::hero,
				"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
				"Hunger")
				->affectHunger(
					static_cast<float>(restoration) *
					static_cast<float>(Dungeon::hero->pointsInTalent(
						hero::Talent::SOUL_EATER)) /
					3.0f);

			if (Dungeon::hero->HP < Dungeon::hero->HT) {
				const int32_t heal = static_cast<int32_t>(std::ceil(
					static_cast<float>(restoration) * 0.4f));
				Dungeon::hero->HP = spd::Math::min(
					Dungeon::hero->HT, Dungeon::hero->HP + heal);
				if (Dungeon::hero->sprite != nullptr) {
					Dungeon::hero->sprite->showStatusWithIcon(
						sprites::CharSprite::POSITIVE,
						spd::String(std::to_string(heal)),
						effects::FloatingText::HEALING);
				}
			}
		}
	}

	return Char::defenseProc(enemy, damage);
}

// Java: @Override public float speed() (:902-905)
float Mob::speed() {
	return Char::speed() *
	       buffs::AscensionChallenge::enemySpeedModifier(*this);
}

// Java: public final boolean surprisedBy(Char enemy) (:907-909)
bool Mob::surprisedBy(Char* enemy) {
	return surprisedBy(enemy, true);
}

// Java: public boolean surprisedBy(Char enemy, boolean attacking) (:911-915)
//   return enemy == Dungeon.hero
//       && (enemy.invisible > 0 || !enemySeen ||
//           (fieldOfView != null && fieldOfView.length == Dungeon.level.length()
//            && !fieldOfView[enemy.pos]))
//       && (!attacking || enemy.canSurpriseAttack());
bool Mob::surprisedBy(Char* enemy, bool attacking) {
	if (enemy == nullptr) {
		// Java: enemy == Dungeon.hero is true for null==null and then NPEs;
		// with a real hero it is false. Headless: no hero, so no surprise.
		return false;
	}
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
			"Mob::surprisedBy(): Dungeon.level is null");
	}
	bool fovClause = false;
	if (!fieldOfView.empty() &&
	    fieldOfView.size() == static_cast<size_t>(Dungeon::level->length())) {
		if (enemy->pos < 0 ||
		    static_cast<size_t>(enemy->pos) >= fieldOfView.size()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"Mob::surprisedBy(): enemy.pos %d outside the level",
				enemy->pos);
		}
		fovClause = fieldOfView[static_cast<size_t>(enemy->pos)] == 0;
	}
	return enemy == Dungeon::heroChar() &&
	       (enemy->invisible > 0 || !enemySeen || fovClause) &&
	       (!attacking || enemy->canSurpriseAttack());
}

// Java: public boolean heroShouldInteract() (:917-920)
bool Mob::heroShouldInteract() {
	return alignment != Alignment::ENEMY && buff(kAmok) == nullptr;
}

// Java: public void aggro(Char ch) (:922-927)
void Mob::aggro(Char* ch) {
	enemy = ch;
	if (state != PASSIVE) {
		state = HUNTING;
	}
}

// Java: public void clearEnemy() (:929-933)
void Mob::clearEnemy() {
	enemy = nullptr;
	enemySeen = false;
	if (state == HUNTING) state = WANDERING;
}

// Java: public boolean isTargeting(Char ch) (:935-937)
bool Mob::isTargeting(Char* ch) {
	return enemy == ch;
}

// Java: @Override public void damage(int dmg, Object src) (:939-963).
//
// PORTED: the invulnerability gate, the SLEEPING -> WANDERING wake, the
// target bookkeeping for ordinary sources (including the Wand/ClericSpell/
// ArmorAbility aggro onto the hero) and the super call.
void Mob::damage(int32_t dmg, const Char::DamageSource& src) {
	if (!isInvulnerable(src.className)) {
		if (state == SLEEPING) {
			state = WANDERING;
		}
		if (!src.isInstanceOf(
			    "com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
			    "Corruption") &&
		    state != FLEEING) {
			const bool heroSourced =
				src.isInstanceOf(
					"com.shatteredpixel.shatteredpixeldungeon.items.wands."
					"Wand") ||
				src.isInstanceOf(
					"com.shatteredpixel.shatteredpixeldungeon.actors.hero."
					"ClericSpell") ||
				src.isInstanceOf(
					"com.shatteredpixel.shatteredpixeldungeon.actors.hero."
					"ArmorAbility");
			if (state != HUNTING) {
				alerted = true;
				if (heroSourced) {
					// Java: aggro(Dungeon.hero); target = Dungeon.hero.pos;
					Char* const hero = Dungeon::heroChar();
					if (hero == nullptr) {
						spd::throwJavaException(
							"NullPointerException",
							"Mob::damage(): Dungeon.hero is null (Java NPEs "
							"at aggro(Dungeon.hero), Mob.java:951)");
					}
					aggro(hero);
					target = hero->pos;
				}
			} else {
				if (heroSourced) {
					// Java: recentlyAttackedBy.add(Dungeon.hero);
					Char* const hero = Dungeon::heroChar();
					if (hero == nullptr) {
						spd::throwJavaException(
							"NullPointerException",
							"Mob::damage(): Dungeon.hero is null (Java NPEs "
							"at recentlyAttackedBy.add, Mob.java:956)");
					}
					recentlyAttackedBy.add(hero);
				}
			}
		}
	}

	Char::damage(dmg, src);
}

// ---------------------------------------------------------------------------
// Death (:966-1074).
// ---------------------------------------------------------------------------

// Java: @Override public void destroy() (:966-1020).
//
// PORTED: Char.destroy() (HP 0, actor removal, tracker cleanup), the removal
// from Dungeon.level.mobs, the MindVision reveal, and the enemy-kill tail:
// Statistics, Badges, Bestiary, AscensionChallenge, Hero::earnExp, the vault
// ring-ID progress and the Monk energy gain. Only the floating "+exp" sprite
// effect (:999-1001) is skipped (sprite-only, like AllyBuff::affectAndLoot).
void Mob::destroy() {
	Char::destroy();

	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
			"Mob::destroy(): Dungeon.level is null");
	}
	Dungeon::level->mobs.remove(selfRef());

	// Java dereferences Dungeon.hero from here on. With no hero at all the
	// tail has no subject and is skipped (the headless policy: Java would
	// NPE). A heroChar stand-in can answer the Char-level reads below; the
	// Hero-only reads refuse at their site.
	Char* const heroChar = Dungeon::heroChar();
	if (heroChar == nullptr) {
		return;
	}

	// Java (:973-976): MindVision reveals the level around the corpse.
	// Dungeon.observe() reads the real Hero (viewDistance, talents, pos), so
	// it refuses loudly by itself when only a stand-in is installed.
	if (heroChar->buff(kMindVision) != nullptr) {
		Dungeon::observe();
		scenes::GameScene::updateFog(pos, 2);
	}

	if (!heroChar->isAlive() || alignment != Alignment::ENEMY) {
		return;
	}

	// Java (:980-1018): the enemy bookkeeping. It reads and mutates the real
	// Hero (lvl, subClass, belongings), so a stand-in refuses before any
	// state changes.
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"Mob::destroy(): the enemy-kill tail needs the real Dungeon.hero "
			"(only a heroChar stand-in is installed)");
	}
	hero::Hero& hero = *Dungeon::hero;

	Statistics::enemiesSlain++;
	Badges::validateMonstersSlain();
	Statistics::qualifiedForNoKilling = false;
	// Java: Bestiary.setSeen(getClass()); Bestiary.countEncounter(getClass());
	const spd::Class* const mobClass = spd::findClass(javaClassName());
	journal::Bestiary::setSeen(mobClass);
	journal::Bestiary::countEncounter(mobClass);

	buffs::AscensionChallenge::processEnemyKill(*this);

	int32_t exp = hero.lvl <= maxLvl ? EXP : 0;
	// during ascent, under-levelled enemies grant 10 xp each until level 30;
	// after this enemy kills which reduce the amulet curse still grant 10
	// effective xp for the purposes of on-exp effects (Java :991-997).
	if (hero.buff(kAscensionChallenge) != nullptr && exp == 0 && maxLvl > 0 &&
	    EXP > 0 && hero.lvl < hero::Hero::MAX_LEVEL) {
		exp = javaRoundFloat(10.0f * spawningWeight());
	}

	// Java (:999-1001): hero.sprite.showStatusWithIcon(...) -- the floating
	// "+exp" text is a sprite effect (skipped, as in AllyBuff::affectAndLoot).
	hero.earnExp(exp, javaClassName());

	// in the vault level we manually progress ring IDing, 5 enemies to an ID.
	if (exp == 0 &&
	    std::strcmp(Dungeon::level->javaClassName(), kVaultLevel) == 0) {
		const spd::Ref<items::rings::Ring> ring = hero.belongings.ring();
		if (ring != nullptr) {
			ring->onHeroGainExp(0.2f, &hero);
		}
		const spd::Ref<items::KindofMisc> misc = hero.belongings.misc();
		if (misc != nullptr && misc->isInstanceOf(kRingName)) {
			misc->onHeroGainExp(0.2f, &hero);
		}
	}

	if (hero.subClass == hero::HeroSubClass::MONK) {
		actors::buffs::Buff::affect<actors::buffs::MonkEnergy>(
			Dungeon::hero, kMonkEnergyName)
			->gainEnergy(*this);
	}
}

// Java: @Override public void die(Object cause) (:1022-1074).
//
// The cause is read from Char's in-flight token (Char::deathCause(), fed by
// die(const DamageSource&)): the Chasm EXP halving (:1025-1029) is ported
// exactly. The cause-based talent triggers (:1039-1050) are still guarded by
// whether the hero carries the talents they would fire, so a possible effect is
// refused rather than silently lost.
void Mob::die() {
	// Java (:1025-1029):
	//   if (cause == Chasm.class){
	//       //50% chance to round up, 50% to round down
	//       if (EXP % 2 == 1) EXP += Random.Int(2);
	//       EXP /= 2;
	//   }
	// Exact class identity, like Java's `==`.
	const Char::DamageSource* const cause = deathCause();
	if (cause != nullptr && std::strcmp(cause->className, kChasm) == 0) {
		// 50% chance to round up, 50% to round down
		if (EXP % 2 == 1) EXP += Random::Int(2);
		EXP /= 2;
	}

	if (alignment == Alignment::ENEMY) {
		// Java (:1032-1035): the hazard-assist tracker.
		if (buff(kTrapHazardAssistTracker) != nullptr) {
			Statistics::hazardAssistedKills++;
			Badges::validateHazardAssists();
		}

		// Java (:1037)
		rollToDropLoot();

		// Java (:1039-1050): only for a hero/Weapon/Weapon.Enchantment cause.
		// `cause == Dungeon.hero` is the DamageSource's Char identity; the
		// Weapon/Enchantment forms are exact-name tests on the -fno-rtti token
		// (subclass names cannot answer without a full chain, Char.h's
		// documented limit for bare class tokens).
		const bool heroCause = cause != nullptr && Dungeon::heroChar() != nullptr &&
		                       cause->character == Dungeon::heroChar();
		const bool weaponCause =
			cause != nullptr &&
			(cause->isInstanceOf(
			     "com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon") ||
			 cause->isInstanceOf(
			     "com.shatteredpixel.shatteredpixeldungeon.items.weapon."
			     "Weapon$Enchantment"));
		if (heroCause || weaponCause) {
			if (!Dungeon::hero) {
				spd::throwJavaException(
					"NullPointerException",
					"Mob::die(): Dungeon.hero is null (Java NPEs at "
					"Dungeon.hero.hasTalent, Mob.java:1040)");
			}
			if (Dungeon::hero->hasTalent(hero::Talent::LETHAL_MOMENTUM) &&
			    Random::Float() <
			        0.34f +
			            0.33f * static_cast<float>(
			                        Dungeon::hero->pointsInTalent(
			                            hero::Talent::LETHAL_MOMENTUM))) {
				buffs::Buff::affect<hero::talent::LethalMomentumTracker>(
					Dungeon::hero, kLethalMomentumTracker, 0.0f);
			}
			if (Dungeon::hero->heroClass != hero::HeroClass::DUELIST &&
			    Dungeon::hero->hasTalent(hero::Talent::LETHAL_HASTE) &&
			    Dungeon::hero->buff(kLethalHasteCooldown) == nullptr) {
				buffs::Buff::affect<hero::talent::LethalHasteCooldown>(
					Dungeon::hero, kLethalHasteCooldown, 100.0f);
				buffs::Buff::affect<buffs::GreaterHaste>(
					Dungeon::hero, kGreaterHaste)
					->set(2 + 2 * Dungeon::hero->pointsInTalent(
					               hero::Talent::LETHAL_HASTE));
			}
		}
	}

	Char* const heroChar = Dungeon::heroChar();
	if (heroChar != nullptr && heroChar->isAlive() &&
	    !requireLevel().heroFOV[static_cast<size_t>(pos)]) {
		// Java: GLog.i( Messages.get(this, "died") ); (:1054-1056)
		utils::GLog::i(messages::Messages::get(mobMessageClass(), "died"));
	}

	const bool soulMarked = buff(kSoulMark) != nullptr;

	// The cause token is still in flight here, so Char::die() keeps Java's
	// `if (src != Chasm.class)` sprite-death/fall skip.
	Char::die();

	// Java (:1062-1073): !(this instanceof Wraith) && soulMarked &&
	// Random.Float() < 0.4f*hero.pointsInTalent(NECROMANCERS_MINIONS)/3f.
	// The exact-name check stands in for instanceof (Wraith is ported; its
	// subclasses share the base name check's documented exact-match limit).
	if (soulMarked && std::strcmp(javaClassName(), kWraith) != 0) {
		if (!Dungeon::hero) {
			spd::throwJavaException(
				"NullPointerException",
				"Mob::die(): Dungeon.hero is null (Java NPEs at "
				"Dungeon.hero.pointsInTalent, Mob.java:1064)");
		}
		const float chance =
			0.4f *
			static_cast<float>(Dungeon::hero->pointsInTalent(
				hero::Talent::NECROMANCERS_MINIONS)) /
			3.0f;
		if (Random::Float() < chance) {
			const spd::Ref<Wraith> w = Wraith::spawnAt(pos, kWraith);
			if (w != nullptr) {
				buffs::Buff::affect<buffs::Corruption>(w, kCorruptionName);
				if (requireLevel().heroFOV[static_cast<size_t>(pos)]) {
					effects::CellEmitter::get(pos)->burst(
						effects::particles::ShadowParticle::CURSE, 6);
					watabou::noosa::Sample::instance().play(
						Assets::Sounds::CURSED);
				}
			}
		}
	}
}

// ---------------------------------------------------------------------------
// Loot (:1076-1166).
// ---------------------------------------------------------------------------

// Java: public float lootChance() (:1076-1095).
//   float lootChance = this.lootChance;
//   float dropBonus = RingOfWealth.dropChanceMultiplier(Dungeon.hero);
//   ... BountyHunter/Preparation, ShardOfOblivion ...
//   return lootChance * dropBonus;
// With no hero there are no belongings, talents or trinkets: every factor is
// 1 (their no-gear values), so the raw field is exact (Java would NPE on a null
// hero; the port's query policy takes the "hero has nothing" answer).
float Mob::lootChance() {
	if (Dungeon::hero == nullptr) {
		return lootChance_;
	}

	// Java (:1079): RingOfWealth.dropChanceMultiplier( Dungeon.hero ). The
	// Wealth buff carries the ring's buffed bonus; no ring -> bonus 0 -> 1x.
	float dropBonus =
		items::rings::RingOfWealth::dropChanceMultiplier(*Dungeon::hero);

	// Java (:1081-1090): the BountyHunter tracker only pays out while a
	// Preparation buff is active; 2/4/8/16% per prep level times talent points.
	if (Dungeon::hero->buff(kBountyHunterTracker) != nullptr) {
		const spd::Ref<buffs::Buff> prepBuff =
			Dungeon::hero->buff(kPreparation);
		if (prepBuff != nullptr) {
			auto* const prep = static_cast<buffs::Preparation*>(prepBuff.get());
			float bhBonus = 0.02f * static_cast<float>(spd::Math::pow(
				2.0, static_cast<double>(prep->attackLevel() - 1)));
			bhBonus *= static_cast<float>(
				Dungeon::hero->pointsInTalent(hero::Talent::BOUNTY_HUNTER));
			dropBonus += bhBonus;
		}
	}

	// Java (:1092): dropBonus += ShardOfOblivion.lootChanceMultiplier()-1f;
	dropBonus +=
		items::trinkets::ShardOfOblivion::lootChanceMultiplier() - 1.0f;

	// Java (:1094): return lootChance * dropBonus;
	return lootChance_ * dropBonus;
}

// Java: public void rollToDropLoot() (:1097-1134).
//
// PORTED: the level gate, the stolen-tracker gate (MasterThievesArmband's
// StolenTracker is real), the loot-chance draw and the createLoot() heap drop,
// the Ring of Wealth bonus-drop roll, the Lucky enchant and the Soul Eater
// talent. The sprite half of each drop is Gui-only: a headless heap has no
// sprite and skips it, a live sprite runs the real ItemSprite drop.
void Mob::rollToDropLoot() {
	// Java (:1098): Dungeon.hero.lvl. A null hero is Java's NPE; a
	// heroChar-only stand-in cannot answer Hero-level reads, so only the real
	// Dungeon.hero field is used.
	if (!Dungeon::hero) {
		spd::throwJavaException(
			"NullPointerException",
			"Mob::rollToDropLoot(): Dungeon.hero is null (Java NPEs at "
			"Dungeon.hero.lvl, Mob.java:1098)");
	}
	if (Dungeon::hero->lvl > maxLvl + 2) return;

	// Java (:1100-1106)
	const spd::Ref<buffs::Buff> stolen =
		buff(kMasterThievesArmbandStolenTracker);
	if (stolen == nullptr ||
	    !static_cast<items::artifacts::MasterThievesArmband::StolenTracker*>(
	         stolen.get())
	         ->itemWasStolen()) {
		if (Random::Float() < lootChance()) {
			const spd::Ref<items::Item> lootItem = createLoot();
			if (lootItem != nullptr) {
				// Java (:1105): Dungeon.level.drop(loot, pos).sprite.drop();
				if (!Dungeon::level) {
					spd::throwJavaException(
						"NullPointerException",
						"Mob::rollToDropLoot(): Dungeon.level is null (Java "
						"NPEs at Dungeon.level.drop, Mob.java:1105)");
				}
				const spd::Ref<items::Heap> heap =
					Dungeon::level->drop(lootItem, pos);
				if (heap->sprite != nullptr) {
					heap->sprite->drop();
				}
			}
		}
	}

	// Java (:1110-1120): ring of wealth logic. Ring::getBuffedBonus is Java's
	// getBuffedBonus (MagicImmune -> 0; a SpiritForm fallback still refuses).
	const int32_t wealthBonus =
		items::rings::Ring::getBuffedBonus(*Dungeon::hero, kWealth);
	if (wealthBonus > 0) {
		int32_t rolls = 1;
		if (properties().contains(Char::Property::BOSS)) {
			rolls = 15;
		} else if (properties().contains(Char::Property::MINIBOSS)) {
			rolls = 5;
		}
		const spd::ArrayList<spd::Ref<items::Item>> bonusDrops =
			items::rings::RingOfWealth::tryForBonusDrop(*Dungeon::hero, rolls);
		// Java tests `bonus != null && !bonus.isEmpty()`; the port's
		// tryForBonusDrop returns an empty list for Java's null.
		if (!bonusDrops.isEmpty()) {
			if (!Dungeon::level) {
				spd::throwJavaException(
					"NullPointerException",
					"Mob::rollToDropLoot(): Dungeon.level is null (Java NPEs "
					"at Dungeon.level.drop, Mob.java:1115)");
			}
			for (const spd::Ref<items::Item>& b : bonusDrops) {
				const spd::Ref<items::Heap> heap =
					Dungeon::level->drop(b, pos);
				if (heap->sprite != nullptr) {
					heap->sprite->drop();
				}
			}
			// Java: RingOfWealth.showFlareForBonusDrop(sprite). The Flare
			// VFX layer is a documented loud stub inside the helper; a
			// headless sprite is null and the helper returns exactly like
			// Java's null check.
			items::rings::RingOfWealth::showFlareForBonusDrop(spriteField());
		}
	}

	// Java (:1122-1126): lucky enchant logic.
	const spd::Ref<buffs::Buff> luckProc = buff(kLuckyLuckProc);
	if (luckProc != nullptr) {
		items::weapon::enchantments::Lucky::LuckProc* const proc =
			static_cast<items::weapon::enchantments::Lucky::LuckProc*>(
				luckProc.get());
		const spd::Ref<items::Item> luckyLoot = proc->genLoot();
		if (!Dungeon::level) {
			spd::throwJavaException(
				"NullPointerException",
				"Mob::rollToDropLoot(): Dungeon.level is null (Java NPEs at "
				"Dungeon.level.drop, Mob.java:1124)");
		}
		const spd::Ref<items::Heap> heap =
			Dungeon::level->drop(luckyLoot, pos);
		if (heap->sprite != nullptr) {
			heap->sprite->drop();
		}
		// TODO(Wave 42 lane D): Lucky::showFlare (Lucky.java:68-70) is not
		// declared in the C++ Lucky, so the Flare VFX is skipped.
	}

	// Java (:1128-1132): soul eater talent. The draw happens whenever
	// SoulMark is attached (Java's && short-circuits on the buff, not on the
	// talent points).
	if (buff(kSoulMark) != nullptr &&
	    Random::Int(10) <
		    Dungeon::hero->pointsInTalent(hero::Talent::SOUL_EATER)) {
		// Java passes a null food source; onFoodEaten's only read of it is
		// `foodSource instanceof HornOfPlenty` (:2258), which is false for
		// null. C++ has no nullable reference, so a plain Item -- also not a
		// HornOfPlenty -- stands in with the identical observable result.
		const spd::Ref<items::Item> noFoodSource =
			spd::makeRef<items::Item>();
		hero::talent::onFoodEaten(*Dungeon::hero, 0.0f, *noFoodSource);
	}
}

// Java: public Item createLoot() (:1140-1166).
//
// PORTED: the Generator.Category form, the Class form (with the exotic
// conversion) and the missing-class refusal. The Item-instance form has no
// slot in the port, so the final else returns null exactly like Java's null
// case (see Mob.h).
spd::Ref<items::Item> Mob::createLoot() {
	const int forms = (loot != nullptr ? 1 : 0) +
	                  (lootCategory.has_value() ? 1 : 0);
	if (forms > 1) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"Mob::createLoot(): both the Class and the Generator.Category "
			"loot slots are set; Java's single Object holds exactly one form");
	}

	// Java (:1142-1144)
	if (lootCategory.has_value()) {
		return items::Generator::randomUsingDefaults(*lootCategory);
	}

	// Java (:1146-1158)
	if (loot != nullptr) {
		// ExoticPotion.regToExo / ExoticScroll.regToExo: the Random.Float()
		// draw happens iff the class is a key, exactly like Java, so the RNG
		// stream matches even when the chance is 0.
		const std::string key(loot);
		const std::string* exotic =
			items::potions::exotic::ExoticPotion::regToExo().find(key);
		if (exotic == nullptr) {
			exotic =
				items::scrolls::exotic::ExoticScroll::regToExo().find(key);
		}
		if (exotic != nullptr &&
		    Random::Float() <
		        items::trinkets::ExoticCrystals::consumableExoticChance()) {
			spd::Class* const exoticClass = spd::findClass(exotic->c_str());
			if (exoticClass == nullptr) {
				unportedMethod("Mob::createLoot()", exotic->c_str());
			}
			return items::Generator::random(exoticClass);
		}
		spd::Class* const cls = spd::findClass(loot);
		if (cls == nullptr) {
			unportedMethod("Mob::createLoot()", loot);
		}
		return items::Generator::random(cls);
	}

	// Java (:1160-1164): item = (Item)loot; -- with the port's `loot` being a
	// Class-name slot (Mob.h), the only representable value here is null, and
	// Java returns null for it. An Item INSTANCE has no slot in the port; the
	// mobs that assign one in Java (Eye's Dewdrop, GreatCrab's
	// MysteryMeat.quantity(2)) express it through the Class slot and their own
	// createLoot() overrides.
	return nullptr;
}

// Java: public float spawningWeight() (:1169-1171) -- 1.
float Mob::spawningWeight() {
	return 1.0f;
}

// Java: public boolean reset() (:1173-1175) -- false.
bool Mob::reset() {
	return false;
}

// Java: public void beckon(int cell) (:1177-1185)
void Mob::beckon(int cell) {
	notice();
	if (state != HUNTING && state != FLEEING) {
		state = WANDERING;
	}
	target = cell;
}

// Java: public String description() (:1187-1189)
//   return Messages.get(this, "desc");
// The runtime class name is javaClassName(); the chain continues through
// Mob's own Java ancestors (Mob -> Char -> Actor -> Object, mobMessageClass).
// Intermediate mob superclasses have no no-RTTI representation here; every
// concrete mob carries its own desc key in the message bundles.
spd::String Mob::name() {
	return messages::Messages::get(messageClass(), "name");
}

spd::String Mob::description() {
	return messages::Messages::get(messageClass(), "desc");
}

// Port seam for Java's Messages.get(this, ...): one stable MessageClass per
// runtime class name, chained to Mob's fixed Java ancestor tail. The table is
// process-lifetime (like spritePool): MessageClass pointers must stay valid.
const messages::MessageClass* Mob::messageClass() const {
	static std::map<std::string, messages::MessageClass>* table =
	    new std::map<std::string, messages::MessageClass>();
	const char* const name = javaClassName();
	auto it = table->find(name);
	if (it == table->end()) {
		it = table
		         ->emplace(std::string(name),
		                   messages::MessageClass{nullptr,
		                                           mobMessageClass()})
		         .first;
		it->second.name = it->first.c_str();
	}
	return &it->second;
}

// Java: public String info() (:1191-1199)
spd::String Mob::info() {
	spd::String desc = description();
	for (const spd::Ref<buffs::Buff>& b :
	     buffs("com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	           "ChampionEnemy")) {
		desc = desc + "\n\n_" + messages::Messages::titleCase(b->name()) +
		       "_\n" + b->desc();
	}
	return desc;
}

// Java: public void notice() (:1201-1203) -- sprite.showAlert().
void Mob::notice() {
	if (spriteField() != nullptr) {
		// Java has no null check (sprite is always set); the port guards the
		// headless field.
		spriteField()->showAlert();
	}
}

// Java: public void yell(String str) (:1205-1208).
void Mob::yell(const spd::String& str) {
	utils::GLog::newLine();
	utils::GLog::n(spd::String("%s: \"%s\" "),
	               messages::Messages::titleCase(name()), str);
}

// Java: public Notes.Landmark landmark() (:1212-1214) -- null by default.
// The port returns the landmark's dotted class name (Notes is unported);
// nullptr is Java's null.
const char* Mob::landmark() {
	return nullptr;
}

// ---------------------------------------------------------------------------
// Stealth gameplay (:1554-1730).
// ---------------------------------------------------------------------------

// Java: public void activateSteathGameplayBehaviour() (:1559-1580). Swaps
// the three states, rewriting `state` if it currently points at the old one.
void Mob::activateSteathGameplayBehaviour() {
	if (!usingStealthGamePlay) {
		usingStealthGamePlay = true;

		const spd::Ref<AiState> oldInvestigate = INVESTIGATING;
		INVESTIGATING = spd::makeRef<StealthGameplayInvestigating>(*this);
		if (state == oldInvestigate) {
			state = INVESTIGATING;
		}

		const spd::Ref<AiState> oldWander = WANDERING;
		WANDERING = spd::makeRef<StealthGameplayWandering>(*this);
		if (state == oldWander) {
			state = WANDERING;
		}

		const spd::Ref<AiState> oldSleep = SLEEPING;
		SLEEPING = spd::makeRef<StealthGameplaySleeping>(*this);
		if (state == oldSleep) {
			state = SLEEPING;
		}
	}
}

// Java: public void setupStealthGameplayWanderPositions(int[] wanderPositions,
//     int startingIdx) (:1610-1613). Java stores the array reference; C++
// arrays are values, so this copies (the only Java caller builds it fresh).
void Mob::setupStealthGameplayWanderPositions(
	const std::vector<int32_t>& positions, int startingIdx) {
	wanderPositions = positions;
	wanderPosIdx = startingIdx;
}

// ---------------------------------------------------------------------------
// The AiState classes.
// ---------------------------------------------------------------------------

// Java: protected class Sleeping (:1220-1300)

bool Mob::Sleeping::act(bool enemyInFOV, bool justAlerted) {
	(void)justAlerted;
	// debuffs cause mobs to wake as well
	for (const spd::Ref<buffs::Buff>& b : mob_.buffs()) {
		if (b->type == buffs::Buff::buffType::NEGATIVE) {
			awaken(enemyInFOV);
			if (mob_.state == mob_.SLEEPING) {
				mob_.spend(TICK);  // wait if we can't wake up for some reason
			}
			return true;
		}
	}

	// can be awoken by the least stealthy hostile present, not necessarily
	// just our target
	if (enemyInFOV ||
	    (mob_.enemy != nullptr && mob_.enemy->invisible > 0)) {

		float highestChance = std::numeric_limits<float>::infinity();
		Char* closestHostile = nullptr;

		for (const spd::Ref<Actor>& a : Actor::chars()) {
			Char* const ch = a->asChar();
			SPD_ASSERT(ch != nullptr,
			           "Mob::Sleeping::act: chars() held a non-Char");
			if (mob_.fovAt(ch->pos) && ch->invisible == 0 &&
			    ch->alignment != mob_.alignment &&
			    ch->alignment != Alignment::NEUTRAL) {
				float bestChance = detectionChance(ch);
				// silent steps rogue talent, which also applies to
				// rogue's shadow clone. Java: (ch instanceof Hero ||
				// ch instanceof ShadowClone.ShadowAlly) &&
				// Dungeon.hero.hasTalent(Talent.SILENT_STEPS).
				const bool isHeroOrShadow =
				    ch->asHero() != nullptr ||
				    std::strcmp(ch->javaClassName(), kShadowAlly) == 0;
				// Java dereferences Dungeon.hero here; a hero Char
				// without the Dungeon.hero field is a headless-wiring
				// state, so the read is guarded (the same policy as
				// Mob::die()'s talent reads).
				if (isHeroOrShadow && Dungeon::hero != nullptr &&
				    Dungeon::hero->hasTalent(
				        hero::Talent::SILENT_STEPS)) {
					if (mob_.distance(*ch) >=
					    4 - Dungeon::hero->pointsInTalent(
					            hero::Talent::SILENT_STEPS)) {
						bestChance =
						    std::numeric_limits<float>::infinity();
					}
				}
				// flying characters are naturally stealthy
				if (ch->flying && mob_.distance(*ch) >= 2) {
					bestChance = std::numeric_limits<float>::infinity();
				}
				if (bestChance < highestChance) {
					highestChance = bestChance;
					closestHostile = ch;
				}
			}
		}

		if (closestHostile != nullptr &&
		    Random::Float() < detectionChance(closestHostile)) {
			awaken(enemyInFOV);
			if (mob_.state == mob_.SLEEPING) {
				mob_.spend(TICK);
			}
			return true;
		}
	}

	mob_.enemySeen = false;
	mob_.spend(TICK);
	return true;
}

// chance is 1 in (distance + stealth)
float Mob::Sleeping::detectionChance(Char* enemy) {
	return 1.0f /
	       (static_cast<float>(mob_.distance(*enemy)) + enemy->stealth());
}

void Mob::Sleeping::awaken(bool enemyInFOV) {
	if (enemyInFOV) {
		mob_.enemySeen = true;
		mob_.notice();
		mob_.state = mob_.HUNTING;
		mob_.target = mob_.enemy->pos;
	} else {
		mob_.notice();
		mob_.state = mob_.WANDERING;
		if (!Dungeon::level) {
			spd::throwJavaException(
				"NullPointerException",
				"Mob::Sleeping::awaken(): Dungeon.level is null");
		}
		mob_.target = Dungeon::level->randomDestination(&mob_);
	}

	mob_.spend(TIME_TO_WAKE_UP);
}

// Java: protected class Wandering (:1302-1354)

bool Mob::Wandering::act(bool enemyInFOV, bool justAlerted) {
	if (enemyInFOV &&
	    (justAlerted || Random::Float() < detectionChance(mob_.enemy))) {
		return noticeEnemy();
	}
	return continueWandering();
}

// chance is 1 in (distance/2 + stealth)
float Mob::Wandering::detectionChance(Char* enemy) {
	return 1.0f / (static_cast<float>(mob_.distance(*enemy)) / 2.0f +
	               enemy->stealth());
}

bool Mob::Wandering::noticeEnemy() {
	mob_.enemySeen = true;

	mob_.notice();
	mob_.alerted = true;
	mob_.state = mob_.HUNTING;
	mob_.target = mob_.enemy->pos;

	return true;
}

bool Mob::Wandering::continueWandering() {
	mob_.enemySeen = false;

	const int oldPos = mob_.pos;
	if (mob_.target != -1 && mob_.getCloser(mob_.target)) {
		mob_.spend(1.0f / mob_.speed());
		return mob_.moveSprite(oldPos, mob_.pos);
	}
	mob_.target = randomDestination();
	mob_.spend(TICK);
	return true;
}

int Mob::Wandering::randomDestination() {
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"Mob::Wandering::randomDestination(): Dungeon.level is null");
	}
	return Dungeon::level->randomDestination(&mob_);
}

// Java: protected class Investigating extends Wandering (:1464-1487)

bool Mob::Investigating::act(bool enemyInFOV, bool justAlerted) {
	if (enemyInFOV) {
		mob_.target = mob_.enemy->pos;
	} else {
		// we lose our target BEFORE reaching their last known position
		if (mob_.requireLevel().distance(mob_.pos, mob_.target) <= 1) {
			if (mob_.spriteField() != nullptr) {
				// Java: sprite.showLost(); (Mob.java:1475)
				mob_.spriteField()->showLost();
			}
			mob_.state = mob_.WANDERING;
			mob_.target =
				static_cast<Wandering&>(*mob_.WANDERING).randomDestination();
			mob_.spend(TICK);
			return true;
		}
	}
	return Wandering::act(enemyInFOV, justAlerted);
}

// Java: protected class Hunting (:1359-1460)

bool Mob::Hunting::act(bool enemyInFOV, bool justAlerted) {
	mob_.enemySeen = enemyInFOV;
	if (enemyInFOV && !mob_.isCharmedBy(*mob_.enemy) &&
	    mob_.canAttack(mob_.enemy)) {
		mob_.recentlyAttackedBy.clear();
		mob_.target = mob_.enemy->pos;
		return mob_.doAttack(mob_.enemy);
	}

	// if we cannot attack our target, but were hit by something else that
	// is visible and attackable or closer, swap targets
	if (handleRecentAttackers()) {
		return act(true, justAlerted);
	}

	if (enemyInFOV) {
		mob_.target = mob_.enemy->pos;
	} else if (mob_.enemy == nullptr) {
		if (mob_.spriteField() != nullptr) {
			// Java: sprite.showLost(); (Mob.java:1383)
			mob_.spriteField()->showLost();
		}
		mob_.state = mob_.WANDERING;
		mob_.target =
			static_cast<Wandering&>(*mob_.WANDERING).randomDestination();
		mob_.spend(TICK);
		return true;
	}

	const int oldPos = mob_.pos;
	if (mob_.target != -1 && mob_.getCloser(mob_.target)) {
		mob_.spend(1.0f / mob_.speed());
		return mob_.moveSprite(oldPos, mob_.pos);
	}
	return handleUnreachableTarget(enemyInFOV, justAlerted);
}

bool Mob::Hunting::handleRecentAttackers() {
	bool swapped = false;
	if (!mob_.recentlyAttackedBy.isEmpty()) {
		for (Char* const ch : mob_.recentlyAttackedBy) {
			if (ch != nullptr && ch->isActive() && charsContains(ch) &&
			    mob_.alignment != ch->alignment && mob_.fovAt(ch->pos) &&
			    ch->invisible == 0 && !mob_.isCharmedBy(*ch)) {
				if (mob_.canAttack(ch) || mob_.enemy == nullptr ||
				    mob_.requireLevel().distance(mob_.pos, ch->pos) <
				        mob_.requireLevel().distance(mob_.pos,
				                                     mob_.enemy->pos)) {
					mob_.enemy = ch;
					mob_.target = ch->pos;
					swapped = true;
				}
			}
		}
		mob_.recentlyAttackedBy.clear();
	}
	return swapped;
}

bool Mob::Hunting::handleUnreachableTarget(bool enemyInFOV, bool justAlerted) {
	// if we are large, and being attacked by an unreachable enemy out of FOV
	// then try to 'side-step' a bit vs. a path to them, to try and put them
	// into view
	if (mob_.enemy != nullptr &&
	    Char::hasProp(&mob_, Char::Property::LARGE) && !enemyInFOV &&
	    justAlerted) {
		levels::Level& level = mob_.requireLevel();
		PathFinder::buildDistanceMap(mob_.enemy->pos, level.passable,
		                             8);
		for (int i : PathFinder::NEIGHBOURS8) {
			const int n = mob_.pos + i;
			// Java indexes unchecked and throws at the map edge; the port
			// skips out-of-range neighbours (PathFinder.h's documented
			// no-such-cell policy).
			if (n < 0 || n >= level.length()) {
				continue;
			}
			if (level.openSpace[static_cast<size_t>(n)] &&
			    pathDistanceAt(n) <= pathDistanceAt(mob_.pos)) {
				mob_.target = n;
				return true;
			}
		}
	}

	// prevents rare infinite loop cases
	if (!recursing) {
		Char* const oldEnemy = mob_.enemy;
		mob_.enemy = nullptr;
		mob_.enemy = mob_.chooseEnemy();
		if (mob_.enemy != nullptr && mob_.enemy != oldEnemy) {
			recursing = true;
			const bool result = act(enemyInFOV, justAlerted);
			recursing = false;
			return result;
		}
	}

	mob_.spend(TICK);
	if (!enemyInFOV) {
		if (mob_.spriteField() != nullptr) {
			// Java: sprite.showLost(); (Mob.java:1454)
			mob_.spriteField()->showLost();
		}
		mob_.state = mob_.WANDERING;
		mob_.target =
			static_cast<Wandering&>(*mob_.WANDERING).randomDestination();
	}
	return true;
}

// Java: protected class Fleeing (:1489-1539)

bool Mob::Fleeing::act(bool enemyInFOV, bool justAlerted) {
	(void)justAlerted;
	mob_.enemySeen = enemyInFOV;
	// triggers escape logic when 0-dist rolls a 6 or greater.
	if (mob_.enemy == nullptr ||
	    (!enemyInFOV &&
	     1 + Random::Int(mob_.requireLevel().distance(mob_.pos, mob_.target)) >=
	         6)) {
		escaped();
		if (mob_.state != mob_.FLEEING) {
			mob_.spend(TICK);
			return true;
		}

		// if enemy isn't in FOV, keep running from their previous position.
	} else if (enemyInFOV) {
		mob_.target = mob_.enemy->pos;
	}

	const int oldPos = mob_.pos;
	if (mob_.target != -1 && mob_.getFurther(mob_.target)) {
		mob_.spend(1.0f / mob_.speed());
		return mob_.moveSprite(oldPos, mob_.pos);
	}

	mob_.spend(TICK);
	nowhereToRun();
	return true;
}

void Mob::Fleeing::escaped() {
	// does nothing by default, some enemies have special logic for this
}

// enemies will turn and fight if they have nowhere to run and aren't affected
// by terror
void Mob::Fleeing::nowhereToRun() {
	if (mob_.buff(kTerror) == nullptr && mob_.buff(kDread) == nullptr) {
		if (mob_.enemySeen) {
			if (mob_.spriteField() != nullptr) {
				// Java: sprite.showStatus(CharSprite.WARNING,
				//     Messages.get(Mob.class, "rage")); (Mob.java:1532)
				mob_.spriteField()->showStatus(
					sprites::CharSprite::WARNING,
					messages::Messages::get(mobMessageClass(), "rage"));
			}
			mob_.state = mob_.HUNTING;
		} else {
			mob_.state = mob_.WANDERING;
		}
	}
}

// Java: protected class Passive (:1541-1551)

bool Mob::Passive::act(bool enemyInFOV, bool justAlerted) {
	(void)justAlerted;
	mob_.enemySeen = enemyInFOV;
	mob_.spend(TICK);
	return true;
}

// Java: protected class StealthGameplayInvestigating extends Investigating
// (:1587-1608)

bool Mob::StealthGameplayInvestigating::act(bool enemyInFOV,
                                            bool justAlerted) {
	if (enemyInFOV) {
		mob_.investigatingTurns++;
	} else {
		mob_.investigatingTurns = 0;
	}
	return Investigating::act(enemyInFOV, justAlerted);
}

// chance is 1 in (distance/2 + stealth) at base (classic wandering), but
// reduced if enemy was only just seen
float Mob::StealthGameplayInvestigating::detectionChance(Char* enemy) {
	float chance =
		1.0f / (static_cast<float>(mob_.distance(*enemy)) / 2.0f +
		        enemy->stealth());
	if (mob_.investigatingTurns == 1 && chance <= 1.0f) {
		chance -= 0.33f;
	}
	return chance;
}

// Java: protected class StealthGameplayWandering extends Wandering
// (:1619-1691)

bool Mob::StealthGameplayWandering::act(bool enemyInFOV, bool justAlerted) {
	return Wandering::act(enemyInFOV, justAlerted);
}

float Mob::StealthGameplayWandering::detectionChance(Char* enemy) {
	levels::Level& level = mob_.requireLevel();
	// defaults to 1 in (distance + stealth) (classic sleeping detection)
	if (!level.adjacent(mob_.pos, mob_.previousPos)) {
		return 1.0f / (static_cast<float>(mob_.distance(*enemy)) +
		               enemy->stealth());
	}

	const float movementDir =
		PointF::angle(level.cellToPoint(mob_.previousPos),
		              level.cellToPoint(mob_.pos)) /
		PointF::G2R;
	const float enemyDir =
		PointF::angle(level.cellToPoint(mob_.pos),
		              level.cellToPoint(enemy->pos)) /
		PointF::G2R;
	// classic wandering detection if enemy is touching a 75 degree cone of
	// vision and within 6 tiles
	if (spd::Math::abs(enemyDir - movementDir) <= 37.5f &&
	    level.distance(mob_.pos, enemy->pos) <= 6) {
		return 1.0f / (static_cast<float>(mob_.distance(*enemy)) / 2.0f +
		               enemy->stealth());
		// classic sleeping (i.e. default) detection if enemy is touching a
		// 150 degree vision cone
	} else if (spd::Math::abs(enemyDir - movementDir) <= 75.0f) {
		return 1.0f / (static_cast<float>(mob_.distance(*enemy)) +
		               enemy->stealth());
		// otherwise uses very low chance detection (1/8 at 2 tiles, 0% at 3+)
	} else {
		const float chance =
			1.0f / static_cast<float>(spd::Math::pow(
			           static_cast<double>(mob_.distance(*enemy)) +
			               static_cast<double>(enemy->stealth()),
			           3.0));
		if (chance < 0.1f) {
			return 0.0f;
		}
		return chance;
	}
}

bool Mob::StealthGameplayWandering::noticeEnemy() {
	Wandering::noticeEnemy();
	mob_.alerted = false;
	mob_.state = mob_.INVESTIGATING;
	mob_.investigatingTurns = 0;
	if (mob_.spriteField() != nullptr) {
		// Java: sprite.showInvestigate(); (Mob.java:1658)
		mob_.spriteField()->showInvestigate();
	}
	mob_.spend(TICK);
	// hero must know if they are detected
	if (!mob_.requireLevel().heroFOV[static_cast<size_t>(mob_.pos)]) {
		// Java: Buff.affect(Dungeon.hero, CharAwareness.class, 1f).charID =
		//       id(); (Mob.java:1660-1663)
		actors::buffs::Buff::affect<items::artifacts::TalismanOfForesight::
		                                CharAwareness>(
			Dungeon::hero, kCharAwarenessName, 1.0f)
			->charID = mob_.id();
	}
	return true;
}

int Mob::StealthGameplayWandering::randomDestination() {
	// stay still by default if given no other wandering behaviour
	if (!mob_.wanderPositions.has_value()) {
		mob_.wanderPositions = std::vector<int32_t>{mob_.pos};
	}

	const size_t count = mob_.wanderPositions->size();
	if (count == 0 ||
	    mob_.wanderPosIdx < 0 ||
	    static_cast<size_t>(mob_.wanderPosIdx) >= count) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Mob::StealthGameplayWandering::randomDestination(): "
			"wanderPosIdx %d with %d positions",
			mob_.wanderPosIdx, static_cast<int>(count));
	}
	int wanderPos =
		(*mob_.wanderPositions)[static_cast<size_t>(mob_.wanderPosIdx)];
	if (wanderPos == mob_.pos) {
		if (count > 1) {
			mob_.wanderPosIdx++;
			if (static_cast<size_t>(mob_.wanderPosIdx) == count) {
				mob_.wanderPosIdx = 0;
			}
			wanderPos =
				(*mob_.wanderPositions)[static_cast<size_t>(
					mob_.wanderPosIdx)];
		} else {
			// reset this, representing the mob looking around in place
			mob_.previousPos = mob_.pos;
			if (mob_.spriteField() != nullptr) {
				// Java: sprite.idle(); (Mob.java:1686)
				mob_.spriteField()->idle();
			}
		}
	}
	return wanderPos;
}

// Java: protected class StealthGameplaySleeping extends Sleeping
// (:1693-1730)

bool Mob::StealthGameplaySleeping::act(bool enemyInFOV, bool justAlerted) {
	// stay still by default if given no other wandering behaviour
	if (!mob_.wanderPositions.has_value()) {
		mob_.wanderPositions = std::vector<int32_t>{mob_.pos};
	}
	return Sleeping::act(enemyInFOV, justAlerted);
}

void Mob::StealthGameplaySleeping::awaken(bool enemyInFOV) {
	Sleeping::awaken(enemyInFOV);
	if (mob_.state == mob_.HUNTING) {
		mob_.alerted = false;
		mob_.state = mob_.INVESTIGATING;
		mob_.investigatingTurns = 0;
		if (mob_.spriteField() != nullptr) {
			// Java: sprite.showInvestigate(); (Mob.java:1711)
			mob_.spriteField()->showInvestigate();
		}
		// hero must know if they are detected
		if (!mob_.requireLevel().heroFOV[static_cast<size_t>(mob_.pos)]) {
			// Java: Buff.affect(Dungeon.hero, CharAwareness.class,
			//       1f).charID = id(); (Mob.java:1713-1715)
			actors::buffs::Buff::affect<items::artifacts::TalismanOfForesight::
			                                CharAwareness>(
				Dungeon::hero, kCharAwarenessName, 1.0f)
				->charID = mob_.id();
		}
	}
}

// chance is 1 in (distance + stealth)^2, 0 below 10%
float Mob::StealthGameplaySleeping::detectionChance(Char* enemy) {
	const float chance =
		1.0f / static_cast<float>(spd::Math::pow(
		           static_cast<double>(mob_.distance(*enemy)) +
		               static_cast<double>(enemy->stealth()),
		           2.0));
	if (chance < 0.1f) {
		return 0.0f;
	}
	return chance;
}

// ---------------------------------------------------------------------------
// Allies (:1732-1829).
// ---------------------------------------------------------------------------

// Java: public static void holdAllies(Level level) (:1734-1736)
void Mob::holdAllies(levels::Level& level) {
	Char* const hero = Dungeon::heroChar();
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Mob::holdAllies(): Dungeon.hero is null (Java NPEs at "
			"Dungeon.hero.pos, Mob.java:1735)");
	}
	holdAllies(level, hero->pos);
}

// Java: public static void holdAllies(Level level, int holdFromPos)
// (:1738-1758)
void Mob::holdAllies(levels::Level& level, int holdFromPos) {
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"Mob::holdAllies(): Dungeon.level is null (Java NPEs at "
			"Dungeon.level.distance, Mob.java:1753)");
	}
	heldAllies.clear();
	// Java: for (Mob mob : level.mobs.toArray(new Mob[0])) -- a snapshot.
	for (const spd::Ref<Mob>& mobRef : level.mobs.toArray()) {
		Mob* const mob = mobRef.get();
		// preserve directable allies or empowered intelligent allies no
		// matter where they are
		const bool directable =
			std::strcmp(mob->javaClassName(), kDirectableAlly) == 0;
		const bool empowered =
			!directable && mob->intelligentAlly &&
			hero::abilities::cleric::PowerOfMany::getPoweredAlly() == mob;
		if (directable || empowered) {
			if (directable) {
				// The exact-name check guarantees the concrete class, so the
				// downcast is the port's no-RTTI stand-in for Java's cast.
				static_cast<npcs::DirectableAlly*>(mob)
					->clearDefensingPos();
			}
			level.mobs.remove(mobRef);
			heldAllies.add(mobRef);
			// preserve other intelligent allies if they are near the hero
		} else if (mob->alignment == Alignment::ALLY &&
		           mob->intelligentAlly &&
		           Dungeon::level->distance(holdFromPos, mob->pos) <= 5) {
			level.mobs.remove(mobRef);
			heldAllies.add(mobRef);
		}
	}
}

// Java: public static void restoreAllies(Level level, int pos) (:1760-1762)
void Mob::restoreAllies(levels::Level& level, int pos) {
	restoreAllies(level, pos, -1);
}

// Java: public static void restoreAllies(Level level, int pos,
//     int gravitatePos) (:1764-1825)
void Mob::restoreAllies(levels::Level& level, int pos, int gravitatePos) {
	if (!heldAllies.isEmpty()) {
		if (!Dungeon::level) {
			spd::throwJavaException(
				"NullPointerException",
				"Mob::restoreAllies(): Dungeon.level is null");
		}

		std::vector<int32_t> candidatePositions;
		for (int i : PathFinder::NEIGHBOURS8) {
			const int cell = i + pos;
			// Java indexes unchecked and throws at the map edge; the port
			// skips out-of-range neighbours (PathFinder.h's policy).
			if (cell < 0 || cell >= Dungeon::level->length()) {
				continue;
			}
			if (!Dungeon::level->solid[static_cast<size_t>(cell)] &&
			    !Dungeon::level->avoid[static_cast<size_t>(cell)] &&
			    level.findMob(cell) == nullptr) {
				candidatePositions.push_back(cell);
			}
		}

		// gravitate pos sets a preferred location for allies to be closer to
		if (gravitatePos == -1) {
			// Java: Collections.shuffle(candidatePositions) -- an unseeded
			// java.util.Random, i.e. not reproducible in Java either. The
			// port pins the game's seeded Random instead (documented
			// divergence, same policy as HashMap iteration order).
			Random::shuffle(candidatePositions);
		} else {
			// Java: Collections.sort, a stable sort by distance.
			std::stable_sort(
				candidatePositions.begin(), candidatePositions.end(),
				[gravitatePos](int32_t t1, int32_t t2) {
					return Dungeon::level->distance(gravitatePos, t1) <
					       Dungeon::level->distance(gravitatePos, t2);
				});
		}

		// Java: if (Stasis.getStasisAlly() != null) ... -- Stasis is
		// unported and no stasis ally can exist; treated as null.

		// Java: if (Stasis.getStasisAlly() != null) { for each mob with a
		// PowerBuff, detach it } (:1787-1794).
		if (hero::spells::Stasis::getStasisAlly() != nullptr) {
			for (const spd::Ref<Mob>& mobRef :
			     Dungeon::level->mobs.toArray()) {
				const spd::Ref<buffs::Buff> pb =
					mobRef->buff(kPowerBuff);
				if (pb != nullptr) {
					static_cast<hero::abilities::cleric::PowerBuff*>(
						pb.get())
						->detach();
				}
			}
		}

		for (const spd::Ref<Mob>& ally : heldAllies) {
			// can only have one empowered ally at once, prioritize incoming
			// ally
			if (ally->buff(kPowerBuff) != nullptr) {
				for (const spd::Ref<Mob>& mobRef :
				     Dungeon::level->mobs.toArray()) {
					const spd::Ref<buffs::Buff> pb =
						mobRef->buff(kPowerBuff);
					if (pb != nullptr) {
						static_cast<hero::abilities::cleric::PowerBuff*>(
							pb.get())
							->detach();
					}
				}
			}

			level.mobs.add(ally);
			ally->state = ally->WANDERING;

			if (!candidatePositions.empty()) {
				ally->pos = candidatePositions.front();
				candidatePositions.erase(candidatePositions.begin());
			} else {
				ally->pos = pos;
			}
			if (ally->spriteField() != nullptr) {
				// Java: ally.sprite.place(ally.pos); (:1815)
				ally->spriteField()->place(ally->pos);
			}

			if (ally->fieldOfView.size() !=
			    static_cast<size_t>(level.length())) {
				ally->fieldOfView.assign(static_cast<size_t>(level.length()),
				                         0);
			}
			Dungeon::level->updateFieldOfView(*ally, ally->fieldOfView);
		}
	}
	heldAllies.clear();
}

// Java: public static void clearHeldAllies() (:1827-1829)
void Mob::clearHeldAllies() {
	heldAllies.clear();
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
