// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// Talent (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   Talent.java (1223 lines)
//
// WHAT THIS IS:
//   * the Talent enum: all 160 constants in Java declaration order. The order
//     is the save format's name table (Bundle writes enum.name()), pinned by
//     tests/hero/talent_golden.txt. Java's constructor argument is the ICON id
//     (not an ordinal); the enum's ordinal is the declaration index, and no
//     code saves it, so the C++ enum is a plain scoped enum with the same
//     declaration order;
//   * the per-constant metadata (name/icon/maxPoints) in TALENT_TABLE, plus
//     the Messages-backed title()/desc(boolean) (the meta_desc branch);
//   * the nested Talent$X buff classes (32 of them), each a real C++ class
//     with Java's binary '$' name, saved fields and registration;
//   * the static tables and hooks Hero.java calls: tierLevelThresholds,
//     MAX_TALENT_TIERS, initClassTalents/initSubclassTalents/initArmorTalents,
//     storeTalentsInBundle/restoreTalentsFromBundle, onTalentUpgraded,
//     onFoodEaten, itemIDSpeedFactor, onPotionUsed, onScrollUsed,
//     onRunestoneUsed, onArtifactUsed, onItemEquipped, onItemCollected and
//     onAttackProc.
//
// STRUCTURE: C++ enums cannot contain nested types, so the Java members that
// lived inside the enum are split in two:
//     enum class Talent          -- the enum itself, in namespace hero;
//     namespace talent           -- the nested buffs (Java Talent$X) and the
//                                   static members (Java Talent.method()).
//   Java's Talent.HEARTY_MEAL is Talent::HEARTY_MEAL; Java's
//   Talent.PatientStrikeTracker is talent::PatientStrikeTracker. The binary
//   names stay Java's: "...actors.hero.Talent$PatientStrikeTracker".
//
// PORTED IN FULL (headless): the enum/table/metadata, every nested buff's
// fields, bundle round-trip and timing logic, points-in-talent init/save/
// restore, upgradeTalent's map update, talentPointsSpent/Available and the
// talent hooks whose effects are representable with the ported classes
// (onAttackProc's tracker math, onFoodEaten's Haste/PhysicalEmpower/
// WarriorFoodImmunity, onPotionUsed's Liquid Agility trackers,
// onTalentUpgraded's Protective Shadows attach, itemIDSpeedFactor, ...).
//
// LOUD, DOCUMENTED STUBS (each abort names the dependency, never a silent
// no-op):
//   * talentIcon(HEROIC_ENERGY) with no Dungeon.hero AND no
//     GamesInProgress.selectedClass -- Java's switch on the null enum throws
//     NPE (the selected class is wired when set);
//   * title()'s Ratmogrify branch -- Ratmogrify.useRatroicEnergy is unported,
//     so the normal title is always used (documented, not silently wrong:
//     the branch cannot be true in this build);
//   * ProtectiveShadowsTracker::act's Barrier branch -- Barrier is unported;
//     the detach branch (no talent or not invisible) is real;
//   * every tintIcon() override -- com.watabou.noosa.Image is unported (the
//     same refusal Haste.cpp makes);
//   * the hook branches that need unported classes: ScrollOfRecharging,
//     Barrier, ScrollEmpower, ArtifactRecharge, EnhancedRings, DivineSense,
//     RecallInscription, BrokenSeal, ShardOfOblivion, Ring, CloakOfShadows,
//     HolyTome, MeleeWeapon.Charger, SpiritBow and the sprite/GLog text.
//
// NOT PORTED AT ALL (no ported caller, needs unported classes): nothing of
// Talent's own code; only the Java/UI tail of the hooks listed above.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/java_list.h"
#include "compat/java_map.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/CounterBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/FlavourBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MeleeWeapon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace items {
class Item;
}  // namespace items

namespace messages {
struct MessageClass;
}  // namespace messages

