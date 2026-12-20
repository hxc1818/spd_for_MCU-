// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.Char
// (SPN v4.0.3), HEADLESS CORE IMPLEMENTATION.
//
// Char.h owns the port's scope, the representation decisions and the full
// NOT-PORTED list; this file implements exactly the surface declared there,
// with the Java line numbers cited at every behaviour that could drift.
//
// NAMING: Java's add(Buff buff) declares a parameter named `buff` next to a
// method named buff(), which Java allows because fields, methods and locals
// live in different namespaces. C++ has one namespace for locals, so inside
// the member bodies the parameter hides the method and every query call is
// spelled this->buff(...) -- visually noisier, semantically identical, and
// the shadowing checker never sees a call site (it only flags param==
// method-name on Class::method definitions that call the name unqualified).
//
// Save keys and name queries: the exact dotted Java spellings, verbatim.
// The tracker/effect classes they name (Charm, Dread, Terror, SnipersMark,
// the talent trackers, DeathMarkTracker, Slow, Chill, Speed, timeFreeze,
// TimeBubble, Cleanse, SpectatorFreeze, LostInventory) have no C++ port yet
// and CANNOT be instantiated through the registry (their stub factories are
// fatal). A query answering "yes" therefore means a test double or a
// hand-registered subclass is attached, and the bodies below either model
// the interaction through a seam (buffObject(), :1099-1118) or refuse
// loudly (the time-math gates) -- never half-apply an unported behaviour.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ArcaneArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AscensionChallenge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Berserk.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bleeding.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ChampionEnemy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Charm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Chill.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Dread.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FireImbue.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FrostImbue.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LifeLink.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Momentum.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Paralysis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Preparation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ShieldBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Terror.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/rogue/DeathMark.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/warrior/Endure.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/BeamingRay.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/ShieldOfLight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/BrokenSeal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/TimekeepersHourglass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Bulk.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/AntiMagic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Flow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Obfuscation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Swiftness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Viscosity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfElements.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/FerretTuft.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/EnchantmentProc.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Grim.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Kinetic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Vorpal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Splash.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ShadowParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Earthroot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Swiftthistle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TargetHealthIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/Random.h"
#include "game/com/watabou/noosa/audio/Sample.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {

// ---------------------------------------------------------------------------
// Save keys (:332-337). Java declares TAG_SHLD = "SHLD" alongside these but
// the base Char never writes it (the shield bookkeeping that used it lives
// in the unported combat family), so it is not re-declared here; Hero's port
// can spell its own keys the day it lands.
//
// The effect/tracker names: exactly Java's getClass().getName() -- top-level
// classes are dotted, member classes keep Java's binary '$' (the spelling
// each class's own javaClassName() uses; see e.g. ChampionEnemy.h). A name
// with the wrong separator silently never matches. timeFreeze is a NON-static member
// class in Java (TimekeepersHourglass.java:350), so Java's own Bundle skips
// it in the registry -- but spendConstant() still queries it by name, and
// the port spells it the same way.
// ---------------------------------------------------------------------------

namespace {

const char* const POS = "pos";               // :332
const char* const PREV_POS = "prev_pos";     // :333
const char* const TAG_HP = "HP";             // :334
const char* const TAG_HT = "HT";             // :335
const char* const BUFFS = "buffs";           // :337

const char* const kCleanse =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
	"PotionOfCleansing.Cleanse";
const char* const kAllyBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AllyBuff";
const char* const kLostInventory =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LostInventory";
const char* const kSpectatorFreeze =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist."
	"Challenge.SpectatorFreeze";

const char* const kCharm =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Charm";
const char* const kDread =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Dread";
const char* const kTerror =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror";
const char* const kSnipersMark =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.SnipersMark";
const char* const kFollowupStrikeTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"FollowupStrikeTracker";
const char* const kDeadlyFollowupTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"DeadlyFollowupTracker";
const char* const kDeathMarkTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.rogue."
	"DeathMark$DeathMarkTracker";

const char* const kSlow =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Slow";
const char* const kChill =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Chill";
const char* const kSpeed =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Speed";
const char* const kTimeFreeze =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TimekeepersHourglass$timeFreeze";
const char* const kTimeBubble =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle$TimeBubble";

// speed()'s buff factors (Char.java:770-783) and move()'s Vertigo gate.
const char* const kCripple =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";
const char* const kStamina =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Stamina";
const char* const kAdrenaline =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Adrenaline";
const char* const kHaste =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Haste";
const char* const kVertigo =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Vertigo";

// isInvulnerable()'s second buff (SpectatorFreeze is declared above with the
// other pre-existing names).
const char* const kInvulnerability =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Invulnerability";

// properties()'s one buff-derived property (Char.java:1407-1409). ChampionEnemy's
// nested classes keep Java's binary '$' spelling (ChampionEnemy.h), so the
// exact-class query must use it too.
const char* const kChampionGiant =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"ChampionEnemy$Giant";

// Java's `new HashSet<>(c)` dedups at merge time; the port's name lists are
// ArrayLists, so the merge reproduces the Set semantics with this helper.
// Every entry added to a resistance/immunity list goes through it.
void addAllDistinct(spd::ArrayList<spd::String>& dst,
                    const spd::ArrayList<spd::String>& src) {
	for (const spd::String& s : src) {
		if (!dst.contains(s)) {
			dst.add(s);
		}
	}
}

// Char's message chain (Object -> Actor -> Char) for Messages.get(this, ...).
// Shared by name() and the sprite status lines.
const messages::MessageClass* charMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                 nullptr};
	static const messages::MessageClass kActorClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObjectClass};
	static const messages::MessageClass kCharClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Char", &kActorClass};
	return &kCharClass;
}

// ---------------------------------------------------------------------------
// Combat constants: dotted Java class names (the -fno-rtti class identity).
// ---------------------------------------------------------------------------

const char* const kHero =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";
const char* const kAscensionChallenge =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AscensionChallenge";

// attack()
const char* const kPreparation =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Preparation";
const char* const kIlluminated =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.GuidingLight$"
	"Illuminated";
const char* const kBerserk =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Berserk";
const char* const kFury =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Fury";
const char* const kPowerBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"PowerOfMany$PowerBuff";
const char* const kChampionEnemy =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ChampionEnemy";
const char* const kEndureTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.warrior."
	"Endure$EndureTracker";
const char* const kChallengeArena =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfChallenge$ChallengeArena";
const char* const kAuraBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"AuraOfProtection$AuraBuff";
const char* const kLifeLinkSpellBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"LifeLinkSpell$LifeLinkSpellBuff";
const char* const kMeditateResistance =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy$MonkAbility$"
	"Meditate$MeditateResistance";
const char* const kWeakness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Weakness";
const char* const kVulnerable =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Vulnerable";
const char* const kViscosityTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Viscosity$"
	"ViscosityTracker";
const char* const kFireImbue =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FireImbue";
const char* const kFrostImbue =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FrostImbue";
const char* const kCombinedLethality =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"CombinedLethalityAbilityTracker";
const char* const kMissileWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"MissileWeapon";
const char* const kMonkUnarmedTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy$MonkAbility$"
	"UnarmedAbilityTracker";
const char* const kBeamingRayBoost =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.BeamingRay$"
	"BeamingRayBoost";
const char* const kBruteRage =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Brute$BruteRage";
const char* const kMeleeWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MeleeWeapon";

// hit()
const char* const kBless =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bless";
const char* const kHex =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hex";
const char* const kDaze =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Daze";
const char* const kMonkFocus =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy$MonkAbility$"
	"Focus$FocusBuff";

// damage()
const char* const kLifeLink =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LifeLink";
const char* const kHunger =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hunger";
const char* const kFrost =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Frost";
const char* const kMagicalSleep =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicalSleep";
const char* const kSickleHarvestBleedTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Sickle$"
	"HarvestBleedTracker";
const char* const kVorpalTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Vorpal$"
	"VorpalTracker";
const char* const kGrimTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Grim$"
	"GrimTracker";
const char* const kKineticTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Kinetic$"
	"KineticTracker";
const char* const kConservedDamage =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Kinetic$"
	"ConservedDamage";
const char* const kVorpal =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Vorpal";
const char* const kBrokenSealWarriorShield =
	"com.shatteredpixel.shatteredpixeldungeon.items.BrokenSeal$WarriorShield";
const char* const kBleeding =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";
const char* const kArcaneArmor =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ArcaneArmor";

// damage()'s floating-damage icon block (Char.java:1024-1066): the source
// classes that pick a specific icon. Each is a dotted Java name compared
// through DamageSource::isInstanceOf (Java's `src instanceof ...`).
const char* const kPickaxe =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Pickaxe";
const char* const kElectricity =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Electricity";
const char* const kGeyserTrap =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.GeyserTrap";
const char* const kStormCloud =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.StormCloud";
const char* const kToxicGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas";
const char* const kCorrosion =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Corrosion";
const char* const kPoison =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";
const char* const kOoze =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Ooze";
const char* const kDeferredDamage =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Viscosity$"
	"DeferedDamage";
const char* const kCorruption =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Corruption";

// Java's Chasm.class: the level feature is not a Bundlable, so the -fno-rtti
// form is its dotted name (also used by die()'s sprite-skip test).
const char* const kChasm =
	"com.shatteredpixel.shatteredpixeldungeon.levels.features.Chasm";

// Java (:1077-1092): NO_ARMOR_PHYSICAL_SOURCES -- a HashSet<Class> tested with
// contains(src.getClass()), i.e. EXACT class identity. The port stores the
// same dotted names and compares the token's exact className, which is what
// the HashSet lookup did.
const char* const kNoArmorPhysicalSources[] = {
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalSpire$"
	"SpireSpike",
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGeomancer$"
	"Boulder",
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGeomancer$"
	"GnollRockFall",
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.GnollRockfallTrap",
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$"
	"KingDamager",
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$Summoning",
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LifeLink",
	kChasm,
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfBlastWave$"
	"Knockback",
	"com.shatteredpixel.shatteredpixeldungeon.items.Heap",
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Necromancer$"
	"SummoningBlockDamage",
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.DriedRose$"
	"GhostHero$NoRoseDamage",
};

// The Messages class chain for the two status lines that name a buff key:
// Messages.get(Preparation.class, "assassinated") and
// Messages.get(CombinedLethalityAbilityTracker.class, "executed").
const messages::MessageClass kObjectMessageClass{"java.lang.Object", nullptr};
const messages::MessageClass kActorMessageClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor",
	&kObjectMessageClass};
const messages::MessageClass kBuffMessageClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff",
	&kActorMessageClass};
const messages::MessageClass kPreparationMessageClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Preparation",
	&kBuffMessageClass};
const messages::MessageClass kFlavourBuffMessageClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.FlavourBuff",
	&kBuffMessageClass};
const messages::MessageClass kCombinedLethalityMessageClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"CombinedLethalityAbilityTracker",
	&kFlavourBuffMessageClass};
const messages::MessageClass kLifeLinkMessageClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LifeLink",
	&kBuffMessageClass};

// damage()'s defenseProc() constants follow.
const char* const kEarthrootArmor =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Earthroot$Armor";
const char* const kShieldOfLightTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.ShieldOfLight$"
	"ShieldOfLightTracker";

// glyphLevel()/isImmune()
const char* const kBrimstone =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Brimstone";
const char* const kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";

// ShieldBuff bookkeeping (the class is ported in this batch).
const char* const kShieldBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ShieldBuff";

// attack()'s hero-death tail: the friendly-magic sources whose names stand in
// for Java's instanceof (none of the three has a subclass in the Java tree).
const char* const kEarthGuardian =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfLivingEarth$"
	"EarthGuardian";
const char* const kMirrorImage =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.MirrorImage";
const char* const kPrismaticImage =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.PrismaticImage";

// Java's cause.getClass() for Dungeon::fail/Rankings: the port's Class token.
// A name the registry does not know has no C++ Class; Java always had one, so
// this is a loud port refusal rather than a null handed to Rankings.
const spd::Class* classOf(const char* javaClassName) {
	const spd::Class* const cls = spd::findClass(javaClassName);
	if (cls == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"%s is not registered in the port's class registry",
			javaClassName);
	}
	return cls;
}
const spd::Class* classOf(const Char& ch) {
	return classOf(ch.javaClassName());
}



}  // namespace

// ---------------------------------------------------------------------------
// The Actor seam.
// ---------------------------------------------------------------------------

// Java: `((Char) x).buffs()` (:280 upcast, :1183-1185 body). The hook's
// element type is Ref<Actor> because Actor.h only forward-declares Char;
// the upcast is the same blind cast Java performs.
std::vector<spd::Ref<Actor>> Char::charBuffs() const {
	std::vector<spd::Ref<Actor>> out;
	out.reserve(buffs_.vec().size());
	for (const spd::Ref<buffs::Buff>& b : buffs_.vec()) {
		out.push_back(b);
	}
	return out;
}

