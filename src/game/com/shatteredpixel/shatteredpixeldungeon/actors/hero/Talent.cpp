// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// Talent (SPN v4.0.3), implementation. Talent.h owns the port's scope and its
// representation decisions; the bodies cite the Java lines that could drift.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"

#include <algorithm>
#include <cstring>
#include <initializer_list>
#include <optional>
#include <string>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GamesInProgress.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ArtifactRecharge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/EnhancedRings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Haste.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/PhysicalEmpower.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Recharging.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Roots.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ScrollEmpower.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/WandEmpower.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/DivineSense.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/RecallInscription.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/BrokenSeal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/CloakOfShadows.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRecharging.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/ShardOfOblivion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/SpiritBow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/generated_melee_weapons.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/utils/GameMath.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {

namespace {

// Loud refusal for a dependency with no port yet -- the same shape Hero.cpp
// uses.
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// The shared reference Java passed around freely. Char is Ref-owned (see
// Char.h); an unmanaged char is outside the ownership contract and refuses
// loudly rather than fabricate a dangling reference (Buff::selfRef's rule).
spd::Ref<Char> refOf(Char& c) {
	if (c.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Talent: an unmanaged Char (%s) cannot be passed where Java passed "
			"`this`; construct it with spd::makeRef", c.javaClassName());
	}
	return c.shared_from_this();
}

// Java's Dungeon.hero dereference: NPE when the game has no hero.
Hero& requireHero() {
	if (!Dungeon::hero) {
		spd::throwJavaException("NullPointerException",
		                        "Talent: Dungeon.hero is null");
	}
	return *Dungeon::hero;
}

// Java's blind (Hero) cast: no RTTI, so the exact class-name check stands in
// for the ClassCastException -- the same seam Invisibility.cpp uses.
constexpr const char* kHeroName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";

Hero& asHero(Char& c) {
	if (std::strcmp(c.javaClassName(), kHeroName) != 0) {
		spd::throwJavaException(
			"ClassCastException",
			"Talent: %s cannot be cast to Hero", c.javaClassName());
	}
	return static_cast<Hero&>(c);
}

// Java: Reflection.newInstance(Class<? extends Item>): the registry entry is
// the class, the result is an Item. Java returned null for an unknown class
// and the caller NPE'd; the port refuses with the class's name (the same
// helper shape RecallInscription.cpp uses).
spd::Ref<items::Item> newItemOf(const spd::Class* cls, const char* where) {
	if (cls == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: item class is null (Java NPE'd in Reflection.newInstance)",
			where);
	}
	spd::Bundlable* const raw = spd::newInstance(cls->name);
	if (raw == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"%s: no C++ class is registered under the Java name \"%s\"",
			where, cls->name);
	}
	// Java's generic (Item) cast: the registry entry names an Item subclass.
	return spd::Ref<items::Item>(static_cast<items::Item*>(raw));
}

int32_t talentIndex(Talent t) {
	const int32_t i = static_cast<int32_t>(t);
	if (i < 0 || i >= TALENT_COUNT) {
		spd::throwJavaException("IllegalArgumentException",
		                        "Talent ordinal %d is out of range", i);
	}
	return i;
}

template <class T>
void addAll(spd::ArrayList<T>& out, std::initializer_list<T> in) {
	for (const T& v : in) out.add(v);
}

// --- Java class names the name-based tests compare against ------------------
constexpr const char* kArmorName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor";
constexpr const char* kWeaponName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";
constexpr const char* kMeleeWeaponName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.MeleeWeapon";
constexpr const char* kMissileWeaponName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"MissileWeapon";
constexpr const char* kSpiritBowName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.SpiritBow";
constexpr const char* kSpiritArrowName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.SpiritBow$SpiritArrow";
constexpr const char* kWandName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
constexpr const char* kRingName =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring";
constexpr const char* kCloakOfShadowsName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.CloakOfShadows";
constexpr const char* kHolyTomeName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.HolyTome";
constexpr const char* kRevealedAreaName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.RevealedArea";
constexpr const char* kLostInventoryName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LostInventory";

// Item families and trackers the RECALL_INSCRIPTION hooks compare against.
constexpr const char* kScrollName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";
constexpr const char* kScrollOfUpgradeName =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfUpgrade";
constexpr const char* kRunestoneName =
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.Runestone";
constexpr const char* kStoneOfIntuitionName =
	"com.shatteredpixel.shatteredpixeldungeon.items.stones.StoneOfIntuition";
constexpr const char* kRecallUsedItemTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"RecallInscription$UsedItemTracker";
constexpr const char* kIntuitionUseTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.stones."
	"StoneOfIntuition$IntuitionUseTracker";

// Ported buffs the hooks attach by name (Buff statics take the class name).
constexpr const char* kHasteName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Haste";
constexpr const char* kInvisibilityName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Invisibility";
constexpr const char* kPhysicalEmpowerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.PhysicalEmpower";
constexpr const char* kRechargingName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Recharging";
constexpr const char* kWandEmpowerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.WandEmpower";

// The Java binary-name prefix every Talent$X class shares.
#define TALENT_BUFF_NAME(simple) \
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$" simple

constexpr const char* kImprovisedProjectileCooldown =
	TALENT_BUFF_NAME("ImprovisedProjectileCooldown");
constexpr const char* kLethalMomentumTracker =
	TALENT_BUFF_NAME("LethalMomentumTracker");
constexpr const char* kStrikingWaveTracker =
	TALENT_BUFF_NAME("StrikingWaveTracker");
constexpr const char* kWandPreservationCounter =
	TALENT_BUFF_NAME("WandPreservationCounter");
constexpr const char* kEmpoweredStrikeTracker =
	TALENT_BUFF_NAME("EmpoweredStrikeTracker");
constexpr const char* kProtectiveShadowsTracker =
	TALENT_BUFF_NAME("ProtectiveShadowsTracker");
constexpr const char* kBountyHunterTracker =
	TALENT_BUFF_NAME("BountyHunterTracker");
constexpr const char* kRejuvenatingStepsCooldown =
	TALENT_BUFF_NAME("RejuvenatingStepsCooldown");
constexpr const char* kRejuvenatingStepsFurrow =
	TALENT_BUFF_NAME("RejuvenatingStepsFurrow");
constexpr const char* kSeerShotCooldown = TALENT_BUFF_NAME("SeerShotCooldown");
constexpr const char* kSpiritBladesTracker =
	TALENT_BUFF_NAME("SpiritBladesTracker");
constexpr const char* kPatientStrikeTracker =
	TALENT_BUFF_NAME("PatientStrikeTracker");
constexpr const char* kAggressiveBarrierCooldown =
	TALENT_BUFF_NAME("AggressiveBarrierCooldown");
constexpr const char* kLiquidAgilEVATracker =
	TALENT_BUFF_NAME("LiquidAgilEVATracker");
constexpr const char* kLiquidAgilACCTracker =
	TALENT_BUFF_NAME("LiquidAgilACCTracker");
constexpr const char* kLethalHasteCooldown =
	TALENT_BUFF_NAME("LethalHasteCooldown");
constexpr const char* kSwiftEquipCooldown =
	TALENT_BUFF_NAME("SwiftEquipCooldown");
constexpr const char* kDeadlyFollowupTracker =
	TALENT_BUFF_NAME("DeadlyFollowupTracker");
constexpr const char* kPreciseAssaultTracker =
	TALENT_BUFF_NAME("PreciseAssaultTracker");
constexpr const char* kVariedChargeTracker =
	TALENT_BUFF_NAME("VariedChargeTracker");
constexpr const char* kCombinedLethalityAbilityTracker =
	TALENT_BUFF_NAME("CombinedLethalityAbilityTracker");
constexpr const char* kCombinedEnergyAbilityTracker =
	TALENT_BUFF_NAME("CombinedEnergyAbilityTracker");
constexpr const char* kCounterAbilityTacker =
	TALENT_BUFF_NAME("CounterAbilityTacker");
constexpr const char* kSatiatedSpellsTracker =
	TALENT_BUFF_NAME("SatiatedSpellsTracker");
constexpr const char* kSearingLightCooldown =
	TALENT_BUFF_NAME("SearingLightCooldown");
constexpr const char* kCachedRationsDropped =
	TALENT_BUFF_NAME("CachedRationsDropped");
constexpr const char* kNatureBerriesDropped =
	TALENT_BUFF_NAME("NatureBerriesDropped");
constexpr const char* kWarriorFoodImmunity =
	TALENT_BUFF_NAME("WarriorFoodImmunity");
constexpr const char* kProvokedAngerTracker =
	TALENT_BUFF_NAME("ProvokedAngerTracker");
constexpr const char* kLingeringMagicTracker =
	TALENT_BUFF_NAME("LingeringMagicTracker");
constexpr const char* kSuckerPunchTracker =
	TALENT_BUFF_NAME("SuckerPunchTracker");
constexpr const char* kFollowupStrikeTracker =
	TALENT_BUFF_NAME("FollowupStrikeTracker");

#undef TALENT_BUFF_NAME

// Java's empty blacklists (Talent.java:1169-1177): no talent has been removed
// or renamed yet. Kept as empty vectors so the restore checks read exactly
// like Java's contains() calls.
const std::vector<std::string>& removedTalents() {
	static const std::vector<std::string> kNames;
	return kNames;
}
const std::vector<std::pair<std::string, std::string>>& renamedTalents() {
	static const std::vector<std::pair<std::string, std::string>> kNames;
	return kNames;
}
bool containsName(const std::vector<std::string>& names,
                  const std::string& name) {
	return std::find(names.begin(), names.end(), name) != names.end();
}

}  // namespace

// ---------------------------------------------------------------------------
// The enum table (Talent.java:96-203). Index == declaration order.
// ---------------------------------------------------------------------------