namespace actors {
namespace hero {

class Hero;
namespace abilities {
class ArmorAbility;
}  // namespace abilities
enum class HeroClass : int32_t;
enum class HeroSubClass : int32_t;

// Java's declaration order (Talent.java:96-203). Ordinal == declaration
// index; the constructor's int is the icon id, kept in TALENT_TABLE.
enum class Talent : int32_t {
	// Warrior T1
	HEARTY_MEAL, VETERANS_INTUITION, PROVOKED_ANGER, IRON_WILL,
	// Warrior T2
	IRON_STOMACH, LIQUID_WILLPOWER, RUNIC_TRANSFERENCE, LETHAL_MOMENTUM,
	IMPROVISED_PROJECTILES,
	// Warrior T3
	HOLD_FAST, STRONGMAN,
	// Berserker T3
	ENDLESS_RAGE, DEATHLESS_FURY, ENRAGED_CATALYST,
	// Gladiator T3
	CLEAVE, LETHAL_DEFENSE, ENHANCED_COMBO,
	// Heroic Leap T4
	BODY_SLAM, IMPACT_WAVE, DOUBLE_JUMP,
	// Shockwave T4
	EXPANDING_WAVE, STRIKING_WAVE, SHOCK_FORCE,
	// Endure T4
	SUSTAINED_RETRIBUTION, SHRUG_IT_OFF, EVEN_THE_ODDS,
	// Mage T1
	EMPOWERING_MEAL, SCHOLARS_INTUITION, LINGERING_MAGIC, BACKUP_BARRIER,
	// Mage T2
	ENERGIZING_MEAL, INSCRIBED_POWER, WAND_PRESERVATION, ARCANE_VISION,
	SHIELD_BATTERY,
	// Mage T3
	DESPERATE_POWER, ALLY_WARP,
	// Battlemage T3
	EMPOWERED_STRIKE, MYSTICAL_CHARGE, EXCESS_CHARGE,
	// Warlock T3
	SOUL_EATER, SOUL_SIPHON, NECROMANCERS_MINIONS,
	// Elemental Blast T4
	BLAST_RADIUS, ELEMENTAL_POWER, REACTIVE_BARRIER,
	// Wild Magic T4
	WILD_POWER, FIRE_EVERYTHING, CONSERVED_MAGIC,
	// Warp Beacon T4
	TELEFRAG, REMOTE_BEACON, LONGRANGE_WARP,
	// Rogue T1
	CACHED_RATIONS, THIEFS_INTUITION, SUCKER_PUNCH, PROTECTIVE_SHADOWS,
	// Rogue T2
	MYSTICAL_MEAL, INSCRIBED_STEALTH, WIDE_SEARCH, SILENT_STEPS,
	ROGUES_FORESIGHT,
	// Rogue T3
	ENHANCED_RINGS, LIGHT_CLOAK,
	// Assassin T3
	ENHANCED_LETHALITY, ASSASSINS_REACH, BOUNTY_HUNTER,
	// Freerunner T3
	EVASIVE_ARMOR, PROJECTILE_MOMENTUM, SPEEDY_STEALTH,
	// Smoke Bomb T4
	HASTY_RETREAT, BODY_REPLACEMENT, SHADOW_STEP,
	// Death Mark T4
	FEAR_THE_REAPER, DEATHLY_DURABILITY, DOUBLE_MARK,
	// Shadow Clone T4
	SHADOW_BLADE, CLONED_ARMOR, PERFECT_COPY,
	// Huntress T1
	NATURES_BOUNTY, SURVIVALISTS_INTUITION, FOLLOWUP_STRIKE, NATURES_AID,
	// Huntress T2
	INVIGORATING_MEAL, LIQUID_NATURE, REJUVENATING_STEPS,
	HEIGHTENED_SENSES, DURABLE_PROJECTILES,
	// Huntress T3
	POINT_BLANK, SEER_SHOT,
	// Sniper T3
	FARSIGHT, SHARED_ENCHANTMENT, SHARED_UPGRADES,
	// Warden T3
	DURABLE_TIPS, BARKSKIN, SHIELDING_DEW,
	// Spectral Blades T4
	FAN_OF_BLADES, PROJECTING_BLADES, SPIRIT_BLADES,
	// Natures Power T4
	GROWING_POWER, NATURES_WRATH, WILD_MOMENTUM,
	// Spirit Hawk T4
	EAGLE_EYE, GO_FOR_THE_EYES, SWIFT_SPIRIT,
	// Duelist T1
	STRENGTHENING_MEAL, ADVENTURERS_INTUITION, PATIENT_STRIKE,
	AGGRESSIVE_BARRIER,
	// Duelist T2
	FOCUSED_MEAL, LIQUID_AGILITY, WEAPON_RECHARGING, LETHAL_HASTE,
	SWIFT_EQUIP,
	// Duelist T3
	PRECISE_ASSAULT, DEADLY_FOLLOWUP,
	// Champion T3
	VARIED_CHARGE, TWIN_UPGRADES, COMBINED_LETHALITY,
	// Monk T3
	UNENCUMBERED_SPIRIT, MONASTIC_VIGOR, COMBINED_ENERGY,
	// Challenge T4
	CLOSE_THE_GAP, INVIGORATING_VICTORY, ELIMINATION_MATCH,
	// Elemental Strike T4
	ELEMENTAL_REACH, STRIKING_FORCE, DIRECTED_POWER,
	// Feint T4
	FEIGNED_RETREAT, EXPOSE_WEAKNESS, COUNTER_ABILITY,
	// Cleric T1
	SATIATED_SPELLS, HOLY_INTUITION, SEARING_LIGHT, SHIELD_OF_LIGHT,
	// Cleric T2
	ENLIGHTENING_MEAL, RECALL_INSCRIPTION, SUNRAY, DIVINE_SENSE, BLESS,
	// Cleric T3
	CLEANSE, LIGHT_READING,
	// Priest T3
	HOLY_LANCE, HALLOWED_GROUND, MNEMONIC_PRAYER,
	// Paladin T3
	LAY_ON_HANDS, AURA_OF_PROTECTION, WALL_OF_LIGHT,
	// Ascended Form T4
	DIVINE_INTERVENTION, JUDGEMENT, FLASH,
	// Trinity T4
	BODY_FORM, MIND_FORM, SPIRIT_FORM,
	// Power of Many T4
	BEAMING_RAY, LIFE_LINK, STASIS,
	// universal T4
	HEROIC_ENERGY,
	// Ratmogrify T4
	RATSISTANCE, RATLOMACY, RATFORCEMENTS,
};

constexpr int32_t TALENT_COUNT = 160;

// One enum constant's metadata: Java's name(), the icon constructor argument
// and maxPoints (the two-argument constructor defaults to 2).
struct TalentInfo {
	const char* name;
	int32_t icon;
	int32_t maxPoints;
};

// Index == static_cast<int32_t>(Talent), Java declaration order.
extern const TalentInfo TALENT_TABLE[TALENT_COUNT];

// Java: name() -- the save-format spelling.
const char* talentName(Talent t);

// Java: Enum.valueOf(Talent.class, name) -- IllegalArgumentException when the
// name is unknown (loud, like the Java throw).
Talent talentValueOf(const char* name);

// Java's valueOf with the exception swallowed (the restore path catches it):
// false and an untouched `out` when the name is unknown.
bool talentTryValueOf(const char* name, Talent& out);

// Java: maxPoints().
int32_t talentMaxPoints(Talent t);

// Java: icon(). HEROIC_ENERGY's icon depends on the hero's class (and on the
// unported Ratmogrify.useRatroicEnergy, see the header note); with no
// Dungeon.hero the GamesInProgress fallback is unported and refuses.
int32_t talentIcon(Talent t);

// Java: title() and desc()/desc(boolean), through the Messages text layer.
// The Ratmogrify title branch is unported (see the header note).
spd::String talentTitle(Talent t);
spd::String talentDesc(Talent t);
spd::String talentDesc(Talent t, bool metamorphed);

// -fno-rtti message seam, same shape as HeroClass's.
const messages::MessageClass* talentMessageClass();

// -------------------------------------------------------------------------
// Java's static members (Talent.java:432-1221), in namespace `talent`
// because a C++ enum cannot carry them.
// -------------------------------------------------------------------------

namespace talent {

// Java: public static final int MAX_TALENT_TIERS = 4; (:961).
constexpr int32_t MAX_TALENT_TIERS = 4;

// Java: public static int[] tierLevelThresholds = {0,2,7,13,21,31}; (:436).
// Mutable exactly like Java's public array (the game never writes it).
extern int32_t TALENT_TIER_LEVEL_THRESHOLDS[6];

// -------------------------------------------------------------------------
// Nested buff/effect classes (Talent.java:205-430, :585-586, :680-682,
// :929-959). Every one below is a concrete Bundlable registered under its
// Java binary name.
// -------------------------------------------------------------------------

class ImprovisedProjectileCooldown : public buffs::FlavourBuff {
public:
	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

class LethalMomentumTracker : public buffs::FlavourBuff {
public:
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

class StrikingWaveTracker : public buffs::FlavourBuff {
public:
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

class WandPreservationCounter : public buffs::CounterBuff {
public:
	// Java's instance initializer: { revivePersists = true; }.
	WandPreservationCounter();

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

class EmpoweredStrikeTracker : public buffs::FlavourBuff {
public:
	// Java: public boolean delayedDetach = false; (:215) -- NOT a save field
	// (Talent.java has no store/restore for it).
	bool delayedDetach = false;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

class ProtectiveShadowsTracker : public buffs::Buff {
public:
	bool act() override;

	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java: float barrierInc = 0.5f; (:218), saved as "barrier_inc".
	float barrierInc = 0.5f;
};

class BountyHunterTracker : public buffs::FlavourBuff {
public:
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

class RejuvenatingStepsCooldown : public buffs::FlavourBuff {
public:
	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

class RejuvenatingStepsFurrow : public buffs::CounterBuff {
public:
	// Java's instance initializer: { revivePersists = true; }.
	RejuvenatingStepsFurrow();

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

class SeerShotCooldown : public buffs::FlavourBuff {
public:
	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

class SpiritBladesTracker : public buffs::FlavourBuff {
public:
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

class PatientStrikeTracker : public buffs::Buff {
public:
	// Java: public int pos; (:268).
	int32_t pos = 0;

