// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero
// (SPN v4.0.3), HEADLESS CORE. See Hero.h.

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
#include <limits>
#include <optional>
#include <string>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Bones.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GamesInProgress.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/ToxicGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AdrenalineSurge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AscensionChallenge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Berserk.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bless.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Combo.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Corrosion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Drowsy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Foresight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/GreaterHaste.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hunger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MonkEnergy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/HoldFast.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invulnerability.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Levitation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LostInventory.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Momentum.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Regeneration.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/SnipersMark.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/PhysicalEmpower.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/cleric/AscendedForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/duelist/Challenge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/duelist/ElementalStrike.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/huntress/NaturesPower.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/warrior/Endure.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/BodyForm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/HallowedGround.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/HolyWard.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Smite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Ankh.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/AlchemistsToolkit.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/CapeOfThorns.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/CloakOfShadows.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/EquipableItem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/MagicalHolster.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/CrystalKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/GoldenKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/IronKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/keys/WornKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/WornShortsword.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/EtherealChains.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HornOfPlenty.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/MasterThievesArmband.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/SkeletonKey.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/DriedRose.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/TalismanOfForesight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/elixirs/ElixirOfMight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/PotionOfDivineInspiration.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHealing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Stone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfAccuracy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfEvasion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfForce.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfFuror.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfHaste.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfMight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfTenacity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ScrollOfChallenge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfLivingEarth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MagesStaff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/RoundShield.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Sai.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Document.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/Chasm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/WeakFloorRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/ShadowCaster.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/AlchemyScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Splash.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/DarkGold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/HeroSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StatusPane.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/QuickSlotButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndHero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndResurrect.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTradeItem.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/GameMath.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/ThirteenLeafClover.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {

namespace {

namespace utils = spd::game::com::watabou::utils;
// GLog lives in the game's own utils namespace, which the alias above shadows.
namespace spd_utils =
	::spd::game::com::shatteredpixel::shatteredpixeldungeon::utils;

// Loud refusal for a dependency with no port yet -- the same shape as
// items::unportedMethod (Item.cpp) and levels' file-local one (Level.cpp).
[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// The shared reference Java passed around freely. Char is Ref-owned (Char.h);
// an unmanaged char is outside the ownership contract and refuses loudly
// rather than fabricate a dangling reference (Buff::selfRef's rule, and the
// same helper Talent.cpp uses).
spd::Ref<Char> refOf(Char& c) {
	if (c.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Hero: an unmanaged Char (%s) cannot be passed where Java passed "
			"`this`; construct it with spd::makeRef", c.javaClassName());
	}
	return c.shared_from_this();
}

// Messages.get(this, ...) for Hero: Java's class chain Hero -> Char -> Object.
// The port has no Hero::messageClass, so the chain is built here by name.
const messages::MessageClass* heroMessages() {
	static const messages::MessageClass kCharClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Char", nullptr};
	static const messages::MessageClass kHeroClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero",
		&kCharClass};
	return &kHeroClass;
}

// Java's anonymous Callback bodies (actMine). std::function carries the
// lambda; there is no throw path, so -fno-exceptions is unaffected.
class FunctionCallback : public watabou::utils::Callback {
public:
	explicit FunctionCallback(std::function<void()> fn)
	    : fn_(std::move(fn)) {}

	void call() override { fn_(); }

private:
	std::function<void()> fn_;
};

// --- Java class names the guarded branches name ------------------------------
constexpr const char* kAscensionChallenge =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AscensionChallenge";
constexpr const char* kPotionOfExperience =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfExperience";

// --- Buff names the ported bodies query by class name (-fno-rtti rule) ------
// Only the presence is ever tested: when one is attached, the method that
// needed its unported members refuses.
constexpr const char* kAdrenalineSurge =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AdrenalineSurge";
constexpr const char* kAwareness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Awareness";
constexpr const char* kAlchemistsToolkitKitEnergy =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.AlchemistsToolkit$kitEnergy";
constexpr const char* kBerserk =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Berserk";
constexpr const char* kElixirHTBoost =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs.ElixirOfMight$HTBoost";
constexpr const char* kEndureTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.warrior.Endure$EndureTracker";
constexpr const char* kEtherealChainsChainsRecharge =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.EtherealChains$chainsRecharge";
constexpr const char* kForesight =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Foresight";
constexpr const char* kGreaterHaste =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.GreaterHaste";
constexpr const char* kHornOfPlentyHornRecharge =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.HornOfPlenty$hornRecharge";
constexpr const char* kLevitation =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Levitation";
constexpr const char* kMasterThievesArmbandThievery =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.MasterThievesArmband$Thievery";
constexpr const char* kMindVision =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MindVision";
constexpr const char* kMomentum =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Momentum";
constexpr const char* kNaturesPowerTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.huntress.NaturesPower$naturesPowerTracker";
constexpr const char* kTalismanForesight =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.TalismanOfForesight$Foresight";
constexpr const char* kWandPreservationCounter =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$WandPreservationCounter";
constexpr const char* kSnake =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Snake";
constexpr const char* kWellID =
	"com.shatteredpixel.shatteredpixeldungeon.levels.rooms.special."
	"WeakFloorRoom$WellID";
// Hero::handle's MiningLevel/Pickaxe branch: the level is compared by its
// dotted class name (-fno-rtti) and the Pickaxe is looked up in the backpack by
// the same name. Neither class is ported yet, so the branch never fires.
constexpr const char* kMiningLevel =
	"com.shatteredpixel.shatteredpixeldungeon.levels.MiningLevel";
constexpr const char* kPickaxe =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.Pickaxe";
// Sai's nested Duelist hit-streak buff (Hero.java:493, :2388).
constexpr const char* kSaiComboStrikeTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	"Sai$ComboStrikeTracker";

// Mob::landmark()/Blob::landmark() return the dotted enum constant
// ("...Notes$Landmark.WELL_OF_HEALTH", the Mob.h convention); Notes::add
// takes the enum, so strip the prefix.
journal::Notes::Landmark landmarkOf(const char* dotted) {
	const char* dot = std::strrchr(dotted, '.');
	return journal::Notes::landmarkValueOf(dot != nullptr ? dot + 1 : dotted);
}

// --- the combat batch's class names -----------------------------------------
constexpr const char* kMonkUnarmedTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy$"
	"MonkAbility$UnarmedAbilityTracker";
constexpr const char* kMonkFocus =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy$"
	"MonkAbility$Focus$FocusBuff";
constexpr const char* kSwordDance =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Scimitar$"
	"SwordDance";
constexpr const char* kComboParryTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Combo$ParryTracker";
constexpr const char* kComboRiposteTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Combo$RiposteTracker";
constexpr const char* kRoundShieldGuardTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.RoundShield$"
	"GuardTracker";
// RingOfForce.Force.class (RingOfForce.java:34): the ring buff's JVM name.
constexpr const char* kRingOfForceForce =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.RingOfForce$Force";
constexpr const char* kQuarterstaffDefensiveStance =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Quarterstaff$"
	"DefensiveStance";
constexpr const char* kLiquidAgilEVATracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"LiquidAgilEVATracker";
constexpr const char* kLiquidAgilACCTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"LiquidAgilACCTracker";
constexpr const char* kPreciseAssaultTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"PreciseAssaultTracker";
constexpr const char* kLethalMomentumTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"LethalMomentumTracker";
constexpr const char* kHoldFast =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.HoldFast";
constexpr const char* kBodyForm =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.BodyForm$"
	"BodyFormBuff";
constexpr const char* kHolyWep =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.HolyWeapon$"
	"HolyWepBuff";
// HolyWeapon.INSTANCE's class: the damage() source token (it is a ClericSpell,
// neither a Char nor a Buff).
constexpr const char* kHolyWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.HolyWeapon";
constexpr const char* kSmiteTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.Smite$"
	"SmiteTracker";
constexpr const char* kHolyWard =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.HolyWard$"
	"HolyArmBuff";
constexpr const char* kRockArmor =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfLivingEarth$"
	"RockArmor";
constexpr const char* kAscendedForm =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"AscendedForm$AscendBuff";
constexpr const char* kFlail =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Flail";
constexpr const char* kWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";
constexpr const char* kMissileWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"MissileWeapon";
constexpr const char* kCombo =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Combo";
constexpr const char* kSnipersMark =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.SnipersMark";
constexpr const char* kSpiritArrow =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.SpiritBow$"
	"SpiritArrow";