const TalentInfo TALENT_TABLE[TALENT_COUNT] = {
	{"HEARTY_MEAL", 0, 2},
	{"VETERANS_INTUITION", 1, 2},
	{"PROVOKED_ANGER", 2, 2},
	{"IRON_WILL", 3, 2},
	{"IRON_STOMACH", 4, 2},
	{"LIQUID_WILLPOWER", 5, 2},
	{"RUNIC_TRANSFERENCE", 6, 2},
	{"LETHAL_MOMENTUM", 7, 2},
	{"IMPROVISED_PROJECTILES", 8, 2},
	{"HOLD_FAST", 9, 3},
	{"STRONGMAN", 10, 3},
	{"ENDLESS_RAGE", 11, 3},
	{"DEATHLESS_FURY", 12, 3},
	{"ENRAGED_CATALYST", 13, 3},
	{"CLEAVE", 14, 3},
	{"LETHAL_DEFENSE", 15, 3},
	{"ENHANCED_COMBO", 16, 3},
	{"BODY_SLAM", 17, 4},
	{"IMPACT_WAVE", 18, 4},
	{"DOUBLE_JUMP", 19, 4},
	{"EXPANDING_WAVE", 20, 4},
	{"STRIKING_WAVE", 21, 4},
	{"SHOCK_FORCE", 22, 4},
	{"SUSTAINED_RETRIBUTION", 23, 4},
	{"SHRUG_IT_OFF", 24, 4},
	{"EVEN_THE_ODDS", 25, 4},
	{"EMPOWERING_MEAL", 32, 2},
	{"SCHOLARS_INTUITION", 33, 2},
	{"LINGERING_MAGIC", 34, 2},
	{"BACKUP_BARRIER", 35, 2},
	{"ENERGIZING_MEAL", 36, 2},
	{"INSCRIBED_POWER", 37, 2},
	{"WAND_PRESERVATION", 38, 2},
	{"ARCANE_VISION", 39, 2},
	{"SHIELD_BATTERY", 40, 2},
	{"DESPERATE_POWER", 41, 3},
	{"ALLY_WARP", 42, 3},
	{"EMPOWERED_STRIKE", 43, 3},
	{"MYSTICAL_CHARGE", 44, 3},
	{"EXCESS_CHARGE", 45, 3},
	{"SOUL_EATER", 46, 3},
	{"SOUL_SIPHON", 47, 3},
	{"NECROMANCERS_MINIONS", 48, 3},
	{"BLAST_RADIUS", 49, 4},
	{"ELEMENTAL_POWER", 50, 4},
	{"REACTIVE_BARRIER", 51, 4},
	{"WILD_POWER", 52, 4},
	{"FIRE_EVERYTHING", 53, 4},
	{"CONSERVED_MAGIC", 54, 4},
	{"TELEFRAG", 55, 4},
	{"REMOTE_BEACON", 56, 4},
	{"LONGRANGE_WARP", 57, 4},
	{"CACHED_RATIONS", 64, 2},
	{"THIEFS_INTUITION", 65, 2},
	{"SUCKER_PUNCH", 66, 2},
	{"PROTECTIVE_SHADOWS", 67, 2},
	{"MYSTICAL_MEAL", 68, 2},
	{"INSCRIBED_STEALTH", 69, 2},
	{"WIDE_SEARCH", 70, 2},
	{"SILENT_STEPS", 71, 2},
	{"ROGUES_FORESIGHT", 72, 2},
	{"ENHANCED_RINGS", 73, 3},
	{"LIGHT_CLOAK", 74, 3},
	{"ENHANCED_LETHALITY", 75, 3},
	{"ASSASSINS_REACH", 76, 3},
	{"BOUNTY_HUNTER", 77, 3},
	{"EVASIVE_ARMOR", 78, 3},
	{"PROJECTILE_MOMENTUM", 79, 3},
	{"SPEEDY_STEALTH", 80, 3},
	{"HASTY_RETREAT", 81, 4},
	{"BODY_REPLACEMENT", 82, 4},
	{"SHADOW_STEP", 83, 4},
	{"FEAR_THE_REAPER", 84, 4},
	{"DEATHLY_DURABILITY", 85, 4},
	{"DOUBLE_MARK", 86, 4},
	{"SHADOW_BLADE", 87, 4},
	{"CLONED_ARMOR", 88, 4},
	{"PERFECT_COPY", 89, 4},
	{"NATURES_BOUNTY", 96, 2},
	{"SURVIVALISTS_INTUITION", 97, 2},
	{"FOLLOWUP_STRIKE", 98, 2},
	{"NATURES_AID", 99, 2},
	{"INVIGORATING_MEAL", 100, 2},
	{"LIQUID_NATURE", 101, 2},
	{"REJUVENATING_STEPS", 102, 2},
	{"HEIGHTENED_SENSES", 103, 2},
	{"DURABLE_PROJECTILES", 104, 2},
	{"POINT_BLANK", 105, 3},
	{"SEER_SHOT", 106, 3},
	{"FARSIGHT", 107, 3},
	{"SHARED_ENCHANTMENT", 108, 3},
	{"SHARED_UPGRADES", 109, 3},
	{"DURABLE_TIPS", 110, 3},
	{"BARKSKIN", 111, 3},
	{"SHIELDING_DEW", 112, 3},
	{"FAN_OF_BLADES", 113, 4},
	{"PROJECTING_BLADES", 114, 4},
	{"SPIRIT_BLADES", 115, 4},
	{"GROWING_POWER", 116, 4},
	{"NATURES_WRATH", 117, 4},
	{"WILD_MOMENTUM", 118, 4},
	{"EAGLE_EYE", 119, 4},
	{"GO_FOR_THE_EYES", 120, 4},
	{"SWIFT_SPIRIT", 121, 4},
	{"STRENGTHENING_MEAL", 128, 2},
	{"ADVENTURERS_INTUITION", 129, 2},
	{"PATIENT_STRIKE", 130, 2},
	{"AGGRESSIVE_BARRIER", 131, 2},
	{"FOCUSED_MEAL", 132, 2},
	{"LIQUID_AGILITY", 133, 2},
	{"WEAPON_RECHARGING", 134, 2},
	{"LETHAL_HASTE", 135, 2},
	{"SWIFT_EQUIP", 136, 2},
	{"PRECISE_ASSAULT", 137, 3},
	{"DEADLY_FOLLOWUP", 138, 3},
	{"VARIED_CHARGE", 139, 3},
	{"TWIN_UPGRADES", 140, 3},
	{"COMBINED_LETHALITY", 141, 3},
	{"UNENCUMBERED_SPIRIT", 142, 3},
	{"MONASTIC_VIGOR", 143, 3},
	{"COMBINED_ENERGY", 144, 3},
	{"CLOSE_THE_GAP", 145, 4},
	{"INVIGORATING_VICTORY", 146, 4},
	{"ELIMINATION_MATCH", 147, 4},
	{"ELEMENTAL_REACH", 148, 4},
	{"STRIKING_FORCE", 149, 4},
	{"DIRECTED_POWER", 150, 4},
	{"FEIGNED_RETREAT", 151, 4},
	{"EXPOSE_WEAKNESS", 152, 4},
	{"COUNTER_ABILITY", 153, 4},
	{"SATIATED_SPELLS", 160, 2},
	{"HOLY_INTUITION", 161, 2},
	{"SEARING_LIGHT", 162, 2},
	{"SHIELD_OF_LIGHT", 163, 2},
	{"ENLIGHTENING_MEAL", 164, 2},
	{"RECALL_INSCRIPTION", 165, 2},
	{"SUNRAY", 166, 2},
	{"DIVINE_SENSE", 167, 2},
	{"BLESS", 168, 2},
	{"CLEANSE", 169, 3},
	{"LIGHT_READING", 170, 3},
	{"HOLY_LANCE", 171, 3},
	{"HALLOWED_GROUND", 172, 3},
	{"MNEMONIC_PRAYER", 173, 3},
	{"LAY_ON_HANDS", 174, 3},
	{"AURA_OF_PROTECTION", 175, 3},
	{"WALL_OF_LIGHT", 176, 3},
	{"DIVINE_INTERVENTION", 177, 4},
	{"JUDGEMENT", 178, 4},
	{"FLASH", 179, 4},
	{"BODY_FORM", 180, 4},
	{"MIND_FORM", 181, 4},
	{"SPIRIT_FORM", 182, 4},
	{"BEAMING_RAY", 183, 4},
	{"LIFE_LINK", 184, 4},
	{"STASIS", 185, 4},
	{"HEROIC_ENERGY", 26, 4},
	{"RATSISTANCE", 215, 4},
	{"RATLOMACY", 216, 4},
	{"RATFORCEMENTS", 217, 4},
};

// ---------------------------------------------------------------------------
// Metadata (Talent.java:432-495).
// ---------------------------------------------------------------------------

const char* talentName(Talent t) {
	return TALENT_TABLE[talentIndex(t)].name;
}

Talent talentValueOf(const char* name) {
	Talent out = Talent::HEARTY_MEAL;
	if (talentTryValueOf(name, out)) return out;
	spd::throwJavaException("IllegalArgumentException",
	                        "No enum constant %s.%s",
	                        "com.shatteredpixel.shatteredpixeldungeon.actors."
	                        "hero.Talent",
	                        name != nullptr ? name : "null");
}

bool talentTryValueOf(const char* name, Talent& out) {
	if (name == nullptr) return false;
	for (int32_t i = 0; i < TALENT_COUNT; ++i) {
		if (std::strcmp(name, TALENT_TABLE[i].name) == 0) {
			out = static_cast<Talent>(i);
			return true;
		}
	}
	return false;
}

int32_t talentMaxPoints(Talent t) {
	return TALENT_TABLE[talentIndex(t)].maxPoints;
}

// Java: icon() (:447-470). HEROIC_ENERGY is the only constant whose icon is
// not the constructor argument.
int32_t talentIcon(Talent t) {
	if (t != Talent::HEROIC_ENERGY) {
		return TALENT_TABLE[talentIndex(t)].icon;
	}
	// Java: if (Ratmogrify.useRatroicEnergy) return 218; -- Ratmogrify is
	// unported, so that branch cannot be true in this build (documented in
	// Talent.h).
	// Java: HeroClass cls = Dungeon.hero != null ? Dungeon.hero.heroClass
	//          : GamesInProgress.selectedClass;
	const std::optional<HeroClass> cls =
		Dungeon::hero ? std::optional<HeroClass>(Dungeon::hero->heroClass)
		              : GamesInProgress::selectedClass;
	if (!cls.has_value()) {
		// Java's `switch (cls)` unboxes the enum and throws when it is null.
		spd::throwJavaException(
			"NullPointerException",
			"Talent::icon(HEROIC_ENERGY): no Dungeon.hero and "
			"GamesInProgress::selectedClass is null (Java's switch threw)");
	}
	switch (*cls) {
	case HeroClass::MAGE:
		return 58;
	case HeroClass::ROGUE:
		return 90;
	case HeroClass::HUNTRESS:
		return 122;
	case HeroClass::DUELIST:
		return 154;
	case HeroClass::CLERIC:
		return 186;
	case HeroClass::WARRIOR:
	default:
		return 26;
	}
}

// Java: title() (:476-481).
spd::String talentTitle(Talent t) {
	// Java's Ratmogrify branch is unported and unreachable here (see
	// Talent.h); the normal title is the only representable answer.
	return messages::Messages::get(talentMessageClass(),
	                               spd::String(talentName(t)) + ".title");
}

spd::String talentDesc(Talent t) {
	return talentDesc(t, false);
}

// Java: desc(boolean) (:487-495).
spd::String talentDesc(Talent t, bool metamorphed) {
	const spd::String key = spd::String(talentName(t));
	if (metamorphed) {
		const spd::String metaDesc = messages::Messages::get(
			talentMessageClass(), key + ".meta_desc");
		if (!(metaDesc ==
		      spd::String(messages::Messages::NO_TEXT_FOUND))) {
			return messages::Messages::get(talentMessageClass(),
			                               key + ".desc") +
			       "\n\n" + metaDesc;
		}
	}
	return messages::Messages::get(talentMessageClass(), key + ".desc");
}

// Java's enum superclass is java.lang.Enum, which has no messages; the chain
// ends here (null superclass == Object), same shape as HeroClass's.
const messages::MessageClass* talentMessageClass() {
	static const messages::MessageClass kTalent = {
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent", nullptr};
	return &kTalent;
}

// ---------------------------------------------------------------------------
// Nested buff/effect classes (Talent.java:205-430).
//
// Each is Java's Talent$X: binary '$' name, own Messages chain, registered so
// a save can rebuild it. Fields the Java bundle stores are stored under
// Java's exact key spellings; fields Java leaves transient stay transient.
// ---------------------------------------------------------------------------

namespace talent {

// Java's static imports of Random/GameMath, spelled as type aliases in this
// namespace so every unqualified use below is Java's call.
using Random = spd::game::com::watabou::utils::Random;
using GameMath = spd::game::com::watabou::utils::GameMath;

// Java: public static int[] tierLevelThresholds (:436) -- mutable like
// Java's public array, declared in Talent.h.
int32_t TALENT_TIER_LEVEL_THRESHOLDS[6] = {0, 2, 7, 13, 21, 31};

// Java: ImprovisedProjectileCooldown (:205-209).
int32_t ImprovisedProjectileCooldown::icon() {
	return ui::BuffIndicator::TIME;
}

// Java: icon.hardlight(0.15f, 0.2f, 0.5f). Image is unported.
void ImprovisedProjectileCooldown::tintIcon(watabou::noosa::Image& icon) {
	(void)icon;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Talent$ImprovisedProjectileCooldown::tintIcon: com.watabou.noosa."
		"Image is not ported (Talent.java:207)");
}

float ImprovisedProjectileCooldown::iconFadePercent() {
	return Math::max(0.0f, visualcooldown() / 50.0f);
}

const char* ImprovisedProjectileCooldown::javaClassName() const {
	return kImprovisedProjectileCooldown;
}

bool ImprovisedProjectileCooldown::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kImprovisedProjectileCooldown) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* ImprovisedProjectileCooldown::messageClass()
	const {
	static const messages::MessageClass kChain{
		kImprovisedProjectileCooldown, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// Java: LethalMomentumTracker (:210).
const char* LethalMomentumTracker::javaClassName() const {
	return kLethalMomentumTracker;
}

bool LethalMomentumTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kLethalMomentumTracker) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* LethalMomentumTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kLethalMomentumTracker, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// Java: StrikingWaveTracker (:211).
const char* StrikingWaveTracker::javaClassName() const {
	return kStrikingWaveTracker;
}

bool StrikingWaveTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kStrikingWaveTracker) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* StrikingWaveTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kStrikingWaveTracker, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// Java: WandPreservationCounter (:212) -- { revivePersists = true; }.
WandPreservationCounter::WandPreservationCounter() {
	revivePersists = true;
}

const char* WandPreservationCounter::javaClassName() const {
	return kWandPreservationCounter;
}