	// Java's instance initializer: { type = Buff.buffType.POSITIVE; }.
	PatientStrikeTracker();

	bool act() override;
	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;

	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

class AggressiveBarrierCooldown : public buffs::FlavourBuff {
public:
	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

class LiquidAgilEVATracker : public buffs::FlavourBuff {
public:
	// Java's instance initializer: actPriority = HERO_PRIO+1.
	LiquidAgilEVATracker();

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

class LiquidAgilACCTracker : public buffs::FlavourBuff {
public:
	// Java: public int uses; (:305), saved as "uses".
	int32_t uses = 0;

	// Java's instance initializer: { type = buffType.POSITIVE; }.
	LiquidAgilACCTracker();

	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;

	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

class LethalHasteCooldown : public buffs::FlavourBuff {
public:
	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

class SwiftEquipCooldown : public buffs::FlavourBuff {
public:
	// Java: public boolean secondUse; (:330), saved as "second_use".
	bool secondUse = false;

	bool hasSecondUse() const;
	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;

	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

class DeadlyFollowupTracker : public buffs::FlavourBuff {
public:
	// Java: public int object; (:355), saved as "object".
	int32_t object = 0;

	// Java's instance initializer: { type = Buff.buffType.POSITIVE; }.
	DeadlyFollowupTracker();

	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;
	int32_t buffObject() const override;

	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

class PreciseAssaultTracker : public buffs::FlavourBuff {
public:
	// Java's instance initializer: { type = buffType.POSITIVE; }.
	PreciseAssaultTracker();

	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

class VariedChargeTracker : public buffs::Buff {
public:
	// Java: public Class weapon; (:379), saved as "weapon" (Bundle.put(Class)).
	const spd::Class* weapon = nullptr;

	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

class CombinedLethalityAbilityTracker : public buffs::FlavourBuff {
public:
	// Java: public MeleeWeapon weapon; (:394) -- transient, not saved.
	spd::Ref<items::weapon::melee::MeleeWeapon> weapon;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

class CombinedEnergyAbilityTracker : public buffs::FlavourBuff {
public:
	// Java: public boolean monkAbilused = false; (:397)
	//       public boolean wepAbilUsed = false; (:398)
	bool monkAbilused = false;
	bool wepAbilUsed = false;

	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

class CounterAbilityTacker : public buffs::FlavourBuff {
public:
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

class SatiatedSpellsTracker : public buffs::Buff {
public:
	int32_t icon() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

class SearingLightCooldown : public buffs::FlavourBuff {
public:
	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

class CachedRationsDropped : public buffs::CounterBuff {
public:
	// Java's instance initializer: { revivePersists = true; }.
	CachedRationsDropped();

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

class NatureBerriesDropped : public buffs::CounterBuff {
public:
	// Java's instance initializer: { revivePersists = true; }.
	NatureBerriesDropped();

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

class WarriorFoodImmunity : public buffs::FlavourBuff {
public:
	// Java's instance initializer: { actPriority = HERO_PRIO+1; }.
	WarriorFoodImmunity();

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

class ProvokedAngerTracker : public buffs::FlavourBuff {
public:
	// Java's instance initializer: { type = Buff.buffType.POSITIVE; }.
	ProvokedAngerTracker();

	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

class LingeringMagicTracker : public buffs::FlavourBuff {
public:
	// Java's instance initializer: { type = Buff.buffType.POSITIVE; }.
	LingeringMagicTracker();

	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

class SuckerPunchTracker : public buffs::Buff {
public:
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

class FollowupStrikeTracker : public buffs::FlavourBuff {
public:
	// Java: public int object; (:943), saved as "object".
	int32_t object = 0;