// Java: protected boolean act() (:197-209). Resizes fieldOfView to the level,
// refreshes it, and throws items off an IMMOVABLE char. The FOV update is now
// real (Level::updateFieldOfView's mob branch); throwItems() is the loud
// refusal, and only an IMMOVABLE char reaches it.
bool Char::act() {
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"Char::act(): Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.length, Char.java:199)");
	}
	const size_t len = static_cast<size_t>(Dungeon::level->length());
	if (fieldOfView.size() != len) {
		fieldOfView.assign(len, 0);
	}
	Dungeon::level->updateFieldOfView(*this, fieldOfView);

	// Java: if (properties().contains(Property.IMMOVABLE)) throwItems();
	if (properties().contains(Property::IMMOVABLE)) {
		throwItems();
	}
	return false;
}

// ---------------------------------------------------------------------------
// Name and interaction (:228-310).
// ---------------------------------------------------------------------------

// Java: Messages.get(this, "name") (:228-230). The port's class identity is
// the explicit MessageClass chain; Char's own chain is Object -> Actor ->
// Char. A subclass whose Java message chain differs overrides name() (Mimic
// does); there is no RTTI to pick the runtime class here.
spd::String Char::name() {
	return messages::Messages::get(charMessageClass(), "name");
}

// Java: canInteract(Char c) (:232-243). Both branches are fully ported: the
// adjacency test and the hero's ALLY_WARP talent.
bool Char::canInteract(Char* c) {
	if (c == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "Char::canInteract(): c is null");
	}
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"Char::canInteract(): Dungeon.level is null (Char.java:233)");
	}
	if (Dungeon::level->adjacent(pos, c->pos)) {
		return true;
	}
	if (c == Dungeon::hero.get() && alignment == Alignment::ALLY &&
	    !hasProp(this, Property::IMMOVABLE)) {
		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Char::canInteract(): Dungeon.hero is null (Char.java:238)");
		}
		if (Dungeon::level->distance(pos, c->pos) <=
		    2 * Dungeon::hero->pointsInTalent(hero::Talent::ALLY_WARP)) {
			return true;
		}
	}
	return false;
}

// Java: interact(Char c) (:246-310) -- swaps places by default.
//
// PORTED: the hazard/room/immovable gates, the ALLY_WARP warp branch up to
// Dungeon.observe(), the paralysis/root/Vertigo gate and the swap (moveSprite,
// both moves, both sprite moves, the spend and the Freerunner Momentum stack).
// SEAMS: Dungeon.observe() (:280) is still a loud stub unless a test hook is
// installed; GameScene.updateFog() (:281) is rendering-only and skipped, the
// same policy as DisplacingDart.
bool Char::interact(Char* c) {
	if (c == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "Char::interact(): c is null");
	}
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"Char::interact(): Dungeon.level is null (Char.java:250)");
	}
	levels::Level& level = *Dungeon::level;

	// don't allow char to swap onto hazard unless they're flying
	// you can swap onto a hazard though, as you're not the one instigating
	if (!level.passable[static_cast<size_t>(pos)] && !c->flying) {
		return true;
	}

	// can't swap into a space without room
	if ((properties().contains(Property::LARGE) &&
	     !level.openSpace[static_cast<size_t>(c->pos)]) ||
	    (c->properties().contains(Property::LARGE) &&
	     !level.openSpace[static_cast<size_t>(pos)])) {
		return true;
	}

	// we do a little raw position shuffling here so that the characters are
	// never on the same cell when logic such as occupyCell() is triggered
	const int32_t oldPos = pos;
	const int32_t newPos = c->pos;

	// can't swap or ally warp if either char is immovable
	if (hasProp(this, Property::IMMOVABLE) ||
	    hasProp(c, Property::IMMOVABLE)) {
		return true;
	}

	// warp instantly with allies in this case
	if (c == Dungeon::hero.get() &&
	    Dungeon::hero->hasTalent(hero::Talent::ALLY_WARP)) {
		spd::game::com::watabou::utils::PathFinder::buildDistanceMap(
			c->pos, spd::game::com::watabou::utils::BArray::or_(level.passable, level.avoid,
			                                    nullptr));
		if (spd::game::com::watabou::utils::PathFinder::distance[static_cast<size_t>(pos)] == INT32_MAX) {
			return true;
		}
		pos = newPos;
		c->pos = oldPos;
		items::scrolls::ScrollOfTeleportation::appear(*this, newPos);
		items::scrolls::ScrollOfTeleportation::appear(*c, oldPos);
		Dungeon::observe();
		// Java: GameScene.updateFog(); -- rendering only, skipped.
		return true;
	}

	// can't swap places if one char has restricted movement
	if (paralysed > 0 || c->paralysed > 0 || rooted || c->rooted ||
	    this->buff(kVertigo) != nullptr ||
	    c->buff(kVertigo) != nullptr) {
		return true;
	}

	c->pos = oldPos;
	moveSprite(oldPos, newPos);
	move(newPos);

	c->pos = newPos;
	if (c->sprite != nullptr) {
		// Java: c.sprite.move( newPos, oldPos );
		c->sprite->move(newPos, oldPos);
	}
	c->move(oldPos);

	c->spend(1.0f / c->speed());

	if (c == Dungeon::hero.get()) {
		if (Dungeon::hero->subClass == hero::HeroSubClass::FREERUNNER) {
			buffs::Buff::affect<buffs::Momentum>(
				Dungeon::hero,
				"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
				"Momentum")
				->gainStack();
		}
		Dungeon::hero->busy();
	}

	return true;
}

// ---------------------------------------------------------------------------
// Buff queries (:1183-1218).
// ---------------------------------------------------------------------------

// Java: public synchronized LinkedHashSet<Buff> buffs() (:1183-1185) -- a
// fresh LinkedHashSet copy, so callers iterate a snapshot.
spd::LinkedHashSet<spd::Ref<buffs::Buff>> Char::buffs() const {
	return buffs_;
}

// Java: buffs(Class<T>) (:1187-1197) -- every buff ASSIGNABLE FROM the class
// (c.isInstance(b)). The port's assignability test is the isInstanceOf()
// seam. Java returned a plain HashSet (order unspecified); the compat
// LinkedHashSet's insertion order is the port's pinned deterministic order,
// the same policy java_map.h applies to every translated HashSet.
spd::LinkedHashSet<spd::Ref<buffs::Buff>> Char::buffs(
	const char* buffName) const {
	spd::LinkedHashSet<spd::Ref<buffs::Buff>> filtered;
	for (const spd::Ref<buffs::Buff>& b : buffs_.vec()) {
		if (b->isInstanceOf(buffName)) {
			filtered.add(b);
		}
	}
	return filtered;
}

// Java: buff(Class<T>) (:1199-1208) -- the buff whose EXACT class is c, or
// null. Exact match: strcmp over the runtime javaClassName(), never
// isInstanceOf -- an attached subclass does not answer for its parent here.
spd::Ref<buffs::Buff> Char::buff(const char* buffName) const {
	for (const spd::Ref<buffs::Buff>& b : buffs_.vec()) {
		if (std::strcmp(b->javaClassName(), buffName) == 0) {
			return b;
		}
	}
	return spd::Ref<buffs::Buff>();
}

// Java: isCharmedBy(Char) (:1210-1218). The Charm-object read goes through
// the buffObject() seam, which models Java's `public int object` field
// (Charm.java:31). ch.id() lazily allocates, so the argument stays mutable.
bool Char::isCharmedBy(Char& ch) const {
	const int32_t chID = ch.id();
	for (const spd::Ref<buffs::Buff>& b : buffs_.vec()) {
		if (b->isInstanceOf(kCharm) && b->buffObject() == chID) {
			return true;
		}
	}
	return false;
}

// ---------------------------------------------------------------------------
// Membership (:1220-1281).
// ---------------------------------------------------------------------------

// Java: public synchronized boolean add(Buff) (:1220-1254), the three gates
// in their exact order.
bool Char::add(const spd::Ref<buffs::Buff>& buff) {

	// Gate 1 (:1222-1228): while Cleansed, NEGATIVE buffs are refused
	// unless they are an AllyBuff (abstract -- a name query only) or a
	// LostInventory.
	if (this->buff(kCleanse) != nullptr) {
		if (buff->type == buffs::Buff::buffType::NEGATIVE &&
		    !buff->isInstanceOf(kAllyBuff) &&
		    !buff->isInstanceOf(kLostInventory)) {
			return false;
		}
	}

	// Gate 2 (:1230-1232), verbatim: the freeze only bites when the game
	// is loaded (sprite != null).
	if (sprite != nullptr && this->buff(kSpectatorFreeze) != nullptr) {
		return false;  // can't add buffs while frozen and game is loaded
	}

	buffs_.add(buff);
	// Java: if (Actor.chars().contains(this)) Actor.add(buff) (:1235) --
	// a buff of an UNSCHEDULED char joins the set but not the scheduler;
	// Actor::add(char) later schedules the whole set via charBuffs().
	if (Actor::chars().contains(selfRefAsActor())) {
		Actor::add(buff);
	}

	// The announce block (:1237-1250): showStatus + Messages.titleCase on
	// the sprite, exactly like Java. A sprite-less char (headless world)
	// skips it, same as Java's null check; the actual floating text needs
	// GameScene's statuses group (CharSprite::showStatus is a no-op without
	// a scene, like Java's null GameScene.status()).
	if (sprite != nullptr && sprite->alive && buff->announced) {
		const spd::String title =
			messages::Messages::titleCase(buff->name());
		switch (buff->type) {
		case buffs::Buff::buffType::POSITIVE:
			sprite->showStatus(sprites::CharSprite::POSITIVE, title);
			break;
		case buffs::Buff::buffType::NEGATIVE:
			sprite->showStatus(sprites::CharSprite::WARNING, title);
			break;
		case buffs::Buff::buffType::NEUTRAL:
		default:
			sprite->showStatus(sprites::CharSprite::NEUTRAL, title);
			break;
		}
	}

	return true;
}

// Java: remove(Buff) (:1256-1262) -- always true, in Java's words.
bool Char::remove(const spd::Ref<buffs::Buff>& buff) {
	buffs_.remove(buff);
	Actor::remove(buff);
	return true;
}

// Java: remove(Class<? extends Buff>) (:1264-1268) -- detach every
// assignable buff. buffs(name) already returned a copy, so the iteration is
// a snapshot exactly like Java's.
void Char::remove(const char* buffName) {
	const spd::LinkedHashSet<spd::Ref<buffs::Buff>> matches =
		this->buffs(buffName);
	for (const spd::Ref<buffs::Buff>& b : matches) {
		remove(b);
	}
}

// Java: @Override protected synchronized void onRemove() (:1270-1275) --
// Actor::remove(char) lands here; detach every buff. The snapshot is
// Java's toArray() -- detach() mutates the set, so the live set cannot be
// iterated.
void Char::onRemove() {
	const spd::ArrayList<spd::Ref<buffs::Buff>> snapshot = buffs_.toArray();
	for (const spd::Ref<buffs::Buff>& b : snapshot) {
		b->detach();
	}
}

// Java: updateSpriteState() (:1277-1281) -- LIVE iteration over the set
// (Java's for-each, no copy). A fx() override that adds or removes buffs
// during the walk would have thrown ConcurrentModificationException in
// Java; the port does not check and the default fx() is a no-op, so the
// divergence only exists for future fx overrides, like Java's own CME did.
void Char::updateSpriteState() {
	for (const spd::Ref<buffs::Buff>& b : buffs_.vec()) {
		b->fx(true);
	}
}

// ---------------------------------------------------------------------------
// Death (:1094-1147).
// ---------------------------------------------------------------------------

// Java: destroy() (:1094-1120). The six tracker clauses (:1098-1119) are
// one loop over the exact same names: Java's clause does
// `ch.buff(X) != null && ch.buff(X).object == id()` and then
// `ch.buff(X).detach()` -- three lookups that cannot disagree (buff() is a
// pure read) -- so the single cached lookup is behaviour-identical.
// The chars() snapshot is Java's toArray(new Char[0]): detach() mutates
// chars_ through Actor::remove, so the live set cannot be iterated.
void Char::destroy() {
	HP = 0;
	Actor::remove(selfRefAsActor());

	const char* const kTrackers[] = {
		kCharm, kDread, kTerror, kSnipersMark,
		kFollowupStrikeTracker, kDeadlyFollowupTracker};

	const int32_t myId = id();
	const spd::ArrayList<spd::Ref<Actor>> charsSnapshot =
		Actor::chars().toArray();
	for (const spd::Ref<Actor>& chRef : charsSnapshot) {
		Char* const ch = chRef->asChar();
		// Every member of chars_ claimed asChar() != null on the way in
		// (Actor::add only joins chars on that branch, Actor.cpp:447).
		SPD_ASSERT(ch != nullptr, "chars() held a non-Char");
		for (const char* const tracker : kTrackers) {
			const spd::Ref<buffs::Buff> b = ch->buff(tracker);
			if (b != nullptr && b->buffObject() == myId) {
				b->detach();
			}
		}
	}
}