bool WandPreservationCounter::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kWandPreservationCounter) == 0 ||
	       buffs::CounterBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* WandPreservationCounter::messageClass() const {
	static const messages::MessageClass kChain{
		kWandPreservationCounter, buffs::CounterBuff::messageClass()};
	return &kChain;
}

// Java: EmpoweredStrikeTracker (:213-216).
const char* EmpoweredStrikeTracker::javaClassName() const {
	return kEmpoweredStrikeTracker;
}

bool EmpoweredStrikeTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kEmpoweredStrikeTracker) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* EmpoweredStrikeTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kEmpoweredStrikeTracker, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// Java: ProtectiveShadowsTracker (:217-253): the Barrier grant while the
// talent is held and the hero is invisible, else detach. barrier_inc
// round-trips.
bool ProtectiveShadowsTracker::act() {
	if (target == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "Talent$ProtectiveShadowsTracker::act(): "
		                        "target is null");
	}
	Hero& hero = asHero(*target);
	if (hero.hasTalent(Talent::PROTECTIVE_SHADOWS) && target->invisible > 0) {
		// barrier every 2/1 turns, to a max of 3/5
		const spd::Ref<buffs::Barrier> barrier =
			buffs::Buff::affect<buffs::Barrier>(
				refOf(*target),
				"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
				"Barrier");
		const int32_t points =
			hero.pointsInTalent(Talent::PROTECTIVE_SHADOWS);
		if (barrier->shielding() < 1 + 2 * points) {
			barrierInc += 0.5f * static_cast<float>(points);
		}
		if (barrierInc >= 1.0f) {
			barrierInc = 0.0f;
			barrier->incShield(1);
		} else {
			barrier->incShield(0);  // resets barrier decay
		}
	} else {
		detach();
	}
	spend(TICK);
	return true;
}

// Java: private static final String BARRIER_INC = "barrier_inc"; (:241).
namespace {
const char* const BARRIER_INC = "barrier_inc";
}  // namespace

void ProtectiveShadowsTracker::storeInBundle(spd::Bundle& bundle) const {
	buffs::Buff::storeInBundle(bundle);
	bundle.putFloat(BARRIER_INC, barrierInc);
}

void ProtectiveShadowsTracker::restoreFromBundle(spd::Bundle& bundle) {
	buffs::Buff::restoreFromBundle(bundle);
	barrierInc = bundle.getFloat(BARRIER_INC);
}

const char* ProtectiveShadowsTracker::javaClassName() const {
	return kProtectiveShadowsTracker;
}

bool ProtectiveShadowsTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kProtectiveShadowsTracker) == 0 ||
	       buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* ProtectiveShadowsTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kProtectiveShadowsTracker, buffs::Buff::messageClass()};
	return &kChain;
}

// Java: BountyHunterTracker (:254).
const char* BountyHunterTracker::javaClassName() const {
	return kBountyHunterTracker;
}

bool BountyHunterTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kBountyHunterTracker) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* BountyHunterTracker::messageClass() const {
	static const messages::MessageClass kChain{kBountyHunterTracker,
	                                            buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// Java: RejuvenatingStepsCooldown (:255-259).
int32_t RejuvenatingStepsCooldown::icon() {
	return ui::BuffIndicator::TIME;
}

// Java: icon.hardlight(0f, 0.35f, 0.15f).
void RejuvenatingStepsCooldown::tintIcon(watabou::noosa::Image& icon) {
	(void)icon;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Talent$RejuvenatingStepsCooldown::tintIcon: com.watabou.noosa.Image "
		"is not ported (Talent.java:257)");
}

// Java (:258): GameMath.gate(0, visualcooldown() / (15 - 5*points), 1).
float RejuvenatingStepsCooldown::iconFadePercent() {
	const int32_t points =
		requireHero().pointsInTalent(Talent::REJUVENATING_STEPS);
	return GameMath::gate(
		0.0f, visualcooldown() / (15.0f - 5.0f * static_cast<float>(points)),
		1.0f);
}

const char* RejuvenatingStepsCooldown::javaClassName() const {
	return kRejuvenatingStepsCooldown;
}

bool RejuvenatingStepsCooldown::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kRejuvenatingStepsCooldown) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* RejuvenatingStepsCooldown::messageClass() const {
	static const messages::MessageClass kChain{
		kRejuvenatingStepsCooldown, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// Java: RejuvenatingStepsFurrow (:260) -- { revivePersists = true; }.
RejuvenatingStepsFurrow::RejuvenatingStepsFurrow() {
	revivePersists = true;
}

const char* RejuvenatingStepsFurrow::javaClassName() const {
	return kRejuvenatingStepsFurrow;
}

bool RejuvenatingStepsFurrow::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kRejuvenatingStepsFurrow) == 0 ||
	       buffs::CounterBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* RejuvenatingStepsFurrow::messageClass() const {
	static const messages::MessageClass kChain{
		kRejuvenatingStepsFurrow, buffs::CounterBuff::messageClass()};
	return &kChain;
}

// Java: SeerShotCooldown (:261-265).
//
// icon() asks target.buff(RevealedArea.class); RevealedArea is unported, so
// no such buff can exist. The lookup is by name, and when a future port
// attaches one the answer is NONE without needing any of its members --
// exactly Java.
int32_t SeerShotCooldown::icon() {
	if (target == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "Talent$SeerShotCooldown::icon(): target is "
		                        "null");
	}
	return target->buff(kRevealedAreaName) != nullptr
	           ? ui::BuffIndicator::NONE
	           : ui::BuffIndicator::TIME;
}

// Java: icon.hardlight(0.7f, 0.4f, 0.7f).
void SeerShotCooldown::tintIcon(watabou::noosa::Image& icon) {
	(void)icon;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Talent$SeerShotCooldown::tintIcon: com.watabou.noosa.Image is not "
		"ported (Talent.java:263)");
}

float SeerShotCooldown::iconFadePercent() {
	return Math::max(0.0f, visualcooldown() / 20.0f);
}

const char* SeerShotCooldown::javaClassName() const {
	return kSeerShotCooldown;
}

bool SeerShotCooldown::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kSeerShotCooldown) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* SeerShotCooldown::messageClass() const {
	static const messages::MessageClass kChain{kSeerShotCooldown,
	                                            buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// Java: SpiritBladesTracker (:266).
const char* SpiritBladesTracker::javaClassName() const {
	return kSpiritBladesTracker;
}

bool SpiritBladesTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kSpiritBladesTracker) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* SpiritBladesTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kSpiritBladesTracker, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// Java: PatientStrikeTracker (:267-292).
PatientStrikeTracker::PatientStrikeTracker() {
	type = buffs::Buff::buffType::POSITIVE;
}

// Java (:273-280): detach when the hero moved, otherwise wait one turn.
bool PatientStrikeTracker::act() {
	if (target == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "Talent$PatientStrikeTracker::act(): target "
		                        "is null");
	}
	if (pos != target->pos) {
		detach();
	} else {
		spend(TICK);
	}
	return true;
}

int32_t PatientStrikeTracker::icon() {
	return ui::BuffIndicator::TIME;
}

// Java: icon.hardlight(0.5f, 0f, 1f).
void PatientStrikeTracker::tintIcon(watabou::noosa::Image& icon) {
	(void)icon;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Talent$PatientStrikeTracker::tintIcon: com.watabou.noosa.Image is "
		"not ported (Talent.java:271)");
}

// Java: private static final String POS = "pos"; (:281).
namespace {
const char* const POS = "pos";
}  // namespace

void PatientStrikeTracker::storeInBundle(spd::Bundle& bundle) const {
	buffs::Buff::storeInBundle(bundle);
	bundle.putInt(POS, pos);
}

void PatientStrikeTracker::restoreFromBundle(spd::Bundle& bundle) {
	buffs::Buff::restoreFromBundle(bundle);
	pos = bundle.getInt(POS);
}

const char* PatientStrikeTracker::javaClassName() const {
	return kPatientStrikeTracker;
}

bool PatientStrikeTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kPatientStrikeTracker) == 0 ||
	       buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* PatientStrikeTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kPatientStrikeTracker, buffs::Buff::messageClass()};
	return &kChain;
}

// Java: AggressiveBarrierCooldown (:293-297).
int32_t AggressiveBarrierCooldown::icon() {
	return ui::BuffIndicator::TIME;
}

// Java: icon.hardlight(0.35f, 0f, 0.7f).
void AggressiveBarrierCooldown::tintIcon(watabou::noosa::Image& icon) {
	(void)icon;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Talent$AggressiveBarrierCooldown::tintIcon: com.watabou.noosa.Image "
		"is not ported (Talent.java:295)");
}

float AggressiveBarrierCooldown::iconFadePercent() {
	return Math::max(0.0f, visualcooldown() / 50.0f);
}

const char* AggressiveBarrierCooldown::javaClassName() const {
	return kAggressiveBarrierCooldown;
}

bool AggressiveBarrierCooldown::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kAggressiveBarrierCooldown) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* AggressiveBarrierCooldown::messageClass() const {
	static const messages::MessageClass kChain{
		kAggressiveBarrierCooldown, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// Java: LiquidAgilEVATracker (:298-303) -- actPriority = HERO_PRIO+1, so it
// detaches after the hero acts, not after mobs act.
LiquidAgilEVATracker::LiquidAgilEVATracker() {
	actPriority_ = Actor::HERO_PRIO + 1;
}

const char* LiquidAgilEVATracker::javaClassName() const {
	return kLiquidAgilEVATracker;
}

bool LiquidAgilEVATracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kLiquidAgilEVATracker) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* LiquidAgilEVATracker::messageClass() const {
	static const messages::MessageClass kChain{
		kLiquidAgilEVATracker, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// Java: LiquidAgilACCTracker (:304-323).
LiquidAgilACCTracker::LiquidAgilACCTracker() {
	type = buffs::Buff::buffType::POSITIVE;
}

int32_t LiquidAgilACCTracker::icon() {
	return ui::BuffIndicator::INVERT_MARK;
}

// Java: icon.hardlight(0.5f, 0f, 1f).
void LiquidAgilACCTracker::tintIcon(watabou::noosa::Image& icon) {
	(void)icon;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Talent$LiquidAgilACCTracker::tintIcon: com.watabou.noosa.Image is "
		"not ported (Talent.java:309)");
}

float LiquidAgilACCTracker::iconFadePercent() {
	return Math::max(0.0f, 1.0f - (visualcooldown() / 5.0f));
}

// Java: private static final String USES = "uses"; (:312).
namespace {
const char* const USES = "uses";
}  // namespace

void LiquidAgilACCTracker::storeInBundle(spd::Bundle& bundle) const {
	buffs::FlavourBuff::storeInBundle(bundle);
	bundle.putInt(USES, uses);
}

void LiquidAgilACCTracker::restoreFromBundle(spd::Bundle& bundle) {
	buffs::FlavourBuff::restoreFromBundle(bundle);
	uses = bundle.getInt(USES);
}

const char* LiquidAgilACCTracker::javaClassName() const {
	return kLiquidAgilACCTracker;
}

bool LiquidAgilACCTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kLiquidAgilACCTracker) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* LiquidAgilACCTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kLiquidAgilACCTracker, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// Java: LethalHasteCooldown (:324-328).
int32_t LethalHasteCooldown::icon() {
	return ui::BuffIndicator::TIME;
}

// Java: icon.hardlight(0.35f, 0f, 0.7f).
void LethalHasteCooldown::tintIcon(watabou::noosa::Image& icon) {
	(void)icon;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Talent$LethalHasteCooldown::tintIcon: com.watabou.noosa.Image is not "
		"ported (Talent.java:326)");
}

float LethalHasteCooldown::iconFadePercent() {
	return Math::max(0.0f, visualcooldown() / 100.0f);
}

const char* LethalHasteCooldown::javaClassName() const {
	return kLethalHasteCooldown;
}

