// SPD-MCU -- port of ...actors.mobs.Skeleton. See Skeleton.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Skeleton.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Skeleton";

// -fno-rtti class tests spell the exact dotted Java name (Buff.h's rule).
const char* const kAscensionChallenge =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AscensionChallenge";
const char* const kRockArmor =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfLivingEarth$RockArmor";
const char* const kEarthrootArmor =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Earthroot$Armor";
const char* const kMagicImmune =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
const char* const kShieldOfLightTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"ShieldOfLight$ShieldOfLightTracker";
const char* const kHolyArmBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"HolyWard$HolyArmBuff";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Skeleton", Skeleton);
}  // namespace

// Java's instance initializer (:49-63).
Skeleton::Skeleton() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.SkeletonSprite";

	HP = HT = 25;
	defenseSkill_ = 9;

	EXP = 5;
	maxLvl = 10;

	// Java: loot = Generator.Category.WEAPON; (:58) -- the port's typed slot
	// is lootCategory and `loot` stays null (Mob.h's field note).
	lootCategory = items::Generator::Category::WEAPON;
	lootChance_ = 0.1667f;  // by default, see lootChance()

	properties_.add(Char::Property::UNDEAD);
	properties_.add(Char::Property::INORGANIC);
}

const char* Skeleton::javaClassName() const {
	return kName;
}

// Java: return Random.NormalIntRange( 2, 10 ); (:67)
int32_t Skeleton::damageRoll() {
	return Random::NormalIntRange(2, 10);
}

// Java: @Override public void die(Object cause) (:70-141)
void Skeleton::die() {
	// Java: super.die( cause ); (:73)
	Mob::die();

	// Java: if (cause == Chasm.class) return; (:75)
	// The cause parameter is gone with Char's (Char.h): Char::die() documents
	// the same drop. Chasm has no C++ port, and no death in this build can
	// carry that cause (it comes from the unported chasm-fall path), so the
	// early return is unreachable. Falling through runs the explosion, which
	// is what Java does for every other cause.

	bool heroKilled = false;
	for (std::size_t i = 0; i < PathFinder::NEIGHBOURS8.size(); i++) {
		// Java: Char ch = findChar( pos + PathFinder.NEIGHBOURS8[i] ); (:79)
		Char* const ch =
			Actor::findChar(pos + PathFinder::NEIGHBOURS8[i]);
		if (ch == nullptr || !ch->isAlive()) {
			continue;
		}

		// Java: int damage = Math.round(Random.NormalIntRange(6, 12));
		// (:81) -- NormalIntRange already returns an int, so Math.round is
		// the identity; kept as the explicit float round below with the
		// Ascension product.
		int32_t damage = Random::NormalIntRange(6, 12);

		// Java: damage = Math.round( damage *
		//     AscensionChallenge.statModifier(this) ); (:82)
		// statModifier is exactly 1 with no hero, or with a hero that has no
		// AscensionChallenge attached (AscensionChallenge.java:105-108), so
		// the product is float(damage) and Math.round(float) -- floor(x+0.5f)
		// as an int -- is the identity for the positive values above. A hero
		// that DOES carry the buff needs the unported modifiers map
		// (AscensionChallenge.java:109-125): refuse, never guess a factor.
		Char* const heroChar = Dungeon::heroChar();
		if (heroChar != nullptr &&
		    heroChar->buff(kAscensionChallenge) != nullptr) {
			spd::throwJavaException(
				"UnsupportedOperationException",
				"Skeleton::die() is not implemented yet: it needs "
				"AscensionChallenge::statModifier's modifiers map "
				"(AscensionChallenge.java:105-125), which is not ported");
		}
		const float scale = 1.0f;
		damage = static_cast<int32_t>(
			std::floor(static_cast<float>(damage) * scale + 0.5f));

		// all sources of DR are 2x effective vs. bone explosion
		// this does not consume extra uses of rock armor and earthroot armor

		// Java: WandOfLivingEarth.RockArmor rockArmor =
		//     ch.buff(WandOfLivingEarth.RockArmor.class);
		//     if (rockArmor != null) { ... absorb, % reduction twice ... }
		// (:87-92). RockArmor is unported and a test double CAN attach it.
		if (ch->buff(kRockArmor) != nullptr) {
			spd::throwJavaException(
				"UnsupportedOperationException",
				"Skeleton::die() is not implemented yet: it needs "
				"WandOfLivingEarth$RockArmor::absorb (Skeleton.java:87-92), "
				"which is not ported");
		}

		// Java: Earthroot.Armor armor = ch.buff( Earthroot.Armor.class );
		//     if (damage > 0 && armor != null) { ... flat reduction twice ... }
		// (:94-99). Earthroot$Armor is unported.
		if (damage > 0 && ch->buff(kEarthrootArmor) != nullptr) {
			spd::throwJavaException(
				"UnsupportedOperationException",
				"Skeleton::die() is not implemented yet: it needs "
				"Earthroot$Armor::absorb (Skeleton.java:94-99), which is "
				"not ported");
		}

		// Java: if (ch.buff(MagicImmune.class) == null) { ... } (:101-122)
		if (ch->buff(kMagicImmune) == nullptr) {
			// Java: ShieldOfLight.ShieldOfLightTracker shield =
			//     ch.buff(ShieldOfLight.ShieldOfLightTracker.class);
			//     if (shield != null && shield.object == id()) { ... }
			// (:102-107). The tracker is unported; even its `object == id()`
			// comparison cannot be evaluated, so its mere presence refuses
			// (rather than guessing which branch Java would take).
			if (ch->buff(kShieldOfLightTracker) != nullptr) {
				spd::throwJavaException(
					"UnsupportedOperationException",
					"Skeleton::die() is not implemented yet: it needs "
					"ShieldOfLight$ShieldOfLightTracker's object/id(), "
					"Talent points and TargetHealthIndicator "
					"(Skeleton.java:102-107), which are not ported");
			}

			// Java: else if (ch == Dungeon.hero
			//         && Dungeon.hero.heroClass != HeroClass.CLERIC
			//         && Dungeon.hero.hasTalent(Talent.SHIELD_OF_LIGHT)
			//         && TargetHealthIndicator.instance.target() == this) {
			//     if (Random.Int(6) < 1 + pointsInTalent(...)) damage -= 2; }
			// (:108-116). The target() check is unported; refusing when the
			// first three conditions hold never guesses whether it matched.
			if (ch == Dungeon::hero.get() &&
			    Dungeon::hero->heroClass != hero::HeroClass::CLERIC &&
			    Dungeon::hero->hasTalent(hero::Talent::SHIELD_OF_LIGHT)) {
				spd::throwJavaException(
					"UnsupportedOperationException",
					"Skeleton::die() is not implemented yet: it needs "
					"TargetHealthIndicator::instance.target() and "
					"Talent points (Skeleton.java:108-116), which are not "
					"ported");
			}

			// Java: if (ch.buff(HolyWard.HolyArmBuff.class) != null){
			//     damage -= Dungeon.hero.subClass == HeroSubClass.PALADIN ? 6 : 2;
			// } (:118-121). HolyArmBuff is unported.
			if (ch->buff(kHolyArmBuff) != nullptr) {
				spd::throwJavaException(
					"UnsupportedOperationException",
					"Skeleton::die() is not implemented yet: it needs "
					"Hero::subClass and HolyWard$HolyArmBuff "
					"(Skeleton.java:118-121), which are not ported");
			}
		}

		// Java: damage = Math.max( 0, damage - (ch.drRoll() + ch.drRoll()) );
		// (:125) -- Java evaluates the left drRoll() first; sequence them.
		const int32_t dr1 = ch->drRoll();
		const int32_t dr2 = ch->drRoll();
		damage = std::max(0, damage - (dr1 + dr2));

		// Java: ch.damage( damage, this ); (:126)
		ch->damage(damage, Char::DamageSource(*this));

		// Java: if (ch == Dungeon.hero && !ch.isAlive()) heroKilled = true;
		// (:127-129)
		if (ch == Dungeon::hero.get() && !ch->isAlive()) {
			heroKilled = true;
		}
	}

	// Java: if (Dungeon.level.heroFOV[pos]) {
	//     Sample.INSTANCE.play( Assets.Sounds.BONES );
	// } (:133-135)
	// Dungeon.level is dereferenced directly in Java: a null level is an NPE.
	// heroFOV is a plain boolean[] there: a null array is an NPE and an
	// out-of-range pos an ArrayIndexOutOfBoundsException; reproduce both
	// instead of a vector read.
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"Skeleton::die(): Dungeon.level is null (Java NPEs at "
			"Dungeon.level.heroFOV, Skeleton.java:133)");
	}
	levels::Level& level = *Dungeon::level;
	if (level.heroFOV.empty()) {
		spd::throwJavaException(
			"NullPointerException",
			"Skeleton::die(): Dungeon.level.heroFOV is null (Skeleton.java:"
			"133)");
	}
	if (pos < 0 || static_cast<std::size_t>(pos) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Skeleton::die(): pos %d outside heroFOV (Skeleton.java:133)",
			pos);
	}
	if (level.heroFOV[static_cast<std::size_t>(pos)]) {
		// Sample.INSTANCE.play(Assets.Sounds.BONES) is audio only: Sample
		// and Assets are unported, and no gameplay state depends on the
		// sound, so it is skipped rather than calling an unported class.
	}

	// Java: if (heroKilled) {
	//     Dungeon.fail( this );
	//     GLog.n( Messages.get(this, "explo_kill") );
	// } (:137-140)
	if (heroKilled) {
		spd::throwJavaException(
			"UnsupportedOperationException",
			"Skeleton::die() is not implemented yet: it needs Dungeon::fail "
			"and GLog (Skeleton.java:137-140), which are not ported");
	}
}