	// Java's instance initializer: { type = buffType.POSITIVE; }.
	FollowupStrikeTracker();

	int32_t icon() override;
	void tintIcon(watabou::noosa::Image& icon) override;
	float iconFadePercent() override;
	int32_t buffObject() const override;

	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// -------------------------------------------------------------------------
// Static tables and hooks (Talent.java:963-1221).
// -------------------------------------------------------------------------

void initClassTalents(Hero& hero);
void initClassTalents(HeroClass cls,
                      spd::ArrayList<spd::LinkedHashMap<Talent, int32_t>>& talents);
void initClassTalents(HeroClass cls,
                      spd::ArrayList<spd::LinkedHashMap<Talent, int32_t>>& talents,
                      spd::LinkedHashMap<Talent, Talent>& replacements);

void initSubclassTalents(Hero& hero);
void initSubclassTalents(HeroSubClass cls,
                         spd::ArrayList<spd::LinkedHashMap<Talent, int32_t>>& talents);

void initArmorTalents(Hero& hero);
void initArmorTalents(
	abilities::ArmorAbility& abil,
	spd::ArrayList<spd::LinkedHashMap<Talent, int32_t>>& talents);

// Java: storeTalentsInBundle/restoreTalentsFromBundle (:1146-1221). The
// store clamps over-max points in the hero's map, exactly like Java (a
// documented mutation, see Talent.cpp).
void storeTalentsInBundle(spd::Bundle& bundle, Hero& hero);
void restoreTalentsFromBundle(spd::Bundle& bundle, Hero& hero);

// Java: onTalentUpgraded(Hero, Talent) (:497-583).
void onTalentUpgraded(Hero& hero, Talent talent);

// Java: onFoodEaten(Hero, float, Item) (:588-678).
void onFoodEaten(Hero& hero, float foodVal, items::Item& foodSource);

// Java: itemIDSpeedFactor(Hero, Item) (:684-710) -- fully representable:
// every type test is the port's name-based isInstanceOf.
float itemIDSpeedFactor(Hero& hero, items::Item& item);

// Java: onPotionUsed(Hero, int, float) (:712-761).
void onPotionUsed(Hero& hero, int32_t cell, float factor);

// Java: onScrollUsed(Hero, int, float, Class<? extends Item>) (:763-784).
// The Class is the port's registry entry (no RTTI).
void onScrollUsed(Hero& hero, int32_t pos, float factor, const spd::Class* cls);

// Java: onRunestoneUsed(Hero, int, Class<? extends Item>) (:786-803).
void onRunestoneUsed(Hero& hero, int32_t pos, const spd::Class* cls);

// Java: onArtifactUsed(Hero) (:805-831) -- reads Dungeon.hero like Java.
void onArtifactUsed();

// Java: onItemEquipped(Hero, Item) (:833-861).
void onItemEquipped(Hero& hero, items::Item& item);

// Java: onItemCollected(Hero, Item) (:863-867).
void onItemCollected(Hero& hero, items::Item& item);

// Java: onAttackProc(Hero, Char, int) (:869-927).
int32_t onAttackProc(Hero& hero, Char& enemy, int32_t dmg);

}  // namespace talent
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