bool LethalHasteCooldown::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kLethalHasteCooldown) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* LethalHasteCooldown::messageClass() const {
	static const messages::MessageClass kChain{
		kLethalHasteCooldown, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// Java: SwiftEquipCooldown (:329-353).
bool SwiftEquipCooldown::hasSecondUse() const {
	return secondUse;
}

int32_t SwiftEquipCooldown::icon() {
	return ui::BuffIndicator::TIME;
}

// Java (:336-339): the tint depends on hasSecondUse(); Image is unported.
void SwiftEquipCooldown::tintIcon(watabou::noosa::Image& icon) {
	(void)icon;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Talent$SwiftEquipCooldown::tintIcon: com.watabou.noosa.Image is not "
		"ported (Talent.java:337-338)");
}

float SwiftEquipCooldown::iconFadePercent() {
	return GameMath::gate(0.0f, visualcooldown() / 20.0f, 1.0f);
}

// Java: private static final String SECOND_USE = "second_use"; (:342).
namespace {
const char* const SECOND_USE = "second_use";
}  // namespace

void SwiftEquipCooldown::storeInBundle(spd::Bundle& bundle) const {
	buffs::FlavourBuff::storeInBundle(bundle);
	bundle.putBool(SECOND_USE, secondUse);
}

void SwiftEquipCooldown::restoreFromBundle(spd::Bundle& bundle) {
	buffs::FlavourBuff::restoreFromBundle(bundle);
	secondUse = bundle.getBoolean(SECOND_USE);
}

const char* SwiftEquipCooldown::javaClassName() const {
	return kSwiftEquipCooldown;
}

bool SwiftEquipCooldown::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kSwiftEquipCooldown) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* SwiftEquipCooldown::messageClass() const {
	static const messages::MessageClass kChain{
		kSwiftEquipCooldown, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// Java: DeadlyFollowupTracker (:354-371).
DeadlyFollowupTracker::DeadlyFollowupTracker() {
	type = buffs::Buff::buffType::POSITIVE;
}

int32_t DeadlyFollowupTracker::icon() {
	return ui::BuffIndicator::INVERT_MARK;
}

// Java: icon.hardlight(0.5f, 0f, 1f).
void DeadlyFollowupTracker::tintIcon(watabou::noosa::Image& icon) {
	(void)icon;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Talent$DeadlyFollowupTracker::tintIcon: com.watabou.noosa.Image is "
		"not ported (Talent.java:358)");
}

float DeadlyFollowupTracker::iconFadePercent() {
	return Math::max(0.0f, 1.0f - (visualcooldown() / 5.0f));
}

int32_t DeadlyFollowupTracker::buffObject() const {
	return object;
}

// Java: private static final String OBJECT = "object"; (:360).
namespace {
const char* const OBJECT = "object";
}  // namespace

void DeadlyFollowupTracker::storeInBundle(spd::Bundle& bundle) const {
	buffs::FlavourBuff::storeInBundle(bundle);
	bundle.putInt(OBJECT, object);
}

void DeadlyFollowupTracker::restoreFromBundle(spd::Bundle& bundle) {
	buffs::FlavourBuff::restoreFromBundle(bundle);
	object = bundle.getInt(OBJECT);
}

const char* DeadlyFollowupTracker::javaClassName() const {
	return kDeadlyFollowupTracker;
}

bool DeadlyFollowupTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kDeadlyFollowupTracker) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* DeadlyFollowupTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kDeadlyFollowupTracker, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// Java: PreciseAssaultTracker (:372-377).
PreciseAssaultTracker::PreciseAssaultTracker() {
	type = buffs::Buff::buffType::POSITIVE;
}

int32_t PreciseAssaultTracker::icon() {
	return ui::BuffIndicator::INVERT_MARK;
}

// Java: icon.hardlight(1f, 1f, 0f).
void PreciseAssaultTracker::tintIcon(watabou::noosa::Image& icon) {
	(void)icon;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Talent$PreciseAssaultTracker::tintIcon: com.watabou.noosa.Image is "
		"not ported (Talent.java:375)");
}

float PreciseAssaultTracker::iconFadePercent() {
	return Math::max(0.0f, 1.0f - (visualcooldown() / 5.0f));
}

const char* PreciseAssaultTracker::javaClassName() const {
	return kPreciseAssaultTracker;
}

bool PreciseAssaultTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kPreciseAssaultTracker) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* PreciseAssaultTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kPreciseAssaultTracker, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// Java: VariedChargeTracker (:378-392) -- saves the weapon's Class.
// Java: private static final String WEAPON = "weapon"; (:381).
namespace {
const char* const WEAPON = "weapon";
}  // namespace

void VariedChargeTracker::storeInBundle(spd::Bundle& bundle) const {
	buffs::Buff::storeInBundle(bundle);
	bundle.putClass(WEAPON, weapon);
}

void VariedChargeTracker::restoreFromBundle(spd::Bundle& bundle) {
	buffs::Buff::restoreFromBundle(bundle);
	weapon = bundle.getClass(WEAPON);
}

const char* VariedChargeTracker::javaClassName() const {
	return kVariedChargeTracker;
}

bool VariedChargeTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kVariedChargeTracker) == 0 ||
	       buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* VariedChargeTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kVariedChargeTracker, buffs::Buff::messageClass()};
	return &kChain;
}

// Java: CombinedLethalityAbilityTracker (:393-395) -- the MeleeWeapon field
// is transient (no bundle override in Java).
const char* CombinedLethalityAbilityTracker::javaClassName() const {
	return kCombinedLethalityAbilityTracker;
}

bool CombinedLethalityAbilityTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kCombinedLethalityAbilityTracker) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* CombinedLethalityAbilityTracker::messageClass()
	const {
	static const messages::MessageClass kChain{
		kCombinedLethalityAbilityTracker,
		buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// Java: CombinedEnergyAbilityTracker (:396-414).
// Java: MONK_ABIL_USED = "monk_abil_used"; WEP_ABIL_USED = "wep_abil_used"
// (:400-401).
namespace {
const char* const MONK_ABIL_USED = "monk_abil_used";
const char* const WEP_ABIL_USED = "wep_abil_used";
}  // namespace

void CombinedEnergyAbilityTracker::storeInBundle(spd::Bundle& bundle) const {
	buffs::FlavourBuff::storeInBundle(bundle);
	bundle.putBool(MONK_ABIL_USED, monkAbilused);
	bundle.putBool(WEP_ABIL_USED, wepAbilUsed);
}

void CombinedEnergyAbilityTracker::restoreFromBundle(spd::Bundle& bundle) {
	buffs::FlavourBuff::restoreFromBundle(bundle);
	monkAbilused = bundle.getBoolean(MONK_ABIL_USED);
	wepAbilUsed = bundle.getBoolean(WEP_ABIL_USED);
}

const char* CombinedEnergyAbilityTracker::javaClassName() const {
	return kCombinedEnergyAbilityTracker;
}

bool CombinedEnergyAbilityTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kCombinedEnergyAbilityTracker) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* CombinedEnergyAbilityTracker::messageClass()
	const {
	static const messages::MessageClass kChain{
		kCombinedEnergyAbilityTracker, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// Java: CounterAbilityTacker (:415) -- Java's spelling, kept for the save.
const char* CounterAbilityTacker::javaClassName() const {
	return kCounterAbilityTacker;
}

bool CounterAbilityTacker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kCounterAbilityTacker) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* CounterAbilityTacker::messageClass() const {
	static const messages::MessageClass kChain{
		kCounterAbilityTacker, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// Java: SatiatedSpellsTracker (:416-421).
int32_t SatiatedSpellsTracker::icon() {
	return ui::BuffIndicator::SPELL_FOOD;
}

const char* SatiatedSpellsTracker::javaClassName() const {
	return kSatiatedSpellsTracker;
}

bool SatiatedSpellsTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kSatiatedSpellsTracker) == 0 ||
	       buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* SatiatedSpellsTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kSatiatedSpellsTracker, buffs::Buff::messageClass()};
	return &kChain;
}

// Java: SearingLightCooldown (:422-430).
int32_t SearingLightCooldown::icon() {
	return ui::BuffIndicator::TIME;
}

// Java: icon.hardlight(0f, 0f, 1f).
void SearingLightCooldown::tintIcon(watabou::noosa::Image& icon) {
	(void)icon;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Talent$SearingLightCooldown::tintIcon: com.watabou.noosa.Image is "
		"not ported (Talent.java:428)");
}

float SearingLightCooldown::iconFadePercent() {
	return Math::max(0.0f, visualcooldown() / 20.0f);
}

const char* SearingLightCooldown::javaClassName() const {
	return kSearingLightCooldown;
}

bool SearingLightCooldown::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kSearingLightCooldown) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* SearingLightCooldown::messageClass() const {
	static const messages::MessageClass kChain{
		kSearingLightCooldown, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// Java: CachedRationsDropped (:585) -- { revivePersists = true; }.
CachedRationsDropped::CachedRationsDropped() {
	revivePersists = true;
}

const char* CachedRationsDropped::javaClassName() const {
	return kCachedRationsDropped;
}

bool CachedRationsDropped::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kCachedRationsDropped) == 0 ||
	       buffs::CounterBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* CachedRationsDropped::messageClass() const {
	static const messages::MessageClass kChain{
		kCachedRationsDropped, buffs::CounterBuff::messageClass()};
	return &kChain;
}

// Java: NatureBerriesDropped (:586) -- { revivePersists = true; }.
NatureBerriesDropped::NatureBerriesDropped() {
	revivePersists = true;
}

const char* NatureBerriesDropped::javaClassName() const {
	return kNatureBerriesDropped;
}

bool NatureBerriesDropped::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kNatureBerriesDropped) == 0 ||
	       buffs::CounterBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* NatureBerriesDropped::messageClass() const {
	static const messages::MessageClass kChain{
		kNatureBerriesDropped, buffs::CounterBuff::messageClass()};
	return &kChain;
}

// Java: WarriorFoodImmunity (:680-682) -- { actPriority = HERO_PRIO+1; }.
WarriorFoodImmunity::WarriorFoodImmunity() {
	actPriority_ = Actor::HERO_PRIO + 1;
}

const char* WarriorFoodImmunity::javaClassName() const {
	return kWarriorFoodImmunity;
}

bool WarriorFoodImmunity::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kWarriorFoodImmunity) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* WarriorFoodImmunity::messageClass() const {
	static const messages::MessageClass kChain{
		kWarriorFoodImmunity, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// Java: ProvokedAngerTracker (:929-934).
ProvokedAngerTracker::ProvokedAngerTracker() {
	type = buffs::Buff::buffType::POSITIVE;
}

int32_t ProvokedAngerTracker::icon() {
	return ui::BuffIndicator::WEAPON;
}

// Java: icon.hardlight(1.43f, 1.43f, 1.43f).
void ProvokedAngerTracker::tintIcon(watabou::noosa::Image& icon) {
	(void)icon;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Talent$ProvokedAngerTracker::tintIcon: com.watabou.noosa.Image is "
		"not ported (Talent.java:932)");
}

float ProvokedAngerTracker::iconFadePercent() {
	return Math::max(0.0f, 1.0f - (visualcooldown() / 5.0f));
}

const char* ProvokedAngerTracker::javaClassName() const {
	return kProvokedAngerTracker;
}

bool ProvokedAngerTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kProvokedAngerTracker) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* ProvokedAngerTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kProvokedAngerTracker, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// Java: LingeringMagicTracker (:935-940).
LingeringMagicTracker::LingeringMagicTracker() {
	type = buffs::Buff::buffType::POSITIVE;
}

int32_t LingeringMagicTracker::icon() {
	return ui::BuffIndicator::WEAPON;
}

// Java: icon.hardlight(1.43f, 1.43f, 0f).
void LingeringMagicTracker::tintIcon(watabou::noosa::Image& icon) {
	(void)icon;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Talent$LingeringMagicTracker::tintIcon: com.watabou.noosa.Image is "
		"not ported (Talent.java:938)");
}

float LingeringMagicTracker::iconFadePercent() {
	return Math::max(0.0f, 1.0f - (visualcooldown() / 5.0f));
}

const char* LingeringMagicTracker::javaClassName() const {
	return kLingeringMagicTracker;
}

bool LingeringMagicTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kLingeringMagicTracker) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* LingeringMagicTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kLingeringMagicTracker, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// Java: SuckerPunchTracker (:941) -- an empty Buff.
const char* SuckerPunchTracker::javaClassName() const {
	return kSuckerPunchTracker;
}

bool SuckerPunchTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kSuckerPunchTracker) == 0 ||
	       buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* SuckerPunchTracker::messageClass() const {
	static const messages::MessageClass kChain{kSuckerPunchTracker,
	                                            buffs::Buff::messageClass()};
	return &kChain;
}

// Java: FollowupStrikeTracker (:942-959).
FollowupStrikeTracker::FollowupStrikeTracker() {
	type = buffs::Buff::buffType::POSITIVE;
}