// Java: @Override public float lootChance() (:143-148)
//   //each drop makes future drops 1/3 as likely
//   // so loot chance looks like: 1/6, 1/18, 1/54, 1/162, etc.
//   return super.lootChance()
//       * (float)Math.pow(1/3f, Dungeon.LimitedDrops.SKELE_WEP.count);
// 1/3f is a float, widened to double for Math.pow, then the result is cast
// back to float -- reproduced exactly. Mob::lootChance() is the hero-less
// field read; with a hero it refuses (rings/talents/trinkets are unported).
float Skeleton::lootChance() {
	return Mob::lootChance() *
	       static_cast<float>(std::pow(
	           static_cast<double>(1.0f / 3.0f),
	           static_cast<double>(
	               Dungeon::LimitedDrops::SKELE_WEP.count)));
}

// Java: @Override public Item createLoot() (:150-154)
spd::Ref<items::Item> Skeleton::createLoot() {
	// Java: Dungeon.LimitedDrops.SKELE_WEP.count++; (:152)
	Dungeon::LimitedDrops::SKELE_WEP.count++;
	// Java: return super.createLoot(); (:153)
	return Mob::createLoot();
}

// Java: @Override public int attackSkill( Char target ) { return 12; }
// (:156-159)
int32_t Skeleton::attackSkill(Char* target) {
	(void)target;
	return 12;
}

// Java: @Override public int drRoll() {
//     return super.drRoll() + Random.NormalIntRange(0, 5);
// } (:161-164)
// The two calls are sequenced explicitly: both draw from Random and C++ does
// not order operands of `+`, while Java evaluates left to right.
int32_t Skeleton::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 5);
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