// Java's `x instanceof Mimic`: Mimic has four concrete subclasses in the port
// and each reports its own exact javaClassName(), so the -fno-rtti stand-in
// lists all four instead of matching only the base name.
bool isMimic(const Char& ch) {
	const char* const n = ch.javaClassName();
	return std::strcmp(n,
	                  "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	                  "Mimic") == 0 ||
	       std::strcmp(n,
	                   "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	                   "GoldenMimic") == 0 ||
	       std::strcmp(n,
	                   "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	                   "CrystalMimic") == 0 ||
	       std::strcmp(n,
	                   "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	                   "EbonyMimic") == 0;
}

// Java: the anonymous VFX-priority Actor Hero.attackProc adds for the Sniper
// (Hero.java:1566-1587): it applies SnipersMark on the next actor tick and
// removes itself. The port's Actor has no self-reference, so this named
// subclass owns one (the MonkEnergy precedent) instead of leaking a self-owning
// actor.
class SnipersMarkActor : public Actor,
                         public std::enable_shared_from_this<SnipersMarkActor> {
public:
	SnipersMarkActor(const spd::Ref<Hero>& hero,
	                 const spd::Ref<Char>& enemy,
	                 const spd::Ref<items::KindOfWeapon>& wep)
		: hero_(hero), enemy_(enemy), wep_(wep) {
		actPriority_ = Actor::VFX_PRIO;
	}

	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.actors.hero."
		       "Hero$SnipersMarkActor";
	}

	bool act() override {
		if (enemy_->isAlive()) {
			if (hero_->hasTalent(Talent::SHARED_UPGRADES)) {
				const int32_t levelBonus = std::min(
					2 * hero_->pointsInTalent(Talent::SHARED_UPGRADES),
					wep_->buffedLvl());
				// bonus dmg is 16.67% x weapon level, max of 2/4/6
				const float bonusDmg =
					static_cast<float>(levelBonus) / 6.0f;
				buffs::Buff::prolong<buffs::SnipersMark>(
					hero_, kSnipersMark,
					buffs::SnipersMark::DURATION +
						static_cast<float>(levelBonus))
					->set(enemy_->id(), bonusDmg);
			} else {
				buffs::Buff::prolong<buffs::SnipersMark>(
					hero_, kSnipersMark, buffs::SnipersMark::DURATION)
					->set(enemy_->id(), 0.0f);
			}
		}
		Actor::remove(std::static_pointer_cast<Actor>(shared_from_this()));
		return true;
	}

private:
	spd::Ref<Hero> hero_;
	spd::Ref<Char> enemy_;
	spd::Ref<items::KindOfWeapon> wep_;
};

// --- the damage/death batch's class names -----------------------------------
constexpr const char* kAnkh =
	"com.shatteredpixel.shatteredpixeldungeon.items.Ankh";
constexpr const char* kGhostHero =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"DriedRose$GhostHero";
constexpr const char* kInvulnerability =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Invulnerability";
constexpr const char* kSacrificialFireMarked =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs."
	"SacrificialFire$Marked";

// --- the Hero.Doom implementors (doomOf) ------------------------------------
constexpr const char* kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
constexpr const char* kPoison =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";
constexpr const char* kCorrosion =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Corrosion";
constexpr const char* kToxicGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas";
constexpr const char* kChasm =
	"com.shatteredpixel.shatteredpixeldungeon.levels.features.Chasm";
constexpr const char* kTimekeepersHourglassTimeStasis =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TimekeepersHourglass$timeStasis";
constexpr const char* kTimeStasis =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.TimeStasis";
constexpr const char* kHunger =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hunger";
constexpr const char* kDarkGold =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.DarkGold";
constexpr const char* kKeyRecharge =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"SkeletonKey$keyRecharge";
constexpr const char* kKeyReplacementTracker =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"SkeletonKey$KeyReplacementTracker";
constexpr const char* kViscosityDeferedDamage =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs."
	"Viscosity$DeferedDamage";
constexpr const char* kDrowsy =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Drowsy";
constexpr const char* kChallengeArena =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.exotic."
	"ScrollOfChallenge$ChallengeArena";
constexpr const char* kMeditateResistance =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy$"
	"MonkAbility$Meditate$MeditateResistance";
constexpr const char* kCapeOfThornsThorns =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"CapeOfThorns$Thorns";
constexpr const char* kWarriorFoodImmunity =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"WarriorFoodImmunity";
constexpr const char* kDuelParticipant =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.duelist."
	"Challenge$DuelParticipant";
constexpr const char* kTenacity =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings."
	"RingOfTenacity$Tenacity";
constexpr const char* kMagicImmune =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
constexpr const char* kSpiritForm =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"SpiritForm$SpiritFormBuff";

// --- Save keys, Java's spelling (:294-304) ----------------------------------
constexpr const char* CLASS = "class";
constexpr const char* SUBCLASS = "subClass";
constexpr const char* ABILITY = "armorAbility";
constexpr const char* ATTACK = "attackSkill";
constexpr const char* DEFENSE = "defenseSkill";
constexpr const char* STRENGTH = "STR";
constexpr const char* STR_BONUS = "STR_BONUS";
constexpr const char* LEVEL = "lvl";
constexpr const char* EXPERIENCE = "exp";
constexpr const char* HTBOOST = "htboost";

// Java: Hero.class.getName() -- the registry key.
constexpr const char* kJavaClassName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";

// Java's `(int)Math.ceil(double)`: NaN -> 0, saturation at the int range,
// otherwise the ceiling. C++'s double->int conversion is UB out of range.
int32_t javaCeilToInt(double v) {
	if (std::isnan(v)) return 0;
	if (v >= 2147483647.0) return INT32_MAX;
	if (v <= -2147483648.0) return INT32_MIN;
	return static_cast<int32_t>(std::ceil(v));
}

// Java's Math.round(float) -> int: NaN -> 0, saturation at the int range, else
// floor(x + 0.5). spd::Math::round has the rounding but not the saturation,
// and the accuracy math can reach infinity (a 3-point talent multiplier).
int32_t javaRoundToInt(float v) {
	if (std::isnan(v)) return 0;
	if (v >= 2147483647.0f) return INT32_MAX;
	if (v <= -2147483648.0f) return INT32_MIN;
	return spd::Math::round(v);
}

const bool kHeroRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero", Hero);

}  // namespace

// ---------------------------------------------------------------------------
// Construction (:199-258).
// ---------------------------------------------------------------------------

Hero::Hero() : belongings(this) {
	// Java instance initializer (:199-203).
	actPriority_ = Actor::HERO_PRIO;
	alignment = Alignment::ALLY;

	// Java (:252-257).
	HP = HT = 20;
	STR_ = STARTING_STR;
}

const char* Hero::javaClassName() const {
	return kJavaClassName;
}

// ---------------------------------------------------------------------------
// Stats (:260-292).
// ---------------------------------------------------------------------------

// Java: public void updateHT(boolean boostHP) (:260-275).
//
// RingOfMight.HTMultiplier(this) is the real ring formula (1.05 per buffed
// level, 1 with no ring), and the ElixirOfMight.HTBoost buff is ported.
void Hero::updateHT(bool boostHP) {
	const int32_t curHT = HT;

	HT = 20 + 5 * (lvl - 1) + HTBoost;

	const float multiplier =
		items::rings::RingOfMight::HTMultiplier(*this);
	HT = spd::Math::round(multiplier * static_cast<float>(HT));

	const spd::Ref<items::potions::elixirs::ElixirOfMight::HTBoost> htBoost =
		std::static_pointer_cast<
			items::potions::elixirs::ElixirOfMight::HTBoost>(
			buff(kElixirHTBoost));
	if (htBoost != nullptr) {
		HT += htBoost->boost();
	}

	if (boostHP) {
		HP += std::max(HT - curHT, 0);
	}
	HP = std::min(HP, HT);
}

// Java: public int STR() (:277-292). RingOfMight's bonus, AdrenalineSurge's
// boost and the STRONGMAN talent (Java's exact
// floor(STR * (0.03 + 0.05*points))).
int32_t Hero::STR() const {
	int32_t strBonus = 0;

	// Java's STR() is non-const; the port's is const, so the Char& the ring
	// helper takes is a const_cast of the same object (no mutation).
	strBonus += items::rings::RingOfMight::strengthBonus(
		const_cast<Hero&>(*this));

	const spd::Ref<actors::buffs::AdrenalineSurge> adrenaline =
		std::static_pointer_cast<actors::buffs::AdrenalineSurge>(
			buff(kAdrenalineSurge));
	if (adrenaline != nullptr) {
		strBonus += adrenaline->boost();
	}

	if (hasTalent(Talent::STRONGMAN)) {
		// Java: (int)Math.floor(STR * (0.03f + 0.05f*points)). The cast
		// saturates in Java; Math::toInt is the port's saturating conversion.
		strBonus += Math::toInt(Math::floor(
			static_cast<float>(STR_) *
			(0.03f +
			 0.05f * static_cast<float>(pointsInTalent(Talent::STRONGMAN)))));
	}

	return STR_ + strBonus;
}

// ---------------------------------------------------------------------------
// Save (:294-352).
// ---------------------------------------------------------------------------

void Hero::storeInBundle(spd::Bundle& bundle) const {
	Char::storeInBundle(bundle);

	bundle.putEnum(CLASS, HERO_CLASS_NAMES, static_cast<int>(heroClass));
	bundle.putEnum(SUBCLASS, HERO_SUB_CLASS_NAMES, static_cast<int>(subClass));

	// Java: bundle.put(ABILITY, armorAbility); -- Bundle::put writes nothing
	// for a null Bundlable, exactly Java's org.json put(key, null).
	if (armorAbility != nullptr) {
		bundle.putBundlable(ABILITY, armorAbility.get());
	}

	// Java: Talent.storeTalentsInBundle(bundle, this) (:1146-1167). Java's
	// method clamps over-max points back into the hero's map; Bundlable's
	// store is const here, so the mutation is an explicit const_cast, not a
	// dropped side effect (Talent.cpp).
	talent::storeTalentsInBundle(bundle, const_cast<Hero&>(*this));

	bundle.putInt(ATTACK, attackSkill_);
	bundle.putInt(DEFENSE, defenseSkill_);

	bundle.putInt(STRENGTH, STR_);
	// Java (:320-321): the bonus is stored for previewing runs.
	bundle.putInt(STR_BONUS, STR() - STR_);

	bundle.putInt(LEVEL, lvl);
	bundle.putInt(EXPERIENCE, exp);

	bundle.putInt(HTBOOST, HTBoost);

	belongings.storeInBundle(bundle);
}

void Hero::restoreFromBundle(spd::Bundle& bundle) {
	// Java reads these three BEFORE super (:334-337).
	lvl = bundle.getInt(LEVEL);
	exp = bundle.getInt(EXPERIENCE);
	HTBoost = bundle.getInt(HTBOOST);

	Char::restoreFromBundle(bundle);

	heroClass = static_cast<HeroClass>(
		bundle.getEnum(CLASS, HERO_CLASS_NAMES, HERO_CLASS_COUNT));
	subClass = static_cast<HeroSubClass>(
		bundle.getEnum(SUBCLASS, HERO_SUB_CLASS_NAMES, HERO_SUB_CLASS_COUNT));

	// Java: armorAbility = (ArmorAbility)bundle.get(ABILITY); (:335). A real
	// ability object aborts in Bundle::get (the concrete class is unported);
	// a missing/null entry leaves the slot empty, exactly Java.
	if (bundle.contains(ABILITY)) {
		armorAbility = spd::Ref<abilities::ArmorAbility>(
			static_cast<abilities::ArmorAbility*>(bundle.get(ABILITY)));
	}

	// Java: Talent.restoreTalentsFromBundle(bundle, this) (:336).
	talent::restoreTalentsFromBundle(bundle, *this);

	attackSkill_ = bundle.getInt(ATTACK);
	defenseSkill_ = bundle.getInt(DEFENSE);

	STR_ = bundle.getInt(STRENGTH);

	belongings.restoreFromBundle(bundle);
}

// Java: public static void preview(GamesInProgress.Info info, Bundle bundle)
// (:354-365).
void Hero::preview(GamesInProgress::Info& info, spd::Bundle& bundle) {
	info.level = bundle.getInt(LEVEL);
	info.str = bundle.getInt(STRENGTH);
	info.strBonus = bundle.getInt(STR_BONUS);
	info.exp = bundle.getInt(EXPERIENCE);
	// Char.TAG_HP/TAG_HT/TAG_SHLD (Char.java:334-336). The port's Char keeps
	// the first two file-local and never writes SHLD, exactly like Java's
	// storeInBundle, so a missing SHLD reads as 0.
	info.hp = bundle.getInt("HP");
	info.ht = bundle.getInt("HT");
	info.shld = bundle.getInt("SHLD");
	info.heroClass = static_cast<HeroClass>(
		bundle.getEnum(CLASS, HERO_CLASS_NAMES, HERO_CLASS_COUNT));
	info.subClass = static_cast<HeroSubClass>(
		bundle.getEnum(SUBCLASS, HERO_SUB_CLASS_NAMES, HERO_SUB_CLASS_COUNT));
	Belongings::preview(info, bundle);
}

// Port-only reduced overload pinned by tests/hero/test_hero_fatal.cpp
// ("preview"): Java has only the Info overload above, so there is no Info to
// fill here and the loud refusal stays.
void Hero::preview(spd::Bundle& bundle) {
	(void)bundle;
	unportedMethod("Hero::preview(Bundle)",
	               "a GamesInProgress::Info to fill; use "
	               "Hero::preview(GamesInProgress::Info&, Bundle&)");
}

// ---------------------------------------------------------------------------
// Talents (:367-420).
// ---------------------------------------------------------------------------

bool Hero::hasTalent(Talent talent) const {
	return pointsInTalent(talent) > 0;
}

// Java (:371-379): the first tier map that lists the talent wins.
int32_t Hero::pointsInTalent(Talent talent) const {
	for (int32_t i = 0; i < talents.size(); ++i) {
		const spd::LinkedHashMap<Talent, int32_t>& tier = talents.get(i);
		for (const Talent f : tier.keySet()) {
			if (f == talent) return tier.get(f);
		}
	}
	return 0;
}

// Java (:381-389): the Java loop increments the talent in EVERY tier that
// lists it (only one ever does), then runs the upgrade hook.
void Hero::upgradeTalent(Talent talent) {
	for (int32_t i = 0; i < talents.size(); ++i) {
		spd::LinkedHashMap<Talent, int32_t>& tier = talents.get(i);
		for (const Talent f : tier.keySet()) {
			if (f == talent) tier.put(talent, tier.get(talent) + 1);
		}
	}
	talent::onTalentUpgraded(*this, talent);
}

// Java (:391-397).
int32_t Hero::talentPointsSpent(int32_t tier) const {
	int32_t total = 0;
	for (const int32_t i : talents.get(tier - 1).values()) {
		total += i;
	}
	return total;
}

// Java (:399-407).
int32_t Hero::talentPointsAvailable(int32_t tier) const {
	const int32_t* const thresholds = talent::TALENT_TIER_LEVEL_THRESHOLDS;
	if (lvl < (thresholds[tier] - 1) ||
	    (tier == 3 && subClass == HeroSubClass::NONE) ||
	    (tier == 4 && armorAbility == nullptr)) {
		return 0;
	} else if (lvl >= thresholds[tier + 1]) {
		return thresholds[tier + 1] - thresholds[tier] -
		       talentPointsSpent(tier) + bonusTalentPoints(tier);
	} else {
		return 1 + lvl - thresholds[tier] - talentPointsSpent(tier) +
		       bonusTalentPoints(tier);
	}
}

// Java (:409-419): +2 for a tier the Divine Inspiration tracker boosts.
int32_t Hero::bonusTalentPoints(int32_t tier) const {
	const int32_t* const thresholds = talent::TALENT_TIER_LEVEL_THRESHOLDS;
	if (lvl < (thresholds[tier] - 1) ||
	    (tier == 3 && subClass == HeroSubClass::NONE) ||
	    (tier == 4 && armorAbility == nullptr)) {
		return 0;
	}
	const spd::Ref<
		items::potions::exotic::PotionOfDivineInspiration::
			DivineInspirationTracker>
		tracker = std::static_pointer_cast<
			items::potions::exotic::PotionOfDivineInspiration::
				DivineInspirationTracker>(
			buff("com.shatteredpixel.shatteredpixeldungeon.items.potions."
			     "exotic.PotionOfDivineInspiration$DivineInspirationTracker"));
	if (tracker != nullptr && tracker->isBoosted(tier)) {
		return 2;
	}
	return 0;
}

// ---------------------------------------------------------------------------
// Identity (:422-424).
// ---------------------------------------------------------------------------

spd::String Hero::className() const {
	// Java: subClass == null || subClass == NONE ? heroClass.title() :
	// subClass.title(). A C++ enum cannot be null; NONE is the rest.
	if (subClass == HeroSubClass::NONE) {
		return heroClassTitle(heroClass);
	}
	return heroSubClassTitle(subClass);
}

// ---------------------------------------------------------------------------
// Time (:822-842). Public shadows of Char's protected members, exactly like
// the Java overrides.
// ---------------------------------------------------------------------------

void Hero::spend(float time) {
	Char::spend(time);
}

void Hero::spendConstant(float time) {
	Char::spendConstant(time);
}

void Hero::spendAndNextConstant(float time) {
	busy();
	spendConstant(time);
	next();
}

void Hero::spendAndNext(float time) {
	busy();
	spend(time);
	next();
}

// ---------------------------------------------------------------------------
// The turn (:844-1041).
// ---------------------------------------------------------------------------

void Hero::busy() {
	ready_ = false;
}

void Hero::next() {
	// Java: @Override public void next() { if (isAlive()) super.next(); }
	// SHADOW: Actor::next() is not virtual, so calls through Actor* skip this
	// guard (see Hero.h).
	if (isAlive()) {
		Actor::next();
	}
}

bool Hero::isAlive() const {
	// Java (:2328-2338): a Berserk buff can keep a 0-HP hero alive. The
	// cached reference is Java's `berserk` field, kept even after the buff
	// detaches until HP rises above 0 again (mutable only because isAlive is
	// const in the port; Java's field is plain).
	if (HP <= 0) {
		if (berserk_ == nullptr) {
			berserk_ = std::static_pointer_cast<actors::buffs::Berserk>(
				buff(kBerserk));
		}
		return berserk_ != nullptr && berserk_->berserking();
	}
	berserk_ = nullptr;
	return Char::isAlive();
}

void Hero::interrupt() {
	if (isAlive() && curAction != nullptr &&
	    ((curAction->type() == HeroAction::Type::MOVE &&
	      static_cast<HeroAction::Move*>(curAction.get())->dst != pos) ||
	     curAction->type() == HeroAction::Type::LVL_TRANSITION)) {
		lastAction = curAction;
	}
	curAction = nullptr;
	// Java: GameScene.resetKeyHold(); -- UI input only, no headless state.
	resting = false;
}

void Hero::resume() {
	curAction = lastAction;
	lastAction = nullptr;
	damageInterrupt = false;
	next();
}

// Java: private void ready() (:948-994).
void Hero::ready() {
	// Java: if (sprite.looping()) sprite.idle(); -- the headless world has no
	// sprite (Java would NPE there).
	if (sprite != nullptr && sprite->looping()) {
		sprite->idle();
	}
	curAction = nullptr;
	damageInterrupt = true;
	waitOrPickup = false;
	ready_ = true;
	canSelfTrample_ = true;

	// Java: AttackIndicator.updateState(); GameScene.ready(); -- UI-only,
	// no headless state.
	//
	// Java (:961-993): the VaultLevel injury warning. VaultLevel,
	// SPDSettings and Statistics are ported, but the warning itself is a
	// WndOptions/ImpSprite window shown through ShatteredPixelDungeon's
	// render thread -- a UI seam. Wiring only the settings/statistics side
	// effects would count the warning without ever showing it, so the whole
	// branch stays documented here instead of half-ported.
}

bool Hero::act() {
	levels::Level& level = requireLevel();

	// Java: fieldOfView = Dungeon.level.heroFOV; (:848)
	fieldOfView = level.heroFOV;

	const spd::Ref<abilities::warrior::EndureTracker> endure =
		std::static_pointer_cast<abilities::warrior::EndureTracker>(
			buff(kEndureTracker));
	if (endure != nullptr) {
		endure->endEnduring();
	}

	if (!ready_) {
		// Java: a full observe unless resting with neither MindVision nor
		// Awareness.
		if (!resting || buff(kMindVision) != nullptr ||
		    buff(kAwareness) != nullptr) {
			Dungeon::observe();
		} else {
			level.updateFieldOfView(*this, fieldOfView);
			// Java's fieldOfView IS Dungeon.level.heroFOV (one array); the
			// port's BoolArray is a value, so the write-back restores the
			// aliasing for every later reader of heroFOV.
			level.heroFOV = fieldOfView;
		}
	}

	checkVisibleMobs();

	const spd::Ref<items::artifacts::TalismanOfForesight::Foresight>
		talismanForesight =
			std::static_pointer_cast<
				items::artifacts::TalismanOfForesight::Foresight>(
				buff(kTalismanForesight));
	if (talismanForesight != nullptr) {
		talismanForesight->checkAwareness();
	}

	// Java: BuffIndicator.refreshHero(); BuffIndicator.refreshBoss(); --
	// rendering-only, no headless state.

	if (paralysed > 0) {
		curAction = nullptr;
		spendAndNext(Actor::TICK);
		return false;
	}

	bool actResult;
	if (curAction == nullptr) {
		if (resting) {
			spendConstant(TIME_TO_REST);
			next();
		} else {
			ready();
		}

		// Java (:889-896): process search buffs when the level just loaded.
		if (Actor::now() == 0.0f) {
			if (buff(kForesight) != nullptr) {
				search(false);
			} else if (buff(kTalismanForesight) != nullptr) {
				// Re-queried like Java: checkAwareness() above may have
				// detached the buff.
				std::static_pointer_cast<
					items::artifacts::TalismanOfForesight::Foresight>(
					buff(kTalismanForesight))
					->checkAwareness();
			}
		}

		actResult = false;
	} else {
		resting = false;
		ready_ = false;

		switch (curAction->type()) {
		case HeroAction::Type::MOVE:
			actResult =
				actMove(*static_cast<HeroAction::Move*>(curAction.get()));
			break;
		case HeroAction::Type::INTERACT:
			actResult = actInteract(
				*static_cast<HeroAction::Interact*>(curAction.get()));
			break;
		case HeroAction::Type::BUY:
			actResult =
				actBuy(*static_cast<HeroAction::Buy*>(curAction.get()));
			break;
		case HeroAction::Type::PICKUP:
			actResult = actPickUp(
				*static_cast<HeroAction::PickUp*>(curAction.get()));
			break;
		case HeroAction::Type::OPEN_CHEST:
			actResult = actOpenChest(
				*static_cast<HeroAction::OpenChest*>(curAction.get()));
			break;
		case HeroAction::Type::UNLOCK:
			actResult =
				actUnlock(*static_cast<HeroAction::Unlock*>(curAction.get()));
			break;
		case HeroAction::Type::MINE:
			actResult =
				actMine(*static_cast<HeroAction::Mine*>(curAction.get()));
			break;
		case HeroAction::Type::LVL_TRANSITION:
			actResult = actTransition(
				*static_cast<HeroAction::LvlTransition*>(curAction.get()));
			break;
		case HeroAction::Type::ATTACK:
			actResult = actAttack(
				*static_cast<HeroAction::Attack*>(curAction.get()));
			break;
		case HeroAction::Type::ALCHEMY:
			actResult = actAlchemy(
				*static_cast<HeroAction::Alchemy*>(curAction.get()));
			break;
		default:
			// Java's trailing `else actResult = false;`
			actResult = false;
			break;
		}
	}

	return actResult;
}

// Java: public Char attackTarget() (:1512-1514).
Char* Hero::attackTarget() {
	return attackTarget_;
}

// Java: private boolean actMove(HeroAction.Move action) (:1025-1041).
bool Hero::actMove(HeroAction::Move& action) {
	if (getCloser(action.dst)) {
		canSelfTrample_ = false;
		return true;
	} else if (pos == action.dst && canSelfTrample()) {
		// Hero moves in place if there is grass to trample.
		canSelfTrample_ = false;
		requireLevel().pressCell(pos);
		spendAndNext(1.0f / speed());
		return false;
	} else {
		ready();
		return false;
	}
}

// Java: public boolean canSelfTrample() (:1015-1023).
bool Hero::canSelfTrample() {
	if (!canSelfTrample_ || rooted || flying) return false;
	levels::Level& level = requireLevel();
	return level.map[static_cast<size_t>(pos)] == levels::Terrain::HIGH_GRASS ||
	       (heroClass != HeroClass::HUNTRESS &&
	        level.map[static_cast<size_t>(pos)] ==
	            levels::Terrain::FURROWED_GRASS) ||
	       level.plants.get(pos) != nullptr;
}

// Java: private boolean getCloser(final int target) (:1819-1930).
//
// Ported: the path/adjacency decisions, the pit/Levitation branch
// (detachesWithinDelay is real), Chasm, GreaterHaste, Momentum and the move.
// The sprite branch is a guarded seam and search() is the normal virtual call;
// walkingToVisibleTrapInFog is set by handle().
bool Hero::getCloser(int32_t target) {
	levels::Level& level = requireLevel();

	if (target == pos) return false;

	if (rooted) {
		scenes::PixelScene::shake(1.0f, 1.0f);
		return false;
	}

	int32_t step = -1;

	if (level.adjacent(pos, target)) {
		path.clear();  // Java: path = null (empty is the port's null)

		if (Actor::findChar(target) == nullptr) {
			if (target < 0 || target >= level.length()) {
				// Java indexes passable[target] unchecked.
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"Hero::getCloser(): target %d is outside the level",
					target);
			}
			if (level.passable[static_cast<size_t>(target)] ||
			    level.avoid[static_cast<size_t>(target)]) {
				step = target;
			}
			if (walkingToVisibleTrapInFog &&
			    level.traps.get(target) != nullptr) {
				const spd::Ref<levels::traps::Trap> trap =
					level.traps.get(target);
				if (trap->visible && trap->active) {
					return false;
				}
			}
		}
	} else {
		bool newPath = false;
		if (path.isEmpty() || !level.adjacent(pos, path.getFirst())) {
			newPath = true;
		} else if (path.getLast() != target) {
			newPath = true;
		} else {
			const int32_t first = path.get(0);
			if (first < 0 || first >= level.length()) {
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"Hero::getCloser(): path cell %d is outside the level",
					first);
			}
			if (!level.passable[static_cast<size_t>(first)] ||
			    Actor::findChar(first) != nullptr) {
				newPath = true;
			}
		}

		if (newPath) {
			const int32_t len = level.length();
			const utils::BoolArray& p = level.passable;
			const utils::BoolArray& v = level.visited;
			const utils::BoolArray& m = level.mapped;
			utils::BoolArray passable(static_cast<size_t>(len), 0);
			for (int32_t i = 0; i < len; i++) {
				passable[static_cast<size_t>(i)] =
					p[static_cast<size_t>(i)] &&
					(v[static_cast<size_t>(i)] ||
					 m[static_cast<size_t>(i)]);
			}

			const std::optional<utils::PathFinder::Path> newpath =
				Dungeon::findPath(*this, target, passable, fieldOfView,
				                  true);
			if (newpath.has_value() && !path.isEmpty() &&
			    newpath->size() > 2 * path.size()) {
				path.clear();  // Java: path = null
			} else {
				path = newpath.value_or(utils::PathFinder::Path());
			}
		}

		if (path.isEmpty()) return false;  // Java: if (path == null)
		step = path.removeFirst();
	}

	if (step != -1) {
		float delay = 1.0f;

		const spd::Ref<actors::buffs::GreaterHaste> greaterHaste =
			std::static_pointer_cast<actors::buffs::GreaterHaste>(
				buff(kGreaterHaste));
		if (greaterHaste != nullptr) {
			delay = 0.0f;
		}

		if (level.pit[static_cast<size_t>(step)] &&
		    !level.solid[static_cast<size_t>(step)]) {
			// Java (:1893): the pit branch runs if the hero is not flying, or
			// if Levitation is about to run out within this move's delay.
			const spd::Ref<actors::buffs::Levitation> levitation =
				std::static_pointer_cast<actors::buffs::Levitation>(
					buff(kLevitation));
			const bool fall =
				!flying ||
				(levitation != nullptr &&
				 levitation->detachesWithinDelay(delay / speed()));
			if (fall) {
				if (!levels::features::Chasm::jumpConfirmed) {
					levels::features::Chasm::heroJump(
						std::static_pointer_cast<Hero>(refOf(*this)));
					interrupt();
				} else {
					flying = false;
					remove(buff(kLevitation));  // Java: remove(...)
					levels::features::Chasm::heroFall(target);
				}
				canSelfTrample_ = false;
				return false;
			}
		}

		if (greaterHaste != nullptr) {
			greaterHaste->spendMove();
		}

		if (subClass == HeroSubClass::FREERUNNER) {
			buffs::Buff::affect<actors::buffs::Momentum>(
				refOf(*this), kMomentum)
				->gainStack();
		}

		const int32_t oldPos = pos;
		move(step);
		// Java: sprite.move(oldPos, pos);
		if (sprite != nullptr) {
			sprite->move(oldPos, pos);
		}

		spend(delay / speed());

		search(false);

		return true;
	}

	return false;
}