int32_t FollowupStrikeTracker::icon() {
	return ui::BuffIndicator::INVERT_MARK;
}

// Java: icon.hardlight(0f, 0.75f, 1f).
void FollowupStrikeTracker::tintIcon(watabou::noosa::Image& icon) {
	(void)icon;
	spd::throwJavaException(
		"UnsupportedOperationException",
		"Talent$FollowupStrikeTracker::tintIcon: com.watabou.noosa.Image is "
		"not ported (Talent.java:946)");
}

float FollowupStrikeTracker::iconFadePercent() {
	return Math::max(0.0f, 1.0f - (visualcooldown() / 5.0f));
}

int32_t FollowupStrikeTracker::buffObject() const {
	return object;
}

// Java: private static final String OBJECT = "object"; (:948).
namespace {
const char* const FOLLOWUP_OBJECT = "object";
}  // namespace

void FollowupStrikeTracker::storeInBundle(spd::Bundle& bundle) const {
	buffs::FlavourBuff::storeInBundle(bundle);
	bundle.putInt(FOLLOWUP_OBJECT, object);
}

void FollowupStrikeTracker::restoreFromBundle(spd::Bundle& bundle) {
	buffs::FlavourBuff::restoreFromBundle(bundle);
	object = bundle.getInt(FOLLOWUP_OBJECT);
}

const char* FollowupStrikeTracker::javaClassName() const {
	return kFollowupStrikeTracker;
}

bool FollowupStrikeTracker::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kFollowupStrikeTracker) == 0 ||
	       buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* FollowupStrikeTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kFollowupStrikeTracker, buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// Registry: every concrete Talent$X above, under its Java binary name. The
// generated class registry drops its unportedClass() stub for each name.
// ---------------------------------------------------------------------------

namespace {

const bool kRegisteredImprovisedProjectileCooldown = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$ImprovisedProjectileCooldown", ImprovisedProjectileCooldown);
const bool kRegisteredLethalMomentumTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$LethalMomentumTracker", LethalMomentumTracker);
const bool kRegisteredStrikingWaveTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$StrikingWaveTracker", StrikingWaveTracker);
const bool kRegisteredWandPreservationCounter = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$WandPreservationCounter", WandPreservationCounter);
const bool kRegisteredEmpoweredStrikeTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$EmpoweredStrikeTracker", EmpoweredStrikeTracker);
const bool kRegisteredProtectiveShadowsTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$ProtectiveShadowsTracker", ProtectiveShadowsTracker);
const bool kRegisteredBountyHunterTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$BountyHunterTracker", BountyHunterTracker);
const bool kRegisteredRejuvenatingStepsCooldown = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$RejuvenatingStepsCooldown", RejuvenatingStepsCooldown);
const bool kRegisteredRejuvenatingStepsFurrow = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$RejuvenatingStepsFurrow", RejuvenatingStepsFurrow);
const bool kRegisteredSeerShotCooldown = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$SeerShotCooldown", SeerShotCooldown);
const bool kRegisteredSpiritBladesTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$SpiritBladesTracker", SpiritBladesTracker);
const bool kRegisteredPatientStrikeTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$PatientStrikeTracker", PatientStrikeTracker);
const bool kRegisteredAggressiveBarrierCooldown = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$AggressiveBarrierCooldown", AggressiveBarrierCooldown);
const bool kRegisteredLiquidAgilEVATracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$LiquidAgilEVATracker", LiquidAgilEVATracker);
const bool kRegisteredLiquidAgilACCTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$LiquidAgilACCTracker", LiquidAgilACCTracker);
const bool kRegisteredLethalHasteCooldown = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$LethalHasteCooldown", LethalHasteCooldown);
const bool kRegisteredSwiftEquipCooldown = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$SwiftEquipCooldown", SwiftEquipCooldown);
const bool kRegisteredDeadlyFollowupTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$DeadlyFollowupTracker", DeadlyFollowupTracker);
const bool kRegisteredPreciseAssaultTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$PreciseAssaultTracker", PreciseAssaultTracker);
const bool kRegisteredVariedChargeTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$VariedChargeTracker", VariedChargeTracker);
const bool kRegisteredCombinedLethalityAbilityTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$CombinedLethalityAbilityTracker", CombinedLethalityAbilityTracker);
const bool kRegisteredCombinedEnergyAbilityTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$CombinedEnergyAbilityTracker", CombinedEnergyAbilityTracker);
const bool kRegisteredCounterAbilityTacker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$CounterAbilityTacker", CounterAbilityTacker);
const bool kRegisteredSatiatedSpellsTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$SatiatedSpellsTracker", SatiatedSpellsTracker);
const bool kRegisteredSearingLightCooldown = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$SearingLightCooldown", SearingLightCooldown);
const bool kRegisteredCachedRationsDropped = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$CachedRationsDropped", CachedRationsDropped);
const bool kRegisteredNatureBerriesDropped = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$NatureBerriesDropped", NatureBerriesDropped);
const bool kRegisteredWarriorFoodImmunity = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$WarriorFoodImmunity", WarriorFoodImmunity);
const bool kRegisteredProvokedAngerTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$ProvokedAngerTracker", ProvokedAngerTracker);
const bool kRegisteredLingeringMagicTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$LingeringMagicTracker", LingeringMagicTracker);
const bool kRegisteredSuckerPunchTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$SuckerPunchTracker", SuckerPunchTracker);
const bool kRegisteredFollowupStrikeTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$FollowupStrikeTracker", FollowupStrikeTracker);

}  // namespace

// ---------------------------------------------------------------------------
// Talent placement (Talent.java:963-1142). The tier and class affinity of
// every talent live here, exactly as Java encodes them: tier 1/2/3 in
// initClassTalents, tier 3 subclass in initSubclassTalents and tier 4 armor
// ability in initArmorTalents.
// ---------------------------------------------------------------------------

void initClassTalents(Hero& hero) {
	initClassTalents(hero.heroClass, hero.talents, hero.metamorphedTalents);
}

void initClassTalents(
	HeroClass cls,
	spd::ArrayList<spd::LinkedHashMap<Talent, int32_t>>& talents) {
	spd::LinkedHashMap<Talent, Talent> replacements;
	initClassTalents(cls, talents, replacements);
}

void initClassTalents(
	HeroClass cls,
	spd::ArrayList<spd::LinkedHashMap<Talent, int32_t>>& talents,
	spd::LinkedHashMap<Talent, Talent>& replacements) {
	while (talents.size() < MAX_TALENT_TIERS) {
		talents.add(spd::LinkedHashMap<Talent, int32_t>());
	}

	spd::ArrayList<Talent> tierTalents;

	// tier 1
	switch (cls) {
	case HeroClass::MAGE:
		addAll(tierTalents, {Talent::EMPOWERING_MEAL, Talent::SCHOLARS_INTUITION,
		                     Talent::LINGERING_MAGIC, Talent::BACKUP_BARRIER});
		break;
	case HeroClass::ROGUE:
		addAll(tierTalents, {Talent::CACHED_RATIONS, Talent::THIEFS_INTUITION,
		                     Talent::SUCKER_PUNCH, Talent::PROTECTIVE_SHADOWS});
		break;
	case HeroClass::HUNTRESS:
		addAll(tierTalents, {Talent::NATURES_BOUNTY,
		                     Talent::SURVIVALISTS_INTUITION,
		                     Talent::FOLLOWUP_STRIKE, Talent::NATURES_AID});
		break;
	case HeroClass::DUELIST:
		addAll(tierTalents, {Talent::STRENGTHENING_MEAL,
		                     Talent::ADVENTURERS_INTUITION,
		                     Talent::PATIENT_STRIKE, Talent::AGGRESSIVE_BARRIER});
		break;
	case HeroClass::CLERIC:
		addAll(tierTalents, {Talent::SATIATED_SPELLS, Talent::HOLY_INTUITION,
		                     Talent::SEARING_LIGHT, Talent::SHIELD_OF_LIGHT});
		break;
	case HeroClass::WARRIOR:
	default:
		addAll(tierTalents, {Talent::HEARTY_MEAL, Talent::VETERANS_INTUITION,
		                     Talent::PROVOKED_ANGER, Talent::IRON_WILL});
		break;
	}
	for (Talent talent : tierTalents) {
		if (replacements.containsKey(talent)) {
			talent = replacements.get(talent);
		}
		talents.get(0).put(talent, 0);
	}
	tierTalents.clear();

	// tier 2
	switch (cls) {
	case HeroClass::MAGE:
		addAll(tierTalents, {Talent::ENERGIZING_MEAL, Talent::INSCRIBED_POWER,
		                     Talent::WAND_PRESERVATION, Talent::ARCANE_VISION,
		                     Talent::SHIELD_BATTERY});
		break;
	case HeroClass::ROGUE:
		addAll(tierTalents, {Talent::MYSTICAL_MEAL, Talent::INSCRIBED_STEALTH,
		                     Talent::WIDE_SEARCH, Talent::SILENT_STEPS,
		                     Talent::ROGUES_FORESIGHT});
		break;
	case HeroClass::HUNTRESS:
		addAll(tierTalents, {Talent::INVIGORATING_MEAL, Talent::LIQUID_NATURE,
		                     Talent::REJUVENATING_STEPS,
		                     Talent::HEIGHTENED_SENSES,
		                     Talent::DURABLE_PROJECTILES});
		break;
	case HeroClass::DUELIST:
		addAll(tierTalents, {Talent::FOCUSED_MEAL, Talent::LIQUID_AGILITY,
		                     Talent::WEAPON_RECHARGING, Talent::LETHAL_HASTE,
		                     Talent::SWIFT_EQUIP});
		break;
	case HeroClass::CLERIC:
		addAll(tierTalents, {Talent::ENLIGHTENING_MEAL,
		                     Talent::RECALL_INSCRIPTION, Talent::SUNRAY,
		                     Talent::DIVINE_SENSE, Talent::BLESS});
		break;
	case HeroClass::WARRIOR:
	default:
		addAll(tierTalents, {Talent::IRON_STOMACH, Talent::LIQUID_WILLPOWER,
		                     Talent::RUNIC_TRANSFERENCE,
		                     Talent::LETHAL_MOMENTUM,
		                     Talent::IMPROVISED_PROJECTILES});
		break;
	}
	for (Talent talent : tierTalents) {
		if (replacements.containsKey(talent)) {
			talent = replacements.get(talent);
		}
		talents.get(1).put(talent, 0);
	}
	tierTalents.clear();

	// tier 3
	switch (cls) {
	case HeroClass::MAGE:
		addAll(tierTalents, {Talent::DESPERATE_POWER, Talent::ALLY_WARP});
		break;
	case HeroClass::ROGUE:
		addAll(tierTalents, {Talent::ENHANCED_RINGS, Talent::LIGHT_CLOAK});
		break;
	case HeroClass::HUNTRESS:
		addAll(tierTalents, {Talent::POINT_BLANK, Talent::SEER_SHOT});
		break;
	case HeroClass::DUELIST:
		addAll(tierTalents, {Talent::PRECISE_ASSAULT, Talent::DEADLY_FOLLOWUP});
		break;
	case HeroClass::CLERIC:
		addAll(tierTalents, {Talent::CLEANSE, Talent::LIGHT_READING});
		break;
	case HeroClass::WARRIOR:
	default:
		addAll(tierTalents, {Talent::HOLD_FAST, Talent::STRONGMAN});
		break;
	}
	for (Talent talent : tierTalents) {
		if (replacements.containsKey(talent)) {
			talent = replacements.get(talent);
		}
		talents.get(2).put(talent, 0);
	}
	tierTalents.clear();

	// tier 4: TBD in Java too (:1065-1066).
}

void initSubclassTalents(Hero& hero) {
	initSubclassTalents(hero.subClass, hero.talents);
}