// Java: die(Object src) (:1122-1134), the cause-carrying entry point. The
// port's override point is the parameterless die() every subclass overrides,
// so the token is threaded through deathCause_ for the duration of that call
// (and read back by a subclass override that needs Java's cause tests). It is
// restored afterwards, so a nested die() (a sprite callback, a life-link) sees
// its own cause and a subclass that returns early leaves no stale token.
void Char::die(const DamageSource& src) {
	const DamageSource* const saved = deathCause_;
	deathCause_ = &src;
	die();
	deathCause_ = saved;
}

// Java: die(Object src) (:1122-1134). The DeathMarkTracker block (:1123-1126)
// runs the ported detachOnDeath() (DeathMark.java:210-224); destroy() follows.
// Java wraps the sprite block in `if (src != Chasm.class)` -- a Chasm death
// has no sprite animation and no fall -- so the token carried by
// die(const DamageSource&) is tested for the exact Chasm class here. The
// `sprite instanceof MobSprite` check runs through MobSprite::asMobSprite()
// (the -fno-rtti identity stand-in).
void Char::die() {
	if (const spd::Ref<buffs::Buff> mark = this->buff(kDeathMarkTracker)) {
		static_cast<hero::abilities::rogue::DeathMarkTracker*>(mark.get())
			->detachOnDeath();
	}
	destroy();
	// Java: if (src != Chasm.class) -- exact class identity, not
	// instanceof (Chasm has no subclasses).
	const bool chasmSource =
		deathCause_ != nullptr &&
		std::strcmp(deathCause_->className, kChasm) == 0;
	if (sprite != nullptr && !chasmSource) {
		sprite->die();
		// Java (:1130-1132): !flying && Dungeon.level != null &&
		// sprite instanceof MobSprite && Dungeon.level.map[pos] ==
		// Terrain.CHASM -> ((MobSprite)sprite).fall(). -fno-rtti: the exact
		// identity lookup stands in for the instanceof (see MobSprite.h).
		sprites::MobSprite* const mobSprite =
			sprites::MobSprite::asMobSprite(sprite);
		if (!flying && Dungeon::level != nullptr && mobSprite != nullptr &&
		    pos >= 0 &&
		    static_cast<size_t>(pos) < Dungeon::level->map.size() &&
		    Dungeon::level->map[static_cast<size_t>(pos)] ==
		        levels::Terrain::CHASM) {
			mobSprite->fall();
		}
	}
}

// Java: isAlive() (:1141-1143) -- HP > 0 || deathMarked, with the flag
// cached so drawing never calls buff() (the perf comment at :1136-1138).
bool Char::isAlive() const {
	return HP > 0 || deathMarked;
}

// Java: isActive() (:1145-1147) -- isAlive(), nothing more.
bool Char::isActive() const {
	return isAlive();
}

// ---------------------------------------------------------------------------
// Time-math shadows (:1149-1181). C++ SHADOWS, NOT VIRTUAL OVERRIDES -- see
// the divergence note on the declarations in Char.h. Java routes the time into
// an attached TimekeepersHourglass.timeFreeze or Swiftthistle.TimeBubble before
// the actor clock; both processTime() bodies are ported, so the routing is real.
// ---------------------------------------------------------------------------

void Char::spendConstant(float time) {
	if (const spd::Ref<buffs::Buff> freeze = this->buff(kTimeFreeze)) {
		static_cast<items::artifacts::TimekeepersHourglass::timeFreeze*>(
			freeze.get())
			->processTime(time);
		return;
	}

	if (const spd::Ref<buffs::Buff> bubble = this->buff(kTimeBubble)) {
		static_cast<plants::Swiftthistle::TimeBubble*>(bubble.get())
			->processTime(time);
		return;
	}

	Actor::spendConstant(time);
}

void Char::spend(float time) {
	float timeScale = 1.0f;
	if (this->buff(kSlow) != nullptr) {
		// Java (:1170-1172): a static 0.5, and the else-if is the
		// "slowed and chilled do not stack" comment made executable --
		// Slow suppressing the Chill branch IS the stacking rule.
		timeScale *= 0.5f;
	} else if (const spd::Ref<buffs::Buff> chill = this->buff(kChill)) {
		// Java (:1170-1175): the else-if is the "slowed and chilled do not
		// stack" comment made executable -- Slow suppressing the Chill
		// branch IS the stacking rule. Chill is ported, so its factor is
		// evaluated exactly.
		timeScale *= static_cast<buffs::Chill*>(chill.get())->speedFactor();
	}
	if (this->buff(kSpeed) != nullptr) {
		timeScale *= 2.0f;
	}

	Actor::spend(time / timeScale);
}

// ---------------------------------------------------------------------------
// Effectiveness (:1352-1394).
// ---------------------------------------------------------------------------

namespace {

// Java: the Class literals inside Property's tables (:1413-1461). The port
// represents a class by its dotted Java binary name, so these are pure data:
// an entry naming a class with no ported instance simply never matches.
const char* const kPropGrim =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Grim";
const char* const kPropGrimTrap =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.GrimTrap";
const char* const kPropScrollOfRetribution =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
	"ScrollOfRetribution";
const char* const kPropScrollOfPsionicBlast =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfPsionicBlast";
const char* const kPropBleeding =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";
const char* const kPropToxicGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas";
const char* const kPropPoison =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";
const char* const kPropWandOfFireblast =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfFireblast";
const char* const kPropFireElemental =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental."
	"FireElemental";
const char* const kProdBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kPropBlazing =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Blazing";
const char* const kPropWandOfFrost =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfFrost";
const char* const kPropFrostElemental =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental."
	"FrostElemental";
const char* const kPropFrost =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Frost";
const char* const kPropChill =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Chill";
const char* const kPropCorrosion =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Corrosion";
const char* const kPropOoze =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Ooze";
const char* const kPropWandOfLightning =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfLightning";
const char* const kPropShocking =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Shocking";
const char* const kPropPotential =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.Potential";
const char* const kPropElectricity =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Electricity";
const char* const kPropShockingDart =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles.darts."
	"ShockingDart";
const char* const kPropShockElemental =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Elemental."
	"ShockElemental";
const char* const kPropVertigo =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Vertigo";
const char* const kPropTerror =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror";
const char* const kPropAmok =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Amok";
const char* const kPropSleep =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Sleep";
const char* const kPropParalysis =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";
const char* const kPropSlow =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Slow";
const char* const kPropSpeed =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Speed";

spd::ArrayList<spd::String> classNames(
	std::initializer_list<const char*> names) {
	spd::ArrayList<spd::String> out;
	for (const char* name : names) {
		out.add(spd::String(name));
	}
	return out;
}

}  // namespace

// Java (:1414-1441): the resistance tables. Only the constants with a
// non-empty set are listed; Java's no-arg Property() leaves the rest empty.
spd::ArrayList<spd::String> Char::propertyResistances(Property p) {
	switch (p) {
	case Property::BOSS:
		return classNames({kPropGrim, kPropGrimTrap,
		                   kPropScrollOfRetribution,
		                   kPropScrollOfPsionicBlast});
	case Property::FIERY:
		return classNames({kPropWandOfFireblast, kPropFireElemental});
	case Property::ICY:
		return classNames({kPropWandOfFrost, kPropFrostElemental});
	case Property::ACIDIC:
		return classNames({kPropCorrosion});
	case Property::ELECTRIC:
		return classNames({kPropWandOfLightning, kPropShocking,
		                   kPropPotential, kPropElectricity,
		                   kPropShockingDart, kPropShockElemental});
	default:
		return spd::ArrayList<spd::String>();
	}
}

// Java (:1414-1441): the immunity tables.
spd::ArrayList<spd::String> Char::propertyImmunities(Property p) {
	switch (p) {
	case Property::BOSS:
	case Property::MINIBOSS:
		return classNames({kAllyBuff, kDread});
	case Property::INORGANIC:
		return classNames({kPropBleeding, kPropToxicGas, kPropPoison});
	case Property::FIERY:
		return classNames({kProdBurning, kPropBlazing});
	case Property::ICY:
		return classNames({kPropFrost, kPropChill});
	case Property::ACIDIC:
		return classNames({kPropOoze});
	case Property::IMMOVABLE:
		return classNames({kPropVertigo});
	case Property::STATIC:
		return classNames({kAllyBuff, kDread, kPropTerror, kPropAmok,
		                   kCharm, kPropSleep, kPropParalysis, kPropFrost,
		                   kPropChill, kPropSlow, kPropSpeed});
	default:
		return spd::ArrayList<spd::String>();
	}
}

// Java: resist(Class effect) (:1356-1372). The property tables and
// RingOfElements.resist(this, effect) (:1371) are now wired.
// Every matching distinct entry halves ONCE (Java's HashSet dedup);
// repeated halving of 0.5f is exact in binary floating point, so the
// product is bit-identical whatever order the merge produces.
float Char::resist(const buffs::Buff& effect) const {
	spd::ArrayList<spd::String> resists;
	addAllDistinct(resists, resistances);
	for (const Property p : properties()) {
		addAllDistinct(resists, propertyResistances(p));
	}
	for (const spd::Ref<buffs::Buff>& b : buffs_.vec()) {
		addAllDistinct(resists, b->resistances());
	}

	float result = 1.0f;
	for (const spd::String& c : resists) {
		// Java: c.isAssignableFrom(effect) -- the effect instance answers.
		if (effect.isInstanceOf(c.c_str())) {
			result *= 0.5f;
		}
	}
	return result * items::rings::RingOfElements::resist(
	                    *const_cast<Char*>(this), effect);
}

// The DamageSource form of resist(): when the token carries a Buff instance
// the full isInstanceOf semantics apply; for a bare class name only an exact
// match is possible (the port has no class metadata to walk a superclass
// chain). Every damage source the port can produce is either a Char (no
// matching resistance entry names one) or a ported Buff (instance present).
float Char::resist(const DamageSource& effect) const {
	spd::ArrayList<spd::String> resists;
	addAllDistinct(resists, resistances);
	for (const Property p : properties()) {
		addAllDistinct(resists, propertyResistances(p));
	}
	for (const spd::Ref<buffs::Buff>& b : buffs_.vec()) {
		addAllDistinct(resists, b->resistances());
	}

	float result = 1.0f;
	for (const spd::String& c : resists) {
		const bool applies =
			effect.buff != nullptr
				? effect.buff->isInstanceOf(c.c_str())
				: std::strcmp(c.c_str(), effect.className) == 0;
		if (applies) {
			result *= 0.5f;
		}
	}
	// The instance overload when the token carries the Buff, exactly the
	// documented -fno-rtti reduction; a bare name uses the name overload.
	return result *
	       (effect.buff != nullptr
	            ? items::rings::RingOfElements::resist(
	                  *const_cast<Char*>(this), *effect.buff)
	            : items::rings::RingOfElements::resist(
	                  *const_cast<Char*>(this), effect.className));
}

// Java: isImmune(Class effect) (:1376-1394). Same omissions as resist():
// the properties() loop (:1378-1380). The glyphLevel(Brimstone) clause
// (:1384-1386) is ported: with no hero it is -1; with a hero it asks
// Hero::glyphLevel, which refuses only when the hero actually wears armor.
bool Char::isImmune(const buffs::Buff& effect) const {
	spd::ArrayList<spd::String> immunes;
	addAllDistinct(immunes, immunities);
	for (const Property p : properties()) {
		addAllDistinct(immunes, propertyImmunities(p));
	}
	for (const spd::Ref<buffs::Buff>& b : buffs_.vec()) {
		addAllDistinct(immunes, b->immunities());
	}
	if (const_cast<Char*>(this)->glyphLevel(kBrimstone) >= 0) {
		immunes.add(spd::String(kBurning));
	}

	for (const spd::String& c : immunes) {
		if (effect.isInstanceOf(c.c_str())) {
			return true;
		}
	}
	return false;
}

// See resist(const DamageSource&) for the class-token matching rule.
bool Char::isImmune(const DamageSource& effect) const {
	spd::ArrayList<spd::String> immunes;
	addAllDistinct(immunes, immunities);
	for (const Property p : properties()) {
		addAllDistinct(immunes, propertyImmunities(p));
	}
	for (const spd::Ref<buffs::Buff>& b : buffs_.vec()) {
		addAllDistinct(immunes, b->immunities());
	}
	if (const_cast<Char*>(this)->glyphLevel(kBrimstone) >= 0) {
		immunes.add(spd::String(kBurning));
	}

	for (const spd::String& c : immunes) {
		const bool applies =
			effect.buff != nullptr
				? effect.buff->isInstanceOf(c.c_str())
				: std::strcmp(c.c_str(), effect.className) == 0;
		if (applies) {
			return true;
		}
	}
	return false;
}