// Java: public boolean handle( int cell ) (:1932-2020). The selected cell
// becomes the queued HeroAction; the getCloser()/actMove() machinery above
// then executes it on the hero's next turn.
bool Hero::handle(int32_t cell) {
	if (cell == -1) {
		return false;
	}

	levels::Level& level = requireLevel();
	if (cell < 0 || cell >= level.length()) {
		// Java indexes Dungeon.level arrays unchecked (AIOOBE).
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Hero::handle(): cell %d is outside the %d-cell level", cell,
			level.length());
	}
	const size_t at = static_cast<size_t>(cell);

	if (fieldOfView.empty() ||
	    fieldOfView.size() != static_cast<size_t>(level.length())) {
		// Java: fieldOfView = new boolean[Dungeon.level.length()];
		//       Dungeon.level.updateFieldOfView( this, fieldOfView );
		// SEAM(Wave 38 D): Level::updateFieldOfView refuses for the hero
		// (Level.cpp:1718-1723), so refresh through Dungeon::observe(), which
		// mirrors the base sight cast, and alias the level's array -- the
		// same write-back Hero::act does.
		Dungeon::observe();
		fieldOfView = level.heroFOV;
	}

	// Java: if (!visited && !mapped && trap != null && trap.visible
	//           && trap.active) walkingToVisibleTrapInFog = true;
	const spd::Ref<levels::traps::Trap> trap = level.traps.get(cell);
	walkingToVisibleTrapInFog =
		level.visited[at] == 0 && level.mapped[at] == 0 && trap != nullptr &&
		trap->visible && trap->active;

	// Java: Char ch = Actor.findChar( cell ); Heap heap = ...
	Char* const ch = Actor::findChar(cell);
	const spd::Ref<items::Heap> heap = level.heaps.get(cell);

	if (level.map[at] == levels::Terrain::ALCHEMY && cell != pos) {
		curAction = spd::makeRef<HeroAction::Alchemy>(cell);
		return true;
	}

	// Java: ch instanceof Mob. -fno-rtti: membership in the level's mob set is
	// the identity test (the same technique CellSelector::onClick uses).
	mobs::Mob* mob = nullptr;
	for (const spd::Ref<mobs::Mob>& m : level.mobs) {
		if (m.get() == ch) {
			mob = m.get();
			break;
		}
	}

	if (mob != nullptr &&
	    (fieldOfView[at] != 0 ||
	     Char::hasProp(ch, Char::Property::OBJECT))) {
		if (mob->heroShouldInteract()) {
			curAction = spd::makeRef<HeroAction::Interact>(ch);
		} else {
			curAction = spd::makeRef<HeroAction::Attack>(ch);
		}
	} else if (std::strcmp(level.javaClassName(), kMiningLevel) == 0 &&
	           belongings.getItem(kPickaxe) != nullptr &&
	           (level.map[at] == levels::Terrain::WALL ||
	            level.map[at] == levels::Terrain::WALL_DECO ||
	            level.map[at] == levels::Terrain::MINE_CRYSTAL ||
	            level.map[at] == levels::Terrain::MINE_BOULDER)) {
		curAction = spd::makeRef<HeroAction::Mine>(cell);
	} else if (heap != nullptr &&
	           // moving to an item doesn't auto-pickup when enemies are near...
	           (visibleEnemies_.isEmpty() || cell == pos ||
	            // ...but only for standard heaps. Chests and similar open as
	            // normal.
	            (heap->type != items::Heap::Type::HEAP &&
	             heap->type != items::Heap::Type::FOR_SALE))) {
		switch (heap->type) {
		case items::Heap::Type::HEAP:
			curAction = spd::makeRef<HeroAction::PickUp>(cell);
			break;
		case items::Heap::Type::FOR_SALE:
			if (heap->size() == 1 && heap->peek()->value() > 0) {
				curAction = spd::makeRef<HeroAction::Buy>(cell);
			} else {
				curAction = spd::makeRef<HeroAction::PickUp>(cell);
			}
			break;
		default:
			curAction = spd::makeRef<HeroAction::OpenChest>(cell);
			break;
		}
	} else if (level.map[at] == levels::Terrain::LOCKED_DOOR ||
	           level.map[at] == levels::Terrain::HERO_LKD_DR ||
	           level.map[at] == levels::Terrain::CRYSTAL_DOOR ||
	           level.map[at] == levels::Terrain::LOCKED_EXIT) {
		curAction = spd::makeRef<HeroAction::Unlock>(cell);
	} else {
		const spd::Ref<levels::features::LevelTransition> transition =
			level.getTransition(cell);
		if (transition != nullptr &&
		    // moving to a transition doesn't automatically trigger it when
		    // enemies are near
		    (visibleEnemies_.isEmpty() || cell == pos) && !level.locked &&
		    !level.plants.containsKey(cell) &&
		    (Dungeon::depth < 26 ||
		     transition->type ==
		         levels::features::LevelTransition::Type::
		             REGULAR_ENTRANCE)) {
			curAction = spd::makeRef<HeroAction::LvlTransition>(cell);
		} else {
			curAction = spd::makeRef<HeroAction::Move>(cell);
			lastAction = nullptr;
		}
	}

	return true;
}

// ---------------------------------------------------------------------------
// The remaining curAction handlers (:1043-1467): each body is ported where
// its headless semantics are representable; every unported tail names its
// exact seam at the call site.
// ---------------------------------------------------------------------------

// Java: private boolean actInteract(HeroAction.Interact action) (:1043-1065).
//
// PORTED: the alive/canInteract gate, sprite.turnTo(pos, ch.pos), the
// interaction itself (Char::interact swaps or ally-warps) and the walk-toward
// branch, including the OBJECT property exception to the field-of-view test.
// NPC dialogue lives in NPC::interact, which names its own unported window.
bool Hero::actInteract(HeroAction::Interact& action) {
	Char* const ch = action.ch;
	if (ch == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Hero::actInteract(): action.ch is null (Java NPEs at "
			"ch.isAlive, Hero.java:1047)");
	}

	if (ch->isAlive() && ch->canInteract(this)) {
		ready();
		if (sprite != nullptr) {
			sprite->turnTo(pos, ch->pos);
		}
		return ch->interact(this);
	}

	if ((fovAt(ch->pos) || Char::hasProp(ch, Char::Property::OBJECT)) &&
	    getCloser(ch->pos)) {
		return true;
	}
	ready();
	return false;
}

bool Hero::actBuy(HeroAction::Buy& action) {
	const int32_t dst = action.dst;
	if (pos == dst) {
		ready();

		const spd::Ref<items::Heap> heap = requireLevel().heaps.get(dst);
		if (heap != nullptr && heap->type == items::Heap::Type::FOR_SALE &&
		    heap->size() == 1) {
			// Java: Game.runOnRenderThread(() -> GameScene.show(
			//           new WndTradeItem(heap, false)));
			// The port is single-threaded and runs it directly; with no
			// live scene there is nothing to show.
			if (scenes::GameScene::scene != nullptr) {
				scenes::GameScene::show(
					spd::makeRef<windows::WndTradeItem>(*heap));
			}
		}
		return false;
	} else if (getCloser(dst)) {
		return true;
	} else {
		ready();
		return false;
	}
}

bool Hero::actPickUp(HeroAction::PickUp& action) {
	levels::Level& level = requireLevel();
	const int32_t dst = action.dst;
	if (pos == dst) {
		const spd::Ref<items::Heap> heap = level.heaps.get(pos);
		if (heap != nullptr) {
			const spd::Ref<items::Item> item = heap->peek();
			if (item->doPickUp(this)) {
				heap->pickUp();
				// Java's GLog block (important/unimportant pickups) is UI.
				curAction = nullptr;
			} else {
				if (waitOrPickup) {
					spendAndNextConstant(TIME_TO_REST);
				}

				// allow the hero to move between levels even if they can't
				// collect the item
				if (level.getTransition(pos) != nullptr) {
					// Java: throwItems(). Char's body is ported; its final
					// drop still refuses while Level::drop is the level
					// batch's loud stub.
					throwItems();
				} else if (heap->sprite != nullptr) {
					// Java: heap.sprite.drop().
					heap->sprite->drop();
				}

				// Java: GLog.newLine(); GLog.n(you_cant_have) -- UI.
				ready();
			}
		} else {
			ready();
		}

		return false;
	} else if (getCloser(dst)) {
		return true;
	} else {
		ready();
		return false;
	}
}

bool Hero::actOpenChest(HeroAction::OpenChest& action) {
	levels::Level& level = requireLevel();
	const int32_t dst = action.dst;
	if (level.adjacent(pos, dst) || pos == dst) {
		path.clear();

		const spd::Ref<items::Heap> heap = level.heaps.get(dst);
		if (heap != nullptr && heap->type != items::Heap::Type::HEAP &&
		    heap->type != items::Heap::Type::FOR_SALE) {
			bool noKey = false;
			if (heap->type == items::Heap::Type::LOCKED_CHEST) {
				noKey = Dungeon::branch != 0 ||
				        journal::Notes::keyCount(
				            items::keys::GoldenKey(Dungeon::depth)) < 1;
			} else if (heap->type == items::Heap::Type::CRYSTAL_CHEST) {
				noKey = Dungeon::branch != 0 ||
				        journal::Notes::keyCount(
				            items::keys::CrystalKey(Dungeon::depth)) < 1;
			}

			if (noKey) {
				// Java: GLog.w(Messages.get(this, "locked_chest")).
				ready();
				return false;
			}

			switch (heap->type) {
			case items::Heap::Type::TOMB:
				// Java: Sample TOMB; PixelScene.shake(1, 0.5f).
				watabou::noosa::Sample::instance().play(
					Assets::Sounds::TOMB);
				scenes::PixelScene::shake(1.0f, 0.5f);
				break;
			case items::Heap::Type::SKELETON:
			case items::Heap::Type::REMAINS:
				break;
			default:
				// Java: Sample UNLOCK.
				watabou::noosa::Sample::instance().play(
					Assets::Sounds::UNLOCK);
				break;
			}

			if (sprite != nullptr) {
				// Java: sprite.operate(dst).
				sprite->operate(dst);
			} else {
				// No sprite: the operate animation that would fire
				// onOperateComplete cannot run, so run it directly (the
				// actAttack convention).
				onOperateComplete();
			}
		} else {
			ready();
		}

		return false;
	} else if (getCloser(dst)) {
		return true;
	} else {
		ready();
		return false;
	}
}

bool Hero::actUnlock(HeroAction::Unlock& action) {
	levels::Level& level = requireLevel();
	const int32_t doorCell = action.dst;
	if (level.adjacent(pos, doorCell)) {
		path.clear();

		bool hasKey = false;
		const int32_t door = level.map[static_cast<size_t>(doorCell)];

		if (Dungeon::branch != 0) {
			// keys currently do not apply to sub-floors
			hasKey = false;
		} else if (door == levels::Terrain::LOCKED_DOOR &&
		           journal::Notes::keyCount(
		               items::keys::IronKey(Dungeon::depth)) > 0) {
			hasKey = true;
		} else if (door == levels::Terrain::HERO_LKD_DR) {
			const spd::Ref<items::Item> skele =
				belongings.getItem(
					"com.shatteredpixel.shatteredpixeldungeon.items."
					"artifacts.SkeletonKey");
			if (skele != nullptr && !skele->cursed) {
				// Java: GLog.i(SkeletonKey "locked_with_key") -- GLog
				// unported.
				ready();
				return false;
			} else {
				hasKey = true;
			}
		} else if (door == levels::Terrain::CRYSTAL_DOOR &&
		           journal::Notes::keyCount(
		               items::keys::CrystalKey(Dungeon::depth)) > 0) {
			hasKey = true;
		} else if (door == levels::Terrain::LOCKED_EXIT &&
		           journal::Notes::keyCount(
		               items::keys::WornKey(Dungeon::depth)) > 0) {
			hasKey = true;
		}

		if (hasKey) {
			if (sprite != nullptr) {
				// Java: sprite.operate(doorCell); Sample UNLOCK.
				sprite->operate(doorCell);
			} else {
				// No sprite: run the operate callback directly.
				onOperateComplete();
			}
			watabou::noosa::Sample::instance().play(Assets::Sounds::UNLOCK);
		} else {
			// Java: GLog.w(locked_door).
			ready();
		}

		return false;
	} else if (getCloser(doorCell)) {
		return true;
	} else {
		ready();
		return false;
	}
}

// Java: private boolean actMine(HeroAction.Mine action) (:1323-1438).
//
// PORTED: the adjacency/terrain gate, the sprite.attack callback body (gold,
// wall, crystal and boulder mining, discovery, map refresh, crystal-adjacent
// shatter, turn spend) run directly when there is no sprite. The swing's
// animation callback is Java's anonymous Callback, so a real sprite defers the
// body exactly like Java. PixelScene.shake and the emitters are wired (a null
// emitter is the headless world).
// The gold branch calls the real ported Item::doPickUp(Hero) (Wave 54).
bool Hero::actMine(HeroAction::Mine& action) {
	levels::Level& level = requireLevel();
	const int32_t dst = action.dst;

	if (!level.adjacent(pos, dst)) {
		if (getCloser(dst)) {
			return true;
		}
		ready();
		return false;
	}

	path.clear();  // Java: path = null

	if (dst < 0 || static_cast<size_t>(dst) >= level.map.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Hero::actMine(): cell %d is outside the level map "
			"(Hero.java:1326)",
			dst);
	}
	const int32_t terrain = level.map[static_cast<size_t>(dst)];
	if ((terrain == levels::Terrain::WALL ||
	     terrain == levels::Terrain::WALL_DECO ||
	     terrain == levels::Terrain::MINE_CRYSTAL ||
	     terrain == levels::Terrain::MINE_BOULDER) &&
	    level.insideMap(dst)) {
		// Java's anonymous Callback body for sprite.attack(dst, callback).
		const auto mineBody = [this, dst]() {
			levels::Level& lvl = requireLevel();

			bool crystalAdjacent = false;
			for (const int32_t i : utils::PathFinder::NEIGHBOURS8) {
				const int32_t cell = dst + i;
				if (cell < 0 ||
				    static_cast<size_t>(cell) >= lvl.map.size()) {
					continue;
				}
				if (lvl.map[static_cast<size_t>(cell)] ==
				    levels::Terrain::MINE_CRYSTAL) {
					crystalAdjacent = true;
					break;
				}
			}

			const int32_t t = lvl.map[static_cast<size_t>(dst)];
			// 1 hunger spent total for gold/crystal/boulder, 4 for a wall.
			if (t == levels::Terrain::WALL_DECO) {
				const spd::Ref<items::quest::DarkGold> gold =
					spd::makeRef<items::quest::DarkGold>();
				if (gold->doPickUp(Dungeon::hero.get())) {
					const spd::Ref<items::Item> existing = Dungeon::hero
						->belongings.getItem(kDarkGold);
					if (existing != nullptr &&
					    existing->isInstanceOf(kDarkGold) &&
					    existing->quantity() % 5 == 0) {
						if (existing->quantity() >= 40) {
							spd::game::com::shatteredpixel::
								shatteredpixeldungeon::utils::GLog::
									p(messages::Messages::get(
										items::quest::DarkGold::
											staticMessageClass(),
										"you_now_have",
										existing->quantity()));
						} else {
							spd::game::com::shatteredpixel::
								shatteredpixeldungeon::utils::GLog::
									i(messages::Messages::get(
										items::quest::DarkGold::
											staticMessageClass(),
										"you_now_have",
										existing->quantity()));
						}
					}
					// picking up the gold doesn't spend a turn here
					spend(-Actor::TICK);
				} else {
					const spd::Ref<items::Heap> heap =
						lvl.drop(gold, pos);
					if (heap->sprite != nullptr) {
						heap->sprite->drop();
					}
				}
				scenes::PixelScene::shake(0.5f, 0.5f);
				auto* const center = effects::CellEmitter::center(dst);
				if (center != nullptr) {
					center->burst(
						effects::Speck::factory(effects::Speck::STAR), 7);
				}
				watabou::noosa::Sample::instance().play(
					Assets::Sounds::EVOKE);
				levels::Level::set(dst, levels::Terrain::EMPTY_DECO);
				// mining gold doesn't break crystals
				crystalAdjacent = false;
			} else if (t == levels::Terrain::WALL) {
				const spd::Ref<actors::buffs::Hunger> hunger =
					std::static_pointer_cast<actors::buffs::Hunger>(
						buff(kHunger));
				if (hunger == nullptr) {
					spd::throwJavaException(
						"NullPointerException",
						"Hero::actMine(): Hunger is not attached (Java "
						"NPEs at buff(Hunger.class), Hero.java:1369)");
				}
				hunger->affectHunger(-3.0f);
				scenes::PixelScene::shake(0.5f, 0.5f);
				auto* const emitter = effects::CellEmitter::get(dst);
				if (emitter != nullptr) {
					emitter->burst(
						effects::Speck::factory(effects::Speck::ROCK), 2);
				}
				watabou::noosa::Sample::instance().play(
					Assets::Sounds::MINE);
				levels::Level::set(dst, levels::Terrain::EMPTY_DECO);
			} else if (t == levels::Terrain::MINE_CRYSTAL) {
				effects::Splash::at(dst, 0xFFFFFF, 5);
				watabou::noosa::Sample::instance().play(
					Assets::Sounds::SHATTER);
				levels::Level::set(dst, levels::Terrain::EMPTY);
			} else if (t == levels::Terrain::MINE_BOULDER) {
				effects::Splash::at(dst, 0x555555, 5);
				watabou::noosa::Sample::instance().play(
					Assets::Sounds::MINE, 0.6f);
				levels::Level::set(dst, levels::Terrain::EMPTY_DECO);
			}

			for (const int32_t i : utils::PathFinder::NEIGHBOURS9) {
				const int32_t cell = dst + i;
				if (cell < 0 ||
				    static_cast<size_t>(cell) >=
				        lvl.discoverable.size()) {
					spd::throwJavaException(
						"ArrayIndexOutOfBoundsException",
						"Hero::actMine(): cell %d is outside "
						"discoverable (Hero.java:1389)",
						cell);
				}
				lvl.discoverable[static_cast<size_t>(cell)] = 1;
			}
			for (const int32_t i : utils::PathFinder::NEIGHBOURS9) {
				scenes::GameScene::updateMap(dst + i);
			}

			if (crystalAdjacent) {
				// Java defers this through a Delayer(0.2f) on sprite.parent;
				// the delay is animation-only, so the port runs it inline.
				bool broke = false;
				for (const int32_t i : utils::PathFinder::NEIGHBOURS8) {
					const int32_t cell = dst + i;
					if (cell < 0 ||
					    static_cast<size_t>(cell) >= lvl.map.size()) {
						continue;
					}
					if (lvl.map[static_cast<size_t>(cell)] ==
					    levels::Terrain::MINE_CRYSTAL) {
						effects::Splash::at(cell, 0xFFFFFF, 5);
						levels::Level::set(cell,
						                   levels::Terrain::EMPTY);
						broke = true;
					}
				}
				if (broke) {
					watabou::noosa::Sample::instance().play(
						Assets::Sounds::SHATTER);
				}
				for (const int32_t i : utils::PathFinder::NEIGHBOURS9) {
					scenes::GameScene::updateMap(dst + i);
				}
				spendAndNext(Actor::TICK);
				ready();
			} else {
				spendAndNext(Actor::TICK);
				ready();
			}

			Dungeon::observe();
		};

		if (sprite != nullptr) {
			sprite->attack(
				dst, spd::makeRef<FunctionCallback>(std::function<void()>(
				         mineBody)));
		} else {
			// No sprite: the animation that would fire the callback cannot
			// run, so run its body directly.
			mineBody();
		}
	} else {
		ready();
	}
	return false;
}

bool Hero::actTransition(HeroAction::LvlTransition& action) {
	levels::Level& level = requireLevel();
	const spd::Ref<levels::features::LevelTransition> transition =
		level.getTransition(action.dst);

	if (rooted) {
		scenes::PixelScene::shake(1.0f, 1.0f);
		ready();
		return false;
	} else if (!level.locked && transition != nullptr &&
	           transition->inside(pos)) {
		if (level.activateTransition(
				std::static_pointer_cast<Hero>(refOf(*this)), transition)) {
			curAction = nullptr;
		} else {
			ready();
		}
		return false;
	} else if (getCloser(action.dst)) {
		return true;
	} else {
		ready();
		return false;
	}
}

bool Hero::actAttack(HeroAction::Attack& action) {
	attackTarget_ = action.target;

	if (attackTarget_ == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Hero::actAttack(): target is null (Java NPEs at isCharmedBy, "
			"Hero.java:1473)");
	}

	if (isCharmedBy(*attackTarget_)) {
		// Java: GLog.w(Messages.get(Charm.class, "cant_attack")).
		ready();
		return false;
	}

	if (attackTarget_->isAlive() && canAttack(attackTarget_) &&
	    attackTarget_->invisible == 0) {
		if (heroClass != HeroClass::DUELIST &&
		    hasTalent(Talent::AGGRESSIVE_BARRIER) &&
		    buff("com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
		         "AggressiveBarrierCooldown") == nullptr &&
		    (static_cast<float>(HP) / static_cast<float>(HT)) <= 0.5f) {
			const int32_t shieldAmt =
				1 + 2 * pointsInTalent(Talent::AGGRESSIVE_BARRIER);
			buffs::Buff::affect<actors::buffs::Barrier>(
				refOf(*this),
				"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
				"Barrier")
				->setShield(shieldAmt);
			// Java: sprite.showStatusWithIcon(POSITIVE, shieldAmt,
			// FloatingText.SHIELDING).
			if (sprite != nullptr) {
				sprite->showStatusWithIcon(
					sprites::CharSprite::POSITIVE,
					spd::String(std::to_string(shieldAmt)),
					effects::FloatingText::SHIELDING);
			}
			buffs::Buff::affect<talent::AggressiveBarrierCooldown>(
				refOf(*this),
				"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
				"AggressiveBarrierCooldown",
				50.0f);
		}
		// Java: sprite.attack(attackTarget.pos); the strike itself runs from
		// the animation's onComplete -> Hero::onAttackComplete(). Headless
		// there is no sprite, so that callback runs directly.
		if (sprite != nullptr) {
			sprite->attack(attackTarget_->pos);
		} else {
			onAttackComplete();
		}
		return false;
	} else {
		if (fovAt(attackTarget_->pos) && getCloser(attackTarget_->pos)) {
			attackTarget_ = nullptr;
			return true;
		} else {
			ready();
			attackTarget_ = nullptr;
			return false;
		}
	}
}

// Java: private boolean actAlchemy(HeroAction.Alchemy action) (:1095-1119).
// The distance gate, the distance check, the cursed-toolkit gate, the
// getCloser branch and the AlchemyScene switch are ported.
bool Hero::actAlchemy(HeroAction::Alchemy& action) {
	const int32_t dst = action.dst;
	levels::Level& level = requireLevel();

	if (level.distance(dst, pos) <= 1) {
		ready();

		const spd::Ref<items::artifacts::AlchemistsToolkit::kitEnergy> kit =
			std::static_pointer_cast<
				items::artifacts::AlchemistsToolkit::kitEnergy>(
				buff(kAlchemistsToolkitKitEnergy));
		if (kit != nullptr) {
			if (kit->isCursed()) {
				spd_utils::GLog::w(messages::Messages::get(
					items::artifacts::AlchemistsToolkit::staticMessageClass(),
					"cursed"));
				return false;
			}
		}

		scenes::AlchemyScene::clearToolkit();
		watabou::noosa::Game::switchScene(scenes::AlchemyScene::createScene);
		return false;
	} else if (getCloser(dst)) {
		return true;
	}

	ready();
	return false;
}

// ---------------------------------------------------------------------------
// Visible enemies (:1726-1815).
// ---------------------------------------------------------------------------

int32_t Hero::visibleEnemies() const {
	return visibleEnemies_.size();
}

spd::Ref<mobs::Mob> Hero::visibleEnemy(int32_t index) const {
	const int32_t n = visibleEnemies_.size();
	if (n == 0) {
		// Java: index % 0 -> ArithmeticException.
		spd::throwJavaException("ArithmeticException",
		                        "Hero::visibleEnemy(): no visible enemies");
	}
	const int32_t i = index % n;
	if (i < 0 || i >= n) {
		spd::throwJavaException("IndexOutOfBoundsException",
		                        "Hero::visibleEnemy(%d), size %d", index, n);
	}
	return visibleEnemies_.get(i);
}

spd::ArrayList<spd::Ref<mobs::Mob>> Hero::getVisibleEnemies() const {
	return visibleEnemies_;
}

// Java: public void checkVisibleMobs() (:1726-1803).
//
// Real: landmark recording, the visible-enemy list, the autoAim/Ballistica
// target selection, the interrupt, and the blob-landmark scan (Notes and Blob
// are ported). The mind-visioned half is wired through Ballistica, including
// the Snake guide-page read. QuickSlotButton.target(target) and the crosshair
// refresh are UI-only and stay out (documented below).
void Hero::checkVisibleMobs() {
	levels::Level& level = requireLevel();

	spd::ArrayList<spd::Ref<mobs::Mob>> visible;
	bool newMob = false;

	mobs::Mob* target = nullptr;
	for (const spd::Ref<mobs::Mob>& m : level.mobs.toArray()) {
		if (fovAt(m->pos) && m->landmark() != nullptr) {
			journal::Notes::add(landmarkOf(m->landmark()));
		}

		if (fovAt(m->pos) && m->alignment == Alignment::ENEMY) {
			visible.add(m);
			if (!visibleEnemies_.contains(m)) {
				newMob = true;
			}

			// Java (:1744-1757): the condition is
			//   (!mindVisionEnemies.contains(m) && QuickSlotButton.autoAim(m) != -1)
			//   || (mindVisionEnemies.contains(m) && new Ballistica(...).collisionPos == m.pos)
			// Both halves are real now that Item::targetingPos is ported.
			bool targeted = false;
			if (!mindVisionEnemies.contains(m)) {
				// Java: QuickSlotButton.autoAim(m) != -1. The bare Item it
				// builds uses Item::targetingPos -> throwPos (Ballistica).
				targeted = ui::QuickSlotButton::autoAim(m.get()) != -1;
			} else {
				mechanics::Ballistica b(pos, m->pos,
				                        mechanics::Ballistica::PROJECTILE);
				targeted = b.collisionPos.has_value() &&
				           *b.collisionPos == m->pos;
			}

			if (targeted) {
				if (target == nullptr) {
					target = m.get();
				} else if (distance(*target) > distance(*m)) {
					target = m.get();
				}
				// Java: m instanceof Snake. -fno-rtti: the exact runtime
				// class name (Snake has no subclasses in this tree).
				if (std::strcmp(m->javaClassName(), kSnake) == 0 &&
				    level.distance(m->pos, pos) <= 4 &&
				    !journal::Document::isPageRead(
					    journal::Document::ADVENTURERS_GUIDE,
					    journal::Document::GUIDE_EXAMINING)) {
					// Java: GameScene.flashForDocument(...) -- UI only.
					journal::Document::readPage(
						journal::Document::ADVENTURERS_GUIDE,
						journal::Document::GUIDE_EXAMINING);
				}
			}
		}
	}

	// Java: Char lastTarget = QuickSlotButton.lastTarget; if (target != null
	// && ...) QuickSlotButton.target(target); -- UI-only (the target computed
	// above only feeds the quickslot crosshair).

	if (newMob) {
		if (resting) {
			Dungeon::observe();
		}
		interrupt();
	}

	visibleEnemies_ = visible;

	// Java (:1778-1802): scan the blobs for landmarks.
	for (const spd::Ref<blobs::Blob>& b : level.blobs.values()) {
		if (b->volume > 0 && b->landmark() != nullptr &&
		    !journal::Notes::contains(landmarkOf(b->landmark()))) {
			int32_t cell;
			bool found = false;
			for (int i = b->area.top; i < b->area.bottom; i++) {
				for (int j = b->area.left; j < b->area.right; j++) {
					cell = j + i * level.width();
					if (cell < 0 ||
					    static_cast<size_t>(cell) >= b->cur.size()) {
						spd::throwJavaException(
							"ArrayIndexOutOfBoundsException",
							"Hero::checkVisibleMobs(): blob cell %d is "
							"outside its cur array (Blob.cur[cell], "
							"Hero.java:1787)",
							cell);
					}
					if (fovAt(cell) && b->cur[static_cast<size_t>(cell)] > 0) {
						journal::Notes::add(landmarkOf(b->landmark()));
						found = true;
						break;
					}
				}
				if (found) break;
			}

			// Clear blobs that only exist for landmarks.
			if (found && b->isInstanceOf(kWellID)) {
				b->fullyClear();
			}
		}
	}
}

// ---------------------------------------------------------------------------
// Experience (:2022-2128).
// ---------------------------------------------------------------------------

// Java: public void earnExp(int exp, Class source) (:2022-2120).
//
// The artifact/buff charge gains (chains, horn, toolkit, armband, berserk),
// the item and furrow-counter shares and the exp/level loop are all ported;
// the level-up tail runs Java's GLog/sprite/Badges sequence with the port's
// sprite-null skip.
void Hero::earnExp(int32_t amount, const char* sourceClassName) {
	// xp granted by the ascension challenge is only for on-exp gain effects
	if (sourceClassName == nullptr ||
	    std::strcmp(sourceClassName, kAscensionChallenge) != 0) {
		exp += amount;
	}
	const float percent =
		static_cast<float>(amount) / static_cast<float>(maxExp());

	// Java (:2030-2043): artifact/buff charge gains.
	const spd::Ref<items::artifacts::EtherealChains::chainsRecharge> chains =
		std::static_pointer_cast<
			items::artifacts::EtherealChains::chainsRecharge>(
			buff(kEtherealChainsChainsRecharge));
	if (chains != nullptr) chains->gainExp(percent);

	const spd::Ref<items::artifacts::HornOfPlenty::hornRecharge> horn =
		std::static_pointer_cast<
			items::artifacts::HornOfPlenty::hornRecharge>(
			buff(kHornOfPlentyHornRecharge));
	if (horn != nullptr) horn->gainCharge(percent);

	const spd::Ref<items::artifacts::AlchemistsToolkit::kitEnergy> kit =
		std::static_pointer_cast<
			items::artifacts::AlchemistsToolkit::kitEnergy>(
			buff(kAlchemistsToolkitKitEnergy));
	if (kit != nullptr) kit->gainCharge(percent);

	const spd::Ref<items::artifacts::MasterThievesArmband::Thievery>
		armband = std::static_pointer_cast<
			items::artifacts::MasterThievesArmband::Thievery>(
			buff(kMasterThievesArmbandThievery));
	if (armband != nullptr) armband->gainCharge(percent);

	const spd::Ref<actors::buffs::Berserk> berserk =
		std::static_pointer_cast<actors::buffs::Berserk>(buff(kBerserk));
	if (berserk != nullptr) berserk->recover(percent);

	if (sourceClassName == nullptr ||
	    std::strcmp(sourceClassName, kPotionOfExperience) != 0) {
		// Java (:2046-2048): every carried item gains the exp share. Fully
		// ported -- Item::onHeroGainExp is a virtual with its base no-op.
		for (Belongings::ItemIterator it = belongings.iterator();
		     it.hasNext();) {
			it.next()->onHeroGainExp(percent, this);
		}
		// Java (:2049-2066): three talent furrow counters.
		// Java (:2049-2055): the rejuvenating-steps furrow counter is ported
		// (Talent.h), so this part is real.
		if (buff("com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
		         "RejuvenatingStepsFurrow") != nullptr) {
			const spd::Ref<buffs::Buff> furrow = buff(
				"com.shatteredpixel.shatteredpixeldungeon.actors.hero."
				"Talent$RejuvenatingStepsFurrow");
			const spd::Ref<talent::RejuvenatingStepsFurrow> counter =
				std::static_pointer_cast<talent::RejuvenatingStepsFurrow>(
					furrow);
			counter->countDown(percent * 200.0f);
			if (counter->count() <= 0.0f) {
				counter->detach();
			}
		}
		const spd::Ref<
			abilities::duelist::ElementalStrikeFurrowCounter>
			elementalFurrow = std::static_pointer_cast<
				abilities::duelist::ElementalStrikeFurrowCounter>(
				buff("com.shatteredpixel.shatteredpixeldungeon.actors.hero."
				     "abilities.duelist.ElementalStrike$"
				     "ElementalStrikeFurrowCounter"));
		if (elementalFurrow != nullptr) {
			elementalFurrow->countDown(percent * 20.0f);
			if (elementalFurrow->count() <= 0.0f) {
				elementalFurrow->detach();
			}
		}
		const spd::Ref<spells::HallowedGround::HallowedFurrowTracker>
			hallowedFurrow = std::static_pointer_cast<
				spells::HallowedGround::HallowedFurrowTracker>(
				buff("com.shatteredpixel.shatteredpixeldungeon.actors.hero."
				     "spells.HallowedGround$HallowedFurrowTracker"));
		if (hallowedFurrow != nullptr) {
			hallowedFurrow->countDown(percent * 100.0f);
			if (hallowedFurrow->count() <= 0.0f) {
				hallowedFurrow->detach();
			}
		}
	}

	bool levelUp = false;
	while (exp >= maxExp()) {
		exp -= maxExp();

		// Java (:2073-2076): the counter is detached only at WAND_PRESERVATION
		// level 2; the talent state is real now.
		if (buff(kWandPreservationCounter) != nullptr &&
		    pointsInTalent(Talent::WAND_PRESERVATION) == 2) {
			buff(kWandPreservationCounter)->detach();
		}

		if (lvl < MAX_LEVEL) {
			lvl++;
			levelUp = true;

			const spd::Ref<
				items::potions::elixirs::ElixirOfMight::HTBoost>
				htBoost = std::static_pointer_cast<
					items::potions::elixirs::ElixirOfMight::HTBoost>(
					buff(kElixirHTBoost));
			if (htBoost != nullptr) {
				htBoost->onLevelUp();
			}

			updateHT(true);
			attackSkill_++;
			defenseSkill_++;
		} else {
			// Java: Buff.prolong(this, Bless.class, Bless.DURATION).
			buffs::Buff::prolong<actors::buffs::Bless>(
				refOf(*this), "com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bless",
				actors::buffs::Bless::DURATION);
			exp = 0;

			// Java: GLog.newLine(); GLog.p(level_cap); Sample LEVELUP.
			spd_utils::GLog::newLine();
			spd_utils::GLog::p(
				messages::Messages::get(heroMessages(), "level_cap"));
			watabou::noosa::Sample::instance().play(
				Assets::Sounds::LEVELUP);
		}
	}

	if (levelUp) {
		// Java (:2103-2114): the GLog/CharSprite block runs only with a
		// sprite; headless it is skipped exactly like Java's null check.
		if (sprite != nullptr) {
			spd_utils::GLog::newLine();
			spd_utils::GLog::p(
				messages::Messages::get(heroMessages(), "new_level"));
			sprite->showStatus(
				sprites::CharSprite::POSITIVE,
				messages::Messages::get(heroMessages(), "level_up"));
			watabou::noosa::Sample::instance().play(
				Assets::Sounds::LEVELUP);
			if (lvl < talent::TALENT_TIER_LEVEL_THRESHOLDS
			              [talent::MAX_TALENT_TIERS + 1]) {
				spd_utils::GLog::newLine();
				spd_utils::GLog::p(
					messages::Messages::get(heroMessages(), "new_talent"));
				ui::StatusPane::talentBlink = 10.0f;
				windows::WndHero::lastIdx = 1;
			}
		}
		items::Item::updateQuickslot();
		Badges::validateLevelReached();
	}
}

int32_t Hero::maxExp() const {
	return maxExp(lvl);
}

int32_t Hero::maxExp(int32_t lvl) {
	return 5 + lvl * 5;
}

// Java (:713-719). The Random.Float() draw happens before the branch, so the
// RNG order is Java's even when the clover is absent.
int32_t Hero::heroDamageIntRange(int32_t min, int32_t max) {
	if (watabou::utils::Random::Float() <
	    items::trinkets::ThirteenLeafClover::alterHeroDamageChance()) {
		return items::trinkets::ThirteenLeafClover::alterDamageRoll(min, max);
	} else {
		return watabou::utils::Random::NormalIntRange(min, max);
	}
}

// ---------------------------------------------------------------------------
// Char overrides that are LOUD STUBS (see Hero.h).
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Char overrides (see Hero.h): the representable part of each Java body is
// ported; the gear/talent branches refuse loudly when they would contribute.
// ---------------------------------------------------------------------------

// Java: RingOfForce.fightingUnarmed(Hero) (RingOfForce.java:285-...). The
// ring's method is fully ported, so this is a direct forward.
bool Hero::fightingUnarmed() {
	return items::rings::RingOfForce::fightingUnarmed(*this);
}

// Java: @Override public boolean attack(Char enemy, float dmgMulti,
// float dmgBonus, float accMulti) (:500-512).
//
// PORTED: the super attack and both talent-tracker cleanup tails. The
// MissileWeapon test goes through the attacking weapon's isInstanceOf chain
// (null is not an instance, exactly like Java).
bool Hero::attack(Char* enemy, float dmgMulti, float dmgBonus,
                  float accMulti) {
	const bool result = Char::attack(enemy, dmgMulti, dmgBonus, accMulti);
	const spd::Ref<items::KindOfWeapon> wep = belongings.attackingWeapon();
	if (wep == nullptr || !wep->isInstanceOf(kMissileWeapon)) {
		const spd::Ref<talent::PreciseAssaultTracker> precise =
			std::static_pointer_cast<talent::PreciseAssaultTracker>(
				buff(kPreciseAssaultTracker));
		if (precise != nullptr) {
			precise->detach();
		} else {
			const spd::Ref<talent::LiquidAgilACCTracker> liquidAcc =
				std::static_pointer_cast<talent::LiquidAgilACCTracker>(
					buff(kLiquidAgilACCTracker));
			if (liquidAcc != nullptr && liquidAcc->uses <= 0) {
				liquidAcc->detach();
			}
		}
	}
	return result;
}

// Java: public int attackSkill(Char target) (:515-570). Every factor is wired,
// including Scimitar.SwordDance's 1.5x accuracy.
int32_t Hero::attackSkill(Char* target) {
	const spd::Ref<items::KindOfWeapon> wep = belongings.attackingWeapon();

	float accuracy = 1.0f;
	accuracy *= items::rings::RingOfAccuracy::accuracyMultiplier(
		const_cast<Hero&>(*this));

	// precise assault and liquid agility
	if (wep == nullptr || !wep->isInstanceOf(kMissileWeapon)) {
		if ((hasTalent(Talent::PRECISE_ASSAULT) ||
		     hasTalent(Talent::LIQUID_AGILITY))
		    // does not trigger on ability attacks
		    && belongings.abilityWeapon != wep &&
		    buff(kMonkUnarmedTracker) == nullptr) {

			// non-duelist benefit for precise assault, can stack with
			// liquid agility
			if (heroClass != HeroClass::DUELIST) {
				// persistent +10%/20%/30% ACC for other heroes
				accuracy *= 1.0f +
				            0.1f *
				                static_cast<float>(
					                pointsInTalent(Talent::PRECISE_ASSAULT));
			}

			// Java's Flail.SpinAbilityTracker / Crossbow.ChargedShot
			// branches are unreachable here: those trackers are not ported
			// and nothing in this build can attach them.
			const spd::Ref<talent::PreciseAssaultTracker> precise =
				std::static_pointer_cast<talent::PreciseAssaultTracker>(
					buff("com.shatteredpixel.shatteredpixeldungeon.actors.hero."
					     "Talent$PreciseAssaultTracker"));
			const spd::Ref<talent::LiquidAgilACCTracker> liquidAcc =
				std::static_pointer_cast<talent::LiquidAgilACCTracker>(
					buff("com.shatteredpixel.shatteredpixeldungeon.actors.hero."
					     "Talent$LiquidAgilACCTracker"));
			if (precise != nullptr) {
				// 2x/5x/inf. ACC for duelist if she just used a weapon ability
				switch (pointsInTalent(Talent::PRECISE_ASSAULT)) {
				default:
				case 1:
					accuracy *= 2.0f;
					break;
				case 2:
					accuracy *= 5.0f;
					break;
				case 3:
					accuracy *= std::numeric_limits<float>::infinity();
					break;
				}
			} else if (liquidAcc != nullptr) {
				// 3x/inf. ACC, depending on talent level
				accuracy *= pointsInTalent(Talent::LIQUID_AGILITY) == 2
					? std::numeric_limits<float>::infinity()
					: 3.0f;
				liquidAcc->uses--;
			}
		}
	} else {
		const spd::Ref<actors::buffs::Momentum> momentum =
			std::static_pointer_cast<actors::buffs::Momentum>(
				buff(kMomentum));
		if (momentum != nullptr && momentum->freerunning()) {
			accuracy *= 1.0f +
			            static_cast<float>(
				            pointsInTalent(Talent::PROJECTILE_MOMENTUM)) /
			                2.0f;
		}
	}

	if (buff(kSwordDance) != nullptr) {
		accuracy *= 1.50f;
	}

	if (!fightingUnarmed()) {
		return spd::Math::max(
			1, javaRoundToInt(
				static_cast<float>(attackSkill_) * accuracy *
				wep->accuracyFactor(this, target)));
	} else {
		return spd::Math::max(
			1, javaRoundToInt(static_cast<float>(attackSkill_) * accuracy));
	}
}

// Java: public int defenseSkill(Char enemy) (:572-616). Combo, RingOfEvasion,
// Liquid Agility and Quarterstaff's DefensiveStance are wired; RoundShield's
// GuardTracker is checked by name (its full definition lives in
// RoundShield.cpp).
int32_t Hero::defenseSkill(Char* enemy) {
	if (buff(kComboParryTracker) != nullptr) {
		if (canAttack(enemy) && enemy != nullptr &&
		    !isCharmedBy(*enemy)) {
			buffs::Buff::affect<buffs::Combo::RiposteTracker>(
				refOf(*this), kComboRiposteTracker)
				->enemy = enemy;
		}
		return Char::INFINITE_EVASION;
	}

	if (buff(kRoundShieldGuardTracker) != nullptr) {
		return Char::INFINITE_EVASION;
	}

	float evasion = static_cast<float>(defenseSkill_);

	evasion *= items::rings::RingOfEvasion::evasionMultiplier(*this);

	const spd::Ref<talent::LiquidAgilEVATracker> liquidEva =
		std::static_pointer_cast<talent::LiquidAgilEVATracker>(
			buff(kLiquidAgilEVATracker));
	if (liquidEva != nullptr) {
		if (pointsInTalent(Talent::LIQUID_AGILITY) == 1) {
			evasion *= 3.0f;
		} else if (pointsInTalent(Talent::LIQUID_AGILITY) == 2) {
			return Char::INFINITE_EVASION;
		}
	}

	if (buff(kQuarterstaffDefensiveStance) != nullptr) {
		evasion *= 3.0f;
	}

	if (paralysed > 0) {
		evasion /= 2.0f;
	}

	if (belongings.armor() != nullptr) {
		evasion = belongings.armor()->evasionFactor(*this, evasion);

		// stone specifically overrides to 0 always, guaranteed hit
		if (belongings.armor()->hasGlyph(
				"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs."
				"Stone",
				this) &&
		    !items::armor::glyphs::Stone::testingEvasion()) {
			return 0;
		}
	}

	return spd::Math::max(1, spd::Math::round(evasion));
}

// Java: public int drRoll() (:647-671).
// PORTED: super (Barkskin 0 with its two draws), the armor DR branch, with all
// the ring/weapon/HoldFast factors guarded.
int32_t Hero::drRoll() {
	int dr = Char::drRoll();

	if (belongings.armor() != nullptr) {
		int armDr = spd::game::com::watabou::utils::Random::NormalIntRange(
			belongings.armor()->DRMin(), belongings.armor()->DRMax());
		if (STR() < belongings.armor()->STRReq()) {
			armDr -= 2 * (belongings.armor()->STRReq() - STR());
		}
		if (armDr > 0) dr += armDr;
	}
	if (belongings.weapon() != nullptr &&
	    !items::rings::RingOfForce::fightingUnarmed(*this)) {
		int wepDr = spd::game::com::watabou::utils::Random::NormalIntRange(
			0, belongings.weapon()->defenseFactor(this));
		if (STR() <
		    static_cast<items::weapon::Weapon*>(belongings.weapon().get())
		        ->STRReq()) {
			wepDr -= 2 * (static_cast<items::weapon::Weapon*>(
			                  belongings.weapon().get())
			                  ->STRReq() -
			              STR());
		}
		if (wepDr > 0) dr += wepDr;
	}

	const spd::Ref<actors::buffs::HoldFast> holdFast =
		std::static_pointer_cast<actors::buffs::HoldFast>(buff(kHoldFast));
	if (holdFast != nullptr) {
		dr += holdFast->armorBonus();
	}

	return dr;
}

// Java: public int damageRoll() (:673-717). Every term is ported; the weapon
// and RingOfForce paths refuse only where their own guards say so.
int32_t Hero::damageRoll() {
	const spd::Ref<items::KindOfWeapon> wep = belongings.attackingWeapon();
	int dmg;

	if (!items::rings::RingOfForce::fightingUnarmed(*this)) {
		dmg = wep->damageRoll(this);

		int forceDmg =
			items::rings::RingOfForce::armedDamageBonus(*this, wep.get());
		// Java: wep instanceof MeleeWeapon && ((MeleeWeapon)wep).augment !=
		// null. The C++ Augment is a value whose default is NONE (Java's
		// non-null default), so only the instanceof remains.
		if (wep->isInstanceOf(
				"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
				"MeleeWeapon")) {
			forceDmg =
				static_cast<items::weapon::Weapon*>(wep.get())
					->augment.damageFactor(forceDmg);
		}
		dmg += forceDmg;
	} else {
		dmg = items::rings::RingOfForce::damageRoll(*this);
		if (items::rings::RingOfForce::unarmedGetsWeaponAugment(*this)) {
			dmg = static_cast<items::weapon::Weapon*>(
			          belongings.attackingWeapon().get())
			          ->augment.damageFactor(dmg);
		}
	}

	const spd::Ref<actors::buffs::PhysicalEmpower> empower =
		std::static_pointer_cast<actors::buffs::PhysicalEmpower>(
			buff("com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
			     "PhysicalEmpower"));
	if (empower != nullptr) {
		dmg += empower->dmgBoost;
		empower->left--;
		if (empower->left <= 0) {
			empower->detach();
		}
		// Java: Sample HIT_STRONG -- audio only.
	}

	if (heroClass != HeroClass::DUELIST &&
	    hasTalent(Talent::WEAPON_RECHARGING) &&
	    (buff("com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	          "Recharging") != nullptr ||
	     buff("com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	          "ArtifactRecharge") != nullptr)) {
		dmg = spd::Math::round(
			static_cast<float>(dmg) *
			(1.025f +
			 0.025f *
			     static_cast<float>(
			         pointsInTalent(Talent::WEAPON_RECHARGING))));
	}

	if (dmg < 0) dmg = 0;
	return dmg;
}

// Java: public int attackProc(Char enemy, int damage) (:1534-1594).
// Wired: super's proc, the weapon selection, Talent.onAttackProc,
// KindOfWeapon.proc, BodyForm's enchantment, the HolyWeapon bonus and Smite.
// The SNIPER VFX actor is the named SnipersMarkActor below.
int32_t Hero::attackProc(Char* enemy, int32_t damage) {
	if (enemy == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Hero::attackProc(): enemy is null (Java NPEs at "
			"enemy.isAlive, Hero.java:1554)");
	}

	damage = Char::attackProc(enemy, damage);

	spd::Ref<items::KindOfWeapon> wep;
	if (items::rings::RingOfForce::fightingUnarmed(*this) &&
	    !items::rings::RingOfForce::unarmedGetsWeaponEnchantment(*this)) {
		wep = nullptr;
	} else {
		wep = belongings.attackingWeapon();
	}

	damage = talent::onAttackProc(*this, *enemy, damage);

	if (wep != nullptr) {
		damage = wep->proc(this, enemy, damage);
	} else {
		const spd::Ref<actors::hero::spells::BodyForm::BodyFormBuff>
			bodyForm = std::static_pointer_cast<
				actors::hero::spells::BodyForm::BodyFormBuff>(
				buff(kBodyForm));
		if (bodyForm != nullptr && bodyForm->enchant() != nullptr) {
			damage = bodyForm->enchant()->proc(
				*spd::makeRef<items::weapon::melee::WornShortsword>(), *this,
				*enemy, damage);
		}
		if (enemy->isAlive() && buff(kHolyWep) != nullptr) {
			// Java: int dmg = subClass == PALADIN ? 6 : 2;
			//       enemy.damage( Math.round(dmg *
			//           Weapon.Enchantment.genericProcChanceMultiplier(this)),
			//           HolyWeapon.INSTANCE );
			const int32_t dmg = subClass == HeroSubClass::PALADIN ? 6 : 2;
			enemy->damage(
				spd::Math::round(
					static_cast<float>(dmg) *
					items::weapon::Weapon::Enchantment::
						genericProcChanceMultiplier(*this)),
				Char::DamageSource(kHolyWeapon));
		}
		if (enemy->isAlive() && buff(kSmiteTracker) != nullptr) {
			enemy->damage(
				actors::hero::spells::Smite::bonusDmg(*this, *enemy),
				Char::DamageSource(
					"com.shatteredpixel.shatteredpixeldungeon.actors.hero."
					"spells.Smite"));
		}
	}

	switch (subClass) {
	case HeroSubClass::SNIPER:
		if (wep != nullptr && wep->isInstanceOf(kMissileWeapon) &&
		    !wep->isInstanceOf(kSpiritArrow) && enemy != this) {
			// Java adds a VFX-priority Actor that applies SnipersMark on its
			// next tick and then removes itself; the named local actor owns
			// the strong references Java's anonymous class captured.
			const spd::Ref<Char> enemyRef = enemy->weak_from_this().lock();
			if (enemyRef == nullptr) {
				spd::throwJavaException(
					"IllegalStateException",
					"Hero::attackProc(SNIPER): an unmanaged enemy (%s) cannot "
					"be captured by the delayed SnipersMark actor; construct "
					"it with spd::makeRef",
					enemy->javaClassName());
			}
			Actor::add(spd::makeRef<SnipersMarkActor>(
				std::static_pointer_cast<Hero>(refOf(*this)), enemyRef, wep));
		}
		break;
	default:
		break;
	}

	return damage;
}

// Java: public int defenseProc(Char enemy, int damage) (:1596-1623).
int32_t Hero::defenseProc(Char* enemy, int32_t damage) {
	if (damage > 0 && subClass == HeroSubClass::BERSERKER) {
		buffs::Buff::affect<actors::buffs::Berserk>(refOf(*this), kBerserk)
			->damage(damage);
	}

	if (belongings.armor() != nullptr) {
		damage = belongings.armor()->proc(enemy, this, damage);
	} else {
		const spd::Ref<spells::BodyForm::BodyFormBuff> bodyForm =
			std::static_pointer_cast<spells::BodyForm::BodyFormBuff>(
				buff(kBodyForm));
		if (bodyForm != nullptr && bodyForm->glyph() != nullptr) {
			if (enemy == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"Hero::defenseProc(): enemy is null (Java NPEs in the "
					"glyph proc, Hero.java:1609)");
			}
			damage = bodyForm->glyph()->proc(
				*spd::makeRef<items::armor::ClothArmor>(), *enemy, *this,
				damage);
		}
		if (buff(kHolyWard) != nullptr) {
			if (enemy == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"Hero::defenseProc(): enemy is null (Java NPEs in "
					"genericProcChanceMultiplier, Hero.java:1613)");
			}
			const int32_t blocking =
				subClass == HeroSubClass::PALADIN ? 3 : 1;
			damage -= spd::Math::round(
				static_cast<float>(blocking) *
				items::armor::Armor::Glyph::genericProcChanceMultiplier(
					*enemy));
		}
	}

	const spd::Ref<items::wands::WandOfLivingEarth::RockArmor> rockArmor =
		std::static_pointer_cast<
			items::wands::WandOfLivingEarth::RockArmor>(buff(kRockArmor));
	if (rockArmor != nullptr) {
		damage = rockArmor->absorb(damage);
	}

	return Char::defenseProc(enemy, damage);
}

// Java: public boolean canSurpriseAttack() (:752-760).
bool Hero::canSurpriseAttack() {
	const spd::Ref<items::KindOfWeapon> w = belongings.attackingWeapon();
	if (w == nullptr) return true;
	if (!w->isInstanceOf(kWeapon)) return true;
	if (fightingUnarmed()) return true;
	if (STR() < static_cast<items::weapon::Weapon*>(w.get())->STRReq()) {
		return false;
	}
	if (w->isInstanceOf(kFlail)) return false;

	return Char::canSurpriseAttack();
}

// Java: public boolean canAttack(Char enemy) (:751-...). Java reads
// Dungeon.hero.belongings; this IS the hero in every representable flow (the
// port has one Hero and no second-hero state), so belongings is read here.
bool Hero::canAttack(Char* enemy) {
	if (enemy == nullptr || pos == enemy->pos) {
		return false;
	}
	bool inChars = false;
	for (const spd::Ref<Actor>& a : Actor::chars()) {
		if (a->asChar() == enemy) {
			inChars = true;
			break;
		}
	}
	if (!inChars) {
		return false;
	}

	levels::Level& level = requireLevel();
	if (level.adjacent(pos, enemy->pos)) {
		return true;
	}

	const spd::Ref<items::KindOfWeapon> wep = belongings.attackingWeapon();
	if (wep != nullptr) {
		return wep->canReach(this, enemy->pos);
	} else {
		const spd::Ref<abilities::cleric::AscendBuff> ascended =
			std::static_pointer_cast<abilities::cleric::AscendBuff>(
				buff(kAscendedForm));
		if (ascended != nullptr) {
			utils::BoolArray passable =
				utils::BArray::not_(level.solid);
			for (const spd::Ref<Actor>& a : Actor::chars()) {
				Char* const ch = a->asChar();
				if (ch != nullptr && ch != this) {
					passable[static_cast<size_t>(ch->pos)] = 0;
				}
			}

			utils::PathFinder::buildDistanceMap(enemy->pos, passable, 3);

			return utils::PathFinder::distance[static_cast<size_t>(pos)] <=
			       3;
		}
		return false;
	}
}

// Java: public float speed() (:721-749). Every factor and both sprint calls are
// wired.
float Hero::speed() {
	float speed = Char::speed();

	speed *= items::rings::RingOfHaste::speedMultiplier(*this);

	if (belongings.armor() != nullptr) {
		speed = belongings.armor()->speedFactor(*this, speed);
	}

	const spd::Ref<actors::buffs::Momentum> momentum =
		std::static_pointer_cast<actors::buffs::Momentum>(buff(kMomentum));
	if (momentum != nullptr) {
		if (sprite != nullptr) {
			// Java: ((HeroSprite)sprite).sprint(momentum.freerunning() ? 1.5f
			// : 1f); -- Hero's own sprite is a HeroSprite (GameScene owns it).
			static_cast<sprites::HeroSprite*>(sprite)->sprint(
				momentum->freerunning() ? 1.5f : 1.0f);
		}
		speed *= momentum->speedMultiplier();
	} else {
		if (sprite != nullptr) {
			// Java: ((HeroSprite)sprite).sprint(1f).
			static_cast<sprites::HeroSprite*>(sprite)->sprint(1.0f);
		}
	}

	const spd::Ref<abilities::huntress::naturesPowerTracker> naturesPower =
		std::static_pointer_cast<abilities::huntress::naturesPowerTracker>(
			buff(kNaturesPowerTracker));
	if (naturesPower != nullptr) {
		speed *= 2.0f +
		         0.25f *
		             static_cast<float>(
		                 pointsInTalent(Talent::GROWING_POWER));
	}

	speed = actors::buffs::AscensionChallenge::modifyHeroSpeed(speed);

	return speed;
}

// Java: @Override public void onAttackComplete() (:2366-2395).
//
// PORTED: the attack, Invisibility.dispel, the attackDelay spend, the
// Gladiator Combo and the Duelist's Sai.ComboStrikeTracker.
// SEAM: AttackIndicator.target is UI-only.
void Hero::onAttackComplete() {
	if (attackTarget_ == nullptr) {
		curAction = nullptr;
		Char::onAttackComplete();
		return;
	}

	// Keep the target alive across attack(): a killed Mob can leave the
	// scheduler during the hit, while Java's reference (and the Combo call
	// below) still uses it. A stack-allocated test Char has no weak ref and
	// stays alive by scope.
	const spd::Ref<Char> targetRef = attackTarget_->weak_from_this().lock();

	// Java: AttackIndicator.target(attackTarget); -- UI-only.

	const bool wasEnemy =
		attackTarget_->alignment == Alignment::ENEMY ||
		(isMimic(*attackTarget_) &&
		 attackTarget_->alignment == Alignment::NEUTRAL);

	const bool hit = attack(attackTarget_);

	buffs::Invisibility::dispel();
	spend(attackDelay());

	if (hit && subClass == HeroSubClass::GLADIATOR && wasEnemy) {
		buffs::Buff::affect<buffs::Combo>(refOf(*this), kCombo)
			->hit(*attackTarget_);
	}

	if (hit && heroClass == HeroClass::DUELIST && wasEnemy) {
		buffs::Buff::affect<items::weapon::melee::Sai::ComboStrikeTracker>(
			refOf(*this), kSaiComboStrikeTracker)
			->addHit(*attackTarget_);
	}

	curAction = nullptr;
	attackTarget_ = nullptr;

	Char::onAttackComplete();
	(void)targetRef;
}

// Java: @Override public void onOperateComplete() (:2403-2500).
//
// PORTED: the unlock and chest flows -- key removal through Notes, Level::set,
// the skeleton-key replacement trackers, the cursed-key distraction branch,
// heap opening, the hunger/spend arithmetic, GameScene::updateKeyDisplay, the
// named Sample sounds and GLog, then Java's
// `curAction = null; if (!ready) super.onOperateComplete();`.
void Hero::onOperateComplete() {
	if (curAction != nullptr &&
	    curAction->type() == HeroAction::Type::UNLOCK) {
		HeroAction::Unlock& action =
			static_cast<HeroAction::Unlock&>(*curAction);
		levels::Level& level = requireLevel();
		const int32_t doorCell = action.dst;
		if (doorCell < 0 ||
		    static_cast<size_t>(doorCell) >= level.map.size()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"Hero::onOperateComplete(): door cell %d is outside the "
				"level map (Hero.java:2408)",
				doorCell);
		}
		const int32_t door = level.map[static_cast<size_t>(doorCell)];

		const spd::Ref<items::artifacts::SkeletonKey::keyRecharge> skele =
			std::static_pointer_cast<
				items::artifacts::SkeletonKey::keyRecharge>(
				buff(kKeyRecharge));
		const spd::Ref<
			items::artifacts::SkeletonKey::KeyReplacementTracker>
			keyUseTrack = std::static_pointer_cast<
				items::artifacts::SkeletonKey::KeyReplacementTracker>(
				buff(kKeyReplacementTracker));

		if (skele != nullptr && skele->isCursed() &&
		    utils::Random::Int(6) != 0) {
			// Java (:2413-2416).
			spd_utils::GLog::n(messages::Messages::get(
				heroMessages(), "key_distracted"));
			spendAndNext(2 * items::keys::Key::TIME_TO_UNLOCK);
			buffs::Buff::affect<actors::buffs::Hunger>(refOf(*this), kHunger)
				->affectHunger(-4);
		} else if (level.distance(pos, doorCell) <= 1) {
			bool hasKey = true;
			if (Dungeon::branch != 0) {
				// keys currently do not work in sub-floors
				hasKey = false;
			} else if (door == levels::Terrain::LOCKED_DOOR) {
				hasKey = journal::Notes::remove(
					spd::makeRef<items::keys::IronKey>(Dungeon::depth));
				if (hasKey) {
					if (keyUseTrack != nullptr) {
						keyUseTrack->processIronLockOpened();
					}
					levels::Level::set(doorCell, levels::Terrain::DOOR);
				}
			} else if (door == levels::Terrain::HERO_LKD_DR) {
				hasKey = true;
				levels::Level::set(doorCell, levels::Terrain::DOOR);
				spd::game::com::shatteredpixel::shatteredpixeldungeon::
					utils::GLog::i(messages::Messages::get(
						items::artifacts::SkeletonKey::staticMessageClass(),
						"force_lock"));
			} else if (door == levels::Terrain::CRYSTAL_DOOR) {
				hasKey = journal::Notes::remove(
					spd::makeRef<items::keys::CrystalKey>(
						Dungeon::depth));
				if (hasKey) {
					if (keyUseTrack != nullptr) {
						keyUseTrack->processCrystalLockOpened();
					}
					levels::Level::set(doorCell, levels::Terrain::EMPTY);
					watabou::noosa::Sample::instance().play(
						Assets::Sounds::TELEPORT);
					auto* const emitter =
						effects::CellEmitter::get(doorCell);
					if (emitter != nullptr) {
						emitter->start(
							effects::Speck::factory(
								effects::Speck::DISCOVER),
							0.025f, 20);
					}
				}
			} else {
				hasKey = journal::Notes::remove(
					spd::makeRef<items::keys::WornKey>(Dungeon::depth));
				if (hasKey) {
					levels::Level::set(doorCell,
					                   levels::Terrain::UNLOCKED_EXIT);
				}
			}

			if (hasKey) {
				// Java: GameScene.updateKeyDisplay();
				scenes::GameScene::updateKeyDisplay();
				scenes::GameScene::updateMap(doorCell);
				spend(items::keys::Key::TIME_TO_UNLOCK);
			}
		}
	} else if (curAction != nullptr &&
	           curAction->type() == HeroAction::Type::OPEN_CHEST) {
		levels::Level& level = requireLevel();
		const int32_t dst =
			static_cast<HeroAction::OpenChest&>(*curAction).dst;
		const spd::Ref<items::Heap> heap = level.heaps.get(dst);
		if (heap == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Hero::onOperateComplete(): heap at %d is null (Java NPEs "
				"at heap.type, Hero.java:2464)",
				dst);
		}

		const spd::Ref<items::artifacts::SkeletonKey::keyRecharge> skele =
			std::static_pointer_cast<
				items::artifacts::SkeletonKey::keyRecharge>(
				buff(kKeyRecharge));
		const spd::Ref<
			items::artifacts::SkeletonKey::KeyReplacementTracker>
			keyUseTrack = std::static_pointer_cast<
				items::artifacts::SkeletonKey::KeyReplacementTracker>(
				buff(kKeyReplacementTracker));

		if (skele != nullptr && skele->isCursed() &&
		    (heap->type == items::Heap::Type::LOCKED_CHEST ||
		     heap->type == items::Heap::Type::CRYSTAL_CHEST) &&
		    utils::Random::Int(6) != 0) {
			// Java (:2463-2468).
			spd_utils::GLog::n(messages::Messages::get(
				heroMessages(), "key_distracted"));
			spend(2 * items::keys::Key::TIME_TO_UNLOCK);
			buffs::Buff::affect<actors::buffs::Hunger>(refOf(*this), kHunger)
				->affectHunger(-4);
		} else if (level.distance(pos, heap->pos) <= 1) {
			bool hasKey = true;
			if (heap->type == items::Heap::Type::SKELETON ||
			    heap->type == items::Heap::Type::REMAINS) {
				watabou::noosa::Sample::instance().play(
					Assets::Sounds::BONES);
			} else if (heap->type == items::Heap::Type::LOCKED_CHEST) {
				// keys currently do not work in sub-floors
				hasKey = Dungeon::branch == 0 &&
				         journal::Notes::remove(
					         spd::makeRef<items::keys::GoldenKey>(
					             Dungeon::depth));
				if (hasKey && keyUseTrack != nullptr) {
					keyUseTrack->processGoldLockOpened();
				}
			} else if (heap->type == items::Heap::Type::CRYSTAL_CHEST) {
				hasKey = Dungeon::branch == 0 &&
				         journal::Notes::remove(
					         spd::makeRef<items::keys::CrystalKey>(
					             Dungeon::depth));
				if (hasKey && keyUseTrack != nullptr) {
					keyUseTrack->processCrystalLockOpened();
				}
			}

			if (hasKey) {
				// Java: GameScene.updateKeyDisplay();
				scenes::GameScene::updateKeyDisplay();
				heap->open(this);
				spend(items::keys::Key::TIME_TO_UNLOCK);
			}
		}
	}
	curAction = nullptr;

	if (!ready_) {
		Char::onOperateComplete();
	}
}

// Java: public boolean search(boolean intentional) (:2502-2651).
//
// Wired: the talent-derived radius/shape, Foresight's scan, the trap/secret
// probability table, the cursed-talisman modifiers (isCursed/charge), level
// .discover, hunger, the interrupt, the sprite status/operate and the SECRET
// sample. Skipped as UI: GameScene.checkedCell/discoverTile/updateFog and
// ScrollOfMagicMapping.discover (a CellEmitter burst only).
bool Hero::search(bool intentional) {
	if (!isAlive()) return false;

	levels::Level& level = requireLevel();
	bool smthFound = false;

	bool circular = pointsInTalent(Talent::WIDE_SEARCH) == 1;
	int32_t distance = heroClass == HeroClass::ROGUE ? 2 : 1;
	if (hasTalent(Talent::WIDE_SEARCH)) distance++;

	const bool foresight = buff(kForesight) != nullptr;
	const bool foresightScan = foresight && !level.mapped[pos];

	if (foresightScan) {
		level.mapped[pos] = 1;
	}

	if (foresight) {
		distance = actors::buffs::Foresight::DISTANCE;
		circular = true;
	}

	const utils::Point c = level.cellToPoint(pos);

	const spd::Ref<items::artifacts::TalismanOfForesight::Foresight>
		talisman = std::static_pointer_cast<
			items::artifacts::TalismanOfForesight::Foresight>(
			buff(kTalismanForesight));
	// Java (:2527): boolean cursed = talisman != null && talisman.isCursed();
	bool cursed = false;
	if (talisman != nullptr) {
		cursed = talisman->isCursed();
	}

	const std::vector<int32_t>& rounding =
		mechanics::ShadowCaster::rounding(distance);

	int32_t left;
	int32_t right;
	int32_t curr;
	for (int32_t y = std::max(0, c.y - distance);
	     y <= std::min(level.height() - 1, c.y + distance); y++) {
		const int32_t dy = std::abs(c.y - y);
		if (!circular) {
			left = c.x - distance;
		} else if (rounding[static_cast<size_t>(dy)] < dy) {
			left = c.x - rounding[static_cast<size_t>(dy)];
		} else {
			left = distance;
			while (rounding[static_cast<size_t>(left)] <
			       rounding[static_cast<size_t>(dy)]) {
				left--;
			}
			left = c.x - left;
		}
		right = std::min(level.width() - 1, c.x + c.x - left);
		left = std::max(0, left);
		for (curr = left + y * level.width();
		     curr <= right + y * level.width(); curr++) {
			if ((foresight || fovAt(curr)) && curr != pos) {
				// GameScene.checkedCell(curr, ...) is UI.
				if (foresight) {
					level.mapped[static_cast<size_t>(curr)] = 1;
				}

				if (level.secret[static_cast<size_t>(curr)]) {
					const spd::Ref<levels::traps::Trap> trap =
						level.traps.get(curr);
					float chance;

					// searches aided by foresight always succeed, even if
					// the trap isn't searchable
					if (foresight) {
						chance = 1.0f;
					} else if (trap != nullptr && !trap->canBeSearched) {
						chance = 0.0f;
					} else if (intentional) {
						chance = 1.0f;

					// unintentional searches always fail with a cursed
					// talisman
					} else if (cursed) {
						chance = 0.0f;

					} else if (level.map[static_cast<size_t>(curr)] ==
					           levels::Terrain::SECRET_TRAP) {
						chance = 0.4f -
						         static_cast<float>(Dungeon::depth) / 250.0f;
					} else {
						chance = 0.2f -
						         static_cast<float>(Dungeon::depth) / 100.0f;
					}

					// don't want to let the player search though hidden
					// doors in tutorial
					if (SPDSettings::intro()) {
						chance = 0.0f;
					}

					if (utils::Random::Float() < chance) {
						const int32_t oldValue =
							level.map[static_cast<size_t>(curr)];

						// GameScene.discoverTile(curr, oldValue) is UI.

						level.discover(curr);

						// ScrollOfMagicMapping.discover(curr) is a
						// CellEmitter/Speck burst only.

						if (fovAt(curr)) smthFound = true;

						if (talisman != nullptr) {
							if (oldValue == levels::Terrain::SECRET_TRAP) {
								talisman->charge(2);
							} else if (oldValue ==
							           levels::Terrain::SECRET_DOOR) {
								talisman->charge(10);
							}
						}
					}
				}
			}
		}
	}

	if (intentional) {
		if (sprite != nullptr) {
			// Java: sprite.showStatus(DEFAULT, Messages.get(this, "search"));
			//         sprite.operate(pos);
			sprite->showStatus(
				sprites::CharSprite::DEFAULT,
				messages::Messages::get(heroMessages(), "search"));
			sprite->operate(pos);
		}
		if (!level.locked) {
			if (cursed) {
				spd_utils::GLog::n(
					messages::Messages::get(heroMessages(),
					                        "search_distracted"));
				buffs::Buff::affect<actors::buffs::Hunger>(refOf(*this),
				                                           kHunger)
					->affectHunger(TIME_TO_SEARCH -
					               2 * HUNGER_FOR_SEARCH);
			} else {
				buffs::Buff::affect<actors::buffs::Hunger>(refOf(*this),
				                                           kHunger)
					->affectHunger(TIME_TO_SEARCH - HUNGER_FOR_SEARCH);
			}
		}
		spendAndNext(TIME_TO_SEARCH);
	}

	if (smthFound) {
		// Java: GLog.w(noticed_smth); Sample SECRET.
		spd_utils::GLog::w(
			messages::Messages::get(heroMessages(), "noticed_smth"));
		watabou::noosa::Sample::instance().play(Assets::Sounds::SECRET);
		interrupt();
	}

	// Java: if (foresight) GameScene.updateFog(pos, DISTANCE+1) -- UI.

	if (talisman != nullptr) {
		talisman->checkAwareness();
	}

	return smthFound;
}

// Port addition: `cause instanceof Hero.Doom` for the cause token the port
// can carry (-fno-rtti). Java's cause is whatever damage() was handed: a Buff
// for the DOT sources, a Blob for gas, Chasm for a fall. Char::DamageSource
// carries the dotted class name and, for buffs, the live instance; each
// ported implementor is recognised by its Java name chain and cast through its
// concrete type.
Hero::Doom* Hero::doomOf(const Char::DamageSource& cause) {
	if (cause.buff != nullptr) {
		// Java handed the live Buff; DamageSource stores it const because
		// damage() only reads it, while onDeath is an ordinary method.
		buffs::Buff& b = const_cast<buffs::Buff&>(*cause.buff);
		if (b.isInstanceOf(kBurning)) {
			return static_cast<Doom*>(static_cast<buffs::Burning*>(&b));
		}
		if (b.isInstanceOf(kPoison)) {
			return static_cast<Doom*>(static_cast<buffs::Poison*>(&b));
		}
		if (b.isInstanceOf(kCorrosion)) {
			return static_cast<Doom*>(static_cast<buffs::Corrosion*>(&b));
		}
		if (b.isInstanceOf(kHunger)) {
			return static_cast<Doom*>(static_cast<buffs::Hunger*>(&b));
		}
		return nullptr;
	}
	if (cause.character != nullptr) {
		return nullptr;
	}
	if (std::strcmp(cause.className, kToxicGas) == 0) {
		// The blob instance is not part of the token; the live one in the
		// level is the object Java passed to damage().
		if (Dungeon::level != nullptr) {
			for (const auto& entry : Dungeon::level->blobs) {
				if (entry.value != nullptr &&
				    entry.value->isInstanceOf(kToxicGas)) {
					return static_cast<Doom*>(
						static_cast<actors::blobs::ToxicGas*>(
							entry.value.get()));
				}
			}
		}
		// No live blob to hand over: the cause exists only as a name, so
		// the death handling cannot run (documented in reallyDie).
		return nullptr;
	}
	if (std::strcmp(cause.className, kChasm) == 0) {
		// Java's fall damage passes `new Chasm()`; the port has no cause
		// object, so the stateless shared instance stands in.
		return &levels::features::Chasm::doomCause();
	}
	return nullptr;
}

// Port addition: `if (cause instanceof Hero.Doom) ((Hero.Doom)cause)
// .onDeath();` -- Java's test-and-call, shared by die() and reallyDie().
void Hero::doomOnDeath(Doom* cause) {
	if (cause != nullptr) {
		cause->onDeath();
	}
}

// Java: @Override public void die(Object cause) (:2183-2249).
//
// PORTED: curAction = null, the ankh scan (blessed preferred), the blessed-ankh
// revive (HP = HT/4, PotionOfHealing::cure, Invulnerability, the TELEPORT
// sample, the revive message, Statistics/Catalog, the ankh detach and the
// GhostHero hook), the unblessed-ankh WndResurrect window (shown synchronously;
// the render-thread hop is a port detail), the Doom cause's onDeath(), the
// SacrificialFire.Marked detach, Actor.fixTime(), super.die() and the call into
// reallyDie().
// SEAMS: SpellSprite::show / GameScene::flash in the blessed branch (UI), and
// the Doom bodies themselves stop at Dungeon::fail (see each implementor).
// Char::die() has no cause parameter in the port, so this override resolves the
// cause from the last damage() source (see lastDamageSource_).
void Hero::die() {
	Doom* cause = nullptr;
	if (lastDamageSource_.has_value()) {
		const Char::DamageSource& src = *lastDamageSource_;
		// A buff source holds a non-owning pointer: Java's reference could
		// never dangle, but the buff may have detached and died between the
		// damage() and this bare die(). Resolve it only while it is still
		// attached to this hero.
		bool stillAttached = true;
		if (src.buff != nullptr) {
			stillAttached = false;
			for (const spd::Ref<buffs::Buff>& b : buffs()) {
				if (b.get() == src.buff) {
					stillAttached = true;
					break;
				}
			}
		}
		if (stillAttached) {
			cause = doomOf(src);
		}
	}
	die(cause);
}

// Port addition: the cause-carrying entry point die() forwards to.
void Hero::die(Doom* cause) {
	lastDamageSource_.reset();
	curAction = nullptr;

	// Java (:2187-2194): look for ankhs, blessed ones preferred. The port's
	// bag-wide walk is Belongings::ItemIterator (getAllItems' traversal).
	spd::Ref<items::Ankh> ankh;
	for (Belongings::ItemIterator it = belongings.iterator(); it.hasNext();) {
		const spd::Ref<items::Item> item = it.next();
		if (item->isInstanceOf(kAnkh)) {
			const spd::Ref<items::Ankh> candidate =
				std::static_pointer_cast<items::Ankh>(item);
			if (ankh == nullptr || candidate->isBlessed()) {
				ankh = candidate;
			}
		}
	}

	if (ankh != nullptr) {
		interrupt();

		if (ankh->isBlessed()) {
			// Java (:2199-2219).
			HP = HT / 4;
			items::potions::PotionOfHealing::cure(*this);
			buffs::Buff::prolong<actors::buffs::Invulnerability>(
				refOf(*this), kInvulnerability,
				actors::buffs::Invulnerability::DURATION);
			// Java: SpellSprite.show(this, SpellSprite.ANKH);
			//       GameScene.flash(0x80FFFF40); -- UI.
			watabou::noosa::Sample::instance().play(Assets::Sounds::TELEPORT);
			spd_utils::GLog::w(
				messages::Messages::get(heroMessages(), "revive"));
			Statistics::ankhsUsed++;
			if (const spd::Class* ankhClass =
			        spd::findClass(kAnkh)) {
				journal::Catalog::countUse(ankhClass);
			}
			ankh->detach(&belongings.backpack);
			for (const spd::Ref<Actor>& a : Actor::chars()) {
				if (std::strcmp(a->javaClassName(), kGhostHero) == 0) {
					static_cast<items::artifacts::DriedRose::GhostHero*>(
						a.get())
						->sayAnhk();
					return;
				}
			}
		} else {
			// Java (:2220-2243). The oracle's comment explains the hack:
			// declare the pending window BEFORE it exists so a save or a
			// rankings submission between here and the callback does not
			// delete the run. The port is single-threaded and runs the
			// render-thread callback synchronously (the UnstableSpellbook
			// convention), so marker and window are installed in one step:
			// the Ref both marks the pending resurrect (Dungeon::saveAll's
			// check) and owns the window until GameScene does.
			const spd::Ref<windows::WndResurrect> wnd =
				spd::makeRef<windows::WndResurrect>(ankh);
			windows::WndResurrect::instance = wnd;
			scenes::GameScene::show(wnd);

			// Java (:2235-2237): if (cause instanceof Hero.Doom)
			// ((Hero.Doom)cause).onDeath();
			doomOnDeath(cause);

			// Java: SacrificialFire.Marked sacMark = buff(...); if != null detach.
			const spd::Ref<buffs::Buff> sacMark = buff(kSacrificialFireMarked);
			if (sacMark != nullptr) {
				sacMark->detach();
			}
		}
		return;
	}

	Actor::fixTime();
	Char::die();
	reallyDie(nullptr, cause);
}

// Port addition: the cause-carrying entry point for a direct die() with an
// explicit Java cause. die() (over Char's parameterless virtual) can only see
// the source recorded by damage(); this overload lets a caller that holds the
// cause hand it straight to Java's `cause instanceof Hero.Doom` logic.
void Hero::die(const Char::DamageSource& cause) {
	die(doomOf(cause));
}

// Java: public static void reallyDie(Object cause) (:2253-2327).
//
// PORTED: the "reveal every discoverable cell, discover secrets" loop,
// Bones::leave(), Dungeon::observe(), GameScene::updateFog(), the belongings
// identify pass (Belongings::identify inlined: its only body is
// item.identify(false) over the iterator, and Belongings.* is outside this
// lane), the item scatter over the neighbouring passable cells, the GhostHero
// sayHeroKilled hook, GameScene::gameOver(), the DEATH sample, the Doom
// cause's onDeath() and Dungeon::deleteGame's run-end path.
// SEAMS: the onDeath bodies themselves stop at their own guarded calls (see
// each implementor).
void Hero::reallyDie(const char* causeClassName, Doom* cause) {
	// The Doom token is what the onDeath tail consumes; a caller that only
	// knows the Java class name still gets Java's `cause instanceof
	// Hero.Doom` answer through doomOf().
	Doom* const resolvedCause =
		cause != nullptr || causeClassName == nullptr
			? cause
			: doomOf(Char::DamageSource(causeClassName));

	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"Hero::reallyDie(): Dungeon.level is null (Java NPEs at "
			"Dungeon.level.length, Hero.java:2255)");
	}
	levels::Level& level = *Dungeon::level;
	const int length = level.length();
	// Java reads the three arrays unchecked: a null array is an NPE and a
	// short one an AIOOBE. The port refuses with the Java exception name.
	if (static_cast<int>(level.map.size()) < length ||
	    level.visited.size() < static_cast<size_t>(length) ||
	    level.discoverable.size() < static_cast<size_t>(length)) {
		if (level.discoverable.empty()) {
			spd::throwJavaException(
				"NullPointerException",
				"Hero::reallyDie(): Dungeon.level.discoverable is null (it "
				"is allocated by cleanWalls; Hero.java:2258)");
		}
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Hero::reallyDie(): Dungeon.level's map/visited/discoverable "
			"arrays are shorter than level.length() (Hero.java:2255-2270)");
	}
	for (int i = 0; i < length; i++) {
		const int32_t terr = level.map[static_cast<size_t>(i)];
		if (!level.discoverable[static_cast<size_t>(i)]) continue;
		level.visited[static_cast<size_t>(i)] = 1;
		if (terr < 0 || terr >= 256) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"Hero::reallyDie(): terrain id %d (Terrain.flags has 256 "
				"entries, Hero.java:2267)",
				static_cast<int>(terr));
		}
		if ((levels::Terrain::flags[static_cast<size_t>(terr)] &
		     levels::Terrain::SECRET) != 0) {
			level.discover(i);
		}
	}

	// Java (:2273-2276).
	Bones::leave();
	Dungeon::observe();
	scenes::GameScene::updateFog();

	// Java (:2278): Dungeon.hero.belongings.identify() -- Belongings::identify
	// is `for (Item item : this) item.identify(false);` and is not ported
	// (Belongings.* is outside this lane), so the exact loop runs here.
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Hero::reallyDie(): Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.belongings, Hero.java:2278)");
	}
	for (Belongings::ItemIterator it = Dungeon::hero->belongings.iterator();
	     it.hasNext();) {
		it.next()->identify(false);
	}

	// Java (:2280-2300): scatter the backpack over neighbouring cells.
	const int32_t heroPos = Dungeon::hero->pos;
	std::vector<int32_t> passableCells;
	for (const int32_t ofs : com::watabou::utils::PathFinder::NEIGHBOURS8) {
		const int32_t cell = heroPos + ofs;
		if (cell < 0 || cell >= length) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"Hero::reallyDie(): neighbour cell %d is outside the "
				"%d-cell level (Hero.java:2285)",
				cell, length);
		}
		if ((level.passable[static_cast<size_t>(cell)] ||
		     level.avoid[static_cast<size_t>(cell)]) &&
		    level.heaps.get(cell) == nullptr) {
			passableCells.push_back(cell);
		}
	}
	utils::Random::shuffle(passableCells);

	std::vector<spd::Ref<items::Item>> items(
		Dungeon::hero->belongings.backpack.items.begin(),
		Dungeon::hero->belongings.backpack.items.end());
	for (const int32_t cell : passableCells) {
		if (items.empty()) {
			break;
		}
		const spd::Ref<items::Item>* const picked = utils::Random::element(items);
		const spd::Ref<items::Item> item = *picked;
		const spd::Ref<items::Heap> dropped = level.drop(item, cell);
		if (dropped != nullptr && dropped->sprite != nullptr) {
			dropped->sprite->drop(heroPos);
		}
		for (size_t i = 0; i < items.size(); i++) {
			if (items[i] == item) {
				items.erase(items.begin() + static_cast<long>(i));
				break;
			}
		}
	}

	// Java (:2302-2306).
	for (const spd::Ref<Actor>& a : Actor::chars()) {
		if (std::strcmp(a->javaClassName(), kGhostHero) == 0) {
			static_cast<items::artifacts::DriedRose::GhostHero*>(a.get())
				->sayHeroKilled();
		}
	}

	// Java (:2308-2320): Game.runOnRenderThread posts
	//   GameScene.gameOver(); Sample.INSTANCE.play(Assets.Sounds.DEATH);
	// then Hero.Doom.onDeath() and Dungeon.deleteGame(curSlot, true).
	// Java posts the callback to the render thread; the port runs such
	// callbacks synchronously (the UnstableSpellbook convention), so the
	// calls happen here in Java's order.
	scenes::GameScene::gameOver();
	watabou::noosa::Sample::instance().play(Assets::Sounds::DEATH);

	// Java (:2316-2318): if (cause instanceof Hero.Doom)
	// ((Hero.Doom)cause).onDeath();
	doomOnDeath(resolvedCause);

	Dungeon::deleteGame(GamesInProgress::curSlot, true);
}

// Java: public void resurrect() (:2653-2685).
void Hero::resurrect() {
	HP = HT;
	live();

	const spd::Ref<items::Item> holsterItem =
		belongings.getItem(
			"com.shatteredpixel.shatteredpixeldungeon.items.bags."
			"MagicalHolster");
	const spd::Ref<items::bags::MagicalHolster> holster =
		std::static_pointer_cast<items::bags::MagicalHolster>(holsterItem);

	buffs::Buff::affect<actors::buffs::LostInventory>(
		refOf(*this),
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LostInventory");
	buffs::Buff::affect<actors::buffs::Invisibility>(
		refOf(*this),
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Invisibility",
		3.0f);
	// lost inventory is dropped in interlevelscene

	// activate items that persist after lost inventory
	for (Belongings::ItemIterator it = belongings.iterator(); it.hasNext();) {
		const spd::Ref<items::Item> i = it.next();
		if (i->isInstanceOf(
				"com.shatteredpixel.shatteredpixeldungeon.items."
				"EquipableItem") &&
		    i->isEquipped(this)) {
			static_cast<items::EquipableItem*>(i.get())->activate(this);
		} else if (i->isInstanceOf(
			           "com.shatteredpixel.shatteredpixeldungeon.items."
			           "artifacts.CloakOfShadows") &&
		           i->keptThroughLostInventory() &&
		           hasTalent(Talent::LIGHT_CLOAK)) {
			static_cast<items::artifacts::CloakOfShadows*>(i.get())
				->activate(this);
		} else if (i->isInstanceOf(
			           "com.shatteredpixel.shatteredpixeldungeon.items."
			           "artifacts.HolyTome") &&
		           i->keptThroughLostInventory() &&
		           hasTalent(Talent::LIGHT_READING)) {
			static_cast<items::artifacts::HolyTome*>(i.get())
				->activate(this);
		} else if (i->isInstanceOf(
			           "com.shatteredpixel.shatteredpixeldungeon.items.wands."
			           "Wand") &&
		           i->keptThroughLostInventory()) {
			items::wands::Wand* const wand =
				static_cast<items::wands::Wand*>(i.get());
			if (holster != nullptr && holster->contains(i.get())) {
				wand->charge(this,
				             items::bags::MagicalHolster::
				                 HOLSTER_SCALE_FACTOR);
			} else {
				wand->charge(this);
			}
		} else if (i->isInstanceOf(
			           "com.shatteredpixel.shatteredpixeldungeon.items.weapon."
			           "melee.MagesStaff") &&
		           i->keptThroughLostInventory()) {
			static_cast<items::weapon::melee::MagesStaff*>(i.get())
				->applyWandChargeBuff(this);
		}
	}

	updateHT(false);
}

// Java: public void live() (:456-462).
void Hero::live() {
	for (const spd::Ref<buffs::Buff>& b : buffs()) {
		if (!b->revivePersists) b->detach();
	}
	buffs::Buff::affect<actors::buffs::Regeneration>(
		refOf(*this),
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Regeneration");
	buffs::Buff::affect<actors::buffs::Hunger>(
		refOf(*this),
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hunger");
}

// Java: public int tier() (:464-473).
int32_t Hero::tier() {
	const spd::Ref<items::armor::Armor> armor = belongings.armor();
	if (armor != nullptr &&
	    armor->isInstanceOf(
	        "com.shatteredpixel.shatteredpixeldungeon.items.armor."
	        "ClassArmor")) {
		// Java: armor instanceof ClassArmor -> 6 (the hero's own armor
		// always shows the top avatar tier).
		return 6;
	} else if (armor != nullptr) {
		return armor->tier;
	} else {
		return 0;
	}
}

// ---------------------------------------------------------------------------
// Methods Hero.java overrides on Char members the port has no base
// declaration for -- LOUD STUBS with reduced signatures.
// ---------------------------------------------------------------------------

int32_t Hero::glyphLevel(const char* glyphClassName) {
	if (belongings.armor() != nullptr &&
	    belongings.armor()->hasGlyph(glyphClassName, this)) {
		return spd::Math::max(Char::glyphLevel(glyphClassName),
		                      belongings.armor()->buffedLvl());
	} else {
		const spd::Ref<spells::BodyForm::BodyFormBuff> bodyForm =
			std::static_pointer_cast<spells::BodyForm::BodyFormBuff>(
				buff(kBodyForm));
		if (bodyForm != nullptr && bodyForm->glyph() != nullptr &&
		    std::strcmp(bodyForm->glyph()->javaClassName(),
		                glyphClassName) == 0) {
			return belongings.armor() != nullptr
				? belongings.armor()->buffedLvl()
				: 0;
		}
		return Char::glyphLevel(glyphClassName);
	}
}

// Java: public void damage(int dmg, Object src) (:1639-1724).
//
// Wired: the time-stasis gate, the interrupt gate (src instanceof
// Hunger/Viscosity.DeferedDamage by class name), Drowsy, Endure, the challenge
// and meditate reductions, CapeOfThorns, WarriorFoodImmunity, RingOfTenacity,
// the HP/shield bookkeeping and DuelParticipant. Only the red screen flash
// (GameScene/Sample) still refuses.
void Hero::damage(int32_t dmg, const Char::DamageSource& src) {
	if (buff(kTimekeepersHourglassTimeStasis) != nullptr ||
	    buff(kTimeStasis) != nullptr) {
		// Java (:1640-1643): frozen in time, the hit is ignored entirely.
		return;
	}

	// regular damage interrupt, triggers on any damage except specific mild
	// DOT effects
	const bool srcIsHunger = src.isInstanceOf(kHunger);
	const bool srcIsDeferredDamage = src.isInstanceOf(kViscosityDeferedDamage);
	if (!(srcIsHunger || srcIsDeferredDamage) && damageInterrupt) {
		interrupt();
	}

	const spd::Ref<actors::buffs::Drowsy> drowsy =
		std::static_pointer_cast<actors::buffs::Drowsy>(buff(kDrowsy));
	if (drowsy != nullptr) {
		drowsy->detach();
		// Java: GLog.w(Messages.get(this, "pain_resist")) -- GLog unported.
	}

	// temporarily assign to a float to avoid rounding a bunch
	float damage = static_cast<float>(dmg);

	if (src.character == nullptr) {
		// reduce damage here if it isn't coming from a character (if it is we
		// already reduced it)
		const spd::Ref<abilities::warrior::EndureTracker> endure =
			std::static_pointer_cast<abilities::warrior::EndureTracker>(
				buff(kEndureTracker));
		if (endure != nullptr) {
			damage = endure->adjustDamageTaken(static_cast<float>(dmg));
		}
		// the same also applies to challenge scroll damage reduction
		if (buff(kChallengeArena) != nullptr) {
			damage *= 0.67f;
		}
		// and to monk meditate damage reduction
		if (buff(kMeditateResistance) != nullptr) {
			damage *= 0.2f;
		}
	}

	const spd::Ref<items::artifacts::CapeOfThorns::Thorns> thorns =
		std::static_pointer_cast<items::artifacts::CapeOfThorns::Thorns>(
			buff(kCapeOfThornsThorns));
	if (thorns != nullptr) {
		damage = static_cast<float>(thorns->proc(
			static_cast<int32_t>(damage), src.character, this));
	}

	if (buff(kWarriorFoodImmunity) != nullptr) {
		const int32_t ironStomach =
			pointsInTalent(Talent::IRON_STOMACH);
		if (ironStomach == 1) {
			damage /= 4.0f;
		} else if (ironStomach == 2) {
			damage = 0.0f;
		}
	}

	dmg = spd::Math::round(damage);

	// we ceil this one to avoid letting the player easily take 0 dmg from
	// tenacity early
	dmg = javaCeilToInt(static_cast<double>(
		static_cast<float>(dmg) *
		items::rings::RingOfTenacity::effectiveDamageMultiplier(*this)));

	int preHP = HP + shielding();
	if (srcIsHunger) preHP -= shielding();
	// Char::die() has no cause parameter in the port: record this hit's
	// source so Hero::die() can run Java's `cause instanceof Hero.Doom`
	// tails -- also for a direct die() after a non-lethal hit. die()
	// consumes it; the next damage() overwrites it.
	lastDamageSource_ = src;
	Char::damage(dmg, src);
	int postHP = HP + shielding();
	if (srcIsHunger) postHP -= shielding();
	const int effectiveDamage = preHP - postHP;

	if (effectiveDamage <= 0) return;

	const spd::Ref<abilities::duelist::DuelParticipant> duel =
		std::static_pointer_cast<abilities::duelist::DuelParticipant>(
			buff(kDuelParticipant));
	if (duel != nullptr) {
		duel->addDamage(effectiveDamage);
	}

	// flash red when hit for serious damage
	const float percentDMG =
		static_cast<float>(effectiveDamage) / static_cast<float>(preHP);
	const float percentHP =
		1.0f - (static_cast<float>(HT - postHP) / static_cast<float>(HT));
	// The flash intensity increases primarily based on damage taken and
	// secondarily on missing HP.
	const float flashIntensity =
		0.25f * (percentDMG * percentDMG) / percentHP;
	// if the intensity is very low don't flash at all
	if (flashIntensity >= 0.05f) {
		// Java (:1710-1723): the capped intensity drives GameScene.flash
		// (red screen) and the HEALTH_WARN/HEALTH_CRITICAL Sample calls --
		// UI and audio, both unported. The semantic tail (interrupt on
		// serious damage) is kept.
		if (isAlive()) {
			interrupt();
			damageInterrupt = true;
		}
	}
}

// Java: public String defenseVerb() (:617-644). The Combo, RoundShield and
// Monk Focus branches are wired; the RoundShield mutation lives in
// RoundShield::guardDefenseVerb because GuardTracker is complete only there.
spd::String Hero::defenseVerb() {
	static const messages::MessageClass kMonkMessages{
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Monk", nullptr};

	const spd::Ref<buffs::Combo::ParryTracker> parry =
		std::static_pointer_cast<buffs::Combo::ParryTracker>(
			buff(kComboParryTracker));
	if (parry != nullptr) {
		parry->parried = true;
		const spd::Ref<buffs::Combo> combo =
			std::static_pointer_cast<buffs::Combo>(
				buff("com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
				     "Combo"));
		if (combo == nullptr || combo->getComboCount() < 9 ||
		    pointsInTalent(Talent::ENHANCED_COMBO) < 2) {
			parry->detach();
		}
		return messages::Messages::get(&kMonkMessages, "parried");
	}

	const spd::Ref<actors::buffs::Buff> guard =
		buff(kRoundShieldGuardTracker);
	if (guard != nullptr) {
		return items::weapon::melee::RoundShield::guardDefenseVerb(*guard);
	}

	const spd::Ref<buffs::MonkEnergy::MonkAbility::Focus::FocusBuff> focus =
		std::static_pointer_cast<
			buffs::MonkEnergy::MonkAbility::Focus::FocusBuff>(
			buff(kMonkFocus));
	if (focus != nullptr) {
		focus->detach();
		// Java: if (sprite != null && sprite.visible)
		//           Sample HIT_PARRY, pitch Random.Float(0.96f, 1.05f).
		if (sprite != nullptr && sprite->visible) {
			watabou::noosa::Sample::instance().play(
				Assets::Sounds::HIT_PARRY, 1.0f,
				watabou::utils::Random::Float(0.96f, 1.05f));
		}
		return messages::Messages::get(&kMonkMessages, "parried");
	}

	return Char::defenseVerb();
}

// Java: public void hitSound(float pitch) (:435-445).
// The weapon branch delegates to attackingWeapon()->hitSound (which may be a
// subclass override); the unarmed branches are Char::hitSound with Java's
// pitch factors.
void Hero::hitSound(float pitch) {
	if (!fightingUnarmed()) {
		const spd::Ref<items::KindOfWeapon> wep = belongings.attackingWeapon();
		if (wep == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Hero::hitSound: attackingWeapon is null (Java NPE'd at "
				"belongings.attackingWeapon().hitSound, Hero.java:438)");
		}
		wep->hitSound(pitch);
		return;
	}
	if (items::rings::Ring::getBuffedBonus(*this, kRingOfForceForce) > 0) {
		// pitch deepens by 2.5% (additive) per point of strength, down to 75%
		Char::hitSound(
			pitch * utils::GameMath::gate(0.75f, 1.25f - 0.025f * STR(), 1.0f));
	} else {
		Char::hitSound(pitch * 1.1f);
	}
}

// Java: public boolean blockSound(float pitch) (:447-454).
bool Hero::blockSound(float pitch) {
	if (belongings.weapon() != nullptr &&
	    belongings.weapon()->defenseFactor(this) >= 4) {
		watabou::noosa::Sample::instance().play(Assets::Sounds::HIT_PARRY, 1.0f,
		                                       pitch);
		return true;
	}
	return Char::blockSound(pitch);
}

// Java: public float attackDelay() (:790-820). Every factor is wired,
// including Scimitar.SwordDance's +0.6 speed when unarmed.
float Hero::attackDelay() {
	const spd::Ref<talent::LethalMomentumTracker> lethalMomentum =
		std::static_pointer_cast<talent::LethalMomentumTracker>(
			buff(kLethalMomentumTracker));
	if (lethalMomentum != nullptr) {
		lethalMomentum->detach();
		return 0.0f;
	}

	float delay = 1.0f;

	if (!fightingUnarmed()) {
		return delay * belongings.attackingWeapon()->delayFactor(this);
	} else {
		float speed = items::rings::RingOfFuror::attackSpeedMultiplier(*this);

		if (buff(kSwordDance) != nullptr) {
			// ditto for furor + sword dance!
			speed += 0.6f;
		}

		if (items::rings::RingOfForce::unarmedGetsWeaponAugment(*this)) {
			delay = static_cast<items::weapon::Weapon*>(
			            belongings.weapon().get())
			            ->augment.delayFactor(delay);
		}

		return delay / speed;
	}
}

// Java: public boolean shoot(Char enemy, MissileWeapon wep) (:475-498).
// The ported MissileWeapon is a KindOfWeapon, so the reduced signature keeps
// Java's flow. PORTED: the thrown-weapon swap, Char::attack, Invisibility
// dispel, the Gladiator Combo and the Duelist's Sai.ComboStrikeTracker.
bool Hero::shoot(Char* enemy, items::KindOfWeapon* wep) {
	if (enemy == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Hero::shoot(): enemy is null (Java NPEs at enemy.alignment, "
			"Hero.java:478)");
	}

	attackTarget_ = enemy;
	const bool wasEnemy =
		enemy->alignment == Alignment::ENEMY ||
		(isMimic(*enemy) && enemy->alignment == Alignment::NEUTRAL);

	// Java: belongings.thrownWeapon = wep; ... belongings.thrownWeapon = null.
	// The port's slot is a Ref, so recover the shared owner the way Item's
	// selfRef() rule does (an unmanaged item refuses loudly).
	spd::Ref<items::KindOfWeapon> wepRef;
	if (wep != nullptr) {
		wepRef = std::static_pointer_cast<items::KindOfWeapon>(
			wep->weak_from_this().lock());
		if (wepRef == nullptr) {
			spd::throwJavaException(
				"IllegalStateException",
				"Hero::shoot(): an unmanaged weapon (%s) cannot be passed "
				"where Java passed a live reference; construct it with "
				"spd::makeRef",
				wep->javaClassName());
		}
	}
	belongings.thrownWeapon = wepRef;
	const bool hit = attack(enemy);
	buffs::Invisibility::dispel();
	belongings.thrownWeapon = nullptr;

	if (hit && subClass == HeroSubClass::GLADIATOR && wasEnemy) {
		buffs::Buff::affect<buffs::Combo>(refOf(*this), kCombo)->hit(*enemy);
	}

	if (hit && heroClass == HeroClass::DUELIST && wasEnemy) {
		buffs::Buff::affect<items::weapon::melee::Sai::ComboStrikeTracker>(
			refOf(*this), kSaiComboStrikeTracker)
			->addHit(*attackTarget_);
	}

	attackTarget_ = nullptr;
	return hit;
}

// ---------------------------------------------------------------------------
// Rest (:1516-1532).
// ---------------------------------------------------------------------------

void Hero::rest(bool fullRest) {
	spendAndNextConstant(TIME_TO_REST);

	// Java: the HOLD_FAST and PATIENT_STRIKE talent blocks.
	if (hasTalent(Talent::HOLD_FAST)) {
		if (heroClass != HeroClass::WARRIOR ||
		    buff("com.shatteredpixel.shatteredpixeldungeon.items.BrokenSeal$"
		         "WarriorShield") != nullptr) {
			buffs::Buff::affect<actors::buffs::HoldFast>(refOf(*this), kHoldFast)
				->pos = pos;
		}
	}
	if (hasTalent(Talent::PATIENT_STRIKE)) {
		// Java: Buff.affect(Dungeon.hero, PatientStrikeTracker.class).pos =
		// Dungeon.hero.pos; -- the tracker is ported (Talent.h), Dungeon.hero
		// is Java's dereference (NPE when absent).
		if (!Dungeon::hero) {
			spd::throwJavaException(
				"NullPointerException",
				"Hero::rest(): Dungeon.hero is null (Java NPEs at "
				"Dungeon.hero.pos, Hero.java:1524)");
		}
		buffs::Buff::affect<talent::PatientStrikeTracker>(
			Dungeon::hero, "com.shatteredpixel.shatteredpixeldungeon.actors."
		                   "hero.Talent$PatientStrikeTracker")
			->pos = Dungeon::hero->pos;
	}

	if (!fullRest) {
		if (sprite != nullptr) {
			// Java: sprite.showStatus(DEFAULT, Messages.get(this, "wait")).
			sprite->showStatus(
				sprites::CharSprite::DEFAULT,
				messages::Messages::get(heroMessages(), "wait"));
		}
	}
	resting = fullRest;
}

// ---------------------------------------------------------------------------
// Helpers.
// ---------------------------------------------------------------------------

levels::Level& Hero::requireLevel() {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "Hero::requireLevel(): Dungeon.level is null");
	}
	return *Dungeon::level;
}

bool Hero::fovAt(int32_t cell) const {
	if (cell < 0 || static_cast<size_t>(cell) >= fieldOfView.size()) {
		// Java would AIOOBE (or NPE on a null array).
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Hero::fovAt(%d): fieldOfView has %d entries", cell,
			static_cast<int>(fieldOfView.size()));
	}
	return fieldOfView[static_cast<size_t>(cell)] != 0;
}

}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