void initSubclassTalents(
	HeroSubClass cls,
	spd::ArrayList<spd::LinkedHashMap<Talent, int32_t>>& talents) {
	if (cls == HeroSubClass::NONE) return;

	while (talents.size() < MAX_TALENT_TIERS) {
		talents.add(spd::LinkedHashMap<Talent, int32_t>());
	}

	spd::ArrayList<Talent> tierTalents;

	// tier 3
	switch (cls) {
	case HeroSubClass::GLADIATOR:
		addAll(tierTalents, {Talent::CLEAVE, Talent::LETHAL_DEFENSE,
		                     Talent::ENHANCED_COMBO});
		break;
	case HeroSubClass::BATTLEMAGE:
		addAll(tierTalents, {Talent::EMPOWERED_STRIKE,
		                     Talent::MYSTICAL_CHARGE, Talent::EXCESS_CHARGE});
		break;
	case HeroSubClass::WARLOCK:
		addAll(tierTalents, {Talent::SOUL_EATER, Talent::SOUL_SIPHON,
		                     Talent::NECROMANCERS_MINIONS});
		break;
	case HeroSubClass::ASSASSIN:
		addAll(tierTalents, {Talent::ENHANCED_LETHALITY,
		                     Talent::ASSASSINS_REACH, Talent::BOUNTY_HUNTER});
		break;
	case HeroSubClass::FREERUNNER:
		addAll(tierTalents, {Talent::EVASIVE_ARMOR,
		                     Talent::PROJECTILE_MOMENTUM,
		                     Talent::SPEEDY_STEALTH});
		break;
	case HeroSubClass::SNIPER:
		addAll(tierTalents, {Talent::FARSIGHT, Talent::SHARED_ENCHANTMENT,
		                     Talent::SHARED_UPGRADES});
		break;
	case HeroSubClass::WARDEN:
		addAll(tierTalents, {Talent::DURABLE_TIPS, Talent::BARKSKIN,
		                     Talent::SHIELDING_DEW});
		break;
	case HeroSubClass::CHAMPION:
		addAll(tierTalents, {Talent::VARIED_CHARGE, Talent::TWIN_UPGRADES,
		                     Talent::COMBINED_LETHALITY});
		break;
	case HeroSubClass::MONK:
		addAll(tierTalents, {Talent::UNENCUMBERED_SPIRIT,
		                     Talent::MONASTIC_VIGOR, Talent::COMBINED_ENERGY});
		break;
	case HeroSubClass::PRIEST:
		addAll(tierTalents, {Talent::HOLY_LANCE, Talent::HALLOWED_GROUND,
		                     Talent::MNEMONIC_PRAYER});
		break;
	case HeroSubClass::PALADIN:
		addAll(tierTalents, {Talent::LAY_ON_HANDS,
		                     Talent::AURA_OF_PROTECTION,
		                     Talent::WALL_OF_LIGHT});
		break;
	case HeroSubClass::BERSERKER:
	default:
		addAll(tierTalents, {Talent::ENDLESS_RAGE, Talent::DEATHLESS_FURY,
		                     Talent::ENRAGED_CATALYST});
		break;
	}
	for (Talent talent : tierTalents) {
		talents.get(2).put(talent, 0);
	}
	tierTalents.clear();
}

void initArmorTalents(Hero& hero) {
	if (hero.armorAbility == nullptr) return;
	initArmorTalents(*hero.armorAbility, hero.talents);
}

void initArmorTalents(
	abilities::ArmorAbility& abil,
	spd::ArrayList<spd::LinkedHashMap<Talent, int32_t>>& talents) {
	while (talents.size() < MAX_TALENT_TIERS) {
		talents.add(spd::LinkedHashMap<Talent, int32_t>());
	}
	for (Talent t : abil.talents()) {
		talents.get(3).put(t, 0);
	}
}

// ---------------------------------------------------------------------------
// Save/restore (Talent.java:1144-1221).
//
// Java's storeTalentsInBundle MUTATES the hero's talent map (it clamps a
// restored over-max value back into the live map). Bundlable::storeInBundle is
// const in the port, so Hero::storeInBundle passes a const_cast here; the
// side effect is Java's, reproduced deliberately.
// ---------------------------------------------------------------------------

namespace {
const char* const TALENT_TIER = "talents_tier_";
const char* const REPLACEMENTS = "replacements";

std::string tierKey(int32_t index) {
	return std::string(TALENT_TIER) + std::to_string(index + 1);
}

void applyRename(std::string& name) {
	for (const std::pair<std::string, std::string>& pair : renamedTalents()) {
		if (pair.first == name) {
			name = pair.second;
			return;
		}
	}
}
}  // namespace

void storeTalentsInBundle(spd::Bundle& bundle, Hero& hero) {
	for (int32_t i = 0; i < MAX_TALENT_TIERS; ++i) {
		spd::LinkedHashMap<Talent, int32_t>& tier = hero.talents.get(i);
		spd::Bundle tierBundle;

		for (const Talent talent : tier.keySet()) {
			if (tier.get(talent) > 0) {
				tierBundle.putInt(talentName(talent), tier.get(talent));
			}
			if (tierBundle.contains(talentName(talent))) {
				tier.put(talent,
				         std::min(tierBundle.getInt(talentName(talent)),
				                  talentMaxPoints(talent)));
			}
		}
		bundle.putBundle(tierKey(i).c_str(), tierBundle);
	}

	spd::Bundle replacementsBundle;
	for (const Talent t : hero.metamorphedTalents.keySet()) {
		replacementsBundle.putString(talentName(t),
		                             talentName(hero.metamorphedTalents.get(t)));
	}
	bundle.putBundle(REPLACEMENTS, replacementsBundle);
}

void restoreTalentsFromBundle(spd::Bundle& bundle, Hero& hero) {
	if (bundle.contains(REPLACEMENTS)) {
		spd::Bundle replacements = bundle.getBundle(REPLACEMENTS);
		for (const std::string& keyIn : replacements.getKeys()) {
			std::string key = keyIn;
			std::string value = replacements.getString(keyIn.c_str());
			applyRename(key);
			applyRename(value);
			if (!containsName(removedTalents(), key) &&
			    !containsName(removedTalents(), value)) {
				Talent keyTalent;
				Talent valueTalent;
				// Java wraps both valueOf calls in try/catch and reports.
				if (talentTryValueOf(key.c_str(), keyTalent) &&
				    talentTryValueOf(value.c_str(), valueTalent)) {
					hero.metamorphedTalents.put(keyTalent, valueTalent);
				} else {
					spd::javaLog(
						"Talent::restoreTalentsFromBundle: unknown "
						"replacement '%s' -> '%s'",
						key.c_str(), value.c_str());
				}
			}
		}
	}

	// Java checks heroClass/subClass != null; a C++ enum is never null, and
	// initSubclassTalents(NONE) returns immediately, so both calls run.
	initClassTalents(hero);
	initSubclassTalents(hero);
	if (hero.armorAbility != nullptr) initArmorTalents(hero);

	for (int32_t i = 0; i < MAX_TALENT_TIERS; ++i) {
		spd::LinkedHashMap<Talent, int32_t>& tier = hero.talents.get(i);
		if (!bundle.contains(tierKey(i).c_str())) continue;
		const spd::Bundle tierBundle = bundle.getBundle(tierKey(i).c_str());
		for (const std::string& tNameIn : tierBundle.getKeys()) {
			const int32_t points = tierBundle.getInt(tNameIn.c_str());
			std::string tName = tNameIn;
			applyRename(tName);
			if (containsName(removedTalents(), tName)) continue;
			Talent talent;
			// Java: try { valueOf } catch { reportException }.
			if (talentTryValueOf(tName.c_str(), talent)) {
				if (tier.containsKey(talent)) {
					tier.put(talent,
					         std::min(points, talentMaxPoints(talent)));
				}
			} else {
				spd::javaLog(
					"Talent::restoreTalentsFromBundle: unknown talent '%s'",
					tName.c_str());
			}
		}
	}
}

// ---------------------------------------------------------------------------
// Effect hooks (Talent.java:497-927). Each ported branch is Java's; each
// unported branch aborts naming its dependency at the exact Java call site.
// ---------------------------------------------------------------------------

void onTalentUpgraded(Hero& hero, Talent talent) {
	// for metamorphosis
	if (talent == Talent::IRON_WILL && hero.heroClass != HeroClass::WARRIOR) {
		buffs::Buff::affect<items::BrokenSeal::WarriorShield>(
			refOf(hero),
			"com.shatteredpixel.shatteredpixeldungeon.items.BrokenSeal$"
			"WarriorShield");
	}

	if (talent == Talent::VETERANS_INTUITION &&
	    hero.pointsInTalent(Talent::VETERANS_INTUITION) == 2) {
		if (hero.belongings.armor() != nullptr &&
		    !items::trinkets::ShardOfOblivion::passiveIDDisabled()) {
			hero.belongings.armor()->identify(true);
		}
	}
	if (talent == Talent::THIEFS_INTUITION &&
	    hero.pointsInTalent(Talent::THIEFS_INTUITION) == 2) {
		if (hero.belongings.ring_ != nullptr &&
		    hero.belongings.ring_->isInstanceOf(kRingName) &&
		    !items::trinkets::ShardOfOblivion::passiveIDDisabled()) {
			static_cast<items::rings::Ring*>(hero.belongings.ring_.get())
				->identify(true);
		}
		if (hero.belongings.misc_ != nullptr &&
		    hero.belongings.misc_->isInstanceOf(kRingName) &&
		    !items::trinkets::ShardOfOblivion::passiveIDDisabled()) {
			static_cast<items::rings::Ring*>(hero.belongings.misc_.get())
				->identify(true);
		}
		Hero& dungeonHero = requireHero();
		for (Belongings::ItemIterator it = dungeonHero.belongings.iterator();
		     it.hasNext();) {
			const spd::Ref<items::Item> item = it.next();
			if (item->isInstanceOf(kRingName)) {
				static_cast<items::rings::Ring*>(item.get())->setKnown();
			}
		}
	}
	if (talent == Talent::THIEFS_INTUITION &&
	    hero.pointsInTalent(Talent::THIEFS_INTUITION) == 1) {
		if (hero.belongings.ring() != nullptr &&
		    hero.belongings.ring()->isInstanceOf(kRingName)) {
			static_cast<items::rings::Ring*>(hero.belongings.ring_.get())
				->setKnown();
		}
		if (hero.belongings.misc() != nullptr &&
		    hero.belongings.misc()->isInstanceOf(kRingName)) {
			static_cast<items::rings::Ring*>(hero.belongings.misc_.get())
				->setKnown();
		}
	}
	if (talent == Talent::ADVENTURERS_INTUITION &&
	    hero.pointsInTalent(Talent::ADVENTURERS_INTUITION) == 2) {
		if (hero.belongings.weapon() != nullptr &&
		    !items::trinkets::ShardOfOblivion::passiveIDDisabled()) {
			hero.belongings.weapon()->identify(true);
		}
		if (hero.belongings.secondWep() != nullptr &&
		    !items::trinkets::ShardOfOblivion::passiveIDDisabled()) {
			hero.belongings.secondWep()->identify(true);
		}
	}

	if (talent == Talent::PROTECTIVE_SHADOWS && hero.invisible > 0) {
		// Fully representable: the tracker is ported (and its Barrier
		// branch only fires when it acts).
		buffs::Buff::affect<ProtectiveShadowsTracker>(
			refOf(hero), kProtectiveShadowsTracker);
	}

	if (talent == Talent::LIGHT_CLOAK && hero.heroClass == HeroClass::ROGUE) {
		// Java walks belongings.backpack; the port's Backpack has no public
		// iterator, so the full ItemIterator is used. An artifact can only
		// be in the artifact slot, which is part of the iterator too.
		Hero& dungeonHero = requireHero();
		for (Belongings::ItemIterator it = dungeonHero.belongings.iterator();
		     it.hasNext();) {
			const spd::Ref<items::Item> item = it.next();
			if (item->isInstanceOf(kCloakOfShadowsName) &&
			    (!dungeonHero.belongings.lostInventory() ||
			     item->keptThroughLostInventory())) {
				static_cast<items::artifacts::CloakOfShadows*>(item.get())
					->activate(&dungeonHero);
			}
		}
	}

	if (talent == Talent::HEIGHTENED_SENSES || talent == Talent::FARSIGHT ||
	    talent == Talent::DIVINE_SENSE) {
		// Java: Dungeon.observe(); Dungeon.hero.checkVisibleMobs();
		// Dungeon::observe is a loud stub in this build.
		Dungeon::observe();
		requireHero().checkVisibleMobs();
	}

	if (talent == Talent::TWIN_UPGRADES ||
	    talent == Talent::DESPERATE_POWER || talent == Talent::STRONGMAN ||
	    talent == Talent::DURABLE_PROJECTILES) {
		items::Item::updateQuickslot();
	}

	if (talent == Talent::UNENCUMBERED_SPIRIT &&
	    hero.pointsInTalent(talent) == 3) {
		spd::Ref<items::Item> toGive =
			spd::makeRef<items::armor::ClothArmor>();
		toGive->identify();
		if (!toGive->collect()) {
			// Java: Dungeon.level.drop(toGive, hero.pos).sprite.drop().
			// Level::drop is still a loud stub in Level.cpp (the level batch
			// owns it) and the ItemSprite animation is unported.
			unportedMethod("Talent::onTalentUpgraded(UNENCUMBERED_SPIRIT)",
			               "Level::drop (a loud stub in Level.cpp) and "
			               "ItemSprite (the heap drop animation)");
		}
		toGive = spd::makeRef<items::weapon::melee::Gloves>();
		toGive->identify();
		if (!toGive->collect()) {
			unportedMethod("Talent::onTalentUpgraded(UNENCUMBERED_SPIRIT)",
			               "Level::drop (a loud stub in Level.cpp) and "
			               "ItemSprite (the heap drop animation)");
		}
	}

	if (talent == Talent::LIGHT_READING &&
	    hero.heroClass == HeroClass::CLERIC) {
		Hero& dungeonHero = requireHero();
		for (Belongings::ItemIterator it = dungeonHero.belongings.iterator();
		     it.hasNext();) {
			const spd::Ref<items::Item> item = it.next();
			if (item->isInstanceOf(kHolyTomeName) &&
			    (!dungeonHero.belongings.lostInventory() ||
			     item->keptThroughLostInventory())) {
				static_cast<items::artifacts::HolyTome*>(item.get())
					->activate(&dungeonHero);
			}
		}
	}

	// if we happen to have spirit form applied with a ring of might
	if (talent == Talent::SPIRIT_FORM) {
		requireHero().updateHT(false);
	}
}

