// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.AntiMagic
// (SPN v4.0.3), implementation. AntiMagic.h owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/AntiMagic.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace armor {
namespace glyphs {

namespace {

using Random = spd::game::com::watabou::utils::Random;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.AntiMagic";
const char* const kPrefix =
	"com.shatteredpixel.shatteredpixeldungeon.";

}  // namespace

// Java (:78-133): the HashSet<Class> in insertion order, each element the JVM
// binary name (nested classes use '$'). The port's set representation is an
// ArrayList of names -- Buff.h/Char.h pin why (no std::hash<spd::String>).
const spd::ArrayList<spd::String> AntiMagic::RESISTS = {
	kPrefix + spd::String("actors.buffs.MagicalSleep"),
	kPrefix + spd::String("actors.buffs.Charm"),
	kPrefix + spd::String("actors.buffs.Weakness"),
	kPrefix + spd::String("actors.buffs.Vulnerable"),
	kPrefix + spd::String("actors.buffs.Hex"),
	kPrefix + spd::String("actors.buffs.Degrade"),

	kPrefix + spd::String("levels.traps.DisintegrationTrap"),
	kPrefix + spd::String("levels.traps.GrimTrap"),

	kPrefix + spd::String("items.bombs.ArcaneBomb"),
	kPrefix + spd::String("items.bombs.HolyBomb$HolyDamage"),
	kPrefix + spd::String("items.scrolls.ScrollOfRetribution"),
	kPrefix + spd::String("items.scrolls.exotic.ScrollOfPsionicBlast"),
	kPrefix + spd::String("items.scrolls.ScrollOfTeleportation"),
	kPrefix + spd::String("items.weapon.missiles.darts.HolyDart"),

	kPrefix + spd::String("actors.hero.spells.GuidingLight"),
	kPrefix + spd::String("actors.hero.spells.HolyWeapon"),
	kPrefix + spd::String("actors.hero.spells.Sunray"),
	kPrefix + spd::String("actors.hero.spells.HolyLance"),
	kPrefix + spd::String("actors.hero.spells.Smite"),
	kPrefix + spd::String("actors.hero.spells.Judgement"),

	kPrefix + spd::String("actors.hero.abilities.mage.ElementalBlast"),
	kPrefix + spd::String("items.wands.CursedWand"),
	kPrefix + spd::String("items.wands.WandOfBlastWave"),
	kPrefix + spd::String("items.wands.WandOfDisintegration"),
	kPrefix + spd::String("items.wands.WandOfFireblast"),
	kPrefix + spd::String("items.wands.WandOfFrost"),
	kPrefix + spd::String("items.wands.WandOfLightning"),
	kPrefix + spd::String("items.wands.WandOfLivingEarth"),
	kPrefix + spd::String("items.wands.WandOfMagicMissile"),
	kPrefix + spd::String("items.wands.WandOfPrismaticLight"),
	kPrefix + spd::String("items.wands.WandOfTransfusion"),
	kPrefix + spd::String("items.wands.WandOfWarding$Ward"),

	kPrefix + spd::String("items.artifacts.ChaliceOfBlood"),

	kPrefix + spd::String("actors.hero.abilities.duelist.ElementalStrike"),
	kPrefix + spd::String("items.weapon.enchantments.Blazing"),
	kPrefix + spd::String("items.weapon.enchantments.Shocking"),
	kPrefix + spd::String("items.weapon.enchantments.Grim"),
	kPrefix + spd::String("items.weapon.enchantments.Crystal"),

	kPrefix + spd::String("actors.hero.abilities.mage.WarpBeacon"),

	kPrefix + spd::String("actors.mobs.DM100$LightningBolt"),
	kPrefix + spd::String("actors.mobs.Shaman$EarthenBolt"),
	kPrefix + spd::String("actors.mobs.CrystalWisp$LightBeam"),
	kPrefix + spd::String("actors.mobs.Warlock$DarkBolt"),
	kPrefix + spd::String("actors.mobs.Eye$DeathGaze"),
	kPrefix + spd::String("actors.mobs.YogFist$BrightFist$LightBeam"),
	kPrefix + spd::String("actors.mobs.YogFist$DarkFist$DarkBolt"),
};

// Java (:135-140): no proc effect, triggers in Char.damage.
int AntiMagic::proc(Armor& armor, actors::Char& attacker,
                    actors::Char& defender, int damage) {
	(void)armor;
	(void)attacker;
	(void)defender;
	return damage;
}

// Java (:138-145). Both multiplier evaluations happen in Java too; the
// multiplier is the ported genericProcChanceMultiplier, so level >= 0 is
// reachable once Dungeon.hero exists (it dereferences hero.alignment).
int AntiMagic::drRoll(actors::Char& owner, int level) {
	if (level == -1) {
		return 0;
	}
	return Random::NormalIntRange(
		spd::Math::round(static_cast<float>(level) *
		                 genericProcChanceMultiplier(owner)),
		spd::Math::round((3.0f + static_cast<float>(level) * 1.5f) *
		                 genericProcChanceMultiplier(owner)));
}

const char* AntiMagic::javaClassName() const {
	return kName;
}

bool AntiMagic::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Armor::Glyph::isInstanceOf(javaClassName);
}

const messages::MessageClass* AntiMagic::messageClass() const {
	static const messages::MessageClass kChain{
		kName, Armor::Glyph::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.glyphs.AntiMagic",
	AntiMagic);

}  // namespace

}  // namespace glyphs
}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