// ---------------------------------------------------------------------------
// Combat surface Mob overrides (:689-723).
// ---------------------------------------------------------------------------

// Java: public int attackSkill(Char target) (:689-691) -- 0 in the base.
int32_t Char::attackSkill(Char* target) {
	(void)target;
	return 0;
}

// Java: public int defenseSkill(Char enemy) (:693-695) -- 0 in the base.
int32_t Char::defenseSkill(Char* enemy) {
	(void)enemy;
	return 0;
}

// Java: public int drRoll() (:701-707):
//   int dr = 0; dr += Random.NormalIntRange(0, Barkskin.currentLevel(this));
// Barkskin is not ported. With no Barkskin buff attached currentLevel is 0
// (Barkskin.java:119-125), which is the only representable state -- but the
// two Random draws are KEPT (NormalIntRange always draws twice, even for an
// empty range), because dropping them would shift every later draw and break
// determinism against Java.
int32_t Char::drRoll() {
	return spd::game::com::watabou::utils::Random::NormalIntRange(0, 0);
}

// Java: public int damageRoll() (:709-711) -- 1 in the base.
int32_t Char::damageRoll() {
	return 1;
}

// Java: public int defenseProc(Char enemy, int damage) (:723-755).
//
// PORTED: Earthroot.Armor's absorb, the ShieldOfLight tracker's damage cut,
// the hero's own SHIELD_OF_LIGHT talent clause (:735-743, gated on the HUD's
// TargetHealthIndicator targeting the attacker) and the hero's armor glyph
// proc through AuraOfProtection.
int32_t Char::defenseProc(Char* enemy, int32_t damage) {
	if (enemy == nullptr) {
		spd::throwJavaException("NullPointerException",
			"Char::defenseProc(): enemy is null");
	}

	if (const spd::Ref<buffs::Buff> armor = this->buff(kEarthrootArmor)) {
		damage = static_cast<plants::Earthroot::Armor*>(armor.get())
		             ->absorb(damage);
	}

	if (const spd::Ref<buffs::Buff> shield =
	        this->buff(kShieldOfLightTracker)) {
		if (static_cast<hero::spells::ShieldOfLight::ShieldOfLightTracker*>(
		        shield.get())
		        ->object == enemy->id()) {
			if (Dungeon::hero == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"Char::defenseProc(): Dungeon.hero is null (Java NPE'd "
					"at Hero.pointsInTalent, Char.java:732)");
			}
			const int32_t min =
				1 + Dungeon::hero->pointsInTalent(
				        hero::Talent::SHIELD_OF_LIGHT);
			damage -= spd::game::com::watabou::utils::Random::
				NormalIntRange(min, 2 * min);
			damage = spd::Math::max(damage, 0);
		}
	} else if (Dungeon::hero != nullptr &&
	           this == Dungeon::hero.get() &&
	           Dungeon::hero->heroClass != hero::HeroClass::CLERIC &&
	           Dungeon::hero->hasTalent(hero::Talent::SHIELD_OF_LIGHT) &&
	           ui::TargetHealthIndicator::instance != nullptr &&
	           ui::TargetHealthIndicator::instance->target() == enemy) {
		// 33/50/67% chance to block 1 damage at 1/2/3 talent points. Java
		// dereferences the indicator unconditionally; it is constructed by
		// GameScene, and a null instance can only mean a headless/test run
		// (Java would NPE there), so it reads as "no target" instead.
		if (spd::game::com::watabou::utils::Random::Int(6) <
		    1 + Dungeon::hero->pointsInTalent(hero::Talent::SHIELD_OF_LIGHT)) {
			damage -= 1;
		}
	}

	// hero and pris images skip this as they already benefit from the hero's
	// armor glyph proc
	if (asHero() == nullptr &&
	    std::strcmp(
	        javaClassName(),
	        "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs."
	        "PrismaticImage") != 0) {
		hero::Hero* const hero = Dungeon::hero.get();
		if (hero != nullptr && hero->alignment == alignment &&
		    hero->belongings.armor() != nullptr &&
		    hero->buff(kAuraBuff) != nullptr) {
			if (!Dungeon::level) {
				spd::throwJavaException(
					"NullPointerException",
					"Char::defenseProc(): Dungeon.level is null (Java NPE'd "
					"at Level.distance, Char.java:749)");
			}
			if (Dungeon::level->distance(pos, hero->pos) <= 2 ||
			    this->buff(kLifeLinkSpellBuff) != nullptr) {
				damage = hero->belongings.armor()->proc(enemy, this, damage);
			}
		}
	}

	return damage;
}

// Java: public String defenseVerb() (:697-699) -- Messages.get(this,
// "def_verb"). Char's message chain is Object -> Actor -> Char, the same chain
// Buff.cpp builds for Buff. Concrete subclasses with their own def_verb
// override would need their own chain; only the base key is ported.
spd::String Char::defenseVerb() {
	using messages::Messages;
	using messages::MessageClass;
	static const MessageClass kObjectClass{"java.lang.Object", nullptr};
	static const MessageClass kActorClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kObjectClass};
	static const MessageClass kCharClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Char", &kActorClass};
	return Messages::get(&kCharClass, "def_verb");
}

// Java: public void hitSound(float pitch) (:324-326)
//   Sample.INSTANCE.play(Assets.Sounds.HIT, 1, pitch);
void Char::hitSound(float pitch) {
	watabou::noosa::Sample::instance().play(Assets::Sounds::HIT, 1.0f, pitch);
}

// Java: public boolean blockSound(float pitch) (:328-330) -- the base char
// never blocks; only Hero's parry branch answers true.
bool Char::blockSound(float pitch) {
	(void)pitch;
	return false;
}

// Java: public int glyphLevel(Class<? extends Armor.Glyph> cls) (:759-768).
// The class is the dotted Java name (-fno-rtti). With no hero (or no
// AuraOfProtection) Java returns -1. With both, the hero's own override
// answers; Hero::glyphLevel is ported and reads the hero's armor.
int32_t Char::glyphLevel(const char* glyphClassName) {
	hero::Hero* const hero = Dungeon::hero.get();
	if (hero != nullptr && Dungeon::level &&
	    static_cast<Char*>(hero) != this && hero->alignment == alignment &&
	    hero->buff(kAuraBuff) != nullptr &&
	    (Dungeon::level->distance(pos, hero->pos) <= 2 ||
	     this->buff(kLifeLinkSpellBuff) != nullptr)) {
		return hero->glyphLevel(glyphClassName);
	}
	return -1;
}

// Java: public boolean canSurpriseAttack() (:786-788) -- true; only Hero and
// invisible chars override it.
bool Char::canSurpriseAttack() {
	return true;
}

// Java: public float speed() (:770-783).
//   float speed = baseSpeed;
//   Cripple /=2, Stamina *=1.5, Adrenaline *=2, Haste *=3, Dread *=2;
//   speed *= Swiftness/Flow/Bulk.speedBoost(this, glyphLevel(...));
//
// Every factor is wired. glyphLevel() with no hero (or no AuraOfProtection)
// is -1, and every glyph's speedBoost returns 1 for level -1 (the "no glyph"
// contract), so the headless result is unchanged.
float Char::speed() {
	float speed = baseSpeed;
	if (this->buff(kCripple) != nullptr) speed /= 2.0f;
	if (this->buff(kStamina) != nullptr) speed *= 1.5f;
	if (this->buff(kAdrenaline) != nullptr) speed *= 2.0f;
	if (this->buff(kHaste) != nullptr) speed *= 3.0f;
	if (this->buff(kDread) != nullptr) speed *= 2.0f;
	// universal glyph factors
	speed *= items::armor::glyphs::Swiftness::speedBoost(
		*this, glyphLevel(
		           "com.shatteredpixel.shatteredpixeldungeon.items.armor."
		           "glyphs.Swiftness"));
	speed *= items::armor::glyphs::Flow::speedBoost(
		*this, glyphLevel(
		           "com.shatteredpixel.shatteredpixeldungeon.items.armor."
		           "glyphs.Flow"));
	speed *= items::armor::curses::Bulk::speedBoost(
		*this, glyphLevel(
		           "com.shatteredpixel.shatteredpixeldungeon.items.armor."
		           "curses.Bulk"));
	return speed;
}

// Java: public float stealth() (:1283-1289):
//   stealth += Obfuscation.stealthBoost(this, glyphLevel(Obfuscation.class));
float Char::stealth() {
	float stealth = 0.0f;
	stealth += items::armor::glyphs::Obfuscation::stealthBoost(
		*this, glyphLevel(
		           "com.shatteredpixel.shatteredpixeldungeon.items.armor."
		           "glyphs.Obfuscation"));
	return stealth;
}

// Java: public boolean isInvulnerable(Class effect) (:1398-1400) -- the
// argument is unused by the base body, which checks two buffs by class.
bool Char::isInvulnerable(const char* effect) {
	(void)effect;
	return this->buff(kSpectatorFreeze) != nullptr ||
	       this->buff(kInvulnerability) != nullptr;
}

// ---------------------------------------------------------------------------
// Combat (:368-1092).
// ---------------------------------------------------------------------------

using spd::game::com::watabou::utils::Random;

// Java: private static int hitMissIcon = -1; (:687). Shared by hit() (writes)
// and attack()/damage() (read + reset), exactly like the Java static.
int Char::hitMissIcon = -1;

// Test seam, see Char.h.
int Char::hitMissIconForTest() {
	return hitMissIcon;
}

// The -fno-rtti `instanceof Hero` + `(Hero)` cast. Hero has no subclasses in
// the Java tree, so the exact class-name comparison is faithful (the same
// convention Armor.cpp's isHero uses). A non-Hero returns null.
hero::Hero* Char::asHero() {
	if (std::strcmp(javaClassName(), kHero) == 0) {
		return static_cast<hero::Hero*>(this);
	}
	return nullptr;
}

// The -fno-rtti `instanceof Mob` + `(Mob)` cast, the companion of asHero().
// An exact class-name test like asHero's cannot work: Mob has dozens of
// concrete subclasses, and test doubles derive from Char as well. The exact
// identity test is membership in Level::mobs -- a HashSet<Ref<Mob>>, so a
// match proves the dynamic type is a Mob (the same technique Hero::handle and
// CellSelector::onClick use). A Mob outside any level (held ally, mid-spawn,
// or a standalone test double) answers null: a false negative keeps the
// caller on a documented no-op path instead of an unsound downcast.
mobs::Mob* Char::asMob() {
	if (Dungeon::level == nullptr) {
		return nullptr;
	}
	for (const spd::Ref<mobs::Mob>& mob : Dungeon::level->mobs) {
		if (mob.get() == this) {
			return mob.get();
		}
	}
	return nullptr;
}

// Java's `Object src`, see Char.h's DamageSource. The class name comes from
// the virtual javaClassName(); a null bare token was Java's getClass() NPE.
Char::DamageSource::DamageSource(Char& src)
	: className(src.javaClassName()), character(&src), buff(nullptr) {}

Char::DamageSource::DamageSource(const buffs::Buff& src)
	: className(src.javaClassName()), character(nullptr), buff(&src) {}

Char::DamageSource::DamageSource(const char* javaClassName)
	: className(javaClassName), character(nullptr), buff(nullptr) {
	if (javaClassName == nullptr) {
		spd::throwJavaException("NullPointerException",
			"DamageSource: src is null (Java NPE'd at src.getClass())");
	}
}

// Java's `src instanceof Name`. A buff source owns the full assignability
// chain; a bare class token (or a Char) only answers an exact match.
bool Char::DamageSource::isInstanceOf(const char* javaClassName) const {
	if (buff != nullptr) {
		return buff->isInstanceOf(javaClassName);
	}
	return std::strcmp(className, javaClassName) == 0;
}

// Java: public static boolean hit(Char attacker, Char defender, boolean
// magic) (:615-617).
bool Char::hit(Char* attacker, Char* defender, bool magic) {
	return hit(attacker, defender, magic ? 2.0f : 1.0f, magic);
}

// Java: public static boolean hit(Char attacker, Char defender, float
// accMulti, boolean magic) (:619-685).
//
// The accuracy/evasion rolls, every buff/talent/trinket factor, the final
// comparison and the hitMissIcon tracking (:639, :642, :679, :682) are
// ported. Omitted, each documented:
//   * ChampionEnemy loops (:650-652, :666-668) -- refuse when one is attached;
//     a ChampionEnemy has no ported instance.
//   * AscensionChallenge.statModifier (:653, :669) -- 1 without the buff,
//     wired through AscensionChallenge::statModifier.
//   * the hero BLESS talent factors and FerretTuft.evasionMultiplier are
//     wired; Java dereferences Dungeon.hero unconditionally for the former,
//     the port guards the headless no-hero world instead.
bool Char::hit(Char* attacker, Char* defender, float accMulti, bool magic) {
	(void)magic;  // only the 3-arg overload reads it (for accMulti)
	if (attacker == nullptr || defender == nullptr) {
		spd::throwJavaException("NullPointerException",
			"Char::hit(): attacker or defender is null");
	}

	float acuStat = static_cast<float>(attacker->attackSkill(defender));
	float defStat = static_cast<float>(defender->defenseSkill(attacker));

	if (hero::Hero* const h = defender->asHero()) {
		if (h->damageInterrupt) {
			h->interrupt();
		}
	}

	// invisible chars always hit (for the hero this is surprise attacking)
	if (attacker->invisible > 0 && attacker->canSurpriseAttack()) {
		acuStat = static_cast<float>(INFINITE_ACCURACY);
	}

	if (defender->buff(kMonkFocus) != nullptr) {
		defStat = static_cast<float>(INFINITE_EVASION);
	}

	// if accuracy or evasion are large enough, treat them as infinite.
	// note that infinite evasion beats infinite accuracy
	if (defStat >= static_cast<float>(INFINITE_EVASION)) {
		hitMissIcon = effects::FloatingText::getMissReasonIcon(
			*attacker, acuStat, *defender,
			static_cast<float>(INFINITE_EVASION));
		return false;
	} else if (acuStat >= static_cast<float>(INFINITE_ACCURACY)) {
		hitMissIcon = effects::FloatingText::getHitReasonIcon(
			*attacker, static_cast<float>(INFINITE_ACCURACY), *defender,
			defStat);
		return true;
	}

	float acuRoll = Random::Float(acuStat);
	if (attacker->buff(kBless) != nullptr) acuRoll *= 1.25f;
	if (attacker->buff(kHex) != nullptr) acuRoll *= 0.8f;
	if (attacker->buff(kDaze) != nullptr) acuRoll *= 0.5f;
	for (const spd::Ref<buffs::Buff>& b : attacker->buffs(kChampionEnemy)) {
		acuRoll *=
			static_cast<buffs::ChampionEnemy*>(b.get())
				->evasionAndAccuracyFactor();
	}
	acuRoll *= buffs::AscensionChallenge::statModifier(*attacker);
	// Java (:654-659): heroClass first, then the talent, then alignment.
	// Java dereferences Dungeon.hero unconditionally; the null guard is the
	// headless "no hero" world (documented deviation, like heroHasTalent).
	if (Dungeon::hero != nullptr &&
	    Dungeon::hero->heroClass != hero::HeroClass::CLERIC &&
	    Dungeon::hero->hasTalent(hero::Talent::BLESS) &&
	    attacker->alignment == Alignment::ALLY) {
		// + 3%/5%
		acuRoll *= 1.01f + 0.02f * static_cast<float>(
		                          Dungeon::hero->pointsInTalent(
		                              hero::Talent::BLESS));
	}
	acuRoll *= accMulti;

	float defRoll = Random::Float(defStat);
	if (defender->buff(kBless) != nullptr) defRoll *= 1.25f;
	if (defender->buff(kHex) != nullptr) defRoll *= 0.8f;
	if (defender->buff(kDaze) != nullptr) defRoll *= 0.5f;
	for (const spd::Ref<buffs::Buff>& b : defender->buffs(kChampionEnemy)) {
		defRoll *=
			static_cast<buffs::ChampionEnemy*>(b.get())
				->evasionAndAccuracyFactor();
	}
	defRoll *= buffs::AscensionChallenge::statModifier(*defender);
	if (Dungeon::hero != nullptr &&
	    Dungeon::hero->heroClass != hero::HeroClass::CLERIC &&
	    Dungeon::hero->hasTalent(hero::Talent::BLESS) &&
	    defender->alignment == Alignment::ALLY) {
		// + 3%/5%
		defRoll *= 1.01f + 0.02f * static_cast<float>(
		                          Dungeon::hero->pointsInTalent(
		                              hero::Talent::BLESS));
	}
	defRoll *= items::trinkets::FerretTuft::evasionMultiplier();

	if (acuRoll >= defRoll) {
		hitMissIcon = effects::FloatingText::getHitReasonIcon(
			*attacker, acuRoll, *defender, defRoll);
		return true;
	} else {
		hitMissIcon = effects::FloatingText::getMissReasonIcon(
			*attacker, acuRoll, *defender, defRoll);
		return false;
	}
}

// Java: final public boolean attack(Char enemy) (:368-370).
bool Char::attack(Char* enemy) {
	return attack(enemy, 1.0f, 0.0f, 1.0f);
}

// Java: public boolean attack(Char enemy, float dmgMulti, float dmgBonus,
// float accMulti) (:372-610).
//
// PORTED: the hit test, dr subtraction, defenseProc/attackProc, the direct
// damage, the death short-circuit and the return values; every gameplay
// factor (sniper/monk dr, Preparation + BountyHunter, GuidingLight, Berserk,
// Fury, PowerOfMany/BeamingRay, ChampionEnemy, AscensionChallenge, Endure,
// Challenge arena, AuraOfProtection, Meditate, Weakness, Viscosity,
// Vulnerable, Fire/FrostImbue, the Preparation KO and Combined Lethality) is
// wired.
// Remaining seams, each guarded by its exact Java condition:
//   * the hero's MissileWeapon check (:394) goes through the item's
//     isInstanceOf chain;
//   * the hero-death tail now calls Dungeon::fail/GLog for real (the cause is
//     reduced to its Class, Dungeon.h); the friendly-magic Badges branch uses
//     exact class-name identity for its three instanceofs.
bool Char::attack(Char* enemy, float dmgMulti, float dmgBonus,
                  float accMulti) {
	if (enemy == nullptr) return false;

	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"Char::attack(): Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.heroFOV, Char.java:376)");
	}
	levels::Level& level = *Dungeon::level;
	if (pos < 0 || static_cast<size_t>(pos) >= level.heroFOV.size() ||
	    enemy->pos < 0 ||
	    static_cast<size_t>(enemy->pos) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Char::attack(): pos %d / enemy pos %d outside the level's "
			"heroFOV (%d cells)", pos, enemy->pos,
			static_cast<int>(level.heroFOV.size()));
	}
	const bool visibleFight =
		level.heroFOV[static_cast<size_t>(pos)] != 0 ||
		level.heroFOV[static_cast<size_t>(enemy->pos)] != 0;

	if (enemy->isInvulnerable(javaClassName())) {
		// Java :376-383 shows a status line and plays a parry sound when
		// visibleFight. The sprite null-check is the headless policy (Java
		// would NPE on an unlinked enemy); the sample is Java's.
		if (visibleFight) {
			if (enemy->sprite != nullptr) {
				enemy->sprite->showStatus(
					sprites::CharSprite::POSITIVE,
					messages::Messages::get(charMessageClass(),
					                        "invulnerable"));
			}
			watabou::noosa::Sample::instance().play(
				Assets::Sounds::HIT_PARRY, 1.0f, Random::Float(0.96f, 1.05f));
		}
		return false;
	} else if (hit(this, enemy, accMulti, false)) {

		int32_t dr = spd::Math::round(
			static_cast<float>(enemy->drRoll()) *
			buffs::AscensionChallenge::statModifier(*enemy));

		if (hero::Hero* const h = asHero()) {
			const spd::Ref<items::KindOfWeapon> wep =
				h->belongings.attackingWeapon();
			if (wep != nullptr && wep->isInstanceOf(kMissileWeapon) &&
			    h->subClass == hero::HeroSubClass::SNIPER &&
			    !level.adjacent(h->pos, enemy->pos)) {
				dr = 0;
			}
			if (h->buff(kMonkUnarmedTracker) != nullptr) {
				dr = 0;
			}
		}

		// we use a float here briefly so that we don't have to constantly
		// round while potentially applying various multiplier effects
		float dmg;
		const spd::Ref<buffs::Buff> prepBuff = this->buff(kPreparation);
		buffs::Preparation* const prep =
			prepBuff != nullptr
				? static_cast<buffs::Preparation*>(prepBuff.get())
				: nullptr;
		if (prep != nullptr) {
			dmg = static_cast<float>(prep->damageRoll(*this));
			if (this == Dungeon::hero.get() &&
			    Dungeon::hero->hasTalent(hero::Talent::BOUNTY_HUNTER)) {
				buffs::Buff::affect<hero::talent::BountyHunterTracker>(
					Dungeon::hero,
					"com.shatteredpixel.shatteredpixeldungeon.actors.hero."
					"Talent$BountyHunterTracker",
					0.0f);
			}
		} else {
			dmg = static_cast<float>(damageRoll());
		}

		dmg = dmg * dmgMulti;

		// flat damage bonus is affected by multipliers
		dmg += dmgBonus;

		const spd::Ref<buffs::Buff> illuminated =
			enemy->buff(kIlluminated);
		if (illuminated != nullptr) {
			illuminated->detach();
			if (this == Dungeon::hero.get() &&
			    Dungeon::hero->hasTalent(hero::Talent::SEARING_LIGHT)) {
				dmg += 1.0f + 2.0f *
				                   static_cast<float>(
				                       Dungeon::hero->pointsInTalent(
				                           hero::Talent::SEARING_LIGHT));
			}
			if (this != Dungeon::hero.get() && Dungeon::hero != nullptr &&
			    Dungeon::hero->subClass == hero::HeroSubClass::PRIEST) {
				enemy->damage(
					5 + Dungeon::hero->lvl,
					DamageSource(
						"com.shatteredpixel.shatteredpixeldungeon.actors."
						"hero.spells.GuidingLight"));
			}
		}

		if (const spd::Ref<buffs::Buff> berserk = this->buff(kBerserk)) {
			dmg = static_cast<buffs::Berserk*>(berserk.get())
			          ->damageFactor(dmg);
		}

		if (this->buff(kFury) != nullptr) {
			dmg *= 1.5f;
		}

		if (this->buff(kPowerBuff) != nullptr) {
			const spd::Ref<buffs::Buff> beam =
				this->buff(kBeamingRayBoost);
			if (beam != nullptr &&
			    static_cast<hero::spells::BeamingRay::BeamingRayBoost*>(
			        beam.get())
				    ->object == enemy->id()) {
				if (Dungeon::hero == nullptr) {
					spd::throwJavaException(
						"NullPointerException",
						"Char::attack(): Dungeon.hero is null (Java NPE'd "
						"at Hero.pointsInTalent, Char.java:443)");
				}
				dmg *= 1.3f + 0.05f *
				                   static_cast<float>(
				                       Dungeon::hero->pointsInTalent(
				                           hero::Talent::BEAMING_RAY));
			} else {
				dmg *= 1.25f;
			}
		}

		for (const spd::Ref<buffs::Buff>& b : buffs(kChampionEnemy)) {
			dmg *= static_cast<buffs::ChampionEnemy*>(b.get())
			           ->meleeDamageFactor();
		}

		dmg *= buffs::AscensionChallenge::statModifier(*this);

		// friendly endure
		if (const spd::Ref<buffs::Buff> endure = this->buff(kEndureTracker)) {
			dmg = static_cast<hero::abilities::warrior::EndureTracker*>(
			          endure.get())
			          ->damageFactor(dmg);
		}
		// enemy endure
		if (const spd::Ref<buffs::Buff> endure =
		        enemy->buff(kEndureTracker)) {
			dmg = static_cast<hero::abilities::warrior::EndureTracker*>(
			          endure.get())
			          ->adjustDamageTaken(dmg);
		}

		if (enemy->buff(kChallengeArena) != nullptr) {
			dmg *= 0.67f;
		}

		if (Dungeon::hero != nullptr &&
		    Dungeon::hero->alignment == enemy->alignment &&
		    Dungeon::hero->buff(kAuraBuff) != nullptr &&
		    (level.distance(enemy->pos, Dungeon::hero->pos) <= 2 ||
		     enemy->buff(kLifeLinkSpellBuff) != nullptr)) {
			dmg *= 0.9f -
			       0.1f * static_cast<float>(
			                  Dungeon::hero->pointsInTalent(
			                      hero::Talent::AURA_OF_PROTECTION));
		}

		if (enemy->buff(kMeditateResistance) != nullptr) {
			dmg *= 0.2f;
		}

		if (this->buff(kWeakness) != nullptr) {
			dmg *= 0.67f;
		}

		int32_t effectiveDamage =
			enemy->defenseProc(this, spd::Math::round(dmg));
		// do not trigger on-hit logic if defenseProc returned a negative value
		if (effectiveDamage >= 0) {
			effectiveDamage = spd::Math::max(effectiveDamage - dr, 0);

			if (const spd::Ref<buffs::Buff> viscosity =
			        enemy->buff(kViscosityTracker)) {
				effectiveDamage =
					static_cast<items::armor::glyphs::Viscosity::
					                ViscosityTracker*>(viscosity.get())
						->deferDamage(effectiveDamage);
				viscosity->detach();
			}

			// vulnerable specifically applies after armor reductions
			if (enemy->buff(kVulnerable) != nullptr) {
				// Java: effectiveDamage *= 1.33f -- int compound assignment
				// truncates toward zero.
				effectiveDamage = spd::Math::toInt(
					static_cast<float>(effectiveDamage) * 1.33f);
			}

			effectiveDamage = attackProc(enemy, effectiveDamage);
		}
		// Java :500-504: the hit/block sounds play when visibleFight. The
		// block query is skipped when the hit dealt damage (short-circuit).
		if (visibleFight) {
			if (effectiveDamage > 0 ||
			    !enemy->blockSound(Random::Float(0.96f, 1.05f))) {
				hitSound(Random::Float(0.87f, 1.15f));
			}
		}

		// If the enemy is already dead, interrupt the attack.
		// This matters as defence procs can sometimes inflict self-damage,
		// such as armor glyphs.
		if (!enemy->isAlive()) {
			return true;
		}

		enemy->damage(effectiveDamage, *this);

		if (const spd::Ref<buffs::Buff> imbue = this->buff(kFireImbue)) {
			static_cast<buffs::FireImbue*>(imbue.get())->proc(*enemy);
		}
		if (const spd::Ref<buffs::Buff> imbue = this->buff(kFrostImbue)) {
			static_cast<buffs::FrostImbue*>(imbue.get())->proc(*enemy);
		}

		// Java's Preparation KO block (:517-532).
		if (enemy->isAlive() && enemy->alignment != alignment &&
		    prep != nullptr && prep->canKO(*enemy)) {
			enemy->HP = 0;
			for (const spd::Ref<buffs::Buff>& b : enemy->buffs(kBruteRage)) {
				b->detach();
			}
			if (!enemy->isAlive()) {
				// Java: enemy.die(this) (:523).
				enemy->die(DamageSource(*this));
			} else {
				// helps with triggering any on-damage effects that need to
				// activate
				enemy->damage(-1, *this);
				hero::abilities::rogue::DeathMark::processFearTheReaper(
					*enemy);
			}
			// Java (:529-531): if (enemy.sprite != null)
			//     enemy.sprite.showStatus(NEGATIVE,
			//         Messages.get(Preparation.class, "assassinated"));
			if (enemy->sprite != nullptr) {
				enemy->sprite->showStatus(
					sprites::CharSprite::NEGATIVE,
					messages::Messages::get(&kPreparationMessageClass,
					                        "assassinated"));
			}
		}

		// Java (:534-555): Combined Lethality's execute.
		if (hero::Hero* const h = asHero()) {
			if (const spd::Ref<buffs::Buff> trackerBuff =
			        h->buff(kCombinedLethality)) {
				const spd::Ref<items::KindOfWeapon> wep =
					h->belongings.attackingWeapon();
				auto* const tracker =
					static_cast<hero::talent::CombinedLethalityAbilityTracker*>(
						trackerBuff.get());
				if (wep != nullptr && wep->isInstanceOf(kMeleeWeapon) &&
				    tracker->weapon != wep) {
					if (enemy->isAlive() &&
					    enemy->alignment != alignment &&
					    !hasProp(enemy, Property::BOSS) &&
					    !hasProp(enemy, Property::MINIBOSS) &&
					    (static_cast<float>(enemy->HP) /
					         static_cast<float>(enemy->HT) <=
					     0.4f *
					         static_cast<float>(h->pointsInTalent(
					             hero::Talent::COMBINED_LETHALITY)) /
					         3.0f)) {
						enemy->HP = 0;
						for (const spd::Ref<buffs::Buff>& b :
						     enemy->buffs(kBruteRage)) {
							b->detach();
						}
						if (!enemy->isAlive()) {
							// Java: enemy.die(this) (:544).
							enemy->die(DamageSource(*this));
						} else {
							enemy->damage(-1, *this);
							hero::abilities::rogue::DeathMark::
								processFearTheReaper(*enemy);
						}
						// Java (:550-552): enemy.sprite.showStatus(
						//   NEGATIVE, Messages.get(
						//     CombinedLethalityAbilityTracker.class,
						//     "executed"));
						if (enemy->sprite != nullptr) {
							enemy->sprite->showStatus(
								sprites::CharSprite::NEGATIVE,
								messages::Messages::get(
									&kCombinedLethalityMessageClass,
									"executed"));
						}
					}
					tracker->detach();
				}
			}
		}

		// Java :557-560: if (enemy.sprite != null) {
		//     enemy.sprite.bloodBurstA( sprite.center(), effectiveDamage );
		//     enemy.sprite.flash();
		// }
		// Java dereferences the attacker's sprite; the port draws only when
		// both sprites exist (headless has neither).
		if (sprite != nullptr && enemy->sprite != nullptr) {
			enemy->sprite->bloodBurstA(sprite->center(), effectiveDamage);
			enemy->sprite->flash();
		}

		if (!enemy->isAlive() && visibleFight) {
			Char* const hero = Dungeon::heroChar();
			if (hero != nullptr) {
				if (enemy == hero) {
					if (this == hero) {
						return true;
					}
					// Java (:562-572): friendly-magic sources count the
					// death. -fno-rtti: exact class-name identity stands in
					// for instanceof (no subclass in the Java tree).
					if (std::strcmp(javaClassName(), kEarthGuardian) == 0 ||
					    std::strcmp(javaClassName(), kMirrorImage) == 0 ||
					    std::strcmp(javaClassName(), kPrismaticImage) == 0) {
						Badges::validateDeathFromFriendlyMagic();
					}
					// Java (:573-575): Dungeon.fail( this ); GLog.n(
					//   Messages.capitalize( Messages.get(
					//     Char.class, "kill", name() ) ) );
					Dungeon::fail(classOf(*this));
					utils::GLog::n(messages::Messages::capitalize(
						messages::Messages::get(charMessageClass(), "kill",
						                        name())));
				} else if (this == hero) {
					// Java (:576-578): GLog.i( Messages.capitalize(
					//   Messages.get( Char.class, "defeat", enemy.name() ) ) );
					utils::GLog::i(messages::Messages::capitalize(
						messages::Messages::get(charMessageClass(), "defeat",
						                        enemy->name())));
				}
			}
		}

		return true;

	} else if (!hasProp(enemy, Property::OBJECT)) {
		// Java :585-602: the defense verb goes to the sprite status line (with
		// the tracked hit/miss reason icon when hit() set one) and the miss
		// sound plays.
		if (enemy->sprite != nullptr) {
			if (hitMissIcon != -1) {
				// dooking is a playful sound Ferrets can make, like low
				// pitched chirping -- English only, like Java.
				if (hitMissIcon == effects::FloatingText::MISS_TUFT &&
				    std::strcmp(messages::Messages::languageCode().c_str(),
				                "en") == 0 &&
				    Random::Int(10) == 0) {
					enemy->sprite->showStatusWithIcon(
						sprites::CharSprite::NEUTRAL, "dooked",
						hitMissIcon);
				} else {
					enemy->sprite->showStatusWithIcon(
						sprites::CharSprite::NEUTRAL,
						enemy->defenseVerb(), hitMissIcon);
				}
				hitMissIcon = -1;
			} else {
				enemy->sprite->showStatus(sprites::CharSprite::NEUTRAL,
				                          enemy->defenseVerb());
			}
		}
		if (visibleFight) {
			// Java: TODO enemy.defenseSound? -- miss plays even on a parry.
			watabou::noosa::Sample::instance().play(Assets::Sounds::MISS);
		}
		return false;
	} else {
		return false;
	}
}

// Java: public int attackProc(Char enemy, int damage) (:716-721).
int32_t Char::attackProc(Char* enemy, int32_t damage) {
	for (const spd::Ref<buffs::Buff>& b : buffs(kChampionEnemy)) {
		static_cast<buffs::ChampionEnemy*>(b.get())->onAttackProc(*enemy);
	}
	return damage;
}

// Java: public int shielding() (:794-805).
int32_t Char::shielding() {
	if (!needsShieldUpdate) {
		return cachedShield;
	}

	cachedShield = 0;
	for (const spd::Ref<buffs::Buff>& b : buffs_.vec()) {
		if (b->isInstanceOf(kShieldBuff)) {
			// Java's (ShieldBuff) cast; isInstanceOf is the class contract,
			// exactly like the Paralysis casts.
			cachedShield += static_cast<buffs::ShieldBuff*>(b.get())->shielding();
		}
	}
	needsShieldUpdate = false;
	return cachedShield;
}

// Java: public int incomingDOT() (:811-828).
int32_t Char::incomingDOT() {
	if (!needsIncomingDOTUpdate) {
		return cachedIncomingDOT;
	}

	cachedIncomingDOT = 0;
	for (const spd::Ref<buffs::Buff>& b : buffs_.vec()) {
		if (buffs::Buff::DOTbuff* const dot = b->asDOTbuff()) {
			cachedIncomingDOT += spd::Math::round(
				resist(*b) * static_cast<float>(dot->totalIncomingDMG()));
		}
	}
	for (const spd::Ref<buffs::Buff>& b : buffs(kChampionEnemy)) {
		// Java: cachedIncomingDOT = (int)Math.ceil(cachedIncomingDOT * factor)
		// -- int * float stays a float, then Math.ceil widens it.
		cachedIncomingDOT = static_cast<int32_t>(spd::Math::ceil(
			static_cast<double>(static_cast<float>(cachedIncomingDOT) *
			                    static_cast<buffs::ChampionEnemy*>(b.get())
			                        ->damageTakenFactor())));
	}

	needsIncomingDOTUpdate = false;
	return cachedIncomingDOT;
}

// Java: public void damage(int dmg, Object src) (:830-1075).
//
// PORTED end to end: the aliveness/negative guards, the invulnerability
// gate, the Doom multiplier, the resistance/immunity application, Paralysis's
// processDamage, shield absorption (buffs::ShieldBuff::processDamage), the HP math,
// the sprite status lines (invulnerable, WarriorShield, bleed + blood splash,
// Grim's emitter burst and the floating-damage icon block), the LifeLink
// split with its Dungeon::fail/GLog hero-death tail, and the death call.
// Guarded refusals (loud, named): the Sickle/Vorpal tracker tails and
// Kinetic's tracker.
// ChampionEnemy, Charm/Dread recover, Frost/MagicalSleep detach and DeathMark's
// damage bonus are wired. The AuraOfProtection factor, PowerOfMany, AntiMagic
// and the NO_ARMOR icon set have no representable trigger (no gear, no hero
// presence) and are documented at their sites.
void Char::damage(int32_t dmg, const DamageSource& src) {
	if (!isAlive() || dmg < 0) {
		return;
	}

	if (isInvulnerable(src.className)) {
		// Java: sprite.showStatus(POSITIVE, Messages.get(this,
		// "invulnerable")); -- the sprite is the headless policy guard, as in
		// attack() (Java would NPE on an unlinked char).
		if (sprite != nullptr) {
			sprite->showStatus(
				sprites::CharSprite::POSITIVE,
				messages::Messages::get(charMessageClass(), "invulnerable"));
		}
		return;
	}

	// Java (:841-864): split damage across linked chars, dropping links whose
	// target no longer exists. The dead-linked-hero tail calls Dungeon::fail
	// and GLog, and counts the friendly-magic Badge, exactly like Java.
	const bool srcIsLifeLink = src.buff != nullptr
		? src.buff->isInstanceOf(kLifeLink)
		: std::strcmp(src.className, kLifeLink) == 0;
	const bool srcIsHunger = src.buff != nullptr
		? src.buff->isInstanceOf(kHunger)
		: std::strcmp(src.className, kHunger) == 0;
	if (!(srcIsLifeLink || srcIsHunger) && this->buff(kLifeLink) != nullptr) {
		spd::LinkedHashSet<spd::Ref<buffs::Buff>> links = buffs(kLifeLink);
		for (const spd::Ref<buffs::Buff>& linkRef : links.toArray()) {
			auto* const link = static_cast<buffs::LifeLink*>(linkRef.get());
			if (Actor::findById(link->object) == nullptr) {
				links.remove(linkRef);
				link->detach();
			}
		}
		dmg = static_cast<int32_t>(std::ceil(
			static_cast<float>(dmg) /
			static_cast<float>(links.size() + 1)));
		for (const spd::Ref<buffs::Buff>& linkRef : links) {
			auto* const link = static_cast<buffs::LifeLink*>(linkRef.get());
			const spd::Ref<Actor> target = Actor::findById(link->object);
			if (target == nullptr) {
				continue;
			}
			Char* const ch = target->asChar();
			if (ch != nullptr) {
				ch->damage(dmg, *link);
				if (!ch->isAlive()) {
					link->detach();
					if (ch == Dungeon::hero.get()) {
						Badges::validateDeathFromFriendlyMagic();
						// Java (:857-860): Dungeon.fail(src); GLog.n(
						// Messages.get( LifeLink.class, "ondeath" ) );
						Dungeon::fail(classOf(src.className));
						utils::GLog::n(messages::Messages::get(
							&kLifeLinkMessageClass, "ondeath"));
					}
				}
			}
		}
	}

	// temporarily assign to a float to avoid rounding a bunch
	float damage = static_cast<float>(dmg);

	// if dmg is from a character we already reduced it in Char.attack
	if (src.character == nullptr && Dungeon::hero != nullptr) {
		// Java (:871-876) dereferences Dungeon.hero; the no-hero world is
		// guarded (documented deviation, as elsewhere).
		hero::Hero& hero = *Dungeon::hero;
		if (hero.alignment == alignment &&
		    hero.buff(kAuraBuff) != nullptr) {
			if (!Dungeon::level) {
				spd::throwJavaException(
					"NullPointerException",
					"Char::damage(): Dungeon.level is null (Java NPE'd at "
					"Dungeon.level.distance, Char.java:873)");
			}
			if (Dungeon::level->distance(pos, hero.pos) <= 2 ||
			    this->buff(kLifeLinkSpellBuff) != nullptr) {
				damage *= 0.9f - 0.1f * static_cast<float>(
				                     hero.pointsInTalent(
				                         hero::Talent::AURA_OF_PROTECTION));
			}
		}
	}

	if (this->buff(kPowerBuff) != nullptr) {
		if (this->buff(kLifeLinkSpellBuff) != nullptr) {
			if (Dungeon::hero == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"Char::damage(): Dungeon.hero is null (Java NPE'd at "
					"Hero.pointsInTalent, Char.java:880)");
			}
			damage *= 0.70f - 0.05f * static_cast<float>(
			                       Dungeon::hero->pointsInTalent(
			                           hero::Talent::LIFE_LINK));
		} else {
			damage *= 0.75f;
		}
	}

	if (const spd::Ref<buffs::Buff> t = this->buff(kTerror)) {
		static_cast<buffs::Terror*>(t.get())->recover();
	}
	if (const spd::Ref<buffs::Buff> d = this->buff(kDread)) {
		static_cast<buffs::Dread*>(d.get())->recover();
	}
	if (const spd::Ref<buffs::Buff> c = this->buff(kCharm)) {
		static_cast<buffs::Charm*>(c.get())->recover(src);
	}
	// Java: Buff.detach(this, Frost.class); Buff.detach(this, MagicalSleep);
	remove(kFrost);
	remove(kMagicalSleep);
	if (const spd::Ref<buffs::Buff> doom = this->buff(
			"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Doom")) {
		if (!isImmune(*doom)) {
			damage *= 1.67f;
		}
	}
	if (alignment != Alignment::ALLY &&
	    this->buff(kDeathMarkTracker) != nullptr) {
		damage *= 1.25f;
	}

	// two separate things can convert dmg to bleed, handled here
	// (before modifiers are applied back to dmg as we don't want to stack
	// them twice (from this and bleed))
	float bleedAmt = 0.0f;
	bool bleedFromVorpal = false;
	// Java's `Class bleedSrc` (:914): the registry Class token, kept because
	// Bleeding::set stores it and Bleeding::act() reads it later.
	const spd::Class* bleedSrc = nullptr;
	if (src.character != nullptr &&
	    src.character->buff(kSickleHarvestBleedTracker) != nullptr) {
		// Java (:915-920): the Sickle harvest converts this hit into bleed.
		const spd::Ref<buffs::Buff> harvest =
			src.character->buff(kSickleHarvestBleedTracker);
		if (!isImmune(DamageSource(kBleeding))) {
			bleedAmt = static_cast<float>(dmg);
			bleedSrc = spd::findClass(kSickleHarvestBleedTracker);
		}
		harvest->detach();
	} else if (src.character != nullptr &&
	           src.character->buff(kVorpalTracker) != nullptr) {
		const spd::Ref<buffs::Buff> v =
			src.character->buff(kVorpalTracker);
		if (!isImmune(DamageSource(kBleeding))) {
			bleedAmt =
				static_cast<items::weapon::enchantments::Vorpal::
				                VorpalTracker*>(v.get())
					->powerMulti *
				(2.0f + static_cast<float>(dmg) / 2.0f);
			bleedFromVorpal = true;
			bleedSrc = spd::findClass(kVorpal);
		}
		v->detach();
	}

	if (isImmune(src)) {
		damage = 0.0f;
	} else {
		damage *= resist(src);
	}

	dmg = spd::Math::round(damage);

	// we ceil these specifically to favor the player vs. champ dmg reduction
	for (const spd::Ref<buffs::Buff>& b : buffs(kChampionEnemy)) {
		dmg = static_cast<int32_t>(spd::Math::ceil(
			static_cast<double>(static_cast<float>(dmg) *
			                    static_cast<buffs::ChampionEnemy*>(b.get())
			                        ->damageTakenFactor())));
	}

	// Java's AntiMagic.RESISTS block (:945-951). The set holds Class objects;
	// the port stores the same dotted names and compares the source's exact
	// runtime class name (Java's HashSet.contains is Class identity).
	bool srcResistedByAntiMagic = false;
	for (const spd::String& name : items::armor::glyphs::AntiMagic::RESISTS) {
		if (std::strcmp(name.c_str(), src.className) == 0) {
			srcResistedByAntiMagic = true;
			break;
		}
	}
	if (srcResistedByAntiMagic) {
		dmg -= items::armor::glyphs::AntiMagic::drRoll(
			*this,
			glyphLevel(
				"com.shatteredpixel.shatteredpixeldungeon.items.armor."
				"glyphs.AntiMagic"));
		if (const spd::Ref<buffs::Buff> arcane = this->buff(kArcaneArmor)) {
			dmg -= spd::game::com::watabou::utils::Random::NormalIntRange(
				0, static_cast<buffs::ArcaneArmor*>(arcane.get())->level());
		}
		if (dmg < 0) dmg = 0;
	}

	if (const spd::Ref<buffs::Buff> para = this->buff(
			"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis")) {
		static_cast<buffs::Paralysis*>(para.get())->processDamage(dmg);
	}

	const spd::Ref<buffs::Buff> seal =
		this->buff(kBrokenSealWarriorShield);
	if (!srcIsHunger && dmg > 0 &&
	    (HP <= HT / 2 || HP + shielding() - dmg <= HT / 2) &&
	    seal != nullptr &&
	    !static_cast<items::BrokenSeal::WarriorShield*>(seal.get())
	         ->coolingDown()) {
		// Java: sprite.showStatusWithIcon(POSITIVE,
		//     Integer.toString(buff(BrokenSeal.WarriorShield.class)
		//         .maxShield()),
		//     FloatingText.SHIELDING);
		if (sprite != nullptr) {
			sprite->showStatusWithIcon(
				sprites::CharSprite::POSITIVE,
				spd::String(std::to_string(
					static_cast<items::BrokenSeal::WarriorShield*>(
						seal.get())
						->maxShield())
				                .c_str()),
				effects::FloatingText::SHIELDING);
		}
		static_cast<items::BrokenSeal::WarriorShield*>(seal.get())
			->activate();
	}

	// cancel bleed if the vorpal hit is going to kill
	if (bleedFromVorpal && dmg > (shielding() + HP)) {
		bleedAmt = 0.0f;
	}

	if (bleedAmt > 0.0f) {
		spd::Ref<buffs::Bleeding> bleed =
			std::static_pointer_cast<buffs::Bleeding>(this->buff(kBleeding));
		if (bleed == nullptr) {
			bleed = spd::makeRef<buffs::Bleeding>();
		}
		bleed->announced = false;
		bleed->attachTo(*this);
		bleed->set(bleedAmt, bleedSrc);
		// Java (:981-982): the warning status line and a blood splash.
		if (sprite != nullptr) {
			sprite->showStatus(
				sprites::CharSprite::WARNING,
				messages::Messages::titleCase(bleed->name()) + " " +
					spd::String(std::to_string(dmg).c_str()));
			effects::Splash::at(sprite->center(),
			                    -watabou::utils::PointF::PI / 2.0f,
			                    watabou::utils::PointF::PI / 6.0f,
			                    sprite->blood(), 10);
		}
		return;
	}

	int32_t shielded = dmg;
	dmg = buffs::ShieldBuff::processDamage(*this, dmg, src);
	shielded -= dmg;
	HP -= dmg;

	if (HP > 0 && src.character != nullptr &&
	    src.character->buff(kGrimTracker) != nullptr) {
		const spd::Ref<buffs::Buff> g =
			src.character->buff(kGrimTracker);
		auto* const grim =
			static_cast<items::weapon::enchantments::Grim::GrimTracker*>(
				g.get());
		float finalChance = grim->maxChance;
		const float ratio =
			static_cast<float>(HT - HP) / static_cast<float>(HT);
		finalChance *=
			static_cast<float>(std::pow(static_cast<double>(ratio), 2.0));
		if (spd::game::com::watabou::utils::Random::Float() < finalChance) {
			const int32_t extraDmg = spd::Math::round(
				static_cast<float>(HP) *
				resist(DamageSource(
					"com.shatteredpixel.shatteredpixeldungeon.items.weapon."
					"enchantments.Grim")));
			dmg += extraDmg;
			HP -= extraDmg;
			// Java (:1001): sprite.emitter().burst(ShadowParticle.UP, 5).
			if (sprite != nullptr) {
				if (watabou::noosa::particles::Emitter* const emitter =
				        sprite->emitter()) {
					emitter->burst(effects::particles::ShadowParticle::UP, 5);
				}
			}
			if (!isAlive() && grim->qualifiesForBadge) {
				Badges::validateGrimWeapon();
			}
		}
	}

	// Java (:1008-1022): a Kinetic hit banks the overkill as conserved
	// damage on a killing blow against a non-ally, and always detaches the
	// one-shot tracker.
	if (src.character != nullptr &&
	    src.character->buff(kKineticTracker) != nullptr) {
		const spd::Ref<buffs::Buff> tracker =
			src.character->buff(kKineticTracker);
		int32_t dmgToAdd = 0;
		// hitting an ally can spend conserved dmg, but not build it
		if (HP < 0 && alignment != src.character->alignment) {
			dmgToAdd = -HP;
			dmgToAdd -= static_cast<items::weapon::enchantments::Kinetic::
			                        KineticTracker*>(tracker.get())
			                ->conservedDamage;
			// Java calls Weapon.Enchantment.genericProcChanceMultiplier;
			// its headless subset (EnchantmentProc.h) is exact for this
			// build -- every multiplier source is unported, so it is 1f
			// and refuses loudly if one is ever attached.
			dmgToAdd = spd::Math::round(
				static_cast<float>(dmgToAdd) *
				items::weapon::enchantments::enchantProcChanceMultiplier(
					*src.character));
		}
		if (dmgToAdd > 0) {
			buffs::Buff::affect<items::weapon::enchantments::Kinetic::
			                        ConservedDamage>(
				items::weapon::enchantments::refOf(*src.character),
				kConservedDamage)
				->setBonus(dmgToAdd);
		} else if (src.character->buff(kConservedDamage) != nullptr) {
			src.character->buff(kConservedDamage)->detach();
		}
		tracker->detach();
	}

	// Java's floating-damage icon block (:1024-1066): pick the icon for the
	// damage source, apply the tracked hit/miss reason to physical damage, and
	// push the number to the sprite status line. Guarded by the sprite exactly
	// like Java (headless has none).
	if (sprite != nullptr) {
		// defaults to normal damage icon if no other ones apply
		int icon = effects::FloatingText::PHYS_DMG;
		for (const char* const name : kNoArmorPhysicalSources) {
			if (std::strcmp(src.className, name) == 0) {
				icon = effects::FloatingText::PHYS_DMG_NO_BLOCK;
				break;
			}
		}
		if (srcResistedByAntiMagic) icon = effects::FloatingText::MAGIC_DMG;
		if (src.isInstanceOf(kPickaxe)) icon = effects::FloatingText::PICK_DMG;

		hero::Hero* const hero = Dungeon::hero.get();

		// special case for sniper when using ranged attacks
		if (hero != nullptr && src.character == hero &&
		    hero->subClass == hero::HeroSubClass::SNIPER) {
			if (!Dungeon::level) {
				spd::throwJavaException(
					"NullPointerException",
					"Char::damage(): Dungeon.level is null (Java NPE'd at "
					"Dungeon.level.adjacent, Char.java:1034)");
			}
			const spd::Ref<items::KindOfWeapon> wep =
				hero->belongings.attackingWeapon();
			if (!Dungeon::level->adjacent(hero->pos, pos) && wep != nullptr &&
			    wep->isInstanceOf(kMissileWeapon)) {
				icon = effects::FloatingText::PHYS_DMG_NO_BLOCK;
			}
		}

		// special case for monk using unarmed abilities
		if (hero != nullptr && src.character == hero &&
		    hero->buff(kMonkUnarmedTracker) != nullptr) {
			icon = effects::FloatingText::PHYS_DMG_NO_BLOCK;
		}

		if (src.isInstanceOf(kHunger)) icon = effects::FloatingText::HUNGER;
		if (src.isInstanceOf(kBurning)) icon = effects::FloatingText::BURNING;
		if (src.isInstanceOf(kElectricity)) {
			icon = effects::FloatingText::SHOCKING;
		}
		if (src.isInstanceOf(kChill) || src.isInstanceOf(kFrost)) {
			icon = effects::FloatingText::FROST;
		}
		if (src.isInstanceOf(kGeyserTrap) || src.isInstanceOf(kStormCloud)) {
			icon = effects::FloatingText::WATER;
		}
		if (src.isInstanceOf(kBleeding)) {
			icon = effects::FloatingText::BLEEDING;
		}
		if (src.isInstanceOf(kToxicGas)) icon = effects::FloatingText::TOXIC;
		if (src.isInstanceOf(kCorrosion)) {
			icon = effects::FloatingText::CORROSION;
		}
		if (src.isInstanceOf(kPoison)) icon = effects::FloatingText::POISON;
		if (src.isInstanceOf(kOoze)) icon = effects::FloatingText::OOZE;
		if (src.isInstanceOf(kDeferredDamage)) {
			icon = effects::FloatingText::DEFERRED;
		}
		if (src.isInstanceOf(kCorruption)) {
			icon = effects::FloatingText::CORRUPTION;
		}
		if (src.isInstanceOf(kAscensionChallenge)) {
			icon = effects::FloatingText::AMULET;
		}

		if ((icon == effects::FloatingText::PHYS_DMG ||
		     icon == effects::FloatingText::PHYS_DMG_NO_BLOCK) &&
		    hitMissIcon != -1) {
			// extra row for hit icons that are armor-piercing
			if (icon == effects::FloatingText::PHYS_DMG_NO_BLOCK) {
				hitMissIcon += 18;
			}
			icon = hitMissIcon;
		}
		hitMissIcon = -1;

		sprite->showStatusWithIcon(
			sprites::CharSprite::NEGATIVE,
			spd::String(std::to_string(dmg + shielded).c_str()), icon);
	}

	if (HP < 0) HP = 0;

	if (!isAlive()) {
		// Java: die( src ) (:1071).
		die(src);
	} else if (HP == 0 && this->buff(kDeathMarkTracker) != nullptr) {
		hero::abilities::rogue::DeathMark::processFearTheReaper(*this);
	}
}

// ---------------------------------------------------------------------------
// Movement (:1291-1336).
// ---------------------------------------------------------------------------

// Java: public final void move(int step) (:1291-1293)
void Char::move(int step) {
	move(step, true);
}

// Java: public void move(int step, boolean travelling) (:1299-1327).
//
// PORTED: Vertigo's random-step redirection (:1301-1309, all guards intact),
// previousPos bookkeeping, pos assignment, the sprite visibility update
// (:1322-1324) and occupyCell.
// LOUD REFUSALS: Door.leave (:1311-1313) and occupyCell()'s unported parts
// (Level.cpp documents which).
void Char::move(int step, bool travelling) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
			"Char::move(): Dungeon.level is null");
	}
	levels::Level& level = *Dungeon::level;

	// Java: if (travelling && Dungeon.level.adjacent(step, pos) &&
	//             buff(Vertigo.class) != null)
	if (travelling && level.adjacent(step, pos) && this->buff(kVertigo) != nullptr) {
		const int32_t newPos =
			pos + spd::game::com::watabou::utils::PathFinder::NEIGHBOURS8[
				static_cast<size_t>(spd::game::com::watabou::utils::Random::Int(8))];
		if (newPos < 0 || newPos >= level.length()) {
			spd::throwJavaException("ArrayIndexOutOfBoundsException",
				"Char::move(): Vertigo step out of the map (%d)", newPos);
		}
		if (!(level.passable[static_cast<size_t>(newPos)] ||
		      level.avoid[static_cast<size_t>(newPos)]) ||
		    (properties().contains(Property::LARGE) &&
		     !level.openSpace[static_cast<size_t>(newPos)]) ||
		    Actor::findChar(newPos) != nullptr) {
			return;  // don't move
		}
		step = newPos;
	}

	if (level.map[static_cast<size_t>(pos)] == levels::Terrain::OPEN_DOOR) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"Char::move(): standing on an open door needs Door::leave "
			"(Char.java:1311-1313), which is not ported");
	}

	if (travelling) {
		previousPos = pos;
	} else {
		previousPos = -1;
	}
	pos = step;

	// Java: if (this != Dungeon.hero) sprite.visible = heroFOV[pos];
	// The hero's sprite is not fogged; every other linked sprite follows the
	// hero FOV exactly. Without a sprite (headless world) the visual is
	// skipped -- Java would NPE -- the same policy Char.h documents.
	if (this != Dungeon::hero.get() && sprite != nullptr) {
		if (pos < 0 || static_cast<size_t>(pos) >= level.heroFOV.size()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"Char::move(): heroFOV[%d] outside the %d-cell level", pos,
				static_cast<int>(level.heroFOV.size()));
		}
		sprite->visible = level.heroFOV[static_cast<size_t>(pos)] != 0;
	}

	level.occupyCell(*this);
}

// Java: public int distance(Char other) (:1329-1331)
int Char::distance(const Char& other) const {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
			"Char::distance(): Dungeon.level is null");
	}
	return Dungeon::level->distance(pos, other.pos);
}

// Java: public boolean[] modifyPassable(boolean[] passable) (:1333-1336) --
// do nothing by default; some chars can pass over terrain that others can't.
spd::game::com::watabou::utils::BoolArray& Char::modifyPassable(
	spd::game::com::watabou::utils::BoolArray& passable) {
	return passable;
}

// Java: public void onMotionComplete() (:1338-1342) -- does nothing by
// default; the main actor thread already accounts for motion.
void Char::onMotionComplete() {}

// Java: public void onAttackComplete() (:1344-1346) -- next();
void Char::onAttackComplete() {
	next();
}

// Java: public void onOperateComplete() (:1348-1350) -- next();
void Char::onOperateComplete() {
	next();
}

// Java: protected boolean moveSprite(int from, int to) (:312-322):
//
//   if (sprite.isVisible() && sprite.parent != null &&
//       (Dungeon.level.heroFOV[from] || Dungeon.level.heroFOV[to])) {
//       sprite.move( from, to );
//   } else {
//       sprite.turnTo( from, to );
//       sprite.place( to );
//   }
//   return true;
//
// A linked sprite runs the exact branch. With the headless null sprite the
// method returns true without a visual (Java would NPE).
bool Char::moveSprite(int from, int to) {
	if (sprite == nullptr) {
		return true;
	}
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"Char::moveSprite(): Dungeon.level is null (Char.java:314)");
	}
	levels::Level& level = *Dungeon::level;
	const auto inFov = [&level](int cell) {
		if (cell < 0 || static_cast<size_t>(cell) >= level.heroFOV.size()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"Char::moveSprite(): heroFOV[%d] outside the %d-cell level",
				cell, static_cast<int>(level.heroFOV.size()));
		}
		return level.heroFOV[static_cast<size_t>(cell)] != 0;
	};

	if (sprite->isVisible() && sprite->parent != nullptr &&
	    (inFov(from) || inFov(to))) {
		sprite->move(from, to);
	} else {
		sprite->turnTo(from, to);
		sprite->place(to);
	}
	return true;
}

// ---------------------------------------------------------------------------
// Properties (:1402-1467).
// ---------------------------------------------------------------------------

// Java: public HashSet<Property> properties() (:1404-1411) -- a COPY, plus
// LARGE when a ChampionEnemy.Giant buff is attached. The buff's class is the
// exact name query (Char.buff(Class) is exact); a Giant subclass would have
// answered in Java too, but no ChampionEnemy class is ported, so only a test
// double can ever match.
spd::HashSet<Char::Property> Char::properties() const {
	spd::HashSet<Property> props = properties_;
	if (this->buff(kChampionGiant) != nullptr) {
		props.add(Property::LARGE);
	}
	return props;
}

// Java: public static boolean hasProp(Char ch, Property p) (:1465-1467) --
// null-safe, exactly like Java.
bool Char::hasProp(const Char* ch, Property p) {
	return ch != nullptr && ch->properties().contains(p);
}

// Java: protected void throwItems() (:211-226). Ported against the live
// Level::heaps/Heap/Item and Tengu's bomb item classes (both registered now).
// SEAMS: Level::drop is still a loud stub in Level.cpp (the level batch owns
// it), so the final drop refuses until it is wired; the trailing
// `.sprite.drop(pos)` is sprite-only and refuses on a non-null heap sprite.
void Char::throwItems() {
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"Char::throwItems(): Dungeon.level is null (Char.java:212)");
	}
	levels::Level& level = *Dungeon::level;
	const spd::Ref<items::Heap> heap = level.heaps.get(pos);
	if (heap == nullptr || heap->type != items::Heap::Type::HEAP) {
		return;
	}
	const spd::Ref<items::Item> top = heap->peek();
	if (top != nullptr &&
	    (top->isInstanceOf(
	         "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$"
	         "BombAbility$BombItem") ||
	     top->isInstanceOf(
	         "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$"
	         "ShockerAbility$ShockerItem"))) {
		return;
	}

	std::vector<int32_t> candidates;
	for (const int32_t n : spd::game::com::watabou::utils::PathFinder::NEIGHBOURS8) {
		const int32_t cell = pos + n;
		if (cell < 0 ||
		    static_cast<size_t>(cell) >= level.passable.size()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"Char::throwItems(): neighbour %d is outside the map "
				"(Char.java:218)",
				cell);
		}
		if (level.passable[static_cast<size_t>(cell)]) {
			candidates.push_back(cell);
		}
	}
	if (candidates.empty()) {
		return;
	}
	const spd::Ref<items::Heap> dropped = level.drop(
		heap->pickUp(), *Random::element(candidates));
	// Java: ...drop( ... ).sprite.drop( pos ) -- the new heap's ItemSprite is
	// created by GameScene.add(Heap) (GameScene.cpp owns the heap sprite
	// layer), so the visual drop only runs when a scene made one.
	if (dropped != nullptr && dropped->sprite != nullptr) {
		dropped->sprite->drop(pos);
	}
}

// ---------------------------------------------------------------------------
// Bundlable (:339-366).
// ---------------------------------------------------------------------------

// Java: storeInBundle (:339-349). Java writes the LinkedHashSet itself,
// which serialises in insertion order; putCollection receives the same
// order here. The Buff* upcast into Bundlable* is Java's own upcast.
void Char::storeInBundle(spd::Bundle& bundle) const {
	Actor::storeInBundle(bundle);

	bundle.putInt(POS, pos);
	bundle.putInt(PREV_POS, previousPos);
	bundle.putInt(TAG_HP, HP);
	bundle.putInt(TAG_HT, HT);

	std::vector<spd::Bundlable*> buffsOut;
	buffsOut.reserve(buffs_.vec().size());
	for (const spd::Ref<buffs::Buff>& b : buffs_.vec()) {
		buffsOut.push_back(b.get());
	}
	bundle.putCollection(BUFFS, buffsOut);
}

// Java: restoreFromBundle (:351-366). getCollection hands over OWNED raw
// Bundlable* (Java had GC, the port adopts into a Ref immediately), and
// each is adopted BEFORE attachTo so Char::add/Buff::selfRef can take the
// shared reference Java's GC always had. The Buff downcast is Java's blind
// cast `((Buff)b)` (:363) -- a save holding a non-Buff in "buffs" was a
// ClassCastException in Java; the registry only ever builds Bundlables the
// Java tree declared, so the cast is as blind and as safe as Java's.
// attachTo's result is ignored exactly like Java's; a refused buff dies
// with its Ref at the end of the loop iteration.
void Char::restoreFromBundle(spd::Bundle& bundle) {
	Actor::restoreFromBundle(bundle);

	pos = bundle.getInt(POS);
	previousPos = bundle.getInt(PREV_POS);
	HP = bundle.getInt(TAG_HP);
	HT = bundle.getInt(TAG_HT);

	for (spd::Bundlable* b : bundle.getCollection(BUFFS)) {
		if (b != nullptr) {
			const spd::Ref<buffs::Buff> buff(static_cast<buffs::Buff*>(b));
			buff->attachTo(*this);
		}
	}
}

// ---------------------------------------------------------------------------
// Ownership helper.
// ---------------------------------------------------------------------------

// The Ref the Java flows need wherever they passed `this` into
// Actor::add/remove (Java's GC always could). A Char that was never
// constructed through spd::makeRef/the registry has no control block, so
// no Ref can exist and the guard refuses loudly instead of handing out a
// dangling one -- the same rule Buff::selfRef() applies.
spd::Ref<Actor> Char::selfRefAsActor() {
	if (weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Char::selfRefAsActor(): this Char (%s) has no shared owner; "
			"construct it with spd::makeRef or the class registry. Java's "
			"GC could always produce this reference; the port's ownership "
			"contract requires one to exist.",
			javaClassName());
	}
	return shared_from_this();
}

}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