void onFoodEaten(Hero& hero, float foodVal, items::Item& foodSource) {
	(void)foodVal;
	if (hero.hasTalent(Talent::HEARTY_MEAL)) {
		// 4/6 HP healed, when hero is below 33% health (with a little
		// rounding up)
		if (hero.HP / static_cast<float>(hero.HT) < 0.334f) {
			const int32_t healing =
				2 + 2 * hero.pointsInTalent(Talent::HEARTY_MEAL);
			hero.HP = std::min(hero.HP + healing, hero.HT);
			// Java: hero.sprite.showStatusWithIcon(...). Headless skips it
			// when there is no sprite, exactly like Java's null check would;
			// a real sprite is unported.
			if (hero.sprite != nullptr) {
				unportedMethod("Talent::onFoodEaten(HEARTY_MEAL)",
				               "CharSprite and FloatingText");
			}
		}
	}
	if (hero.hasTalent(Talent::IRON_STOMACH)) {
		if (hero.cooldown() > 0) {
			buffs::Buff::affect<WarriorFoodImmunity>(
				refOf(hero), kWarriorFoodImmunity, hero.cooldown());
		}
	}
	if (hero.hasTalent(Talent::EMPOWERING_MEAL)) {
		// 2/3 bonus wand damage for next 3 zaps
		buffs::Buff::affect<buffs::WandEmpower>(refOf(hero), kWandEmpowerName)
			->set(1 + hero.pointsInTalent(Talent::EMPOWERING_MEAL), 3);
		items::scrolls::ScrollOfRecharging::charge(hero);
	}
	int32_t wandChargeTurns = 0;
	if (hero.hasTalent(Talent::ENERGIZING_MEAL)) {
		// 5/8 turns of recharging
		wandChargeTurns += 2 + 3 * hero.pointsInTalent(Talent::ENERGIZING_MEAL);
	}
	int32_t artifactChargeTurns = 0;
	if (hero.hasTalent(Talent::MYSTICAL_MEAL)) {
		// 3/5 turns of recharging
		artifactChargeTurns +=
			1 + 2 * hero.pointsInTalent(Talent::MYSTICAL_MEAL);
	}
	if (hero.hasTalent(Talent::INVIGORATING_MEAL)) {
		// effectively 1/2 turns of haste
		buffs::Buff::prolong<buffs::Haste>(
			refOf(hero), kHasteName,
			0.67f + hero.pointsInTalent(Talent::INVIGORATING_MEAL));
	}
	if (hero.hasTalent(Talent::STRENGTHENING_MEAL)) {
		// 3 bonus physical damage for next 2/3 attacks
		buffs::Buff::affect<buffs::PhysicalEmpower>(refOf(hero),
		                                           kPhysicalEmpowerName)
			->set(3, 1 + hero.pointsInTalent(Talent::STRENGTHENING_MEAL));
	}
	if (hero.hasTalent(Talent::FOCUSED_MEAL)) {
		if (hero.heroClass == HeroClass::DUELIST) {
			// 0.67/1 charge for the duelist. ScrollOfRecharging is ported and
			// already runs in the EMPOWERING_MEAL branch above; only the
			// MeleeWeapon.Charger buff is missing.
			unportedMethod("Talent::onFoodEaten(FOCUSED_MEAL)",
			               "MeleeWeapon$Charger");
		} else {
			// lvl/3 / lvl/2 bonus dmg on next hit for other classes
			buffs::Buff::affect<buffs::PhysicalEmpower>(refOf(hero),
			                                           kPhysicalEmpowerName)
				->set(Math::round(
				          hero.lvl /
				          (4.0f -
				           hero.pointsInTalent(Talent::FOCUSED_MEAL))),
				      1);
		}
	}
	if (hero.hasTalent(Talent::SATIATED_SPELLS)) {
		if (hero.heroClass == HeroClass::CLERIC) {
			buffs::Buff::affect<SatiatedSpellsTracker>(
				refOf(hero), kSatiatedSpellsTracker);
		} else {
			// 3/5 shielding, delayed up to 10 turns
			const int32_t amount =
				1 + 2 * hero.pointsInTalent(Talent::SATIATED_SPELLS);
			const spd::Ref<buffs::Barrier> barrier =
				buffs::Buff::affect<buffs::Barrier>(
					refOf(hero),
					"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
					"Barrier");
			if (barrier->shielding() <= amount) {
				barrier->setShield(amount);
				barrier->delay(Math::max(10.0f - barrier->cooldown(), 0.0f));
			}
		}
	}
	if (hero.hasTalent(Talent::ENLIGHTENING_MEAL)) {
		if (hero.heroClass == HeroClass::CLERIC) {
			const spd::Ref<items::Item> tome =
				hero.belongings.getItem(kHolyTomeName);
			if (tome != nullptr) {
				// 2/3 of a charge at +1, 1 full charge at +2
				static_cast<items::artifacts::HolyTome*>(tome.get())
					->directCharge(
						(1 + hero.pointsInTalent(
						         Talent::ENLIGHTENING_MEAL)) /
						3.0f);
				items::scrolls::ScrollOfRecharging::charge(hero);
			}
		} else {
			// 2/3 turns of recharging, both kinds
			wandChargeTurns +=
				1 + hero.pointsInTalent(Talent::ENLIGHTENING_MEAL);
			artifactChargeTurns +=
				1 + hero.pointsInTalent(Talent::ENLIGHTENING_MEAL);
		}
	}

	// we process these at the end as they can stack together from some talents
	if (wandChargeTurns > 0) {
		buffs::Buff::prolong<buffs::Recharging>(
			refOf(hero), kRechargingName, static_cast<float>(wandChargeTurns));
		items::scrolls::ScrollOfRecharging::charge(hero);
		// Java: SpellSprite.show(hero, SpellSprite.CHARGE) -- UI only.
	}
	if (artifactChargeTurns > 0) {
		const spd::Ref<buffs::ArtifactRecharge> buff =
			buffs::Buff::affect<buffs::ArtifactRecharge>(
				refOf(hero),
				"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
				"ArtifactRecharge");
		if (buff->left() < static_cast<float>(artifactChargeTurns)) {
			buff->set(static_cast<float>(artifactChargeTurns))
				.ignoreHornOfPlenty = foodSource.isInstanceOf(
				"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
				"HornOfPlenty");
		}
		items::scrolls::ScrollOfRecharging::charge(hero);
		// Java: SpellSprite.show(hero, SpellSprite.CHARGE, 0, 1, 1) -- UI.
	}
}

float itemIDSpeedFactor(Hero& hero, items::Item& item) {
	float factor = 1.0f;

	// Affected by both Warrior(1.75x/2.5x) and Duelist(2.5x/inst.) talents
	if (item.isInstanceOf(kMeleeWeaponName)) {
		factor *= 1.0f + 1.5f * hero.pointsInTalent(
		                       Talent::ADVENTURERS_INTUITION);  // instant at +2
		factor *= 1.0f + 0.75f * hero.pointsInTalent(
		                        Talent::VETERANS_INTUITION);
	}
	// Affected by both Warrior(2.5x/inst.) and Duelist(1.75x/2.5x) talents
	if (item.isInstanceOf(kArmorName)) {
		factor *= 1.0f + 0.75f * hero.pointsInTalent(
		                        Talent::ADVENTURERS_INTUITION);
		factor *= 1.0f + hero.pointsInTalent(
		                        Talent::VETERANS_INTUITION);  // instant at +2
	}
	// 3x/instant for Mage (see Wand.wandUsed())
	if (item.isInstanceOf(kWandName)) {
		factor *= 1.0f + 2.0f * hero.pointsInTalent(
		                       Talent::SCHOLARS_INTUITION);
	}
	// 3x/instant speed with Huntress talent (see MissileWeapon.proc)
	if (item.isInstanceOf(kMissileWeaponName)) {
		factor *= 1.0f + 2.0f * hero.pointsInTalent(
		                       Talent::SURVIVALISTS_INTUITION);
	}
	// 2x/instant for Rogue (see onItemEqupped), also id's type on
	// equip/on pickup
	if (item.isInstanceOf(kRingName)) {
		factor *= 1.0f + hero.pointsInTalent(Talent::THIEFS_INTUITION);
	}
	return factor;
}

void onPotionUsed(Hero& hero, int32_t cell, float factor) {
	(void)cell;
	if (hero.hasTalent(Talent::LIQUID_WILLPOWER)) {
		// 6.5/10% of max HP
		const int32_t shieldToGive = Math::round(
			factor * static_cast<float>(hero.HT) *
			(0.030f +
			 0.035f *
			     static_cast<float>(
			         hero.pointsInTalent(Talent::LIQUID_WILLPOWER))));
		// Java: hero.sprite.showStatusWithIcon(...) -- sprite UI only.
		buffs::Buff::affect<buffs::Barrier>(
			refOf(hero),
			"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barrier")
			->setShield(shieldToGive);
	}
	if (hero.hasTalent(Talent::LIQUID_NATURE)) {
		// The gameplay half (roots + terrain) is wired; GameScene.updateMap
		// and the leaf particles are UI and are skipped.
		if (!Dungeon::level) {
			spd::throwJavaException(
				"NullPointerException",
				"Talent::onPotionUsed(LIQUID_NATURE): Dungeon.level is null");
		}
		levels::Level& level = *Dungeon::level;
		auto terrainAt = [&level](int32_t c) -> int32_t {
			if (c < 0 || static_cast<size_t>(c) >= level.map.size()) {
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"Talent::onPotionUsed(LIQUID_NATURE): cell %d is outside "
					"the level map",
					c);
			}
			return level.map[static_cast<size_t>(c)];
		};
		std::vector<int32_t> grassCells;
		for (const int32_t i :
		     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS9) {
			grassCells.push_back(cell + i);
		}
		Random::shuffle(grassCells);
		const int32_t points = hero.pointsInTalent(Talent::LIQUID_NATURE);
		for (const int32_t grassCell : grassCells) {
			Char* const ch = Actor::findChar(grassCell);
			if (ch != nullptr && ch->alignment == Char::Alignment::ENEMY) {
				// 1/2 turns of roots
				buffs::Buff::affect<buffs::Roots>(
					refOf(*ch),
					"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
					"Roots",
					factor * static_cast<float>(points));
			}
			const int32_t t = terrainAt(grassCell);
			if (t == levels::Terrain::EMPTY ||
			    t == levels::Terrain::EMBERS ||
			    t == levels::Terrain::EMPTY_DECO) {
				levels::Level::set(grassCell, levels::Terrain::GRASS,
				                   &level);
			}
		}
		// 4/6 cells total
		const int32_t totalGrassCells = static_cast<int32_t>(
			factor * static_cast<float>(2 + 2 * points));
		while (static_cast<int32_t>(grassCells.size()) > totalGrassCells) {
			grassCells.erase(grassCells.begin());
		}
		for (const int32_t grassCell : grassCells) {
			const int32_t t = terrainAt(grassCell);
			if ((t == levels::Terrain::EMPTY ||
			     t == levels::Terrain::EMPTY_DECO ||
			     t == levels::Terrain::EMBERS ||
			     t == levels::Terrain::GRASS ||
			     t == levels::Terrain::FURROWED_GRASS) &&
			    level.plants.get(grassCell) == nullptr) {
				levels::Level::set(grassCell, levels::Terrain::HIGH_GRASS,
				                   &level);
			}
		}
		Dungeon::observe();
	}
	if (hero.hasTalent(Talent::LIQUID_AGILITY)) {
		buffs::Buff::prolong<LiquidAgilEVATracker>(
			refOf(hero), kLiquidAgilEVATracker,
			hero.cooldown() + Math::max(0.0f, factor - 1.0f));
		if (factor >= 0.5f) {
			buffs::Buff::prolong<LiquidAgilACCTracker>(
				refOf(hero), kLiquidAgilACCTracker, 5.0f)
				->uses = Math::round(factor);
		}
	}
}

