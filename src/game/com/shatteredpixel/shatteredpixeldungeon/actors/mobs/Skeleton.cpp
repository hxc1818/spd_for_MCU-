// SPD-MCU -- port of ...actors.mobs.Skeleton. See Skeleton.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Skeleton.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "compat/Bundle.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AscensionChallenge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/HolyWard.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/ShieldOfLight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfLivingEarth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Earthroot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/TargetHealthIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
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
		damage = spd::Math::round(
			static_cast<float>(damage) *
			buffs::AscensionChallenge::statModifier(*this));

		// all sources of DR are 2x effective vs. bone explosion
		// this does not consume extra uses of rock armor and earthroot armor

		// Java: WandOfLivingEarth.RockArmor rockArmor =
		//     ch.buff(WandOfLivingEarth.RockArmor.class);
		//     if (rockArmor != null) {
		//         int preDmg = damage;
		//         damage = rockArmor.absorb(damage);
		//         damage *= Math.round(damage/(float)preDmg); }
		// (:87-92). The dotted-name query is exact (-fno-rtti), so the cast
		// to the concrete buff is Java's checked cast.
		const spd::Ref<buffs::Buff> rockArmorBuff = ch->buff(kRockArmor);
		if (rockArmorBuff != nullptr) {
			const int32_t preDmg = damage;
			damage = static_cast<items::wands::WandOfLivingEarth::RockArmor*>(
				rockArmorBuff.get())
				->absorb(damage);
			// preDmg is a 6-12+ roll, so the Java float division is defined.
			damage *= static_cast<int32_t>(spd::Math::round(
				static_cast<float>(damage) / static_cast<float>(preDmg)));
		}

		// Java: Earthroot.Armor armor = ch.buff( Earthroot.Armor.class );
		//     if (damage > 0 && armor != null) {
		//         int preDmg = damage;
		//         damage = armor.absorb( damage );
		//         damage -= (preDmg - damage); }
		// (:94-99).
		const spd::Ref<buffs::Buff> earthrootBuff = ch->buff(kEarthrootArmor);
		if (damage > 0 && earthrootBuff != nullptr) {
			const int32_t preDmg = damage;
			damage = static_cast<plants::Earthroot::Armor*>(earthrootBuff.get())
				->absorb(damage);
			damage -= (preDmg - damage);
		}

		// Java: if (ch.buff(MagicImmune.class) == null) { ... } (:101-122)
		if (ch->buff(kMagicImmune) == nullptr) {
			// Java: ShieldOfLight.ShieldOfLightTracker shield =
			//     ch.buff(ShieldOfLight.ShieldOfLightTracker.class);
			//     if (shield != null && shield.object == id()) { ... }
			// (:102-107). object is exposed through Buff::buffObject().
			const spd::Ref<buffs::Buff> shield =
				ch->buff(kShieldOfLightTracker);
			if (shield != nullptr && shield->buffObject() == id()) {
				if (Dungeon::hero == nullptr) {
					spd::throwJavaException(
						"NullPointerException",
						"Skeleton::die(): Dungeon.hero is null "
						"(Skeleton.java:104)");
				}
				const int32_t min =
					1 + Dungeon::hero->pointsInTalent(
					        hero::Talent::SHIELD_OF_LIGHT);
				damage -= Random::NormalIntRange(min, 2 * min);
				damage -= Random::NormalIntRange(min, 2 * min);  // twice
				damage = std::max<int32_t>(damage, 0);
			} else if (ch == Dungeon::hero.get() &&
			           Dungeon::hero->heroClass != hero::HeroClass::CLERIC &&
			           Dungeon::hero->hasTalent(
			               hero::Talent::SHIELD_OF_LIGHT) &&
			           ui::TargetHealthIndicator::instance != nullptr &&
			           ui::TargetHealthIndicator::instance->target() ==
			               this) {
				// 33/50%
				if (Random::Int(6) <
				    1 + Dungeon::hero->pointsInTalent(
				            hero::Talent::SHIELD_OF_LIGHT)) {
					damage -= 2;  // doubled
				}
			}

			// Java: if (ch.buff(HolyWard.HolyArmBuff.class) != null){
			//     damage -= Dungeon.hero.subClass == HeroSubClass.PALADIN
			//               ? 6 : 2; } (:118-121)
			if (ch->buff(kHolyArmBuff) != nullptr) {
				if (Dungeon::hero == nullptr) {
					spd::throwJavaException(
						"NullPointerException",
						"Skeleton::die(): Dungeon.hero is null "
						"(Skeleton.java:120)");
				}
				damage -= Dungeon::hero->subClass ==
						          hero::HeroSubClass::PALADIN
						      ? 6
						      : 2;
			}
		}

		// Java: damage = Math.max( 0, damage - (ch.drRoll() + ch.drRoll()) );
		// (:125) -- Java evaluates the left drRoll() first; sequence them.
		const int32_t dr1 = ch->drRoll();
		const int32_t dr2 = ch->drRoll();
		damage = std::max<int32_t>(0, damage - (dr1 + dr2));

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
		Dungeon::fail(spd::findClass(javaClassName()));
		utils::GLog::n(messages::Messages::get(messageClass(), "explo_kill"));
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