void onScrollUsed(Hero& hero, int32_t pos, float factor,
                  const spd::Class* cls) {
	(void)pos;
	if (hero.hasTalent(Talent::INSCRIBED_POWER)) {
		// 2/3 empowered wand zaps
		buffs::Buff::affect<buffs::ScrollEmpower>(
			refOf(hero),
			"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
			"ScrollEmpower")
			->reset(static_cast<int32_t>(
				factor *
				static_cast<float>(1 +
				                   hero.pointsInTalent(
				                       Talent::INSCRIBED_POWER))));
	}
	if (hero.hasTalent(Talent::INSCRIBED_STEALTH)) {
		// 3/5 turns of stealth
		buffs::Buff::affect<buffs::Invisibility>(
			refOf(hero), kInvisibilityName,
			factor * (1.0f +
			          2.0f * hero.pointsInTalent(Talent::INSCRIBED_STEALTH)));
		// Java: Sample.INSTANCE.play(Assets.Sounds.MELD) -- audio only.
	}
	if (hero.hasTalent(Talent::RECALL_INSCRIPTION)) {
		if (cls == nullptr) {
			// Java NPEs at Scroll.class.isAssignableFrom(null).
			spd::throwJavaException(
				"NullPointerException",
				"Talent::onScrollUsed: cls is null");
		}
		// Java: Scroll.class.isAssignableFrom(cls) && cls !=
		// ScrollOfUpgrade.class. spd::Class has no hierarchy table, so the
		// port instantiates the registry entry and asks its isInstanceOf
		// chain (the RecallInscription::chargeUse precedent).
		const spd::Ref<items::Item> used =
			newItemOf(cls, "Talent::onScrollUsed");
		if (used->isInstanceOf(kScrollName) &&
		    std::strcmp(cls->name, kScrollOfUpgradeName) != 0) {
			if (hero.heroClass == HeroClass::CLERIC) {
				buffs::Buff::prolong<
					spells::RecallInscription::UsedItemTracker>(
					refOf(hero), kRecallUsedItemTrackerName,
					hero.pointsInTalent(Talent::RECALL_INSCRIPTION) == 2
						? 300.0f
						: 10.0f)
					->item = cls;
			} else if (Random::Int(20) <
			           1 + hero.pointsInTalent(Talent::RECALL_INSCRIPTION)) {
				// 10/15%: refund one fresh copy. Java then GLog.p's the
				// "refunded" message -- UI only.
				used->collect();
			}
		}
	}
}

void onRunestoneUsed(Hero& hero, int32_t pos, const spd::Class* cls) {
	(void)pos;
	if (hero.hasTalent(Talent::RECALL_INSCRIPTION)) {
		if (cls == nullptr) {
			// Java NPEs at Runestone.class.isAssignableFrom(null).
			spd::throwJavaException(
				"NullPointerException",
				"Talent::onRunestoneUsed: cls is null");
		}
		// Same assignability technique as onScrollUsed: instantiate the
		// registry entry and ask the instance.
		const spd::Ref<items::Item> used =
			newItemOf(cls, "Talent::onRunestoneUsed");
		if (used->isInstanceOf(kRunestoneName)) {
			if (hero.heroClass == HeroClass::CLERIC) {
				buffs::Buff::prolong<
					spells::RecallInscription::UsedItemTracker>(
					refOf(hero), kRecallUsedItemTrackerName,
					hero.pointsInTalent(Talent::RECALL_INSCRIPTION) == 2
						? 300.0f
						: 10.0f)
					->item = cls;
			} else {
				// don't trigger on 1st intuition use
				if (std::strcmp(cls->name, kStoneOfIntuitionName) == 0 &&
				    hero.buff(kIntuitionUseTrackerName) != nullptr) {
					return;
				}
				// 10/15%: refund one fresh copy. Java then GLog.p's the
				// "refunded" message -- UI only.
				if (Random::Int(20) <
				    1 + hero.pointsInTalent(Talent::RECALL_INSCRIPTION)) {
					used->collect();
				}
			}
		}
	}
}

void onArtifactUsed() {
	Hero& hero = requireHero();
	if (hero.hasTalent(Talent::ENHANCED_RINGS)) {
		buffs::Buff::prolong<buffs::EnhancedRings>(
			refOf(hero),
			"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
			"EnhancedRings",
			3.0f *
				static_cast<float>(
					hero.pointsInTalent(Talent::ENHANCED_RINGS)));
	}

	if (hero.heroClass != HeroClass::CLERIC &&
	    hero.hasTalent(Talent::DIVINE_SENSE)) {
		buffs::Buff::prolong<
			spells::DivineSense::DivineSenseTracker>(
			refOf(hero),
			"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
			"DivineSense$DivineSenseTracker",
			hero.cooldown() + 1.0f);
	}

	// 10/20/30%
	if (hero.heroClass != HeroClass::CLERIC &&
	    hero.hasTalent(Talent::CLEANSE) &&
	    Random::Int(10) < hero.pointsInTalent(Talent::CLEANSE)) {
		bool removed = false;
		for (const spd::Ref<buffs::Buff>& b : hero.buffs()) {
			if (b->type == buffs::Buff::buffType::NEGATIVE &&
			    !b->isInstanceOf(kLostInventoryName)) {
				b->detach();
				removed = true;
			}
		}
		if (removed && hero.sprite != nullptr) {
			// Java: new Flare(6, 32).color(0xFF4CD2, true).show(sprite, 2f)
			// -- sprite VFX only.
		}
	}
}

void onItemEquipped(Hero& hero, items::Item& item) {
	bool identify = false;
	if (hero.pointsInTalent(Talent::VETERANS_INTUITION) == 2 &&
	    item.isInstanceOf(kArmorName)) {
		identify = true;
	}
	if (hero.hasTalent(Talent::THIEFS_INTUITION) &&
	    item.isInstanceOf(kRingName)) {
		if (hero.pointsInTalent(Talent::THIEFS_INTUITION) == 2) {
			identify = true;
		}
		static_cast<items::rings::Ring*>(&item)->setKnown();
	}
	if (hero.pointsInTalent(Talent::ADVENTURERS_INTUITION) == 2 &&
	    item.isInstanceOf(kWeaponName)) {
		identify = true;
	}

	if (identify) {
		if (items::trinkets::ShardOfOblivion::passiveIDDisabled()) {
			if (item.isInstanceOf(kWeaponName)) {
				static_cast<items::weapon::Weapon*>(&item)->setIDReady();
			} else if (item.isInstanceOf(kArmorName)) {
				static_cast<items::armor::Armor*>(&item)->setIDReady();
			} else if (item.isInstanceOf(kRingName)) {
				static_cast<items::rings::Ring*>(&item)->setIDReady();
			}
		} else {
			item.identify();
		}
	}
}

void onItemCollected(Hero& hero, items::Item& item) {
	if (hero.pointsInTalent(Talent::THIEFS_INTUITION) == 2) {
		if (item.isInstanceOf(kRingName)) {
			static_cast<items::rings::Ring*>(&item)->setKnown();
		}
	}
}

int32_t onAttackProc(Hero& hero, Char& enemy, int32_t dmg) {
	if (hero.hasTalent(Talent::PROVOKED_ANGER) &&
	    hero.buff(kProvokedAngerTracker) != nullptr) {
		dmg += 1 + 2 * hero.pointsInTalent(Talent::PROVOKED_ANGER);
		hero.buff(kProvokedAngerTracker)->detach();
	}

	if (hero.hasTalent(Talent::LINGERING_MAGIC) &&
	    hero.buff(kLingeringMagicTracker) != nullptr) {
		dmg += Random::IntRange(hero.pointsInTalent(Talent::LINGERING_MAGIC),
		                        2);
		hero.buff(kLingeringMagicTracker)->detach();
	}

	if (hero.hasTalent(Talent::SUCKER_PUNCH)) {
		// Java: enemy instanceof Mob && ((Mob)enemy).surprisedBy(hero) &&
		// enemy.buff(SuckerPunchTracker.class) == null. The port has no
		// -fno-rtti stand-in for `instanceof Mob` on Char (only Buff/Item
		// carry isInstanceOf), so the test cannot be decided here.
		unportedMethod("Talent::onAttackProc(SUCKER_PUNCH)",
		               "Mob type test (no RTTI seam on Char) and "
		               "Mob::surprisedBy");
	}

	if (hero.hasTalent(Talent::FOLLOWUP_STRIKE) && enemy.isAlive() &&
	    enemy.alignment == Char::Alignment::ENEMY) {
		const spd::Ref<items::KindOfWeapon> weapon =
			hero.belongings.attackingWeapon();
		if (weapon != nullptr && weapon->isInstanceOf(kMissileWeaponName)) {
			buffs::Buff::prolong<FollowupStrikeTracker>(
				refOf(hero), kFollowupStrikeTracker, 5.0f)
				->object = enemy.id();
		} else if (hero.buff(kFollowupStrikeTracker) != nullptr &&
		           hero.buff(kFollowupStrikeTracker)->buffObject() ==
		               enemy.id()) {
			dmg += 1 + hero.pointsInTalent(Talent::FOLLOWUP_STRIKE);
			hero.buff(kFollowupStrikeTracker)->detach();
		}
	}

	if (hero.buff(kSpiritBladesTracker) != nullptr &&
	    Random::Int(10) < 3 * hero.pointsInTalent(Talent::SPIRIT_BLADES)) {
		const spd::Ref<items::Item> bow =
			hero.belongings.getItem(kSpiritBowName);
		if (bow != nullptr) {
			dmg = static_cast<items::weapon::SpiritBow*>(bow.get())
			          ->proc(&hero, &enemy, dmg);
		}
		hero.buff(kSpiritBladesTracker)->detach();
	}

	if (hero.hasTalent(Talent::PATIENT_STRIKE)) {
		const spd::Ref<items::KindOfWeapon> weapon =
			hero.belongings.attackingWeapon();
		const bool missile =
			weapon != nullptr && weapon->isInstanceOf(kMissileWeaponName);
		if (hero.buff(kPatientStrikeTracker) != nullptr && !missile) {
			hero.buff(kPatientStrikeTracker)->detach();
			dmg += Random::IntRange(
				hero.pointsInTalent(Talent::PATIENT_STRIKE), 2);
		}
	}

	if (hero.hasTalent(Talent::DEADLY_FOLLOWUP) &&
	    enemy.alignment == Char::Alignment::ENEMY) {
		const spd::Ref<items::KindOfWeapon> weapon =
			hero.belongings.attackingWeapon();
		const bool missile =
			weapon != nullptr && weapon->isInstanceOf(kMissileWeaponName);
		if (missile) {
			if (!weapon->isInstanceOf(kSpiritArrowName)) {
				buffs::Buff::prolong<DeadlyFollowupTracker>(
					refOf(hero), kDeadlyFollowupTracker, 5.0f)
					->object = enemy.id();
			}
		} else if (hero.buff(kDeadlyFollowupTracker) != nullptr &&
		           hero.buff(kDeadlyFollowupTracker)->buffObject() ==
		               enemy.id()) {
			dmg = Math::round(
				dmg * (1.0f +
				       0.1f * hero.pointsInTalent(Talent::DEADLY_FOLLOWUP)));
		}
	}

	return dmg;
}

}  // namespace talent

}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd